# AI algorithm development

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## Overview

This project is a Buildroot external tree (br2-external) example for the Quectel Pi M2 board. It shows how to add an NPU (RKNN) inference package to the official RK3576 SDK without modifying a single SDK file, and how to build, pack and flash a complete firmware that contains that package.

The `qpi-ai` package installs the script `/opt/qpi-demo/qpi-ai`, a lightweight wrapper around the Rockchip RKNN tools already built into the official SDK:

- **Benchmark**: calls `rknn_benchmark` to report per-frame latency and FPS, on one or both NPU cores.
- **Classification**: calls `rknn_common_test` with MobileNet and prints the Top-5 classes.
- **Detection**: calls `rknn_yolov5_demo` with YOLOv5s and writes an annotated image.

Besides wrapping the vendor tools, the project also ships a **self-contained YOLOv5 inference program** `qpi-ai-demo`: image decoding, letterbox preprocessing, INT8 quantization, NPU inference, output decoding with NMS and box drawing are all implemented in the demo source.

Inference is performed by the SDK-provided `librknnrt` and the rknpu driver, so this demo needs no extra inference framework.

Topics covered by this example:

- what each of the br2-external files (`external.desc`, `external.mk`, `Config.in`) does;
- how to cross compile a C++ program that links `librknnrt` with the Buildroot `generic-package` rules;
- how the RKNN runtime, the rknpu driver and a `.rknn` model work together;
- how models, labels and reference images are organised on the board;
- how build output lands in the target rootfs and is packed into `update.img`.

## Development resources

### SDK acquisition

> Important: the official SDK `RK3576_Linux6.1_BL01_v1.2.0` is not publicly downloadable; please **contact Quectel technical support** to apply for it. After approval, Quectel provides the SDK package and the matching version notes.

### Required SDK packages

The official M2 defconfig enables the following options by default; if missing, enable them in `menuconfig`:

| Purpose | Buildroot option |
| --- | --- |
| RKNN runtime and examples | `BR2_PACKAGE_RKNPU2` (installs `librknnrt`, `rknn_common_test` and the classification model) |
| NPU benchmark | `BR2_PACKAGE_RKNPU2_BENCHMARK` |
| YOLOv5 detection | `BR2_PACKAGE_RKNPU2_YOLOV5_DEMO` |
| Drawing dependencies | `BR2_PACKAGE_OPENCV4`, `BR2_PACKAGE_ROCKCHIP_RGA` |
| On-screen display | `BR2_PACKAGE_GSTREAMER1`, `BR2_PACKAGE_GST1_PLUGINS_BASE`, `BR2_PACKAGE_GST1_PLUGINS_GOOD` |

The example package itself is provided by the external tree of this project as `BR2_PACKAGE_QPI_AI`; its `Config.in` declares `depends on BR2_PACKAGE_RKNPU2`, and the `.mk` sets `QPI_AI_DEPENDENCIES = rknpu2`, so Buildroot builds and stages `rknpu2` before this package.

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

The `model/yolov5/` directory of this demo keeps those files in exactly the on-board layout: `RK3576/yolov5s-640-640.rknn`, `model/bus.jpg` and `model/coco_80_labels_list.txt`, so they can be pushed from that directory:

```bash
cd model/yolov5
adb push RK3576/yolov5s-640-640.rknn /usr/share/model/yolov5/RK3576/
adb push model/bus.jpg               /usr/share/model/yolov5/model/
adb push model/coco_80_labels_list.txt /usr/share/model/yolov5/model/
```

Reference images do not depend on the model and are installed to `/opt/qpi-demo/images/`: `bus.jpg` (detection), `cat_224x224.jpg` and `dog_224x224.jpg` (classification). If they are missing, push them back:

```bash
adb shell "mkdir -p /opt/qpi-demo/images"
adb push bus.jpg            /opt/qpi-demo/images/
adb push cat_224x224.jpg    /opt/qpi-demo/images/
adb push dog_224x224.jpg    /opt/qpi-demo/images/
```

### Development accessories

Note: the accessories are for reference only and vary between environments; for example, a remote adb or SSH session does not need a display.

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

