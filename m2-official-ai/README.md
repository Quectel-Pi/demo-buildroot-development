# AI algorithm development

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## Overview

This project is a Buildroot external tree example based on the Quectel Pi M2 board, demonstrating NPU (RKNN) inference.

The `qpi-ai` package installs the script `/opt/qpi-demo/qpi-ai`, a lightweight wrapper around the Rockchip RKNN tools already built into the official SDK:

- **Benchmark**: calls `rknn_benchmark` to report per-frame latency and FPS, on one or both NPU cores.
- **Classification**: calls `rknn_common_test` with MobileNet and prints the Top-5 classes.
- **Detection**: calls `rknn_yolov5_demo` with YOLOv5s and writes an annotated image.

Besides wrapping the vendor tools, the project also ships a **self-contained YOLOv5 inference program** `qpi-ai-demo`: image decoding, letterbox preprocessing, INT8 quantization, NPU inference, output decoding with NMS and box drawing are all implemented in the demo source.

Inference is performed by the SDK-provided `librknnrt` and the rknpu2 driver, so this demo needs no extra inference framework.

## Development resources

### SDK acquisition

> Important: the official SDK `RK3576_Linux6.1_BL01_v1.2.0` is not publicly downloadable; please **contact Quectel technical support** to apply for it.

### Required SDK packages

The official M2 defconfig enables the following options by default; if missing, enable them in `menuconfig`:

| Purpose | Buildroot option |
| --- | --- |
| RKNN runtime and examples | `BR2_PACKAGE_RKNPU2` (installs `librknnrt`, `rknn_common_test` and the classification model) |
| NPU benchmark | `BR2_PACKAGE_RKNPU2_BENCHMARK` |
| YOLOv5 detection | `BR2_PACKAGE_RKNPU2_YOLOV5_DEMO` |
| Drawing dependencies | `BR2_PACKAGE_OPENCV4`, `BR2_PACKAGE_ROCKCHIP_RGA` |
| On-screen display | `BR2_PACKAGE_GSTREAMER1`, `BR2_PACKAGE_GST1_PLUGINS_BASE`, `BR2_PACKAGE_GST1_PLUGINS_GOOD` |

### Model preparation

| Model | Shipped in firmware | Location |
| --- | --- | --- |
| MobileNet (classification) | Yes | `/usr/share/model/RK3576/mobilenet_v1.rknn` |
| YOLOv5s (detection) | No | push to `/usr/share/model/yolov5/` |

The YOLOv5 model is not packed into the official image (marked "no model" in `Config.in`). After flashing, push `yolov5s-640-640.rknn`, `bus.jpg` and `coco_80_labels_list.txt` to the board:

```bash
adb shell "mkdir -p /usr/share/model/yolov5/RK3576 /usr/share/model/yolov5/model"
adb push yolov5s-640-640.rknn    /usr/share/model/yolov5/RK3576/
adb push bus.jpg                 /usr/share/model/yolov5/model/
adb push coco_80_labels_list.txt /usr/share/model/yolov5/model/
```

Reference images do not depend on the model and are installed to `/opt/qpi-demo/images/`: `bus.jpg` (detection), `cat_224x224.jpg` and `dog_224x224.jpg` (classification). If they are missing, push them back:

```bash
adb shell "mkdir -p /opt/qpi-demo/images"
adb push bus.jpg            /opt/qpi-demo/images/
adb push cat_224x224.jpg    /opt/qpi-demo/images/
adb push dog_224x224.jpg    /opt/qpi-demo/images/
```

### Development accessories

| Accessory | Quantity | Specification |
| --- | --- | --- |
| Quectel Pi M2 board | 1 | - |
| USB-C power adapter | 1 | 27W USB Type-C |
| USB cable | 1 | for adb model push and result image retrieval |
| USB keyboard (optional) | 1 | to run commands in the on-board terminal |
| MIPI DSI display | 1 | to show detection results |

## Project structure

### Buildroot SDK project structure

