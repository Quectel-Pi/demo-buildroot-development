# Hello World

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## 项目简介

本项目是一个基于 Quectel Pi M2 智能主控板的 Buildroot 外部树（br2-external）开发示例，演示如何在不修改官方 RK3576 SDK 源码的前提下，通过外部树机制向 SDK 添加自定义软件包，并编译出包含该软件包的完整固件镜像。

示例软件包 `qpi-hello` 会编译一个 C 语言程序 `helloworld`，安装到目标系统的 `/opt/qpi-demo/helloworld`，运行后打印系统信息，用于验证自定义软件包从「编译 → 打包 → 烧录 → 运行」的完整链路。

## 开发资源汇总

### SDK 获取

> 重要：本示例依赖的官方 SDK `RK3576_Linux6.1_BL01_v1.2.0` 不提供公开下载，需要**联系移远技术支持申请获取**。申请通过后，移远会提供 SDK 压缩包及对应版本说明。

### 开发配件清单

Note：开发配件只是作为参考，不同的开发环境可能会有所差异，例如通过 SSH 远程连接进行开发，可以不使用显示屏。

| 配件名称 | 数量 | 规格参数 |
| --- | --- | --- |
| Quectel Pi M2 智能主控板 | 1 块 | - |
| USB-C 电源线充电器 | 1 个 | 27W USB Type-C 接口充电器，1.2 米线长 |
| 网线 | 1 根 | 线长 1m；千兆 |
| USB 转串口模块（可选） | 1 个 | 用于查看调试串口日志 |
| 显示屏（可选） | 1 个 | HDMI 显示器 |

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
m2-official-hello/                    # demo 工程根目录（对应 GitHub 仓库）
├── README.md                         # 英文说明
├── README_zh.md                      # 中文说明
├── Quectel_PI_M2_Buildroot_Hello.md  # 本开发文档
├── release/
│   └── qpi_m2_hello_update.img       # 编译好的完整固件
└── external/                         # Buildroot 外部树（BR2_EXTERNAL 指向此处）
    ├── external.desc                 # 树名 QPIHELLO 及描述
    ├── external.mk                   # 引入 package/*/*.mk
    ├── Config.in                     # menuconfig 菜单入口
    ├── configs/
    │   └── qpi_hello.config          # 配置片段：BR2_PACKAGE_QPI_HELLO=y
    └── package/qpi-hello/
        ├── Config.in                 # 软件包选项定义
        ├── qpi-hello.mk              # 构建与安装规则（安装到 /opt/qpi-demo/helloworld）
        └── src/
            ├── hello.c               # demo 源码
            └── LICENSE               # MIT 开源协议
```

## 快速上手

### 开发准备

1. 联系移远技术支持，申请官方 SDK `RK3576_Linux6.1_BL01_v1.2.0`。
2. 将 SDK 解压到编译机（推荐 Ubuntu 22.04 x86_64）。
3. 将本示例工程 `m2-official-hello` 放置在编译机上任意位置。
4. 按 SDK 版本说明安装编译依赖。

### 编译固件

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) 加载 M2 默认配置并挂载外部树
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-hello/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) 启用 qpi-hello
#    menuconfig -> "Quectel Pi M2 Hello World demo" -> qpi-hello -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-hello/external \
     menuconfig

# 3) 编译 rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-hello/external

# 4) 打包完整固件并复制到 demo 工程的 release 目录（release 中的镜像即由此生成）
cd ..
./build.sh updateimg
mkdir -p /path/to/m2-official-hello/release
cp output/firmware/update.img \
   /path/to/m2-official-hello/release/qpi_m2_hello_update.img
```

编译完成后，完整固件位于 `output/firmware/update.img`，并已复制为 `release/qpi_m2_hello_update.img`。

> 注意：直接执行 `./build.sh`（不带子命令）会重新加载 `rockchip_rk3576_quectel_pi_m2_defconfig`，从而清掉 menuconfig 里勾选的外部包符号。请先用 `make` 编出 rootfs，再用 `./build.sh updateimg` 打包。

### 烧录

将 `release` 目录下的 `qpi_m2_hello_update.img` 传输到 Windows（scp、U 盘或共享目录均可），使用 SDK 自带的官方烧录工具（`tools/windows/RKDevTool`）烧录：让主控板进入 Maskrom/Loader 模式，打开 RKDevTool，烧录文件选择 `release` 目录下的 `qpi_m2_hello_update.img`，执行烧录，完成后主控板自动重启进入系统。

### 运行程序

登录系统后执行以下命令：

```bash
/opt/qpi-demo/helloworld
```

预期输出如下：

```
Hello World from Quectel Pi M2!
This program was built by the official M2 Buildroot SDK.
System: Linux 6.1.xxx
Machine: aarch64
```

## 常见问题及解决方案

### menuconfig 中找不到 qpi-hello 选项

现象：执行 menuconfig 后未看到 "Quectel Pi M2 Hello World demo" 菜单。

解决方案：

- 确认 `BR2_EXTERNAL` 路径指向 `m2-official-hello/external` 且路径正确。
- 确认已先执行对应的 `rockchip_rk3576_quectel_pi_m2_defconfig`，外部树只有在加载 defconfig 后才会被识别。

### 编译报错：找不到 hello.c 或 LICENSE

现象：编译阶段提示源文件缺失。

解决方案：确认外部树 `package/qpi-hello/src/` 目录下的 `hello.c` 与 `LICENSE` 文件完整存在。

### 执行 `./build.sh` 后固件里没有该程序

原因：`./build.sh` 会重跑 defconfig，覆盖 menuconfig 的勾选。

解决方案：按上文分两步执行（先 `make`，再 `./build.sh updateimg`）；或把 `BR2_PACKAGE_QPI_HELLO=y` 追加到 `output/rockchip_rk3576_quectel_pi_m2/.config` 后执行 `make ... olddefconfig` 再编译。

### 烧录后无法启动

现象：烧录完成但板子无法进入系统。

解决方案：确认烧录的是完整 `update.img`（包含 U-Boot、内核、设备树与 rootfs），并确保与板卡及 SDK 版本匹配。

## 技术支持与贡献

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。

欢迎提交 Issue 反馈问题或 Pull Request 贡献代码改进。
