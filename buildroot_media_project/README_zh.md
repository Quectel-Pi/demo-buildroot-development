# 音视频开发

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## 项目简介

本项目是一个基于 Quectel Pi M2 智能主控板的 Buildroot 外部树（br2-external）音视频示例，演示如何在不修改官方 RK3576 SDK 任何文件的前提下，通过外部树机制向 SDK 添加自定义软件包，并编译、打包、烧录出包含该软件包的完整固件。

示例软件包 `qpi-media` 不做交叉编译，只把一个 shell 脚本安装到目标系统的 `/opt/qpi-demo/qpi-media`。该脚本是对 GStreamer 的轻量封装：

- **视频**：使用 **Rockchip MPP** 硬件解码，输出到 `kmssink`（直接 KMS/DRM，无需桌面）或 `waylandsink`（Weston 已运行时）。
- **音频**：通过板载 **ES8389** 声卡播放，运行 PulseAudio 时用 `pulsesink`，否则用 `alsasink`。

具体解码与渲染全部由官方 SDK 已内置的 GStreamer 与 Rockchip 插件完成，本 demo 本身无需额外编译依赖。

示例涉及的知识点：

- br2-external 三件套（`external.desc`、`external.mk`、`Config.in`）各自的作用；
- Buildroot `generic-package` 如何安装一个脚本类软件包（只有 `INSTALL_TARGET_CMDS`，没有编译步骤）；
- 在板端按运行环境动态选择 GStreamer sink（Wayland / PulseAudio 是否存在）；
- GStreamer `playbin` 配合 Rockchip MPP 的硬件解码管线，以及文件 URI 的正确拼装方式。

## 开发资源汇总

### SDK 获取

> 重要：本示例依赖的官方 SDK `RK3576_Linux6.1_BL01_v1.2.0` 不提供公开下载，需要**联系移远技术支持申请获取**。申请通过后，移远会提供 SDK 压缩包及对应版本说明。

### 依赖的 SDK 软件包

官方 M2 defconfig 默认已开启以下选项；若缺失，可在 `menuconfig` 中启用：

| 用途 | Buildroot 选项 |
| --- | --- |
| GStreamer 核心与工具 | `BR2_PACKAGE_GSTREAMER1`、`BR2_PACKAGE_GST1_PLUGINS_BASE`、`BR2_PACKAGE_GST1_PLUGINS_GOOD` |
| Rockchip 硬件解码 | `BR2_PACKAGE_RK_MPP` |
| Rockchip GStreamer 插件与 sink | `BR2_PACKAGE_GST1_ROCKCHIP` |
| 音频 | `BR2_PACKAGE_ALSA_UTILS`，可选 `BR2_PACKAGE_PULSEAUDIO` |

上述软件包由 defconfig 提供，`qpi-media.mk` 中没有声明 `QPI_MEDIA_DEPENDENCIES`。因此它们不会被自动带入镜像，编译前请在 `menuconfig` 中确认对应符号已打开，否则板端会出现找不到 `gst-launch-1.0`、`playbin` 或 MPP 插件的问题。

### 开发配件清单

Note：开发配件只是作为参考，不同的开发环境可能会有所差异，例如通过 SSH 远程连接进行开发，可以不使用显示屏；只做音频验证时也可以不接音箱。

| 配件名称 | 数量 | 规格参数 |
| --- | --- | --- |
| Quectel Pi M2 智能主控板 | 1 块 | - |
| USB-C 电源线充电器 | 1 个 | 27W USB Type-C 充电器 |
| 网线 | 1 根 | - |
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
buildroot_media_project/              # demo 工程根目录（对应 GitHub 仓库）
├── README.md                         # 英文说明
├── README_zh.md                      # 中文说明
├── release/                          # 固件输出目录（编译打包后生成）
│   └── qpi_m2_media_update.img       # 编译好的完整固件
└── external/                         # Buildroot 外部树（BR2_EXTERNAL 指向此处）
    ├── external.desc                 # 树名 QPIMEDIA 及描述
    ├── external.mk                   # 引入 package/*/*.mk
    ├── Config.in                     # menuconfig 菜单入口
    ├── configs/
    │   └── qpi_media.config          # 配置片段：BR2_PACKAGE_QPI_MEDIA=y
    └── package/qpi-media/
        ├── Config.in                 # 软件包选项定义
        ├── qpi-media.mk              # 安装规则（安装到 /opt/qpi-demo/qpi-media）
        └── src/
            ├── qpi-media             # demo 脚本（GStreamer 命令封装）
            └── LICENSE               # MIT 开源协议
