# AI 算法开发

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## 项目简介

本项目是一个基于 Quectel Pi M2 智能主控板的 Buildroot 外部树（br2-external）示例，演示如何在不修改官方 RK3576 SDK 任何文件的前提下，通过外部树机制向 SDK 添加一个 NPU（RKNN）推理示例包，并编译、打包、烧录出包含该示例的完整固件。

软件包 `qpi-ai` 安装脚本 `/opt/qpi-demo/qpi-ai`，它是对官方 SDK 已内置的 Rockchip RKNN 工具的轻量封装：

- **基准测试**：调用 `rknn_benchmark`，统计模型单帧耗时与 FPS，可指定单核或双核。
- **图像分类**：调用 `rknn_common_test` 与 MobileNet，输出 Top-5 分类结果。
- **目标检测**：调用 `rknn_yolov5_demo` 与 YOLOv5s，输出带检测框的图片。

除封装厂商工具外，工程内还自带一个**自实现的 YOLOv5 推理程序** `qpi-ai-demo`：图像解码、letterbox 预处理、INT8 量化、NPU 推理、输出解码与 NMS、画框输出全部在 demo 源码中完成。

具体推理由官方 SDK 已内置的 `librknnrt` 与 rknpu 驱动完成，本 demo 本身无需额外推理框架。

示例涉及的知识点：

- br2-external 三件套（`external.desc`、`external.mk`、`Config.in`）各自的作用；
- Buildroot `generic-package` 中交叉编译 C++ 程序并链接 `librknnrt` 的写法；
- RKNN 运行时、rknpu 驱动与 `.rknn` 模型三者之间的关系；
- 模型、标签与参考图片在板端的组织方式；
- 编译产物如何进入 target rootfs，并随 `update.img` 一起打包。

## 开发资源汇总

### SDK 获取

> 重要：本示例依赖的官方 SDK `RK3576_Linux6.1_BL01_v1.2.0` 不提供公开下载，需要**联系移远技术支持申请获取**。申请通过后，移远会提供 SDK 压缩包及对应版本说明。

### 依赖的 SDK 软件包

官方 M2 defconfig 默认已开启以下选项；若缺失，可在 `menuconfig` 中启用：

| 用途 | Buildroot 选项 |
| --- | --- |
| RKNN 运行时与示例 | `BR2_PACKAGE_RKNPU2`（含 `librknnrt`、`rknn_common_test` 与分类模型） |
| NPU 基准测试 | `BR2_PACKAGE_RKNPU2_BENCHMARK` |
| YOLOv5 目标检测 | `BR2_PACKAGE_RKNPU2_YOLOV5_DEMO` |
| 检测结果绘图依赖 | `BR2_PACKAGE_OPENCV4`、`BR2_PACKAGE_ROCKCHIP_RGA` |
| 屏幕显示 | `BR2_PACKAGE_GSTREAMER1`、`BR2_PACKAGE_GST1_PLUGINS_BASE`、`BR2_PACKAGE_GST1_PLUGINS_GOOD` |

本示例软件包本身由本工程的外部树提供，选项为 `BR2_PACKAGE_QPI_AI`，在 `Config.in` 中通过 `depends on BR2_PACKAGE_RKNPU2` 依赖 RKNN 运行时；`.mk` 中声明了 `QPI_AI_DEPENDENCIES = rknpu2`，Buildroot 会保证 `rknpu2` 先于本包编译并安装到 staging。

### 模型准备

| 模型 | 是否随固件 | 位置 |
| --- | --- | --- |
| MobileNet（分类） | 是 | `/usr/share/model/RK3576/mobilenet_v1.rknn` |
| YOLOv5s（检测） | 否 | 需推送到 `/usr/share/model/yolov5/` |

YOLOv5 模型官方不打包进镜像（`Config.in` 中注明 "no model"）。烧录后将 `yolov5s-640-640.rknn`、`bus.jpg`、`coco_80_labels_list.txt` 推送到板端：

```bash
adb shell "mkdir -p /usr/share/model/yolov5/RK3576 /usr/share/model/yolov5/model"
adb push yolov5s-640-640.rknn    /usr/share/model/yolov5/RK3576/
adb push bus.jpg                 /usr/share/model/yolov5/model/
adb push coco_80_labels_list.txt /usr/share/model/yolov5/model/
```

本 demo 的 `model/yolov5/` 目录就按上述板端布局存放待推送文件：`RK3576/yolov5s-640-640.rknn`、`model/bus.jpg`、`model/coco_80_labels_list.txt`，在该目录下直接推送即可：

