// qpi-ai-demo: Quectel Pi M2 自实现 YOLOv5 推理管线
//
// 与直接调用厂商 rknn_yolov5_demo 不同，本程序在 demo 内部完整实现
// “图像解码 -> letterbox 预处理 -> INT8 量化 -> NPU 推理 -> 后处理解码
//  -> NMS -> 画框输出”全链路，用于展示 NPU 的实际使用方式。
//
// 用法: qpi-ai-demo <model.rknn> <image.jpg> <out.jpg> [loops]
//
// 依赖: librknnrt（官方 SDK 的 rknpu2 提供），图像编解码使用 stb。

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include <vector>
#include <string>
#include <algorithm>

#include "rknn_api.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define OBJ_CLASS_NUM 80
#define PROP_BOX_SIZE (5 + OBJ_CLASS_NUM)

typedef struct {
    float x, y, w, h;
    float prop;
    int cls;
} box_t;

static const int anchors[3][6] = {
    {10, 13, 16, 30, 33, 23},
    {30, 61, 62, 45, 59, 119},
    {116, 90, 156, 198, 373, 326},
};

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

static int clamp_int(float v, int lo, int hi)
{
    int i = (int)v;
    return i < lo ? lo : (i > hi ? hi : i);
}

static int8_t quant_f32(float v, int32_t zp, float scale)
{
    return (int8_t)clamp_int(v / scale + zp, -128, 127);
}

static float dequant_i8(int8_t v, int32_t zp, float scale)
{
    return ((float)v - (float)zp) * scale;
}

static float iou(const box_t &a, const box_t &b)
{
    float x1 = std::max(a.x, b.x);
    float y1 = std::max(a.y, b.y);
    float x2 = std::min(a.x + a.w, b.x + b.w);
    float y2 = std::min(a.y + a.h, b.y + b.h);
    float inter = std::max(0.0f, x2 - x1) * std::max(0.0f, y2 - y1);
    float uni = a.w * a.h + b.w * b.h - inter;
    return uni <= 0 ? 0 : inter / uni;
}

static void nms(std::vector<box_t> &boxes, float thr)
{
    std::sort(boxes.begin(), boxes.end(),
              [](const box_t &a, const box_t &b) { return a.prop > b.prop; });
    std::vector<box_t> keep;
    std::vector<bool> removed(boxes.size(), false);
    for (size_t i = 0; i < boxes.size(); i++) {
        if (removed[i])
            continue;
        keep.push_back(boxes[i]);
        for (size_t j = i + 1; j < boxes.size(); j++) {
            if (!removed[j] && boxes[i].cls == boxes[j].cls &&
                iou(boxes[i], boxes[j]) > thr)
                removed[j] = true;
        }
    }
    boxes.swap(keep);
}

// 单个输出的解码：灰度置信度筛选 + 类别最大值（输出已含 sigmoid）
static void decode_output(const int8_t *buf, const rknn_tensor_attr &attr,
                          int model_h, std::vector<box_t> &out, float conf_thr)
{
    int grid_h = attr.dims[2];
    int grid_w = attr.dims[3];
    int stride = model_h / grid_h;
    int ai = (stride == 8) ? 0 : (stride == 16 ? 1 : 2);
    int grid_len = grid_h * grid_w;
    int8_t thr_i8 = quant_f32(conf_thr, attr.zp, attr.scale);

    for (int a = 0; a < 3; a++) {
        for (int i = 0; i < grid_h; i++) {
            for (int j = 0; j < grid_w; j++) {
                int base = (PROP_BOX_SIZE * a) * grid_len + i * grid_w + j;
                int8_t conf = buf[base + 4 * grid_len];
                if (conf < thr_i8)
                    continue;

                const int8_t *p = buf + base;
                float bx = dequant_i8(p[0], attr.zp, attr.scale) * 2.0f - 0.5f;
                float by = dequant_i8(p[grid_len], attr.zp, attr.scale) * 2.0f - 0.5f;
                float bw = dequant_i8(p[2 * grid_len], attr.zp, attr.scale) * 2.0f;
                float bh = dequant_i8(p[3 * grid_len], attr.zp, attr.scale) * 2.0f;
                bx = (bx + j) * stride;
                by = (by + i) * stride;
                bw = bw * bw * anchors[ai][a * 2];
                bh = bh * bh * anchors[ai][a * 2 + 1];

                int8_t best = p[5 * grid_len];
                int cls = 0;
                for (int k = 1; k < OBJ_CLASS_NUM; k++) {
                    if (p[(5 + k) * grid_len] > best) {
                        best = p[(5 + k) * grid_len];
                        cls = k;
                    }
                }
                if (best < thr_i8)
                    continue;

                box_t b;
                b.x = bx - bw / 2.0f;
                b.y = by - bh / 2.0f;
                b.w = bw;
                b.h = bh;
                b.prop = dequant_i8(best, attr.zp, attr.scale) *
                         dequant_i8(conf, attr.zp, attr.scale);
                b.cls = cls;
                out.push_back(b);
            }
        }
    }
}

