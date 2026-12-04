# 音视频开发

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## 项目简介

本项目是一个基于 Quectel Pi M2 智能主控板的 Buildroot 外部树示例，演示音视频播放。

软件包 `qpi-media` 安装脚本 `/opt/qpi-demo/qpi-media`，它是对 GStreamer 的轻量封装：

- **视频**：使用 **Rockchip MPP** 硬件解码，输出到 `kmssink`（直接 KMS/DRM，无需桌面）或 `waylandsink`（Weston 已运行时）。
- **音频**：通过板载 **ES8389** 声卡播放，运行 PulseAudio 时用 `pulsesink`，否则用 `alsasink`。

具体解码与渲染全部由官方 SDK 已内置的 GStreamer 与 Rockchip 插件完成，本 demo 本身无需额外编译依赖。

## 开发资源汇总

### SDK 获取

> 重要：本示例依赖的官方 SDK `RK3576_Linux6.1_BL01_v1.2.0` 不提供公开下载，需要**联系移远技术支持申请获取**。

### demo工程获取

在编译机上使用 git 克隆本 demo 工程（仓库地址为占位符，正式发布后替换）：

```bash
sudo apt update
sudo apt install -y git
git clone https://github.com/<GITHUB_REPO>/demo-buildroot-media.git
```

克隆完成后生成 `demo-buildroot-media` 目录，外部树位于 `demo-buildroot-media/m2-official-media/external`；后续命令中的 `/path/to/m2-official-media` 请替换为该实际路径。

### 依赖的 SDK 软件包

官方 M2 defconfig 默认已开启以下选项；若缺失，可在 `menuconfig` 中启用：

| 用途 | Buildroot 选项 |
| --- | --- |
| GStreamer 核心与工具 | `BR2_PACKAGE_GSTREAMER1`、`BR2_PACKAGE_GST1_PLUGINS_BASE`、`BR2_PACKAGE_GST1_PLUGINS_GOOD` |
| Rockchip 硬件解码 | `BR2_PACKAGE_RK_MPP` |
| Rockchip GStreamer 插件与 sink | `BR2_PACKAGE_GST1_ROCKCHIP` |
| 音频 | `BR2_PACKAGE_ALSA_UTILS`，可选 `BR2_PACKAGE_PULSEAUDIO` |

### 开发配件清单

| 配件名称 | 数量 | 规格参数 |
| --- | --- | --- |
| Quectel Pi M2 智能主控板 | 1 块 | - |
| USB-C 电源线充电器 | 1 个 | 27W USB Type-C |
| HDMI 显示屏（可选） | 1 个 | 用于 KMS 输出 |
| 音箱 / 耳机（可选） | 1 个 | 用于音频输出 |
| 音视频文件 | - | MP4/H.264、MP3、WAV 等 |

## 项目结构

### Buildroot SDK 项目结构

```
RK3576_Linux6.1_BL01_v1.2.0/
├── build.sh                    # 编译入口：加载配置、编译内核/根文件系统、打包固件
├── buildroot/                  # Buildroot 主目录
│   ├── configs/                # 板级 defconfig（含 rockchip_rk3576_quectel_pi_m2_defconfig）
│   ├── package/                # Buildroot 内置软件包
│   ├── board/                  # 板级 rootfs overlay、固件片段
│   └── output/                 # 编译输出（.config、build/、target/、images/）
├── kernel-6.1/                 # Linux 6.1 内核源码
├── u-boot/                     # U-Boot 源码
├── rkbin/                      # Rockchip 闭源固件（DDR、BL31 等）
├── device/rockchip/            # 板级配置、分区表与打包脚本
├── tools/                      # 烧录与打包工具（windows/RKDevTool、linux/Linux_Upgrade_Tool）
├── docs/                       # 官方开发文档
└── output/firmware/update.img  # 编译打包后的完整固件（编译后生成）
```

本 demo 以 Buildroot 外部树（`BR2_EXTERNAL`）形式挂载到 `buildroot/` 上参与编译，不修改 SDK 内任何文件；相关编译输出统一位于 `buildroot/output/rockchip_rk3576_quectel_pi_m2/`。

### demo 工程结构

```
m2-official-media/                    # demo 工程根目录（对应 GitHub 仓库）
├── README.md                         # 英文说明
├── README_zh.md                      # 中文说明
├── Quectel_PI_M2_Buildroot_Media.md  # 本开发文档
├── release/
│   └── qpi_m2_media_update.img       # 编译好的完整固件
└── external/                         # Buildroot 外部树（BR2_EXTERNAL 指向此处）
    ├── external.desc                 # 树名 QPIMEDIA 及描述
    ├── external.mk                   # 引入 package/*/*.mk
    ├── Config.in                     # menuconfig 菜单入口
    ├── configs/
    │   └── qpi_media.config          # 配置片段：BR2_PACKAGE_QPI_MEDIA=y
    └── package/qpi-media/
        ├── Config.in                 # 软件包选项定义
        ├── qpi-media.mk              # 构建与安装规则（安装到 /opt/qpi-demo/qpi-media）
        └── src/
            ├── qpi-media             # demo 脚本（GStreamer 命令封装）
            └── LICENSE               # MIT 开源协议
```

