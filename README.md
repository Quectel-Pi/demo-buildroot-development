# Quectel Pi Buildroot Demo

[English](README.md) | [简体中文](README_zh.md)

This repository is dedicated to storing and demonstrating Buildroot development demos for Quectel Pi, providing developers with runnable external tree examples and firmware build references. Each subdirectory is an independent demo containing its Buildroot external tree, source code, config fragment and detailed documentation. Every demo is attached to the official RK3576 SDK via `BR2_EXTERNAL` and built without modifying the SDK source.

## Demo List

| Directory | Content | Description |
| --- | --- | --- |
| m2-official-hello | Hello World | Adds the custom package qpi-hello to the SDK, builds and installs helloworld, which prints system information, verifying the whole chain of "build → pack → flash → run". |
| m2-official-bsp | BSP control | Drives PWM0 through the Linux PWM sysfs interface to blink the onboard USER LED at 1 Hz, demonstrating board-level PWM control. |
| m2-official-media | Audio/video playback | Audio/video playback based on GStreamer and Rockchip MPP hardware decoding; video is output to kmssink/waylandsink and audio is played through the onboard ES8389. |
| m2-official-net | Network communication | Shows eth0/wlan0 status, scans and connects to Wi-Fi hotspots, and tests link bandwidth with iperf3. |
| m2-official-ai | AI inference | Runs a self-implemented YOLOv5 pipeline on the NPU (preprocess/quantize/postprocess/NMS/draw) and also provides benchmark, MobileNet classification and vendor-reference detection commands. |

## Usage

Enter the corresponding demo directory, follow its README to prepare the device environment, obtain the required SDK, and perform the build and flash steps. All demos use the same SDK version, but enable different packages and external trees; refer to each document for details.

This repository provides example code only and does not include the official SDK. Please obtain the related resources through authorized channels, and do not commit license codes or other sensitive information to the repository.

## Reporting Issues

If you encounter any problems during use, feel free to submit a technical inquiry on the official Quectel forum; our technical support team will respond as soon as possible. Issues and Pull Requests are welcome to improve this project.
