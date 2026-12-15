# Hello World

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## 项目简介

本项目是一个基于 Quectel Pi M2 智能主控板的 Buildroot 外部树（br2-external）入门示例，演示如何在不修改官方 RK3576 SDK 任何文件的前提下，通过外部树机制向 SDK 添加自定义软件包，并编译、打包、烧录出包含该软件包的完整固件。

示例软件包 `qpi-hello` 使用 SDK 自带的交叉工具链编译一个 C 语言程序 `helloworld`，安装到目标系统的 `/opt/qpi-demo/helloworld`，运行后打印问候语与系统信息，用于验证「源码 → 交叉编译 → 安装进 rootfs → 打包固件 → 烧录运行」的完整链路。

本示例同时是后续 BSP、音视频、网络、AI 各 demo 的工程骨架：把自己的源码放进 `package/<包名>/src/`，修改 `external.desc` 与几行 `.mk`，即可派生出一个新的 demo。

示例涉及的知识点：

- br2-external 三件套（`external.desc`、`external.mk`、`Config.in`）各自的作用；
- Buildroot `generic-package` 的构建与安装规则；
- 交叉编译变量 `TARGET_CC`、`TARGET_CFLAGS`、`TARGET_LDFLAGS` 的使用；
- 编译产物如何进入 target rootfs，并随 `update.img` 一起打包。

## 开发资源汇总

### SDK 获取

> 重要：本示例依赖的官方 SDK `RK3576_Linux6.1_BL01_v1.2.0` 不提供公开下载，需要**联系移远技术支持申请获取**。申请通过后，移远会提供 SDK 压缩包及对应版本说明。

### 依赖的 SDK 软件包

本示例不需要额外的 Buildroot 软件包，只使用 SDK 默认的交叉工具链：

| 用途 | Buildroot 选项 |
| --- | --- |
| 交叉工具链 | 由 `rockchip_rk3576_quectel_pi_m2_defconfig` 自带（`BR2_TOOLCHAIN_*`） |
| 示例软件包本身 | `BR2_PACKAGE_QPI_HELLO`，由本工程的外部树提供 |

如需在自己的软件包中依赖其他库，在 `.mk` 中增加 `QPI_HELLO_DEPENDENCIES = <包名>`，Buildroot 会保证依赖先于本包编译。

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
buildroot_helloworld_project/         # demo 工程根目录（对应 GitHub 仓库）
├── README.md                         # 英文说明
├── README_zh.md                      # 中文说明
├── release/                          # 固件输出目录（编译打包后生成）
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

### 外部树关键文件说明

| 文件 | 作用 |
| --- | --- |
| `external.desc` | 声明树名 `QPIHELLO`，Buildroot 据此生成 `BR2_EXTERNAL_QPIHELLO_PATH` 等变量 |
| `external.mk` | 汇总引入 `package/*/*.mk`，所有软件包规则从这里被 Buildroot 读取 |
| `Config.in` | menuconfig 的菜单入口，`source` 各软件包的 `Config.in` |
| `configs/qpi_hello.config` | 配置片段，内容为 `BR2_PACKAGE_QPI_HELLO=y`，便于批量复用 |
| `package/qpi-hello/Config.in` | 定义 `BR2_PACKAGE_QPI_HELLO` 选项及其帮助文本 |
| `package/qpi-hello/qpi-hello.mk` | 定义源码位置、编译命令与安装命令 |
| `package/qpi-hello/src/hello.c` | 示例程序源码 |

## 快速上手

### 开发准备

1. 联系移远技术支持，申请官方 SDK `RK3576_Linux6.1_BL01_v1.2.0`。
2. 将 SDK 解压到编译机（推荐 Ubuntu 22.04 x86_64）。
3. 将本示例工程 `buildroot_helloworld_project` 放置在编译机上任意位置。
4. 按 SDK 版本说明安装编译依赖。