```
RK3576_Linux6.1_BL01_v1.2.0/
├── build.sh                    # build entry: load config, build kernel/rootfs, pack firmware
├── buildroot/                  # Buildroot main directory
│   ├── configs/                # board defconfigs (incl. rockchip_rk3576_quectel_pi_m2_defconfig)
│   ├── package/                # Buildroot built-in packages
│   ├── board/                  # board rootfs overlay, firmware fragments
│   └── output/                 # build output (.config, build/, target/, images/)
├── kernel-6.1/                 # Linux 6.1 kernel source
├── u-boot/                     # U-Boot source
├── rkbin/                      # Rockchip closed-source firmware (DDR, BL31, etc.)
├── device/rockchip/            # board configs, partition table and packing scripts
├── tools/                      # flashing and packing tools (windows/RKDevTool, linux/Linux_Upgrade_Tool)
├── docs/                       # official documentation
└── output/firmware/update.img  # complete firmware after build (generated)
```

The demo is attached to `buildroot/` as a Buildroot external tree (`BR2_EXTERNAL`); no SDK file is modified, and all build output goes to `buildroot/output/rockchip_rk3576_quectel_pi_m2/`.

### Demo project structure

```
m2-official-ai/                       # demo root (GitHub repository)
├── README.md                         # English documentation
├── README_zh.md                      # Chinese documentation
├── release/
│   └── qpi_m2_ai_update.img          # prebuilt complete firmware
└── external/                         # Buildroot external tree (BR2_EXTERNAL points here)
    ├── external.desc                 # tree name QPIAI and description
    ├── external.mk                   # include package/*/*.mk
    ├── Config.in                     # menuconfig menu entry
    ├── configs/
    │   └── qpi_ai.config             # config fragment: BR2_PACKAGE_QPI_AI=y
    └── package/qpi-ai/
        ├── Config.in                 # package option definition
        ├── qpi-ai.mk                 # build/install rules (installs to /opt/qpi-demo/qpi-ai, qpi-ai-demo)
        └── src/
            ├── qpi-ai                # demo script (RKNN tool wrapper)
            ├── qpi_ai_demo.cc        # self-implemented YOLOv5 pipeline
            ├── stb_image*.h          # image codec headers (public domain)
            ├── images/
            │   └── bus.jpg           # reference image, installed to /opt/qpi-demo/images
            └── LICENSE               # MIT license
```

Runtime `/opt/qpi-demo/` directory:

```
/opt/qpi-demo/
├── qpi-ai                        # command line entry
├── qpi-ai-demo                   # self-implemented inference program
└── images/                       # reference images (bus.jpg, cat_224x224.jpg, dog_224x224.jpg)
```

## Quick start

### Build firmware

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) Load the M2 default config with the external tree
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-ai/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) Enable qpi-ai
#    menuconfig -> "Quectel Pi M2 AI demo" -> qpi-ai -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-ai/external \
     menuconfig

# 3) Build the rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-ai/external

# 4) Pack the full firmware and copy it into the demo release directory
cd ..
./build.sh updateimg
mkdir -p /path/to/m2-official-ai/release
cp output/firmware/update.img \
   /path/to/m2-official-ai/release/qpi_m2_ai_update.img
```

After the build, the full firmware is `output/firmware/update.img`, copied to `release/qpi_m2_ai_update.img`.

> Note: running `./build.sh` without a sub-command reloads the defconfig and clears the external package symbols selected in menuconfig. Build the rootfs with `make` first, then pack with `./build.sh updateimg`.

### Flash

Copy `release/qpi_m2_ai_update.img` to Windows (scp, USB drive or a shared folder), then use the official flashing tool shipped with the SDK (`tools/windows/RKDevTool`): put the board into Maskrom/Loader mode, open RKDevTool, select the image in `release`, and start flashing. The board reboots into the system when done.

## Usage

```bash
/opt/qpi-demo/qpi-ai <command> [args]
```

| Command | Description |
| --- | --- |
| `info` | Show NPU driver version, NPU load, runtime version and available models |
| `demo [image] [out] [loops]` | Self-implemented pipeline: decode → letterbox → quantize → run → decode → NMS → draw |
| `bench [model] [loops] [cores]` | NPU benchmark; defaults to `yolov5`, 100 loops, auto cores |
| `classify [image]` | MobileNet classification; default `cat_224x224.jpg` |
| `detect [image] [out]` | YOLOv5 detection; default `bus.jpg`, saved to `/tmp/qpi-ai-result.jpg` |
| `show [image]` | Show the picture fullscreen on the screen (HDMI / MIPI); default is the last `detect` result |

`bench` arguments:

- `model`: `yolov5` (default), `mobilenet`, or any `.rknn` file path.
- `loops`: number of iterations, default 100.
- `cores`: `0` auto (default), `1` NPU Core0 only, `2` Core1 only, `3` both cores.

### Examples

```bash
# Show NPU driver, runtime and available models
/opt/qpi-demo/qpi-ai info

