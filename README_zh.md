# Quectel Pi Buildroot Demo

[English](README.md) | [简体中文](README_zh.md)

本仓库专门用于存放和展示 Quectel Pi 上的 Buildroot 开发 Demo，为开发者提供可运行的外部树示例及固件编译参考。每个子目录对应一个独立 Demo，包含其 Buildroot 外部树、源码、配置片段和详细说明；各 Demo 均以 `BR2_EXTERNAL` 方式挂载到官方 RK3576 SDK 上编译，不修改 SDK 源码。

仓库不包含官方 SDK 与编译好的固件：SDK 需通过授权渠道获取，固件由开发者在本机编译生成，可放入对应 Demo 的 `release/` 目录留档。

## 概述

本仓库面向希望在 Quectel Pi M2 上进行系统定制的开发者，按「入门 → 板级控制 → 多媒体 → 网络 → AI」的顺序组织五个 Demo，每个 Demo 聚焦一个方向，并提供可直接复制的完整工程：

- 所有 Demo 共用同一套工程骨架：`external.desc`、`external.mk`、`Config.in`，外加 `package/<包名>/`，学会一个即可照着派生新的 Demo；
- 所有 Demo 都以外部树方式挂载，SDK 目录保持干净，便于随时同步官方更新；
- 所有 Demo 的编译、打包、烧录流程完全一致，差别只在 menuconfig 中勾选的软件包；
- 每个 Demo 都附带中英文说明，包含项目简介、开发资源汇总、项目结构、快速上手、使用方式、实现说明与常见问题。

## 目标平台

| 项目 | 说明 |
| --- | --- |
| 主控板 | Quectel Pi M2 |
| SoC | Rockchip RK3576，八核（4×Cortex-A72 + 4×Cortex-A53），64 位 aarch64 |
| NPU | 片内 NPU，配合 `librknnrt` 与 rknpu 驱动完成 INT8 推理 |
| 视频 | 通过 Rockchip MPP 硬件编解码，由 GStreamer 管线输出到屏幕 |
| 显示 | MIPI DSI 显示屏或 HDMI 显示器 |
| 音频 | 板载 ES8389 声卡 |
| 网络 | 千兆以太网 `eth0` 与 Wi-Fi `wlan0` |


## Demo 列表

| 目录 | 内容 | 说明 | 涉及能力 |
| --- | --- | --- | --- |
| buildroot_helloworld_project | Hello World | 向 SDK 添加自定义软件包 qpi-hello，编译并安装 helloworld，运行后打印系统信息，验证「编译 → 打包 → 烧录 → 运行」完整链路。 | 外部树机制、交叉编译、安装规则 |
| buildroot_bsp_project | BSP 控制 | 通过 Linux PWM sysfs 控制 PWM0，让板载 USER LED 以 1 Hz 闪烁，演示板级 PWM 控制能力。 | PWM sysfs、板载 LED |
| buildroot_media_project | 音视频播放 | 基于 GStreamer 与 Rockchip MPP 硬件解码的音视频播放示例，视频输出到 kmssink/waylandsink，音频经板载 ES8389 播放。 | 硬件解码、GStreamer 管线、音频输出 |
| buildroot_network_project | 网络通信 | 查看 eth0/wlan0 状态、扫描并连接 Wi-Fi 热点、使用 iperf3 测试链路带宽。 | 网络状态、Wi-Fi 连接、带宽测试 |
| buildroot_ai_project | AI 推理 | 在 NPU 上运行自实现的 YOLOv5 全链路推理（预处理/量化/后处理/NMS/画框），并提供基准测试、MobileNet 分类与厂商检测对比命令。 | NPU 推理、YOLOv5 全链路、性能基准 |

## 仓库结构

