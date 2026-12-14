# Quectel Pi Buildroot Demo

[English](README.md) | [简体中文](README_zh.md)

本仓库专门用于存放和展示 Quectel Pi 上的 Buildroot 开发 Demo，为开发者提供可运行的外部树示例及固件编译参考。每个子目录对应一个独立 Demo，包含其 Buildroot 外部树、源码、配置片段和详细说明；各 Demo 均以 `BR2_EXTERNAL` 方式挂载到官方 RK3576 SDK 上编译，不修改 SDK 源码。

## Demo 列表

| 目录 | 内容 | 说明 |
| --- | --- | --- |
| m2-official-hello | Hello World | 向 SDK 添加自定义软件包 qpi-hello，编译并安装 helloworld，运行后打印系统信息，验证「编译 → 打包 → 烧录 → 运行」完整链路。 |
| m2-official-bsp | BSP 控制 | 通过 Linux PWM sysfs 控制 PWM0，让板载 USER LED 以 1 Hz 闪烁，演示板级 PWM 控制能力。 |
| m2-official-media | 音视频播放 | 基于 GStreamer 与 Rockchip MPP 硬件解码的音视频播放示例，视频输出到 kmssink/waylandsink，音频经板载 ES8389 播放。 |
| m2-official-net | 网络通信 | 查看 eth0/wlan0 状态、扫描并连接 Wi-Fi 热点、使用 iperf3 测试链路带宽。 |
| m2-official-ai | AI 推理 | 在 NPU 上运行自实现的 YOLOv5 全链路推理（预处理/量化/后处理/NMS/画框），并提供基准测试、MobileNet 分类与厂商检测对比命令。 |

## 使用说明

请进入对应 Demo 目录，按照其中的 README 准备设备环境、获取所需 SDK，并执行编译和烧录步骤。各 Demo 依赖的 SDK 版本一致，但需要启用的软件包与外部树不同，请以各自文档为准。

本仓库用于提供示例代码，不包含官方 SDK。请通过授权渠道获取相关资源，不要将授权码等敏感信息提交到仓库。

## 报告问题

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。欢迎提交 Issue 和 Pull Request 来改进此项目。
