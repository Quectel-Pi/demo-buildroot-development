# Quectel Pi Buildroot Demo

[English](README.md) | [简体中文](README_zh.md)

This repository is dedicated to storing and demonstrating Buildroot development demos for Quectel Pi, providing developers with runnable external tree examples and firmware build references. Each subdirectory is an independent demo containing its Buildroot external tree, source code, config fragment and detailed documentation. Every demo is attached to the official RK3576 SDK via `BR2_EXTERNAL` and built without modifying the SDK source.

The repository does not include the official SDK or prebuilt firmware: the SDK must be obtained through authorized channels, and the firmware is built locally and may be kept in the `release/` directory of the corresponding demo.

## Overview

This repository targets developers who want to customize the system on Quectel Pi M2. The five demos are ordered as "getting started → board control → multimedia → networking → AI"; each one focuses on a single area and ships a complete project that can be copied directly:

- all demos share the same project skeleton: `external.desc`, `external.mk`, `Config.in`, plus `package/<name>/`, so learning one is enough to derive a new demo;
- all demos are mounted as external trees, leaving the SDK directory untouched and easy to sync with official updates;
- the build, pack and flash flow is identical for every demo; only the packages selected in menuconfig differ;
- every demo ships bilingual documentation covering overview, development resources, project structure, quick start, usage, implementation notes and FAQ.

## Target platform

| Item | Description |
| --- | --- |
| Board | Quectel Pi M2 |
| SoC | Rockchip RK3576, octa-core (4×Cortex-A72 + 4×Cortex-A53), 64-bit aarch64 |
| NPU | on-chip NPU working with `librknnrt` and the rknpu driver for INT8 inference |
| Video | Rockchip MPP hardware codecs, output to the screen through GStreamer pipelines |
| Display | MIPI DSI panel or HDMI monitor |
| Audio | onboard ES8389 codec |
| Network | Gigabit Ethernet `eth0` and Wi-Fi `wlan0` |


## Demo list

| Directory | Content | Description | Capabilities |
| --- | --- | --- | --- |
| buildroot_helloworld_project | Hello World | Adds the custom package qpi-hello to the SDK, builds and installs helloworld, which prints system information, verifying the whole chain of "build → pack → flash → run". | external tree, cross compile, install rules |
| buildroot_bsp_project | BSP control | Drives PWM0 through the Linux PWM sysfs interface to blink the onboard USER LED at 1 Hz, demonstrating board-level PWM control. | PWM sysfs, onboard LED |
| buildroot_media_project | Audio/video playback | Audio/video playback based on GStreamer and Rockchip MPP hardware decoding; video is output to kmssink/waylandsink and audio is played through the onboard ES8389. | hardware decoding, GStreamer pipeline, audio output |
| buildroot_network_project | Network communication | Shows eth0/wlan0 status, scans and connects to Wi-Fi hotspots, and tests link bandwidth with iperf3. | network status, Wi-Fi connection, bandwidth test |
| buildroot_ai_project | AI inference | Runs a self-implemented YOLOv5 pipeline on the NPU (preprocess/quantize/postprocess/NMS/draw) and also provides benchmark, MobileNet classification and vendor-reference detection commands. | NPU inference, full YOLOv5 pipeline, benchmarks |

## Repository structure

```
demo-buildroot-development/
├── README.md                        # English overview (this file)
├── README_zh.md                     # Chinese overview
├── LICENSE                          # repository license
├── buildroot_helloworld_project/    # demo 1: Hello World
│   ├── README.md / README_zh.md     # demo documentation
│   ├── release/                     # prebuilt firmware (not committed)
│   └── external/                    # Buildroot external tree (BR2_EXTERNAL points here)
│       ├── external.desc            # tree name and description
│       ├── external.mk              # include package/*/*.mk
│       ├── Config.in                # menuconfig menu entry
│       ├── configs/                  # config fragment (BR2_PACKAGE_QPI_*=y)
│       └── package/<name>/           # package: source, Config.in, build rules
├── buildroot_bsp_project/           # demo 2: BSP control, same layout
├── buildroot_media_project/         # demo 3: audio/video playback, same layout
├── buildroot_network_project/       # demo 4: network communication, same layout
└── buildroot_ai_project/            # demo 5: AI inference, same layout
```

All five demo directories share the same layout; only package names, sources and README content differ, so any demo can serve as a template for a new project.

## Environment and preparation

| Item | Requirement |
| --- | --- |
| Build host | Ubuntu 22.04 x86_64 (recommended), with the build dependencies listed in the SDK notes |
| SDK | `RK3576_Linux6.1_BL01_v1.2.0`, available on request from Quectel technical support |
| Target board | Quectel Pi M2 (RK3576, aarch64) |
| Debug access | debug UART, ADB or SSH; any one of them is enough |
| Optional accessories | MIPI DSI panel or HDMI monitor, USB keyboard, Ethernet cable, speaker |
| Flashing tool | `tools/windows/RKDevTool` (Windows) or `tools/linux/Linux_Upgrade_Tool` (Linux), shipped with the SDK |

Three notes:

- running `./build.sh` without a sub-command reloads the defconfig and clears the menuconfig selection, so always `make` first and then `./build.sh updateimg`;
- when switching between demos, run defconfig again to avoid keeping package symbols of the previous demo in `.config`;
- the `BR2_EXTERNAL` path is recorded in `output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk`, so renaming or moving the project directory requires running defconfig again.

## Firmware and flashing

The firmware produced by each demo is listed below and lands in its own `release/` directory:

| Demo | Firmware |
| --- | --- |
| buildroot_helloworld_project | `qpi_m2_hello_update.img` |
| buildroot_bsp_project | `qpi_m2_led_update.img` |
| buildroot_media_project | `qpi_m2_media_update.img` |
| buildroot_network_project | `qpi_m2_net_update.img` |
| buildroot_ai_project | `qpi_m2_ai_update.img` |

Flashing is the same for all demos: copy the image to Windows (scp, USB drive or a shared folder), put the board into Maskrom/Loader mode, open RKDevTool, select the `update.img`, and start flashing. The board reboots into the system when done.

## Usage

Enter the corresponding demo directory, follow its README to prepare the device environment, obtain the required SDK, and perform the build and flash steps. All demos use the same SDK version, but enable different packages and external trees; refer to each document for details.

Some demos need additional runtime resources. For example, the YOLOv5 model of the AI demo is not shipped in the image and must be pushed to the board after flashing; see the "Model preparation" section of that demo.

This repository provides example code only and does not include the official SDK. Please obtain the related resources through authorized channels, and do not commit license codes or other sensitive information to the repository.

## Reporting issues

If you encounter any issues during use, please submit technical inquiries on the [Quectel Official Forum](https://forumschinese.quectel.com/c/quectel-pi/58). Our technical support team will respond promptly. Feel free to submit Issues and Pull Requests to improve this project.

## License

The `LICENSE` file at the repository root applies to the repository as a whole.