### 编译固件

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) 加载 M2 默认配置并挂载外部树
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_helloworld_project/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) 启用 qpi-hello
#    menuconfig -> "Quectel Pi M2 Hello World demo" -> qpi-hello -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_helloworld_project/external \
     menuconfig

# 3) 编译 rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_helloworld_project/external

# 4) 打包完整固件并复制到 demo 工程的 release 目录（release 中的镜像即由此生成）
cd ..
./build.sh updateimg
mkdir -p /path/to/buildroot_helloworld_project/release
cp output/firmware/update.img \
   /path/to/buildroot_helloworld_project/release/qpi_m2_hello_update.img
```

编译完成后，完整固件位于 `output/firmware/update.img`，并已复制为 `release/qpi_m2_hello_update.img`。

> 注意：直接执行 `./build.sh`（不带子命令）会重新加载 `rockchip_rk3576_quectel_pi_m2_defconfig`，从而清掉 menuconfig 里勾选的外部包符号。请先用 `make` 编出 rootfs，再用 `./build.sh updateimg` 打包。

编译前后可以用以下命令确认软件包已被 Buildroot 识别并安装进 rootfs：

```bash
# 外部树是否被记录
cat output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk

# 配置项是否已打开
grep BR2_PACKAGE_QPI_HELLO output/rockchip_rk3576_quectel_pi_m2/.config