The demo is attached to `buildroot/` as a Buildroot external tree (`BR2_EXTERNAL`) and does not modify any SDK file; all build output goes to `buildroot/output/rockchip_rk3576_quectel_pi_m2/`.

### Demo project structure

```
buildroot_ai_project/                 # demo root (GitHub repository)
├── README.md                         # English documentation
├── README_zh.md                      # Chinese documentation
├── release/                          # firmware output directory (generated by packing)
│   └── qpi_m2_ai_update.img          # prebuilt complete firmware
├── model/yolov5/                     # model and test image to push to the board
│   ├── RK3576/yolov5s-640-640.rknn   # YOLOv5s detection model
│   └── model/
│       ├── bus.jpg                   # detection test image
│       └── coco_80_labels_list.txt   # 80 class labels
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

### Key files of the external tree

| File | Purpose |
| --- | --- |
| `external.desc` | declares the tree name `QPIAI`; Buildroot derives `BR2_EXTERNAL_QPIAI_PATH` and friends from it |
| `external.mk` | pulls in `package/*/*.mk`, where Buildroot reads all package rules |
| `Config.in` | menuconfig entry that defines the "Quectel Pi M2 AI demo" menu and `source`s each package `Config.in` |
| `configs/qpi_ai.config` | config fragment containing `BR2_PACKAGE_QPI_AI=y` for reuse |
| `package/qpi-ai/Config.in` | defines the `BR2_PACKAGE_QPI_AI` option (`depends on BR2_PACKAGE_RKNPU2`) and its help text |
| `package/qpi-ai/qpi-ai.mk` | defines source location, cross compile command and install command (installs into `/opt/qpi-demo/`) |
| `package/qpi-ai/src/qpi-ai` | command line script wrapping `rknn_benchmark`, `rknn_common_test` and `rknn_yolov5_demo`, and calling `qpi-ai-demo` |
| `package/qpi-ai/src/qpi_ai_demo.cc` | self-implemented YOLOv5 pipeline, links `librknnrt`, uses stb for image codec |
| `package/qpi-ai/src/stb_image*.h` | `stb_image.h`, `stb_image_resize.h`, `stb_image_write.h` for image codec and resize (public domain) |
| `package/qpi-ai/src/images/bus.jpg` | reference image, installed to `/opt/qpi-demo/images/bus.jpg` at build time |

## Quick start

### Preparation

1. Contact Quectel technical support to apply for the official SDK `RK3576_Linux6.1_BL01_v1.2.0`.
2. Extract the SDK on the build machine (Ubuntu 22.04 x86_64 recommended).
3. Place this example project `buildroot_ai_project` anywhere on the build machine.
4. Install the build dependencies according to the SDK version notes.
5. Prepare `yolov5s-640-640.rknn`, `coco_80_labels_list.txt` and `bus.jpg`, and push them to the board after flashing (see "Model preparation"); `cat_224x224.jpg` and `dog_224x224.jpg` for classification are shipped in the image.

### Build firmware

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) Load the M2 default config with the external tree
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_ai_project/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) Enable qpi-ai
#    menuconfig -> "Quectel Pi M2 AI demo" -> qpi-ai -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_ai_project/external \
     menuconfig

# 3) Build the rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_ai_project/external

# 4) Pack the full firmware and copy it into the demo release directory
cd ..
./build.sh updateimg
mkdir -p /path/to/buildroot_ai_project/release
cp output/firmware/update.img \
   /path/to/buildroot_ai_project/release/qpi_m2_ai_update.img
```

After the build, the full firmware is `output/firmware/update.img`, copied to `release/qpi_m2_ai_update.img`.

> Note: running `./build.sh` without a sub-command reloads `rockchip_rk3576_quectel_pi_m2_defconfig` and clears the external package symbols selected in menuconfig. Build the rootfs with `make` first, then pack with `./build.sh updateimg`.

Use the following commands to confirm that the package is recognized and installed into the rootfs:

```bash
# is the external tree recorded
cat output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk

# is the option enabled
grep BR2_PACKAGE_QPI_AI output/rockchip_rk3576_quectel_pi_m2/.config

# are the script, the program and the reference images installed in the target directory
ls -l output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/
```

### Flash

Copy `release/qpi_m2_ai_update.img` to Windows (scp, USB drive or a shared folder), then use the official flashing tool shipped with the SDK (`tools/windows/RKDevTool`): put the board into Maskrom/Loader mode, open RKDevTool, select the image in `release`, and start flashing. The board reboots into the system when done.

## Usage

```bash
/opt/qpi-demo/qpi-ai <command> [args]
```

| Command | Description |
| --- | --- |
| `info` | Show NPU driver version, NPU load, runtime version, whether the three RKNN tools are installed, and the `.rknn` files in the model directory |
| `bench [model] [loops] [cores]` | NPU benchmark; defaults to `yolov5`, 100 loops, auto cores |
| `classify [image]` | MobileNet classification; default `cat_224x224.jpg` |
| `demo [image] [out] [loops]` | Self-implemented pipeline: decode → letterbox → quantize → run → decode → NMS → draw |
| `detect [image] [out]` | YOLOv5 detection; default `bus.jpg`, saved to `/tmp/qpi-ai-result.jpg` |
| `show [image]` | Show the picture fullscreen on the screen (HDMI / MIPI); default is the last `detect` result |

`bench` arguments:

- `model`: `yolov5` (default), `mobilenet`, or any `.rknn` file path.
- `loops`: number of iterations, default 100.
- `cores`: `0` auto (default), `1` NPU Core0 only, `2` Core1 only, `3` both cores.

`demo` runs once by default (`loops` = 1); with a larger value the program also prints the average latency and FPS.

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

Run `/opt/qpi-demo/qpi-ai` without arguments to print the usage text; `info` exits with status `0` on success, so it also works as a smoke test in scripts:

```bash
/opt/qpi-demo/qpi-ai info >/dev/null && echo "qpi-ai OK"
```

## Implementation notes

### How the external tree is found

- `make` is called with `BR2_EXTERNAL=<path>`, and that path must contain `external.desc`;
- Buildroot reads `name: QPIAI` from `external.desc` and generates variables such as `BR2_EXTERNAL_QPIAI_PATH`, the absolute path of the external tree;
- `Config.in` pulls the menu in with `source "$BR2_EXTERNAL_QPIAI_PATH/package/qpi-ai/Config.in"`, and `external.mk` pulls the rules in with `$(sort $(wildcard $(BR2_EXTERNAL_QPIAI_PATH)/package/*/*.mk))`;
- the result is written to `output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk`, so later `make` runs in the same output directory reuse it even without `BR2_EXTERNAL`; therefore **re-run defconfig after changing the directory or path**.

### Models and labels

The paths are defined at the top of the script and can all be overridden by environment variables:

| Variable | Default | Description |
| --- | --- | --- |
| `QPI_AI_MODEL_DIR` | `/usr/share/model` | model root, variable `MODEL_DIR` in the script |
| `QPI_AI_IMAGES` | `/opt/qpi-demo/images` | reference image directory, variable `IMAGES` in the script |
| `QPI_AI_OUT` | `/tmp/qpi-ai-result.jpg` | default result image path, variable `OUT` in the script |
| `QPI_AI_LABELS` | empty | used by `qpi-ai-demo` only; when unset it reads `/usr/share/model/yolov5/model/coco_80_labels_list.txt` |

- The classification model is always `$MODEL_DIR/RK3576/mobilenet_v1.rknn`; the detection model is always `$MODEL_DIR/yolov5/RK3576/yolov5s-640-640.rknn`;
- the default test image comes from `ref_img()`: `$MODEL_DIR/yolov5/model/bus.jpg` when present, otherwise `$IMAGES/bus.jpg`; `classify` defaults to `$MODEL_DIR/cat_224x224.jpg` and falls back to `$IMAGES/cat_224x224.jpg`;
- labels are read differently depending on the caller: the vendor `rknn_yolov5_demo` always reads `./model/coco_80_labels_list.txt` from the current directory, so `detect` runs `cd $MODEL_DIR/yolov5` first; the self-implemented `qpi-ai-demo` reads the file given by `QPI_AI_LABELS`, or the absolute path `/usr/share/model/yolov5/model/coco_80_labels_list.txt` when it is unset;
- the script validates models and binaries before running (`need_bin`, `abs`) and exits with a clear message when something is missing.

### Self-implemented inference pipeline

`demo` uses `qpi-ai-demo`, shipped by this project, and does **not** call the vendor `rknn_yolov5_demo`:

- stb decodes the JPG/PNG and `stbir_resize_uint8` scales it proportionally, then it is centre-padded onto a 640×640 canvas (letterbox), recording the scale and `pad`;
- the input is submitted as UINT8/NHWC with `pass_through = 0`, and the runtime performs the INT8 conversion;
- `dims/zp/scale` of the three output tensors are queried and decoded per stride 8/16/32, with a confidence threshold of 0.25 and per-class NMS (IoU 0.45);
- boxes are mapped back to the original image with the letterbox parameters, drawn in red and written to a JPG with quality 90;
- it prints the model input shape, the letterbox result and `pad`, the number of detections, the class/confidence/box of each detection, and the inference and post-processing latency; with `[loops]` greater than 1 it also prints `ms/run` and FPS.

Reference measurement on `bus.jpg`: 3 `person` and 1 `bus`, confidence 0.67–0.88; about 25 ms per inference and about 52 FPS over 30 consecutive runs. The numbers vary with the image, model version and NPU load, and are for reference only.

### Display pipeline

`show` puts the picture on screen through GStreamer (checked first by `need_bin` for `gst-launch-1.0`):

- Wayland sockets are probed in `$XDG_RUNTIME_DIR` (default `/run`), then `/run/wayland-*` and `/run/user/*/wayland-*`; when one is found, `waylandsink fullscreen=true` is used so the compositor shows the picture on top;
- without Weston, if `/dev/dri/card0` exists, `kmssink force-aspect-ratio=false fullscreen=true` writes straight to the KMS plane;
- when neither is available the script reports that no usable display output was found and exits with a non-zero status;
- the pipeline is `filesrc ! jpegdec ! videoconvert ! imagefreeze ! <sink>`; `imagefreeze` keeps the picture on screen until `Ctrl+C`;
- with no argument it shows `$OUT`, the result of the last `detect`.

### Build and install rules

`qpi-ai.mk` uses the `generic-package` infrastructure; the key variables and commands are:

| Item | Value | Description |
| --- | --- | --- |
| `QPI_AI_VERSION` | `1.0` | version, used in the intermediate directory name |
| `QPI_AI_SITE` | `$(BR2_EXTERNAL_QPIAI_PATH)/package/qpi-ai/src` | source lives in the project, nothing to download |
| `QPI_AI_SITE_METHOD` | `local` | local directory mode, copied into `$(@D)` |
| `QPI_AI_DEPENDENCIES` | `rknpu2` | makes sure `librknnrt` and the RKNN headers are staged first |
| `QPI_AI_LICENSE` / `QPI_AI_LICENSE_FILES` | `MIT` / `LICENSE` | license identifier, collected by `make legal-info` |
| `QPI_AI_BUILD_CMDS` | `$(TARGET_CXX) ... -std=c++11 -O2 -lrknnrt -lm` | cross compiles `qpi_ai_demo.cc`; headers come from `$(STAGING_DIR)/usr/include/rknn` |
| `QPI_AI_INSTALL_TARGET_CMDS` | `$(INSTALL) -D -m 0755 ... $(TARGET_DIR)/opt/qpi-demo/` | installs the script and the program; images are installed with `-m 0644` |

`depends on BR2_PACKAGE_RKNPU2` in `Config.in` makes the option visible only when the RKNN runtime is enabled. `$(TARGET_CXX)` is the Buildroot cross C++ compiler (aarch64 on this board), and `$(TARGET_CXXFLAGS)` / `$(TARGET_LDFLAGS)` keep ABI and library compatibility, so the binary runs directly on the board.

### Build output locations

| Path | Content |
| --- | --- |
| `output/rockchip_rk3576_quectel_pi_m2/build/qpi-ai-1.0/` | intermediate build directory (contains `qpi-ai-demo`) |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-ai` | script installed into the rootfs |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-ai-demo` | program installed into the rootfs |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/images/` | reference images (`bus.jpg`, plus `cat_224x224.jpg` and `dog_224x224.jpg` copied from `/usr/share/model`) |
| `output/rockchip_rk3576_quectel_pi_m2/images/` | rootfs and partition images |
| `output/firmware/update.img` | packed complete firmware |

After editing the `qpi-ai` script or `qpi_ai_demo.cc`, rebuild only this package and pack again:

```bash
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_ai_project/external \
     qpi-ai-rebuild

cd .. && ./build.sh updateimg
```

## FAQ

### The qpi-ai option is missing from menuconfig

Symptom: the "Quectel Pi M2 AI demo" menu does not appear in menuconfig.

Solution:

- Make sure `BR2_EXTERNAL` points to `buildroot_ai_project/external` and that the path is correct (the directory must contain `external.desc`).
- Make sure the matching `rockchip_rk3576_quectel_pi_m2_defconfig` was run first; the external tree is only recognized after that.
- If the project directory was renamed or moved, run defconfig again so that `output/.../.br2-external.mk` records the new path.
- The option has `depends on BR2_PACKAGE_RKNPU2`; it stays hidden while the RKNN runtime is disabled, so enable `BR2_PACKAGE_RKNPU2` first.

### `rknn_benchmark`, `rknn_yolov5_demo` or `gst-launch-1.0` is not found

Symptom: running `bench`, `classify`, `detect` or `show` reports that the tool is missing and asks for the rknpu2 options to be enabled and the image rebuilt.

Solution: enable `BR2_PACKAGE_RKNPU2`, `BR2_PACKAGE_RKNPU2_BENCHMARK` and `BR2_PACKAGE_RKNPU2_YOLOV5_DEMO` in `menuconfig`; `show` also needs GStreamer (`BR2_PACKAGE_GSTREAMER1` with the base/good plugins). Then rebuild the rootfs, pack and flash again.

### `info` shows NPU driver as unknown

Symptom: `/opt/qpi-demo/qpi-ai info` prints `unknown` for the NPU driver.

Solution: the NPU driver is not loaded or debugfs is not mounted. Run:

```bash
ls /sys/kernel/debug/rknpu/
dmesg | grep -i rknpu
```

Make sure the kernel has the RKNPU driver enabled (it is on by default in the official M2 image).

### A model is reported missing

Symptom: `bench`, `classify`, `detect` or `demo` reports a missing model.

Solution:

- The classification model is shipped in the image at `/usr/share/model/RK3576/mobilenet_v1.rknn`.
- The detection model is not, so push it to `/usr/share/model/yolov5/` as described in "Model preparation".
- For your own model, point `QPI_AI_MODEL_DIR` to its directory and make sure it targets the RK3576 platform.

### Detection returns nothing or wrong classes

Symptom: `detect` prints no detection box, or the class names do not match the picture.

Solution: `detect` depends on `./model/coco_80_labels_list.txt`. Always run it through the script (which switches to the model directory) instead of invoking `rknn_yolov5_demo` elsewhere. With `demo`, the labels come from `QPI_AI_LABELS` or the default absolute path, and the file must list the same 80 classes in the same order as the model.

### Nothing appears on the screen after `show`

Symptom: the command returns but the screen stays empty, or it reports that no display output is available.

Solution: `show` needs Weston or a DRM output. Under Weston the script uses `waylandsink fullscreen=true`; without Weston it uses `kmssink`, so `/dev/dri/card0` must exist and the display connector must be `connected` (check with `qpi-ai info`). With a MIPI DSI panel, make sure the backlight is on.

### The program is missing from the firmware after running `./build.sh`

Symptom: `/opt/qpi-demo/qpi-ai` and `/opt/qpi-demo/qpi-ai-demo` do not exist on the board after flashing.

Cause: `./build.sh` reloads the defconfig and overwrites the menuconfig selection.

Solution: follow the two-step flow above (`make` first, then `./build.sh updateimg`); alternatively append `BR2_PACKAGE_QPI_AI=y` to `output/rockchip_rk3576_quectel_pi_m2/.config`, run `make ... olddefconfig`, then build. You can also check on the build machine that the files were created under `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/`.

## Support and contribution

If you encounter any problems during use, feel free to submit a technical inquiry on the official Quectel forum; our technical support team will respond as soon as possible.

Issues and Pull Requests are welcome to improve this project.