## 快速上手

### 编译固件

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) 加载 M2 默认配置并挂载外部树
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-media/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) 启用 qpi-media
#    menuconfig -> "Quectel Pi M2 Media demo" -> qpi-media -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-media/external \
     menuconfig

# 3) 编译 rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-media/external

# 4) 打包完整固件并复制到 demo 工程的 release 目录（release 中的镜像即由此生成）
cd ..
./build.sh updateimg
mkdir -p /path/to/m2-official-media/release
cp output/firmware/update.img \
   /path/to/m2-official-media/release/qpi_m2_media_update.img
```

编译完成后，完整固件位于 `output/firmware/update.img`，并已复制为 `release/qpi_m2_media_update.img`。

> 注意：直接执行 `./build.sh`（不带子命令）会重跑 defconfig，清掉 menuconfig 里勾选的外部包符号。请先用 `make` 编出 rootfs，再用 `./build.sh updateimg` 打包。

### 烧录

将 `release` 目录下的 `qpi_m2_media_update.img` 传输到 Windows（scp、U 盘或共享目录均可），使用 SDK 自带的官方烧录工具（`tools/windows/RKDevTool`）烧录：让主控板进入 Maskrom/Loader 模式，打开 RKDevTool，烧录文件选择 `release` 目录下的 `qpi_m2_media_update.img`，执行烧录，完成后主控板自动重启进入系统。

## 使用方式

```bash
/opt/qpi-demo/qpi-media <命令> [参数]
```

| 命令 | 说明 |
| --- | --- |
| `info` | 列出 ALSA 声卡与 DRM 显示接口 |
| `test` | 播放 5 秒测试图像 + 3 秒 440 Hz 提示音 |
| `play <file>` | 播放音视频文件（自动识别） |
| `audio <file>` | 只播放音频 |
| `video <file>` | 播放视频（含音轨） |
| `stop` | 停止正在运行的 `gst-launch-1.0` 播放 |

### 示例

```bash
# 查看可用的音频/视频设备
/opt/qpi-demo/qpi-media info

# 不用媒体文件也能验证链路
/opt/qpi-demo/qpi-media test

# 播放 1080p H.264 MP4
/opt/qpi-demo/qpi-media play /data/sample.mp4

# 只播放背景音乐
/opt/qpi-demo/qpi-media audio /data/music.mp3

# 停止播放
/opt/qpi-demo/qpi-media stop
```

## 实现说明

- 脚本会加载 `/etc/profile.d/gst.sh`（由 SDK 提供），以设置 Rockchip GStreamer 插件路径。
- **视频 sink 选择**：若设置了 `$WAYLAND_DISPLAY`，或 `${XDG_RUNTIME_DIR:-/run/xdg}` 下存在 Wayland socket，则使用 `waylandsink`；否则用 `kmssink` 直接驱动屏幕。因此本 demo 在基础 console 镜像和 Weston 镜像上都能工作。
- **音频 sink 选择**：存在 `/run/pulse/native` 或 `pulseaudio` 正在运行时用 `pulsesink`，否则用 `alsasink`。
- 播放使用 `playbin`，容器与编解码由已安装的 GStreamer 插件和 MPP 自动选择。
- `stop` 会结束 `gst-launch-1.0` 进程，适用于文件循环播放或终端断开的情况。

## 常见问题及解决方案

### 提示找不到 `gst-launch-1.0` 或 `playbin`

镜像里缺少 GStreamer 工具或 base 插件。在 menuconfig 中启用 `BR2_PACKAGE_GSTREAMER1` 和 `BR2_PACKAGE_GST1_PLUGINS_BASE` 后重新编译。

### 有声音但无画面

- 未运行 Weston 时，`kmssink` 需要有效的 DRM 接口。执行 `qpi-media info` 确认 HDMI 接口为 `connected`。
- 运行 Weston 时，确保执行 demo 的终端已导出 `WAYLAND_DISPLAY`。

### 声音输出到错误设备

用 `qpi-media info` 查看声卡列表；用 `alsamixer` 选择并取消静音 ES8389 输出，或用 PulseAudio 设置默认输出（`pactl set-default-sink ...`）。

### 播放卡顿 / CPU 占用高

确认已安装 Rockchip MPP 插件，否则会走软件解码。同时确认文件是受支持的编码（H.264/H.265 为硬解）。

### 文件刚播放就退出

可能是已安装插件不支持该容器/编码。先用 MP4/H.264 文件验证链路。

## 技术支持与贡献

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。

欢迎提交 Issue 反馈问题或 Pull Request 贡献代码改进。