static void draw_rect(unsigned char *rgb, int w, int h, int x0, int y0, int x1, int y1,
                      unsigned char r, unsigned char g, unsigned char b)
{
    for (int x = x0; x <= x1; x++) {
        for (int t = 0; t < 3; t++) {
            if (x < 0 || x >= w)
                continue;
            int ya = clamp_int(y0 + t, 0, h - 1), yb = clamp_int(y1 - t, 0, h - 1);
            rgb[(ya * w + x) * 3 + 0] = r;
            rgb[(ya * w + x) * 3 + 1] = g;
            rgb[(ya * w + x) * 3 + 2] = b;
            rgb[(yb * w + x) * 3 + 0] = r;
            rgb[(yb * w + x) * 3 + 1] = g;
            rgb[(yb * w + x) * 3 + 2] = b;
        }
    }
    for (int y = y0; y <= y1; y++) {
        for (int t = 0; t < 3; t++) {
            if (y < 0 || y >= h)
                continue;
            int xa = clamp_int(x0 + t, 0, w - 1), xb = clamp_int(x1 - t, 0, w - 1);
            rgb[(y * w + xa) * 3 + 0] = r;
            rgb[(y * w + xa) * 3 + 1] = g;
            rgb[(y * w + xa) * 3 + 2] = b;
            rgb[(y * w + xb) * 3 + 0] = r;
            rgb[(y * w + xb) * 3 + 1] = g;
            rgb[(y * w + xb) * 3 + 2] = b;
        }
    }
}

static int load_labels(const char *path, std::vector<std::string> &names)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return -1;
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        size_t n = strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            line[--n] = '\0';
        names.push_back(line);
    }
    fclose(f);
    return names.empty() ? -1 : 0;
}

static char *load_file(const char *path, size_t *size){
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc(n);
    if (!buf || fread(buf, 1, n, f) != (size_t)n) {
        free(buf);
        buf = NULL;
        n = 0;
    }
    fclose(f);
    *size = n;
    return buf;
}