# 程序是否已安装进 target 目录
ls -l output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/helloworld
```

### 烧录

将 `release` 目录下的 `qpi_m2_hello_update.img` 传输到 Windows（scp、U 盘或共享目录均可），使用 SDK 自带的官方烧录工具（`tools/windows/RKDevTool`）烧录：让主控板进入 Maskrom/Loader 模式，打开 RKDevTool，烧录文件选择 `release` 目录下的 `qpi_m2_hello_update.img`，执行烧录，完成后主控板自动重启进入系统。

## 使用方式

登录系统后执行：

```bash
/opt/qpi-demo/helloworld
```

预期输出：

```
Hello World from Quectel Pi M2!
This program was built by the official M2 Buildroot SDK.
System: Linux 6.1.xxx
Machine: aarch64
```

输出含义：

| 输出行 | 说明 |
| --- | --- |
| `Hello World from Quectel Pi M2!` | 固定问候语，用于确认程序可以正常执行 |
| `This program was built by the official M2 Buildroot SDK.` | 说明程序由官方 SDK 的交叉工具链编译 |
| `System: Linux 6.1.xxx` | 取自 `uname()` 的内核名与内核版本，版本号随镜像不同而变化 |
| `Machine: aarch64` | 取自 `uname()` 的硬件架构，确认运行的是 64 位 ARM 程序 |

程序不需要任何参数，执行后立即返回，退出码为 `0`，因此也可以放在脚本中做冒烟测试：

```bash
/opt/qpi-demo/helloworld && echo "qpi-hello OK"
```

## 实现说明

### 外部树如何被识别

- `make` 时通过 `BR2_EXTERNAL=<路径>` 指定外部树，该路径下必须有 `external.desc`；
- Buildroot 读取 `external.desc` 中的 `name: QPIHELLO`，生成 `BR2_EXTERNAL_QPIHELLO_PATH`（指向外部树的绝对路径）等变量；
- `Config.in` 用 `source "$BR2_EXTERNAL_QPIHELLO_PATH/package/qpi-hello/Config.in"` 引入菜单，`external.mk` 用 `$(sort $(wildcard $(BR2_EXTERNAL_QPIHELLO_PATH)/package/*/*.mk))` 引入构建规则；
- 解析结果写入 `output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk`，同一输出目录后续 `make` 即使不传 `BR2_EXTERNAL` 也会沿用该记录；因此**更换了目录或路径后必须重新执行 defconfig**。

### 构建与安装规则

`qpi-hello.mk` 采用 `generic-package` 模板，关键变量与命令如下：

| 项目 | 值 | 说明 |
| --- | --- | --- |
| `QPI_HELLO_SITE` | `$(BR2_EXTERNAL_QPIHELLO_PATH)/package/qpi-hello/src` | 源码位于工程内，不需要下载 |
| `QPI_HELLO_SITE_METHOD` | `local` | 本地目录方式，Buildroot 直接复制到 `$(@D)` |
| `QPI_HELLO_LICENSE` | `MIT` | 许可证标识，随 `make legal-info` 汇总 |
| `QPI_HELLO_BUILD_CMDS` | `$(TARGET_CC) ... -o $(@D)/helloworld` | 用交叉工具链直接编译单文件 |
| `QPI_HELLO_INSTALL_TARGET_CMDS` | `$(INSTALL) -D -m 0755 ... $(TARGET_DIR)/opt/qpi-demo/` | 安装到 rootfs 的 `/opt/qpi-demo/` |

`$(TARGET_CC)` 是 Buildroot 交叉编译器（本板为 aarch64），`$(TARGET_CFLAGS)`、`$(TARGET_LDFLAGS)` 保证与系统库、ABI 一致，因此编译出的程序可以直接在板端运行。

### 编译产物位置

| 路径 | 内容 |
| --- | --- |
| `output/rockchip_rk3576_quectel_pi_m2/build/qpi-hello-1.0/` | 解包与编译的中间目录（含 `helloworld`） |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/helloworld` | 安装进 rootfs 的文件 |
| `output/rockchip_rk3576_quectel_pi_m2/images/` | rootfs 与各分区镜像 |
| `output/firmware/update.img` | 打包后的完整固件 |

修改 `hello.c` 后只需增量重编本包，再重新打包：

```bash
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_helloworld_project/external \
     qpi-hello-rebuild

cd .. && ./build.sh updateimg
```

## 常见问题及解决方案

### menuconfig 中找不到 qpi-hello 选项

现象：执行 menuconfig 后未看到 "Quectel Pi M2 Hello World demo" 菜单。

解决方案：

- 确认 `BR2_EXTERNAL` 路径指向 `buildroot_helloworld_project/external` 且路径正确（注意该目录下必须有 `external.desc`）。
- 确认已先执行对应的 `rockchip_rk3576_quectel_pi_m2_defconfig`，外部树只有在加载 defconfig 后才会被识别。
- 如果更换过工程目录名或路径，请重新执行 defconfig，让 `output/.../.br2-external.mk` 记录新路径。

### 编译报错：找不到 hello.c 或 LICENSE

现象：编译阶段提示源文件缺失。

解决方案：确认外部树 `package/qpi-hello/src/` 目录下的 `hello.c` 与 `LICENSE` 文件完整存在。

### 执行 `./build.sh` 后固件里没有该程序

原因：`./build.sh` 会重跑 defconfig，覆盖 menuconfig 的勾选。

解决方案：按上文分两步执行（先 `make`，再 `./build.sh updateimg`）；或把 `BR2_PACKAGE_QPI_HELLO=y` 追加到 `output/rockchip_rk3576_quectel_pi_m2/.config` 后执行 `make ... olddefconfig` 再编译。

### 确认程序是否真的进了镜像

现象：烧录后 `/opt/qpi-demo/helloworld` 不存在。

解决方案：先在编译机上检查 `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/helloworld` 是否存在。若不存在，说明包未被选中或编译未生效，用 `grep BR2_PACKAGE_QPI_HELLO output/rockchip_rk3576_quectel_pi_m2/.config` 确认配置；若存在但板端没有，说明烧录的固件不是这次打包的结果。

### 烧录后无法启动

现象：烧录完成但板子无法进入系统。

解决方案：确认烧录的是完整 `update.img`（包含 U-Boot、内核、设备树与 rootfs），并确保与板卡及 SDK 版本匹配。

## 技术支持与贡献

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。

欢迎提交 Issue 反馈问题或 Pull Request 贡献代码改进。