```

### 外部树关键文件说明

| 文件 | 作用 |
| --- | --- |
| `external.desc` | 声明树名 `QPIMEDIA`，Buildroot 据此生成 `BR2_EXTERNAL_QPIMEDIA_PATH` 等变量 |
| `external.mk` | 汇总引入 `package/*/*.mk`，所有软件包规则从这里被 Buildroot 读取 |
| `Config.in` | menuconfig 的菜单入口，定义 "Quectel Pi M2 Media demo" 菜单并 `source` 各软件包的 `Config.in` |
| `configs/qpi_media.config` | 配置片段，内容为 `BR2_PACKAGE_QPI_MEDIA=y`，便于批量复用 |
| `package/qpi-media/Config.in` | 定义 `BR2_PACKAGE_QPI_MEDIA` 选项及其帮助文本 |
| `package/qpi-media/qpi-media.mk` | 定义源码位置、许可证与安装命令（本包不编译任何代码） |
| `package/qpi-media/src/qpi-media` | demo 脚本，负责子命令分发、sink 选择与文件路径处理 |
| `package/qpi-media/src/LICENSE` | MIT 开源协议 |

## 快速上手

### 开发准备

1. 联系移远技术支持，申请官方 SDK `RK3576_Linux6.1_BL01_v1.2.0`。
2. 将 SDK 解压到编译机（推荐 Ubuntu 22.04 x86_64）。
3. 将本示例工程 `buildroot_media_project` 放置在编译机上任意位置。
4. 按 SDK 版本说明安装编译依赖。
5. 准备一个测试文件（MP4/H.264 或 MP3 等），烧录完成后再拷贝到主控板，例如 `/data/sample.mp4`。

### 编译固件

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) 加载 M2 默认配置并挂载外部树
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_media_project/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) 启用 qpi-media
#    menuconfig -> "Quectel Pi M2 Media demo" -> qpi-media -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_media_project/external \
     menuconfig

# 3) 编译 rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_media_project/external

# 4) 打包完整固件并复制到 demo 工程的 release 目录（release 中的镜像即由此生成）
cd ..
./build.sh updateimg
mkdir -p /path/to/buildroot_media_project/release
cp output/firmware/update.img \
   /path/to/buildroot_media_project/release/qpi_m2_media_update.img
```

编译完成后，完整固件位于 `output/firmware/update.img`，并已复制为 `release/qpi_m2_media_update.img`。

> 注意：直接执行 `./build.sh`（不带子命令）会重新加载 `rockchip_rk3576_quectel_pi_m2_defconfig`，从而清掉 menuconfig 里勾选的外部包符号。请先用 `make` 编出 rootfs，再用 `./build.sh updateimg` 打包。

编译前后可以用以下命令确认软件包已被 Buildroot 识别并安装进 rootfs：

```bash
# 外部树是否被记录
cat output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk

# 配置项是否已打开
grep BR2_PACKAGE_QPI_MEDIA output/rockchip_rk3576_quectel_pi_m2/.config

# 脚本是否已安装进 target 目录
ls -l output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-media
```

### 烧录

将 `release` 目录下的 `qpi_m2_media_update.img` 传输到 Windows（scp、U 盘或共享目录均可），使用 SDK 自带的官方烧录工具（`tools/windows/RKDevTool`）烧录：让主控板进入 Maskrom/Loader 模式，打开 RKDevTool，烧录文件选择 `release` 目录下的 `qpi_m2_media_update.img`，执行烧录，完成后主控板自动重启进入系统。

## 使用方式

登录系统后执行：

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

不带子命令、使用 `-h` 或 `--help`、或输入未知子命令时，脚本会打印用法列表并返回 `1`。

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

`info` 的输出分两段，预期形如（声卡与接口名称随板卡、显示器不同而变化）：

```
== 音频设备 (ALSA) ==
...
== 视频设备 (DRM) ==
card0-HDMI-A-1: connected
```

`test` 不需要任何媒体文件，会先后打印两行提示并播放测试图案与提示音：

```
播放 5 秒测试图像 ...
播放 3 秒 440Hz 提示音 ...
```

`play`、`audio`、`video` 三个子命令要求 `<file>` 存在，否则直接报 `qpi-media: 文件不存在: <参数>` 并退出。

## 实现说明

### 外部树如何被识别

- `make` 时通过 `BR2_EXTERNAL=<路径>` 指定外部树，该路径下必须有 `external.desc`；
- Buildroot 读取 `external.desc` 中的 `name: QPIMEDIA`，生成 `BR2_EXTERNAL_QPIMEDIA_PATH`（指向外部树的绝对路径）等变量；
- `Config.in` 用 `source "$BR2_EXTERNAL_QPIMEDIA_PATH/package/qpi-media/Config.in"` 引入菜单，`external.mk` 用 `$(sort $(wildcard $(BR2_EXTERNAL_QPIMEDIA_PATH)/package/*/*.mk))` 引入构建规则；
- 解析结果写入 `output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk`，同一输出目录后续 `make` 即使不传 `BR2_EXTERNAL` 也会沿用该记录；因此**更换了目录或路径后必须重新执行 defconfig**。

### 构建与安装规则

`qpi-media.mk` 采用 `generic-package` 模板，只做复制与安装，不做编译；关键变量与命令如下：

| 项目 | 值 | 说明 |
| --- | --- | --- |
| `QPI_MEDIA_VERSION` | `1.0` | 版本号，决定 `build/qpi-media-1.0/` 中间目录名 |
| `QPI_MEDIA_SITE` | `$(BR2_EXTERNAL_QPIMEDIA_PATH)/package/qpi-media/src` | 源码位于工程内，不需要下载 |
| `QPI_MEDIA_SITE_METHOD` | `local` | 本地目录方式，Buildroot 直接复制到 `$(@D)` |
| `QPI_MEDIA_LICENSE` | `MIT` | 许可证标识，随 `make legal-info` 汇总 |
| `QPI_MEDIA_LICENSE_FILES` | `LICENSE` | 许可证文件，位于 `src/` 下 |
| `QPI_MEDIA_INSTALL_TARGET_CMDS` | `$(INSTALL) -D -m 0755 $(@D)/qpi-media $(TARGET_DIR)/opt/qpi-demo/qpi-media` | 安装到 rootfs 的 `/opt/qpi-demo/`，权限 `0755` |

由于 `qpi-media.mk` 里没有 `QPI_MEDIA_BUILD_CMDS`，Buildroot 只执行「复制源码目录 → 安装脚本」两步，交叉工具链不参与；脚本运行所依赖的 `gst-launch-1.0`、MPP 与 ALSA 工具全部来自镜像中已安装的软件包。

### 视频 sink 选择规则

脚本中的 `vsink()` 按下列顺序判断，命中即返回 `waylandsink`，否则返回 `kmssink`：

| 条件 | 使用的 sink |
| --- | --- |
| 环境变量 `$WAYLAND_DISPLAY` 非空 | `waylandsink` |
| `${XDG_RUNTIME_DIR:-/run/xdg}/wayland-1` 存在（Wayland socket） | `waylandsink` |
| 以上都不满足 | `kmssink` |

因此本 demo 在基础 console 镜像和 Weston 镜像上都能工作：没有 Weston 时 `kmssink` 直接驱动 DRM/KMS 屏幕；Weston 已运行时把画面交给 Wayland compositor。

### 音频 sink 选择

脚本中的 `asink()` 判断 `/run/pulse/native` 是否为 socket，或 `pidof pulseaudio` 是否有输出；成立时返回 `pulsesink`，否则返回 `alsasink`。音频最终由板载 **ES8389** 声卡输出，`info` 子命令会把 `/proc/asound/cards` 与 `aplay -l` 的内容打印出来，便于确认声卡序号。

### 播放管线与支持的编码

各子命令实际执行的 GStreamer 管线：

| 子命令 | 管线 |
| --- | --- |
| `play` / `video` | `gst-launch-1.0 playbin uri="file://<绝对路径>" video-sink="<vsink>" audio-sink="<asink>"` |
| `audio` | `gst-launch-1.0 playbin uri="file://<绝对路径>" audio-sink="<asink>"` |
| `test`（视频） | `gst-launch-1.0 videotestsrc num-buffers=150 ! videoconvert ! <vsink>` |
| `test`（音频） | `gst-launch-1.0 audiotestsrc freq=440 num-buffers=150 ! audioconvert ! audioresample ! <asink>` |

`play` 与 `video` 都使用 `playbin`，容器与编解码由镜像内已安装的 GStreamer 插件和 MPP 自动选择，未安装解码器的流会被跳过。视频解码由 Rockchip MPP 完成（H.264/H.265 为硬解），MP4/H.264、MP3、WAV 常用来验证链路。`test` 的 `num-buffers=150` 即脚本提示的 5 秒测试图案与 3 秒提示音，`test` 会把 GStreamer 自身的输出丢弃，只保留上面两行提示。

### 文件路径处理

脚本中的 `abs_path()` 对用户传入的 `<file>` 依次做三步处理：

1. 若参数以 `file://` 开头，先去掉该前缀；
2. 若结果不以 `/` 开头（相对路径），拼上当前工作目录 `$(pwd)`；
3. 用 `readlink -f` 解析为最终绝对路径，失败时保留原值。