```bash
cd model/yolov5
adb push RK3576/yolov5s-640-640.rknn /usr/share/model/yolov5/RK3576/
adb push model/bus.jpg               /usr/share/model/yolov5/model/
adb push model/coco_80_labels_list.txt /usr/share/model/yolov5/model/
```

参考图片不依赖模型，已随固件安装到 `/opt/qpi-demo/images/`：`bus.jpg`（检测）、`cat_224x224.jpg` 与 `dog_224x224.jpg`（分类）；缺失时可单独推回：

```bash
adb shell "mkdir -p /opt/qpi-demo/images"
adb push bus.jpg            /opt/qpi-demo/images/
adb push cat_224x224.jpg    /opt/qpi-demo/images/
adb push dog_224x224.jpg    /opt/qpi-demo/images/
```

### 开发配件清单

Note：开发配件只是作为参考，不同的开发环境可能会有所差异，例如通过 adb 或 SSH 远程连接进行开发，可以不使用显示屏。

| 配件名称 | 数量 | 规格参数 |
| --- | --- | --- |
| Quectel Pi M2 智能主控板 | 1 块 | - |
| USB-C 电源线充电器 | 1 个 | 27W USB Type-C |
| USB 数据线 | 1 根 | 用于 adb 推送模型、取回结果图片 |
| USB 键盘（可选） | 1 个 | 用于在板端终端执行命令 |
| MIPI DSI 显示屏 | 1 块 | 用于显示检测结果 |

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
buildroot_ai_project/                 # demo 工程根目录（对应 GitHub 仓库）
├── README.md                         # 英文说明
├── README_zh.md                      # 中文说明
├── release/                          # 固件输出目录（编译打包后生成）
│   └── qpi_m2_ai_update.img          # 编译好的完整固件
├── model/yolov5/                     # 待推送到板端的模型与测试图
│   ├── RK3576/yolov5s-640-640.rknn   # YOLOv5s 检测模型
│   └── model/
│       ├── bus.jpg                   # 检测测试图
│       └── coco_80_labels_list.txt   # 80 类标签
└── external/                         # Buildroot 外部树（BR2_EXTERNAL 指向此处）
    ├── external.desc                 # 树名 QPIAI 及描述
    ├── external.mk                   # 引入 package/*/*.mk
    ├── Config.in                     # menuconfig 菜单入口
    ├── configs/
    │   └── qpi_ai.config             # 配置片段：BR2_PACKAGE_QPI_AI=y
    └── package/qpi-ai/
        ├── Config.in                 # 软件包选项定义
        ├── qpi-ai.mk                 # 构建与安装规则（安装到 /opt/qpi-demo/qpi-ai、qpi-ai-demo）
        └── src/
            ├── qpi-ai                # demo 脚本（RKNN 工具封装）
            ├── qpi_ai_demo.cc        # 自实现 YOLOv5 全链路推理程序
            ├── stb_image*.h          # 图像编解码单头文件库（public domain）
            ├── images/
            │   └── bus.jpg           # 参考图片，安装到 /opt/qpi-demo/images
            └── LICENSE               # MIT 开源协议