int main(int argc, char **argv)
{
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <model.rknn> <image> <out.jpg> [loops]\n", argv[0]);
        return 1;
    }
    const char *model_path = argv[1];
    const char *img_path = argv[2];
    const char *out_path = argv[3];
    int loops = (argc > 4) ? atoi(argv[4]) : 1;
    if (loops < 1)
        loops = 1;

    size_t model_size = 0;
    char *model = load_file(model_path, &model_size);
    if (!model) {
        fprintf(stderr, "qpi-ai-demo: 无法读取模型 %s\n", model_path);
        return 1;
    }

    int iw, ih, ic;
    unsigned char *img = stbi_load(img_path, &iw, &ih, &ic, 3);
    if (!img) {
        fprintf(stderr, "qpi-ai-demo: 无法解码图片 %s\n", img_path);
        free(model);
        return 1;
    }

    rknn_context ctx = 0;
    int ret = rknn_init(&ctx, model, model_size, 0, NULL);
    if (ret < 0) {
        fprintf(stderr, "qpi-ai-demo: rknn_init 失败 (%d)\n", ret);
        return 1;
    }

    rknn_input_output_num io_num;
    rknn_query(ctx, RKNN_QUERY_IN_OUT_NUM, &io_num, sizeof(io_num));
    if (io_num.n_input != 1 || io_num.n_output < 3) {
        fprintf(stderr, "qpi-ai-demo: 模型输入/输出数量不符 (in=%d out=%d)\n",
                io_num.n_input, io_num.n_output);
        return 1;
    }

    rknn_tensor_attr in_attr;
    memset(&in_attr, 0, sizeof(in_attr));
    in_attr.index = 0;
    rknn_query(ctx, RKNN_QUERY_INPUT_ATTR, &in_attr, sizeof(in_attr));
    int model_h = in_attr.dims[1];
    int model_w = in_attr.dims[2];
    int model_c = in_attr.dims[3];

    std::vector<rknn_tensor_attr> out_attr(io_num.n_output);
    for (uint32_t i = 0; i < io_num.n_output; i++) {
        memset(&out_attr[i], 0, sizeof(rknn_tensor_attr));
        out_attr[i].index = i;
        rknn_query(ctx, RKNN_QUERY_OUTPUT_ATTR, &out_attr[i], sizeof(rknn_tensor_attr));
    }

    // letterbox：等比缩放后居中填充
    float scale = std::min((float)model_w / iw, (float)model_h / ih);
    int nw = (int)(iw * scale);
    int nh = (int)(ih * scale);
    int pad_x = (model_w - nw) / 2;
    int pad_y = (model_h - nh) / 2;

    std::vector<unsigned char> resized(nw * nh * 3);
    stbir_resize_uint8(img, iw, ih, 0, resized.data(), nw, nh, 0, 3);

    std::vector<unsigned char> canvas(model_w * model_h * model_c, 0);
    for (int y = 0; y < nh; y++)
        memcpy(canvas.data() + ((y + pad_y) * model_w + pad_x) * model_c,
               resized.data() + y * nw * 3, nw * 3);

    // 模型输入为 INT8(NHWC)，量化参数 scale=1/255、zp=-128，等价于
    // 把像素归一化到 [0,1]；直接提交 UINT8 数据由运行时完成该转换。
    rknn_input input;
    memset(&input, 0, sizeof(input));
    input.index = 0;
    input.buf = canvas.data();
    input.size = canvas.size();
    input.type = RKNN_TENSOR_UINT8;
    input.fmt = RKNN_TENSOR_NHWC;
    input.pass_through = 0;

    double t0 = now_ms();
    ret = rknn_inputs_set(ctx, 1, &input);
    if (ret < 0) {
        fprintf(stderr, "qpi-ai-demo: rknn_inputs_set 失败 (%d)\n", ret);
        return 1;
    }
    ret = rknn_run(ctx, NULL);
    if (ret < 0) {
        fprintf(stderr, "qpi-ai-demo: rknn_run 失败 (%d)\n", ret);
        return 1;
    }

    std::vector<rknn_output> outputs(io_num.n_output);
    memset(outputs.data(), 0, sizeof(rknn_output) * io_num.n_output);
    for (uint32_t i = 0; i < io_num.n_output; i++) {
        outputs[i].index = i;
        outputs[i].want_float = 0;
    }
    ret = rknn_outputs_get(ctx, io_num.n_output, outputs.data(), NULL);
    if (ret < 0) {
        fprintf(stderr, "qpi-ai-demo: rknn_outputs_get 失败 (%d)\n", ret);
        return 1;
    }
    double infer_ms = now_ms() - t0;

    double t1 = now_ms();
    std::vector<box_t> dets;
    for (uint32_t i = 0; i < io_num.n_output; i++)
        decode_output((const int8_t *)outputs[i].buf, out_attr[i], model_h, dets, 0.25f);
    nms(dets, 0.45f);
    double post_ms = now_ms() - t1;

    std::vector<std::string> labels;
    const char *labels_path = getenv("QPI_AI_LABELS");
    if (!labels_path)
        labels_path = "/usr/share/model/yolov5/model/coco_80_labels_list.txt";
    load_labels(labels_path, labels);

    printf("Model: %s (input %dx%dx%d INT8)\n", model_path, model_h, model_w, model_c);
    printf("Image: %s (%dx%d) -> letterbox %dx%d, pad (%d,%d)\n",
           img_path, iw, ih, nw, nh, pad_x, pad_y);
    printf("Detections: %zu\n", dets.size());
    for (size_t i = 0; i < dets.size(); i++) {
        float x = (dets[i].x - pad_x) / scale;
        float y = (dets[i].y - pad_y) / scale;
        float w = dets[i].w / scale;
        float h = dets[i].h / scale;
        const char *name = ((size_t)dets[i].cls < labels.size())
                               ? labels[dets[i].cls].c_str()
                               : "unknown";
        printf("  [%2d] %-12s prob=%.3f box=(%.0f,%.0f %.0fx%.0f)\n",
               (int)i, name, dets[i].prop, x, y, w, h);

        int x0 = clamp_int(x, 0, iw - 1), y0 = clamp_int(y, 0, ih - 1);
        int x1 = clamp_int(x + w, 0, iw - 1), y1 = clamp_int(y + h, 0, ih - 1);
        draw_rect(img, iw, ih, x0, y0, x1, y1, 255, 0, 0);
    }

    stbi_write_jpg(out_path, iw, ih, 3, img, 90);
    printf("Result: %s\n", out_path);
    printf("Latency: infer %.2f ms, post %.2f ms\n", infer_ms, post_ms);

    if (loops > 1) {
        double t2 = now_ms();
        for (int i = 1; i < loops; i++) {
            rknn_inputs_set(ctx, 1, &input);
            rknn_run(ctx, NULL);
        }
        double total = now_ms() - t2;
        printf("Loop: %d runs, %.2f ms/run, %.1f FPS\n",
               loops - 1, total / (loops - 1), 1000.0 * (loops - 1) / total);
    }

    rknn_outputs_release(ctx, io_num.n_output, outputs.data());
    rknn_destroy(ctx);
    stbi_image_free(img);
    free(model);
    return 0;
}