随后再用该绝对路径拼出 `uri="file://<绝对路径>"` 传给 `playbin`。因此 `/data/sample.mp4`、`./sample.mp4`、`file:///data/sample.mp4` 三种写法都能用，脚本内部只会拼一次 `file://`。文件不存在时 `need_file()` 会在标准错误输出 `qpi-media: 文件不存在: <原始参数>` 并以非 `0` 状态退出。

### 编译产物位置

| 路径 | 内容 |
| --- | --- |
| `output/rockchip_rk3576_quectel_pi_m2/build/qpi-media-1.0/` | 解包与复制的中间目录（含 `qpi-media` 脚本） |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-media` | 安装进 rootfs 的脚本 |
| `output/rockchip_rk3576_quectel_pi_m2/images/` | rootfs 与各分区镜像 |
| `output/firmware/update.img` | 打包后的完整固件 |

修改 `src/qpi-media` 后只需增量重编本包，再重新打包：

```bash
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_media_project/external \
     qpi-media-rebuild

cd .. && ./build.sh updateimg
```

## 常见问题及解决方案

### 提示找不到 gst-launch-1.0 或 playbin

现象：执行任意子命令时报 `gst-launch-1.0` 不存在，或提示找不到 `playbin` 元素。

解决方案：镜像里缺少 GStreamer 工具或 base 插件。在 menuconfig 中启用 `BR2_PACKAGE_GSTREAMER1` 和 `BR2_PACKAGE_GST1_PLUGINS_BASE` 后重新编译。

### 有声音但无画面

现象：执行 `play` 或 `video` 时只有声音，屏幕没有画面。

解决方案：

- 未运行 Weston 时，`kmssink` 需要有效的 DRM 接口。执行 `qpi-media info` 确认 HDMI 接口为 `connected`，若为 `disconnected` 请检查显示器与线缆。
- 运行 Weston 时，确保执行 demo 的终端已导出 `WAYLAND_DISPLAY`，否则脚本会退回 `kmssink` 而与 compositor 抢显示。

### 声音输出到错误设备

现象：声音从其他声卡/接口输出，或者完全没有声音。

解决方案：用 `qpi-media info` 查看声卡列表；用 `alsamixer` 选择并取消静音 ES8389 输出，或用 PulseAudio 设置默认输出（`pactl set-default-sink ...`）。

### 播放卡顿 / CPU 占用高

现象：视频播放不流畅，`top` 中进程 CPU 占用很高。

解决方案：确认已安装 Rockchip MPP 插件（`BR2_PACKAGE_RK_MPP`、`BR2_PACKAGE_GST1_ROCKCHIP`），否则会走软件解码。同时确认文件是受支持的编码（H.264/H.265 为硬解）。

### 文件刚播放就退出

现象：命令立即返回，既没有画面也没有声音。

解决方案：可能是已安装插件不支持该容器/编码。先用 MP4/H.264 文件验证链路，再用 `qpi-media info` 确认设备状态正常。

### 提示「文件不存在」：`file://` 前缀与相对路径

现象：文件确实存在，但执行 `play`、`audio`、`video` 时报 `qpi-media: 文件不存在: ...`。

解决方案：

- 相对路径是按**脚本运行时的当前工作目录**解析的，脚本会拼上 `$(pwd)` 再用 `readlink -f` 处理。在 Weston 终端、`ssh` 会话或服务里启动时，工作目录可能与预期不同，改用绝对路径最稳妥（例如 `/data/sample.mp4`）。
- 手工传 `file://` URI 时，脚本会先去掉前缀再重新拼成 `uri="file://<绝对路径>"`，因此不要自己再额外加前缀；直接传绝对路径即可，写成 `file:///data/sample.mp4` 也能被正确识别。
- 先用 `ls -l /data/sample.mp4` 确认文件在板端存在；U 盘、SD 卡需要先挂载到某个目录再访问。

## 技术支持与贡献

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。

欢迎提交 Issue 反馈问题或 Pull Request 贡献代码改进。