# Run 200 YOLOv5 iterations on both cores
/opt/qpi-demo/qpi-ai bench yolov5 200 3

# MobileNet classification on the default test image
/opt/qpi-demo/qpi-ai classify

# YOLOv5 detection on the default test image, result saved to /tmp
/opt/qpi-demo/qpi-ai detect

# Detect a given image and choose the output path
/opt/qpi-demo/qpi-ai detect /data/test.jpg /data/result.jpg

# Use the reference image shipped in the image
/opt/qpi-demo/qpi-ai demo /opt/qpi-demo/images/bus.jpg

# Self-implemented pipeline, plus a 30-run throughput measurement
/opt/qpi-demo/qpi-ai demo /data/test.jpg /data/result.jpg 30

# Show the annotated result on the screen
/opt/qpi-demo/qpi-ai show
```

## Implementation notes

- `demo` uses `qpi-ai-demo`, shipped by this project, and does **not** call the vendor `rknn_yolov5_demo`: decode JPG/PNG with stb, scale proportionally and center-pad to 640×640 (letterbox), quantize to INT8 with the model attributes, query `dims/zp/scale` of the three output tensors and decode stride 8/16/32, run per-class NMS (IoU 0.45), then map boxes back to the original image and write the JPG.
- Measured with `bus.jpg`: 3 `person` and 1 `bus`, confidence 0.67–0.88; about 25 ms per inference and about 52 FPS over 30 consecutive runs.
- **Model directory**: `/usr/share/model` by default; set `QPI_AI_MODEL_DIR` to use another directory (e.g. `/data/model`).
- **Reference images**: installed to `/opt/qpi-demo/images` with the firmware (by `qpi-ai.mk` at build time); set `QPI_AI_IMAGES` to use another directory. The default image of `demo`/`detect`/`bench` is `/usr/share/model/yolov5/model/bus.jpg`, falling back to `/opt/qpi-demo/images/bus.jpg` when missing.
- **Display**: `show` uses `waylandsink fullscreen=true` under Weston, and `kmssink force-aspect-ratio=false fullscreen=true` on the KMS plane without Weston; the picture stays on screen until `Ctrl+C`.
- `detect` runs inside `/usr/share/model/yolov5` because the demo reads `./model/coco_80_labels_list.txt` from the current directory; the output path can be set with the second argument or `QPI_AI_OUT`.
- `info` mounts debugfs to read `/sys/kernel/debug/rknpu/{version,load}` and parses the version string embedded in `librknnrt.so`.
- The script validates models and tools before running, and reports a clear message when they are missing.

## FAQ

### `rknn_benchmark` or `rknn_yolov5_demo` is not found

The image does not enable the rknpu2 options. Enable `BR2_PACKAGE_RKNPU2`, `BR2_PACKAGE_RKNPU2_BENCHMARK` (and `BR2_PACKAGE_RKNPU2_YOLOV5_DEMO`) in `menuconfig`, then rebuild.

### `info` shows NPU driver as unknown

The NPU driver is not loaded or debugfs is not mounted. Run:

```bash
ls /sys/kernel/debug/rknpu/
dmesg | grep -i rknpu
```

Make sure the kernel has the RKNPU driver enabled (it is on by default in the official M2 image).

### A model is reported missing

- The classification model is shipped in the image at `/usr/share/model/RK3576/mobilenet_v1.rknn`.
- The detection model is not, so push it to `/usr/share/model/yolov5/` as described in "Model preparation".
- For your own model, point `QPI_AI_MODEL_DIR` to its directory and make sure it targets the RK3576 platform.

### Detection returns nothing or wrong classes

`detect` depends on `./model/coco_80_labels_list.txt`. Always run it through the script (which switches to the right directory) instead of invoking `rknn_yolov5_demo` elsewhere.

### Nothing appears on the screen after `show`

`show` needs Weston or a DRM output. Under Weston the script uses `waylandsink fullscreen=true`; without Weston it uses `kmssink`, so `/dev/dri/card0` must exist and the display connector must be `connected` (check with `qpi-ai info`). With a MIPI DSI panel, make sure the backlight is on.

## Support and contribution

If you encounter any problems during use, feel free to submit a technical inquiry on the official Quectel forum; our technical support team will respond as soon as possible.

Issues and Pull Requests are welcome to improve this project.
