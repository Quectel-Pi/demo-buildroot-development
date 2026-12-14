# AI 算法开发

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## 项目简介

本项目是一个基于 Quectel Pi M2 智能主控板的 Buildroot 外部树示例，演示 NPU（RKNN）推理。

软件包 `qpi-ai` 安装脚本 `/opt/qpi-demo/qpi-ai`，它是对官方 SDK 已内置的 Rockchip RKNN 工具的轻量封装：

- **基准测试**：调用 `rknn_benchmark`，统计模型单帧耗时与 FPS，可指定单核或双核。
- **图像分类**：调用 `rknn_common_test` 与 MobileNet，输出 Top-5 分类结果。
- **目标检测**：调用 `rknn_yolov5_demo` 与 YOLOv5s，输出带检测框的图片。

除封装厂商工具外，工程内还自带一个**自实现的 YOLOv5 推理程序** `qpi-ai-demo`：图像解码、letterbox 预处理、INT8 量化、NPU 推理、输出解码与 NMS、画框输出全部在 demo 源码中完成。

具体推理由官方 SDK 已内置的 `librknnrt` 与 rknpu 驱动完成，本 demo 本身无需额外推理框架。

## 开发资源汇总

### SDK 获取

> 重要：本示例依赖的官方 SDK `RK3576_Linux6.1_BL01_v1.2.0` 不提供公开下载，需要**联系移远技术支持申请获取**。

### 依赖的 SDK 软件包

官方 M2 defconfig 默认已开启以下选项；若缺失，可在 `menuconfig` 中启用：

| 用途 | Buildroot 选项 |
| --- | --- |
| RKNN 运行时与示例 | `BR2_PACKAGE_RKNPU2`（含 `librknnrt`、`rknn_common_test` 与分类模型） |
| NPU 基准测试 | `BR2_PACKAGE_RKNPU2_BENCHMARK` |
| YOLOv5 目标检测 | `BR2_PACKAGE_RKNPU2_YOLOV5_DEMO` |
| 检测结果绘图依赖 | `BR2_PACKAGE_OPENCV4`、`BR2_PACKAGE_ROCKCHIP_RGA` |
| 屏幕显示 | `BR2_PACKAGE_GSTREAMER1`、`BR2_PACKAGE_GST1_PLUGINS_BASE`、`BR2_PACKAGE_GST1_PLUGINS_GOOD` |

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

参考图片不依赖模型，已随固件安装到 `/opt/qpi-demo/images/`：`bus.jpg`（检测）、`cat_224x224.jpg` 与 `dog_224x224.jpg`（分类）；缺失时可单独推回：

```bash
adb shell "mkdir -p /opt/qpi-demo/images"
adb push bus.jpg            /opt/qpi-demo/images/
adb push cat_224x224.jpg    /opt/qpi-demo/images/
adb push dog_224x224.jpg    /opt/qpi-demo/images/
```

### 开发配件清单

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
m2-official-ai/                       # demo 工程根目录（对应 GitHub 仓库）
├── README.md                         # 英文说明
├── README_zh.md                      # 中文说明
├── release/
│   └── qpi_m2_ai_update.img          # 编译好的完整固件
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

## 快速上手

### 编译固件

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) 加载 M2 默认配置并挂载外部树
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-ai/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) 启用 qpi-ai
#    menuconfig -> "Quectel Pi M2 AI demo" -> qpi-ai -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-ai/external \
     menuconfig

# 3) 编译 rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-ai/external

# 4) 打包完整固件并复制到 demo 工程的 release 目录（release 中的镜像即由此生成）
cd ..
./build.sh updateimg
mkdir -p /path/to/m2-official-ai/release
cp output/firmware/update.img \
   /path/to/m2-official-ai/release/qpi_m2_ai_update.img