```

运行时 `/opt/qpi-demo/` 目录：

```
/opt/qpi-demo/
├── qpi-ai                        # 命令行入口
├── qpi-ai-demo                   # 自实现推理程序
└── images/                       # 参考图片（bus.jpg、cat_224x224.jpg、dog_224x224.jpg）
```

### 外部树关键文件说明

| 文件 | 作用 |
| --- | --- |
| `external.desc` | 声明树名 `QPIAI`，Buildroot 据此生成 `BR2_EXTERNAL_QPIAI_PATH` 等变量 |
| `external.mk` | 汇总引入 `package/*/*.mk`，所有软件包规则从这里被 Buildroot 读取 |
| `Config.in` | menuconfig 的菜单入口，定义 "Quectel Pi M2 AI demo" 菜单并 `source` 各软件包的 `Config.in` |
| `configs/qpi_ai.config` | 配置片段，内容为 `BR2_PACKAGE_QPI_AI=y`，便于批量复用 |
| `package/qpi-ai/Config.in` | 定义 `BR2_PACKAGE_QPI_AI` 选项（`depends on BR2_PACKAGE_RKNPU2`）及其帮助文本 |
| `package/qpi-ai/qpi-ai.mk` | 定义源码位置、交叉编译命令与安装命令（安装到 `/opt/qpi-demo/`） |
| `package/qpi-ai/src/qpi-ai` | 命令行脚本，封装 `rknn_benchmark`、`rknn_common_test`、`rknn_yolov5_demo`，并调用 `qpi-ai-demo` |
| `package/qpi-ai/src/qpi_ai_demo.cc` | 自实现 YOLOv5 全链路推理程序，链接 `librknnrt`，图像编解码使用 stb |
| `package/qpi-ai/src/stb_image*.h` | `stb_image.h`、`stb_image_resize.h`、`stb_image_write.h`，图像编解码与缩放（public domain） |
| `package/qpi-ai/src/images/bus.jpg` | 参考图片，编译时安装到 `/opt/qpi-demo/images/bus.jpg` |

## 快速上手

### 开发准备

1. 联系移远技术支持，申请官方 SDK `RK3576_Linux6.1_BL01_v1.2.0`。
2. 将 SDK 解压到编译机（推荐 Ubuntu 22.04 x86_64）。
3. 将本示例工程 `buildroot_ai_project` 放置在编译机上任意位置。
4. 按 SDK 版本说明安装编译依赖。
5. 准备 `yolov5s-640-640.rknn`、`coco_80_labels_list.txt` 与 `bus.jpg`，烧录后推送到板端（见「模型准备」）；分类用的 `cat_224x224.jpg`、`dog_224x224.jpg` 随固件提供。

### 编译固件

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) 加载 M2 默认配置并挂载外部树
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_ai_project/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) 启用 qpi-ai
#    menuconfig -> "Quectel Pi M2 AI demo" -> qpi-ai -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_ai_project/external \
     menuconfig

# 3) 编译 rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_ai_project/external

# 4) 打包完整固件并复制到 demo 工程的 release 目录（release 中的镜像即由此生成）
cd ..
./build.sh updateimg
mkdir -p /path/to/buildroot_ai_project/release
cp output/firmware/update.img \
   /path/to/buildroot_ai_project/release/qpi_m2_ai_update.img
```

编译完成后，完整固件位于 `output/firmware/update.img`，并已复制为 `release/qpi_m2_ai_update.img`。

> 注意：直接执行 `./build.sh`（不带子命令）会重新加载 `rockchip_rk3576_quectel_pi_m2_defconfig`，从而清掉 menuconfig 里勾选的外部包符号。请先用 `make` 编出 rootfs，再用 `./build.sh updateimg` 打包。

编译前后可以用以下命令确认软件包已被 Buildroot 识别并安装进 rootfs：

```bash
# 外部树是否被记录
cat output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk

# 配置项是否已打开
grep BR2_PACKAGE_QPI_AI output/rockchip_rk3576_quectel_pi_m2/.config

# 脚本、程序与参考图片是否已安装进 target 目录
ls -l output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/
```

### 烧录

将 `release` 目录下的 `qpi_m2_ai_update.img` 传输到 Windows（scp、U 盘或共享目录均可），使用 SDK 自带的官方烧录工具（`tools/windows/RKDevTool`）烧录：让主控板进入 Maskrom/Loader 模式，打开 RKDevTool，烧录文件选择 `release` 目录下的 `qpi_m2_ai_update.img`，执行烧录，完成后主控板自动重启进入系统。

## 使用方式

```bash
/opt/qpi-demo/qpi-ai <命令> [参数]
```

| 命令 | 说明 |
| --- | --- |
| `info` | 显示 NPU 驱动版本、NPU 负载、运行时版本、三个 RKNN 工具是否安装，以及模型目录下的 `.rknn` 文件 |
| `bench [model] [loops] [cores]` | NPU 基准测试，默认 `yolov5`、100 次、自动选核 |
| `classify [image]` | MobileNet 图像分类，默认 `cat_224x224.jpg` |
| `demo [image] [out] [loops]` | 自实现全链路推理：解码 → letterbox → 量化 → 推理 → 解码 → NMS → 画框 |
| `detect [image] [out]` | YOLOv5 目标检测，默认 `bus.jpg`，结果默认存到 `/tmp/qpi-ai-result.jpg` |
| `show [image]` | 在屏幕（HDMI / MIPI）全屏显示图片，默认显示上一次 `detect` 的结果 |

`bench` 参数：

- `model`：`yolov5`（默认）、`mobilenet`，或任意 `.rknn` 文件路径。
- `loops`：循环次数，默认 100。
- `cores`：`0` 自动（默认）、`1` 仅 NPU Core0、`2` 仅 Core1、`3` 双核。

`demo` 的 `loops` 默认为 1；大于 1 时程序会额外输出平均单次耗时与 FPS。

### 示例

```bash
# 查看 NPU 驱动、运行时与可用模型
/opt/qpi-demo/qpi-ai info

# 双核跑 200 次 yolov5 基准测试
/opt/qpi-demo/qpi-ai bench yolov5 200 3

# MobileNet 图像分类（默认测试图）
/opt/qpi-demo/qpi-ai classify

# YOLOv5 目标检测（默认测试图），结果保存到 /tmp
/opt/qpi-demo/qpi-ai detect

# 对指定图片检测，并指定输出路径
/opt/qpi-demo/qpi-ai detect /data/test.jpg /data/result.jpg

# 使用镜像内置的参考图片
/opt/qpi-demo/qpi-ai demo /opt/qpi-demo/images/bus.jpg

# 自实现全链路推理，并跑 30 次测吞吐
/opt/qpi-demo/qpi-ai demo /data/test.jpg /data/result.jpg 30

# 在屏幕上查看带框结果
/opt/qpi-demo/qpi-ai show
```

不带参数执行 `/opt/qpi-demo/qpi-ai` 会打印用法说明；`info` 成功执行时退出码为 `0`，因此也可以放在脚本中做冒烟测试：

```bash
/opt/qpi-demo/qpi-ai info >/dev/null && echo "qpi-ai OK"
```

## 实现说明

### 外部树如何被识别

- `make` 时通过 `BR2_EXTERNAL=<路径>` 指定外部树，该路径下必须有 `external.desc`；
- Buildroot 读取 `external.desc` 中的 `name: QPIAI`，生成 `BR2_EXTERNAL_QPIAI_PATH`（指向外部树的绝对路径）等变量；
- `Config.in` 用 `source "$BR2_EXTERNAL_QPIAI_PATH/package/qpi-ai/Config.in"` 引入菜单，`external.mk` 用 `$(sort $(wildcard $(BR2_EXTERNAL_QPIAI_PATH)/package/*/*.mk))` 引入构建规则；
- 解析结果写入 `output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk`，同一输出目录后续 `make` 即使不传 `BR2_EXTERNAL` 也会沿用该记录；因此**更换了目录或路径后必须重新执行 defconfig**。

### 模型与标签

脚本头部集中定义了路径，全部可用环境变量覆盖：

| 变量 | 默认值 | 说明 |
| --- | --- | --- |
| `QPI_AI_MODEL_DIR` | `/usr/share/model` | 模型根目录，脚本内变量 `MODEL_DIR` |
| `QPI_AI_IMAGES` | `/opt/qpi-demo/images` | 参考图片目录，脚本内变量 `IMAGES` |
| `QPI_AI_OUT` | `/tmp/qpi-ai-result.jpg` | 默认结果图片路径，脚本内变量 `OUT` |
| `QPI_AI_LABELS` | 空 | 仅 `qpi-ai-demo` 使用，未设置时读 `/usr/share/model/yolov5/model/coco_80_labels_list.txt` |

- 分类模型固定取 `$MODEL_DIR/RK3576/mobilenet_v1.rknn`，检测模型固定取 `$MODEL_DIR/yolov5/RK3576/yolov5s-640-640.rknn`；
- 默认测试图由脚本内 `ref_img()` 决定：`$MODEL_DIR/yolov5/model/bus.jpg` 存在时优先使用，否则改用 `$IMAGES/bus.jpg`；`classify` 默认图是 `$MODEL_DIR/cat_224x224.jpg`，缺失时回退到 `$IMAGES/cat_224x224.jpg`；
- 标签读取方式取决于调用哪条路径：厂商 `rknn_yolov5_demo` 固定从当前目录读取 `./model/coco_80_labels_list.txt`，因此 `detect` 会先 `cd $MODEL_DIR/yolov5` 再执行；自实现 `qpi-ai-demo` 则读 `QPI_AI_LABELS` 指定的文件，未设置时读绝对路径 `/usr/share/model/yolov5/model/coco_80_labels_list.txt`；
- 脚本在调用前会校验模型与可执行文件是否存在（`need_bin`、`abs`），缺失时直接给出明确提示并退出。

### 自实现推理管线

`demo` 使用本工程自带的 `qpi-ai-demo`，**不调用厂商的 `rknn_yolov5_demo`**：

- stb 解码 JPG/PNG 并在 `stbir_resize_uint8` 中等比缩放，再在 640×640 画布上居中填充（letterbox），记录缩放比与 `pad`；
- 按模型输入属性提交 UINT8/NHWC 数据（`pass_through = 0`），由运行时完成 INT8 转换；
- 查询 3 个输出张量的 `dims/zp/scale`，按 stride 8/16/32 分别解码，置信度阈值 0.25，逐类 NMS（IoU 0.45）；
- 按 letterbox 参数把框映射回原图，画红框后以质量 90 写出 JPG；
- 打印模型输入尺寸、letterbox 结果与 `pad`、检测数量、每个目标的类别/置信度/框，以及推理与后处理耗时；`[loops]` 大于 1 时额外打印 `ms/run` 与 FPS。

实测参考（`bus.jpg`）：3 个 `person` 与 1 个 `bus`，置信度 0.67~0.88；单帧推理约 25 ms，30 次连续推理约 52 FPS。数值随镜像、模型版本与 NPU 负载变化，仅供对照。

### 显示管线

`show` 通过 GStreamer 上屏（先由 `need_bin` 检查 `gst-launch-1.0`）：

- 探测 Wayland socket：先看 `$XDG_RUNTIME_DIR`（默认 `/run`），再看 `/run/wayland-*` 与 `/run/user/*/wayland-*`；找到即用 `waylandsink fullscreen=true`，由桌面合成器上屏；
- 没有 Weston 时，若 `/dev/dri/card0` 存在则用 `kmssink force-aspect-ratio=false fullscreen=true` 直接输出到 KMS 平面；
- 两者都不可用时提示 "未找到可用的显示输出" 并以非 0 退出；
- 管线为 `filesrc ! jpegdec ! videoconvert ! imagefreeze ! <sink>`，`imagefreeze` 让画面保持显示，`Ctrl+C` 退出；
- 不传参数时显示 `$OUT`（即上一次 `detect` 的结果图片）。

### 构建与安装规则

`qpi-ai.mk` 采用 `generic-package` 模板，关键变量与命令如下：

| 项目 | 值 | 说明 |
| --- | --- | --- |
| `QPI_AI_VERSION` | `1.0` | 版本号，决定中间目录名 |
| `QPI_AI_SITE` | `$(BR2_EXTERNAL_QPIAI_PATH)/package/qpi-ai/src` | 源码位于工程内，不需要下载 |
| `QPI_AI_SITE_METHOD` | `local` | 本地目录方式，Buildroot 直接复制到 `$(@D)` |
| `QPI_AI_DEPENDENCIES` | `rknpu2` | 保证 `librknnrt` 与 RKNN 头文件先安装到 staging |
| `QPI_AI_LICENSE` / `QPI_AI_LICENSE_FILES` | `MIT` / `LICENSE` | 许可证标识，随 `make legal-info` 汇总 |
| `QPI_AI_BUILD_CMDS` | `$(TARGET_CXX) ... -std=c++11 -O2 -lrknnrt -lm` | 交叉编译 `qpi_ai_demo.cc`，头文件取自 `$(STAGING_DIR)/usr/include/rknn` |
| `QPI_AI_INSTALL_TARGET_CMDS` | `$(INSTALL) -D -m 0755 ... $(TARGET_DIR)/opt/qpi-demo/` | 安装脚本与可执行程序；图片以 `-m 0644` 安装 |

`Config.in` 中的 `depends on BR2_PACKAGE_RKNPU2` 保证只有启用 RKNN 运行时后才会出现该选项；`$(TARGET_CXX)` 是 Buildroot 交叉 C++ 编译器（本板为 aarch64），`$(TARGET_CXXFLAGS)`、`$(TARGET_LDFLAGS)` 保证与系统库、ABI 一致，因此编译出的程序可以直接在板端运行。

### 编译产物位置

| 路径 | 内容 |
| --- | --- |
| `output/rockchip_rk3576_quectel_pi_m2/build/qpi-ai-1.0/` | 解包与编译的中间目录（含 `qpi-ai-demo`） |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-ai` | 安装进 rootfs 的脚本 |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-ai-demo` | 安装进 rootfs 的程序 |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/images/` | 参考图片（`bus.jpg`，以及从 `/usr/share/model` 复制来的 `cat_224x224.jpg`、`dog_224x224.jpg`） |
| `output/rockchip_rk3576_quectel_pi_m2/images/` | rootfs 与各分区镜像 |
| `output/firmware/update.img` | 打包后的完整固件 |

修改 `qpi-ai` 脚本或 `qpi_ai_demo.cc` 后只需增量重编本包，再重新打包：

```bash
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_ai_project/external \
     qpi-ai-rebuild

cd .. && ./build.sh updateimg
```

## 常见问题及解决方案

### menuconfig 中找不到 qpi-ai 选项

现象：执行 menuconfig 后未看到 "Quectel Pi M2 AI demo" 菜单。

解决方案：

- 确认 `BR2_EXTERNAL` 路径指向 `buildroot_ai_project/external` 且路径正确（注意该目录下必须有 `external.desc`）。
- 确认已先执行对应的 `rockchip_rk3576_quectel_pi_m2_defconfig`，外部树只有在加载 defconfig 后才会被识别。
- 如果更换过工程目录名或路径，请重新执行 defconfig，让 `output/.../.br2-external.mk` 记录新路径。
- 该选项 `depends on BR2_PACKAGE_RKNPU2`，若 RKNN 运行时未启用，选项会被隐藏，请先启用 `BR2_PACKAGE_RKNPU2`。

### 提示找不到 `rknn_benchmark`、`rknn_yolov5_demo` 或 `gst-launch-1.0`

现象：执行 `bench`、`classify`、`detect` 或 `show` 时，脚本报 "未找到 xxx，请在 menuconfig 中启用 rknpu2 相关选项后重新编译"。

解决方案：在 menuconfig 中启用 `BR2_PACKAGE_RKNPU2`、`BR2_PACKAGE_RKNPU2_BENCHMARK`、`BR2_PACKAGE_RKNPU2_YOLOV5_DEMO`；`show` 还需要 GStreamer（`BR2_PACKAGE_GSTREAMER1` 及 base/good 插件）。改完后重新编译 rootfs、重新打包并烧录。

### `info` 显示 NPU driver 为 unknown

现象：执行 `/opt/qpi-demo/qpi-ai info`，输出中的 NPU driver 为 `unknown`。

解决方案：NPU 驱动未加载或 debugfs 未挂载，先执行：

```bash
ls /sys/kernel/debug/rknpu/
dmesg | grep -i rknpu
```

确认内核已启用 RKNPU 驱动（官方 M2 镜像默认开启）。

### 提示缺少模型

现象：`bench`、`classify`、`detect`、`demo` 报 "qpi-ai: 缺少模型: ..."。

解决方案：

- 分类模型随镜像提供，位于 `/usr/share/model/RK3576/mobilenet_v1.rknn`。
- 检测模型不随镜像，需按「模型准备」一节推送到 `/usr/share/model/yolov5/`。
- 自备模型时用 `QPI_AI_MODEL_DIR` 指向模型目录，并注意模型需与 RK3576 平台匹配。

### 检测结果为空或类别错乱

现象：`detect` 不输出检测框，或打印的类别名与画面内容不符。

解决方案：`detect` 依赖 `./model/coco_80_labels_list.txt`，请通过脚本调用（脚本会自动切换到模型目录），不要脱离该目录直接运行 `rknn_yolov5_demo`。使用 `demo` 时标签由 `QPI_AI_LABELS` 或默认绝对路径提供，需保证标签文件为与模型一致的 80 类顺序。

### 执行 `show` 后屏幕没有画面

现象：命令执行完但屏幕没有画面，或提示 "未找到可用的显示输出"。

解决方案：`show` 需要 Weston 或 DRM 输出。运行 Weston 时脚本走 `waylandsink fullscreen=true`；没有 Weston 时走 `kmssink`，需确认 `/dev/dri/card0` 存在且显示接口为 `connected`（可用 `qpi-ai info` 查看）。使用 MIPI DSI 屏时确认背光已打开。

### 执行 `./build.sh` 后固件里没有该程序

现象：烧录后 `/opt/qpi-demo/qpi-ai` 与 `/opt/qpi-demo/qpi-ai-demo` 不存在。

原因：`./build.sh` 会重跑 defconfig，覆盖 menuconfig 的勾选。

解决方案：按上文分两步执行（先 `make`，再 `./build.sh updateimg`）；或把 `BR2_PACKAGE_QPI_AI=y` 追加到 `output/rockchip_rk3576_quectel_pi_m2/.config` 后执行 `make ... olddefconfig` 再编译。也可先在编译机上确认 `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/` 下已生成对应文件。

## 技术支持与贡献

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。

欢迎提交 Issue 反馈问题或 Pull Request 贡献代码改进。