```
demo-buildroot-development/
├── README.md                        # 英文说明（仓库总览）
├── README_zh.md                     # 中文说明（仓库总览）
├── LICENSE                          # 仓库许可
├── buildroot_helloworld_project/    # Demo 1：Hello World
│   ├── README.md / README_zh.md     # Demo 说明
│   ├── release/                     # 编译生成的完整固件（不随仓库提交）
│   └── external/                    # Buildroot 外部树（BR2_EXTERNAL 指向此处）
│       ├── external.desc            # 树名与描述
│       ├── external.mk              # 引入 package/*/*.mk
│       ├── Config.in                # menuconfig 菜单入口
│       ├── configs/                  # 配置片段（BR2_PACKAGE_QPI_*=y）
│       └── package/<包名>/           # 软件包：源码、Config.in、构建规则
├── buildroot_bsp_project/           # Demo 2：BSP 控制，结构同上
├── buildroot_media_project/         # Demo 3：音视频播放，结构同上
├── buildroot_network_project/       # Demo 4：网络通信，结构同上
└── buildroot_ai_project/            # Demo 5：AI 推理，结构同上
```

五个 Demo 目录结构一致，只有软件包名称、源码和 README 内容不同，因此可以直接以任一 Demo 为模板创建新工程。

## 环境与准备

| 项目 | 要求 |
| --- | --- |
| 编译主机 | Ubuntu 22.04 x86_64（推荐），按 SDK 说明安装编译依赖 |
| SDK | `RK3576_Linux6.1_BL01_v1.2.0`，需联系移远技术支持申请获取 |
| 目标板 | Quectel Pi M2（RK3576，aarch64） |
| 调试方式 | 调试串口、ADB、SSH 任选其一即可 |
| 可选配件 | MIPI DSI 屏或 HDMI 显示器、USB 键盘、网线、喇叭 |
| 烧录工具 | SDK 自带 `tools/windows/RKDevTool`（Windows）或 `tools/linux/Linux_Upgrade_Tool`（Linux） |

三点注意事项：

- `./build.sh` 不带子命令时会重新加载 defconfig，清掉 menuconfig 里的勾选，因此务必先 `make` 再用 `./build.sh updateimg`；
- 切换不同 Demo 时建议重新执行 defconfig，避免 `.config` 里残留上一个 Demo 的软件包符号；
- `BR2_EXTERNAL` 路径会被记录到 `output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk`，工程目录改名或移动后需要重新执行 defconfig。

## 固件与烧录

各 Demo 编译后对应生成的固件名如下，均位于各自的 `release/` 目录：

| Demo | 固件 |
| --- | --- |
| buildroot_helloworld_project | `qpi_m2_hello_update.img` |
| buildroot_bsp_project | `qpi_m2_led_update.img` |
| buildroot_media_project | `qpi_m2_media_update.img` |
| buildroot_network_project | `qpi_m2_net_update.img` |
| buildroot_ai_project | `qpi_m2_ai_update.img` |

烧录方式一致：把固件复制到 Windows（scp、U 盘或共享目录），让主控板进入 Maskrom/Loader 模式，打开 RKDevTool 并选择该 `update.img`，执行烧录，完成后主控板自动重启进入系统。

## 使用说明

请进入对应 Demo 目录，按照其中的 README 准备设备环境、获取所需 SDK，并执行编译和烧录步骤。各 Demo 依赖的 SDK 版本一致，但需要启用的软件包与外部树不同，请以各自文档为准。

部分 Demo 需要额外的运行时资源，例如 AI Demo 的 YOLOv5 模型不随镜像提供，需要在烧录后推送到板端，具体步骤见该 Demo 的「模型准备」一节。

本仓库用于提供示例代码，不包含官方 SDK。请通过授权渠道获取相关资源，不要将授权码等敏感信息提交到仓库。

## 报告问题

如在使用过程中遇到问题，欢迎在[移远官方论坛](https://forumschinese.quectel.com/c/quectel-pi/58)提交技术咨询，我们的技术支持团队将及时为您解答。欢迎提交 Issue 和 Pull Request 来改进此项目。

## 许可

仓库根目录的 `LICENSE` 适用于本仓库整体。