```

编译完成后，完整固件位于 `output/firmware/update.img`，并已复制为 `release/qpi_m2_ai_update.img`。

> 注意：直接执行 `./build.sh`（不带子命令）会重跑 defconfig，清掉 menuconfig 里勾选的外部包符号。请先用 `make` 编出 rootfs，再用 `./build.sh updateimg` 打包。

### 烧录

将 `release` 目录下的 `qpi_m2_ai_update.img` 传输到 Windows（scp、U 盘或共享目录均可），使用 SDK 自带的官方烧录工具（`tools/windows/RKDevTool`）烧录：让主控板进入 Maskrom/Loader 模式，打开 RKDevTool，烧录文件选择 `release` 目录下的 `qpi_m2_ai_update.img`，执行烧录，完成后主控板自动重启进入系统。

## 使用方式

```bash
/opt/qpi-demo/qpi-ai <命令> [参数]
```

| 命令 | 说明 |
| --- | --- |
| `info` | 显示 NPU 驱动版本、NPU 负载、运行时版本与可用模型 |
| `demo [image] [out] [loops]` | 自实现全链路推理：解码 → letterbox → 量化 → 推理 → 解码 → NMS → 画框 |
| `bench [model] [loops] [cores]` | NPU 基准测试，默认 `yolov5`、100 次、自动选核 |
| `classify [image]` | MobileNet 图像分类，默认 `cat_224x224.jpg` |
| `detect [image] [out]` | YOLOv5 目标检测，默认 `bus.jpg`，结果默认存到 `/tmp/qpi-ai-result.jpg` |
| `show [image]` | 在屏幕（HDMI / MIPI）全屏显示图片，默认显示上一次 `detect` 的结果 |

`bench` 参数：

- `model`：`yolov5`（默认）、`mobilenet`，或任意 `.rknn` 文件路径。
- `loops`：循环次数，默认 100。
- `cores`：`0` 自动（默认）、`1` 仅 NPU Core0、`2` 仅 Core1、`3` 双核。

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

## 实现说明

- `demo` 使用本工程自带的 `qpi-ai-demo`，**不调用厂商的 `rknn_yolov5_demo`**：stb 解码 JPG/PNG，等比缩放并居中填充到 640×640（letterbox），按模型属性完成 INT8 量化，查询 3 个输出张量的 `dims/zp/scale` 并按 stride 8/16/32 解码，逐类 NMS（IoU 0.45），最后映射回原图并画框写回 JPG。
- 实测（`bus.jpg`）：3 个 `person` 与 1 个 `bus`，置信度 0.67~0.88；单帧推理约 25 ms，30 次连续推理约 52 FPS。
- **模型目录**：默认 `/usr/share/model`，可用环境变量 `QPI_AI_MODEL_DIR` 指定其他目录（如 `/data/model`）。
- **参考图片**：随固件安装在 `/opt/qpi-demo/images`（编译时由 `qpi-ai.mk` 安装），可用 `QPI_AI_IMAGES` 指定；`demo`/`detect`/`bench` 的默认图优先取 `/usr/share/model/yolov5/model/bus.jpg`，缺失时自动改用 `/opt/qpi-demo/images/bus.jpg`。
- **显示**：`show` 在 Weston 运行时走 `waylandsink fullscreen=true`，没有 Weston 时走 `kmssink force-aspect-ratio=false fullscreen=true` 直接输出到 KMS 平面；图片保持显示，`Ctrl+C` 退出。
- `detect` 会在 `/usr/share/model/yolov5` 目录下执行，因为 demo 固定从 `./model/coco_80_labels_list.txt` 读取类别标签；结果图片路径可用第二个参数或 `QPI_AI_OUT` 指定。
- `info` 会挂载 debugfs 读取 `/sys/kernel/debug/rknpu/{version,load}`，并解析 `librknnrt.so` 中的版本字符串。
- 脚本会检查模型与可执行文件是否存在，缺失时给出明确提示。

## 常见问题及解决方案

### 提示找不到 `rknn_benchmark` 或 `rknn_yolov5_demo`

镜像里缺少 rknpu2 相关选项。在 menuconfig 中启用 `BR2_PACKAGE_RKNPU2`、`BR2_PACKAGE_RKNPU2_BENCHMARK`（以及 `BR2_PACKAGE_RKNPU2_YOLOV5_DEMO`）后重新编译。

### `info` 显示 NPU driver 为 unknown

NPU 驱动未加载或 debugfs 未挂载。执行：

```bash
ls /sys/kernel/debug/rknpu/
dmesg | grep -i rknpu
```

确认内核已启用 RKNPU 驱动（官方 M2 镜像默认开启）。

### 提示缺少模型

- 分类模型随镜像提供，位于 `/usr/share/model/RK3576/mobilenet_v1.rknn`。
- 检测模型不随镜像，需按「模型准备」一节推送到 `/usr/share/model/yolov5/`。
- 自备模型时用 `QPI_AI_MODEL_DIR` 指向模型目录，并注意模型需与 RK3576 平台匹配。

### 检测结果为空或类别错乱

`detect` 依赖 `./model/coco_80_labels_list.txt`，请通过脚本调用（脚本会自动切换工作目录），不要脱离该目录直接运行 `rknn_yolov5_demo`。

### 执行 `show` 后屏幕没有画面

`show` 需要 Weston 或 DRM 输出。运行 Weston 时脚本走 `waylandsink fullscreen=true`；没有 Weston 时走 `kmssink`，需确认 `/dev/dri/card0` 存在且显示接口为 `connected`（可用 `qpi-ai info` 查看）。使用 MIPI DSI 屏时确认背光已打开。

## 技术支持与贡献

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。

欢迎提交 Issue 反馈问题或 Pull Request 贡献代码改进。
