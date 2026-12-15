# BSP 基础开发

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## 项目简介

本项目是一个基于 Quectel Pi M2 智能主控板的 Buildroot 外部树（br2-external）示例，演示板级（BSP）控制能力：在不修改官方 RK3576 SDK 任何文件的前提下，通过外部树机制向 SDK 添加自定义软件包，用 **PWM0** 驱动板载 USER LED 闪烁，并编译、打包、烧录出包含该软件包的完整固件。

示例软件包 `qpi-led` 使用 SDK 自带的交叉工具链编译一个 C 语言程序 `led-blink`，安装到目标系统的 `/opt/qpi-demo/led-blink`，运行时直接读写 Linux PWM sysfs 接口让 LED 以 1 Hz 闪烁，不需要额外的内核模块或厂商库，用于验证「源码 → 交叉编译 → 安装进 rootfs → 打包固件 → 烧录运行 → 控制板载外设」的完整链路。

本示例与 Hello World 示例共用同一套外部树骨架：把自己的源码放进 `package/<包名>/src/`，修改 `external.desc` 与几行 `.mk`，即可派生出新的 BSP demo。

示例涉及的知识点：

- br2-external 三件套（`external.desc`、`external.mk`、`Config.in`）各自的作用；
- Buildroot `generic-package` 的构建与安装规则；
- 交叉编译变量 `TARGET_CC`、`TARGET_CFLAGS`、`TARGET_LDFLAGS` 的使用；
- Rockchip PWM v4 的 sysfs 接口（`export`、`period`、`polarity`、`duty_cycle`、`enable`）及其对写入顺序的要求；
- 编译产物如何进入 target rootfs，并随 `update.img` 一起打包。

## 开发资源汇总

### SDK 获取

> 重要：本示例依赖的官方 SDK `RK3576_Linux6.1_BL01_v1.2.0` 不提供公开下载，需要**联系移远技术支持申请获取**。申请通过后，移远会提供 SDK 压缩包及对应版本说明。

### 依赖的 SDK 软件包

本示例不需要额外的 Buildroot 软件包，只使用 SDK 默认的交叉工具链与内核：

| 用途 | Buildroot 选项 |
| --- | --- |
| 交叉工具链 | 由 `rockchip_rk3576_quectel_pi_m2_defconfig` 自带（`BR2_TOOLCHAIN_*`） |
| 内核 PWM 子系统（PWM sysfs 接口） | 由 SDK 默认内核配置与 M2 设备树提供，本示例不新增内核模块 |
| 示例软件包本身 | `BR2_PACKAGE_QPI_LED`，由本工程的外部树提供 |

如需在自己的软件包中依赖其他库，在 `.mk` 中增加 `QPI_LED_DEPENDENCIES = <包名>`，Buildroot 会保证依赖先于本包编译。

### 开发配件清单

Note：开发配件只是作为参考，不同的开发环境可能会有所差异，例如通过 SSH 远程连接进行开发，可以不使用显示屏。

| 配件名称 | 数量 | 规格参数 |
| --- | --- | --- |
| Quectel Pi M2 智能主控板 | 1 块 | - |
| USB-C 电源线充电器 | 1 个 | 27W USB Type-C 接口充电器，1.2 米线长 |
| USB 转串口模块（可选） | 1 个 | 用于查看调试串口日志 |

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
buildroot_bsp_project/                # demo 工程根目录（对应 GitHub 仓库）
├── README.md                         # 英文说明
├── README_zh.md                      # 中文说明
├── release/                          # 固件输出目录（编译打包后生成）
│   └── qpi_m2_led_update.img         # 编译好的完整固件
└── external/                         # Buildroot 外部树（BR2_EXTERNAL 指向此处）
    ├── external.desc                 # 树名 QPIBSP 及描述
    ├── external.mk                   # 引入 package/*/*.mk
    ├── Config.in                     # menuconfig 菜单入口
    ├── configs/
    │   └── qpi_led.config            # 配置片段：BR2_PACKAGE_QPI_LED=y
    └── package/qpi-led/
        ├── Config.in                 # 软件包选项定义
        ├── qpi-led.mk                # 构建与安装规则（安装到 /opt/qpi-demo/led-blink）
        └── src/
            ├── led_blink.c           # demo 源码（PWM sysfs 控制 LED）
            └── LICENSE               # MIT 开源协议
```

### 外部树关键文件说明

| 文件 | 作用 |
| --- | --- |
| `external.desc` | 声明树名 `QPIBSP`，Buildroot 据此生成 `BR2_EXTERNAL_QPIBSP_PATH` 等变量 |
| `external.mk` | 汇总引入 `package/*/*.mk`，所有软件包规则从这里被 Buildroot 读取 |
| `Config.in` | menuconfig 的菜单入口，菜单名称为 `Quectel Pi M2 BSP demo`，`source` 各软件包的 `Config.in` |
| `configs/qpi_led.config` | 配置片段，内容为 `BR2_PACKAGE_QPI_LED=y`，便于批量复用 |
| `package/qpi-led/Config.in` | 定义 `BR2_PACKAGE_QPI_LED` 选项及其帮助文本 |
| `package/qpi-led/qpi-led.mk` | 定义源码位置、编译命令与安装命令 |
| `package/qpi-led/src/led_blink.c` | 示例程序源码（PWM sysfs 控制 PWM0_CH0） |

## 快速上手

### 开发准备

1. 联系移远技术支持，申请官方 SDK `RK3576_Linux6.1_BL01_v1.2.0`。
2. 将 SDK 解压到编译机（推荐 Ubuntu 22.04 x86_64）。
3. 将本示例工程 `buildroot_bsp_project` 放置在编译机上任意位置。
4. 按 SDK 版本说明安装编译依赖。

### 编译固件

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) 加载 M2 默认配置并挂载外部树
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_bsp_project/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) 启用 qpi-led
#    menuconfig -> "Quectel Pi M2 BSP demo" -> qpi-led -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_bsp_project/external \
     menuconfig

# 3) 编译 rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_bsp_project/external

# 4) 打包完整固件并复制到 demo 工程的 release 目录（release 中的镜像即由此生成）
cd ..
./build.sh updateimg
mkdir -p /path/to/buildroot_bsp_project/release
cp output/firmware/update.img \
   /path/to/buildroot_bsp_project/release/qpi_m2_led_update.img
```

编译完成后，完整固件位于 `output/firmware/update.img`，并已复制为 `release/qpi_m2_led_update.img`。

> 注意：直接执行 `./build.sh`（不带子命令）会重新加载 `rockchip_rk3576_quectel_pi_m2_defconfig`，从而清掉 menuconfig 里勾选的外部包符号。请先用 `make` 编出 rootfs，再用 `./build.sh updateimg` 打包。

编译前后可以用以下命令确认软件包已被 Buildroot 识别并安装进 rootfs：

```bash
# 外部树是否被记录
cat output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk

# 配置项是否已打开
grep BR2_PACKAGE_QPI_LED output/rockchip_rk3576_quectel_pi_m2/.config

# 程序是否已安装进 target 目录
ls -l output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/led-blink
```

### 烧录

将 `release` 目录下的 `qpi_m2_led_update.img` 传输到 Windows（scp、U 盘或共享目录均可），使用 SDK 自带的官方烧录工具（`tools/windows/RKDevTool`）烧录：让主控板进入 Maskrom/Loader 模式，打开 RKDevTool，烧录文件选择 `release` 目录下的 `qpi_m2_led_update.img`，执行烧录，完成后主控板自动重启进入系统。

## 使用方式

登录系统后执行：

```bash
/opt/qpi-demo/led-blink
```

板载 USER LED 以 1 Hz 闪烁（亮 500 ms / 灭 500 ms）。按 `Ctrl-C` 停止，程序会关闭 LED、禁用 PWM 通道并 unexport。

预期输出：

```
Blinking Quectel Pi M2 USER LED (PWM0) ... Ctrl-C to stop.
LED stopped.
```

输出含义：

| 输出行 | 说明 |
| --- | --- |
| `Blinking Quectel Pi M2 USER LED (PWM0) ... Ctrl-C to stop.` | PWM 已配置成功、开始闪烁时打印 |
| `LED stopped.` | 收到 `SIGINT`/`SIGTERM` 并完成清理后打印 |

程序不需要任何参数，运行后会一直闪烁直到被中断。若 PWM 节点不存在或属性写入失败，程序会向 stderr 打印错误信息并以退出码 `1` 结束，因此也可以放在脚本中做冒烟检查：正常启动并看到上述第一行、LED 开始闪烁，即说明配置成功。

## 实现说明

### 硬件连接与 PWM 通道

- Pi M2 板载 USER LED（**D0407**）直接连接 SoC 的 **PWM0_CH0**。
- 控制器为 `27330000.pwm`，对应 `/sys/class/pwm/pwmchip0`（`npwm=1`）。
- 该 LED **没有 LED class 节点**，只能通过 PWM sysfs 控制。
- PWM 配置为 5 kHz（`period = 200000 ns`），程序每 500 ms 在 0 与 100% 占空比之间切换。

程序不写死 chip 编号，而是用 glob 匹配 `/sys/devices/platform/27330000.pwm/pwm/pwmchip*`，并要求恰好匹配到一个节点，再把通道路径拼接为 `<chip>/pwm0`。

### PWM sysfs 配置顺序

Rockchip PWM v4 的 sysfs 驱动对写入顺序敏感，程序按以下顺序配置：

1. `export` 通道 0
2. `enable = 0`（避免切换时出现毛刺）
3. `period = 200000`（period 必须最先设置）
4. `polarity = normal`（默认是 `inversed`）
5. `duty_cycle = 200000`（100% 亮度）
6. `enable = 1`

之后通过交替写入 `duty_cycle` 200000 / 0 实现闪烁。退出时写入 `duty_cycle = 0`、`enable = 0` 并 `unexport` 恢复引脚状态。

程序捕获了 `SIGINT` 与 `SIGTERM`，保证异常退出时 LED 也会被正确关闭。

### 外部树如何被识别

- `make` 时通过 `BR2_EXTERNAL=<路径>` 指定外部树，该路径下必须有 `external.desc`；
- Buildroot 读取 `external.desc` 中的 `name: QPIBSP`，生成 `BR2_EXTERNAL_QPIBSP_PATH`（指向外部树的绝对路径）等变量；
- `Config.in` 用 `source "$BR2_EXTERNAL_QPIBSP_PATH/package/qpi-led/Config.in"` 引入菜单，`external.mk` 用 `$(sort $(wildcard $(BR2_EXTERNAL_QPIBSP_PATH)/package/*/*.mk))` 引入构建规则；
- 解析结果写入 `output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk`，同一输出目录后续 `make` 即使不传 `BR2_EXTERNAL` 也会沿用该记录；因此**更换了目录或路径后必须重新执行 defconfig**。

### 构建与安装规则

`qpi-led.mk` 采用 `generic-package` 模板，关键变量与命令如下：

| 项目 | 值 | 说明 |
| --- | --- | --- |
| `QPI_LED_VERSION` | `1.0` | 版本号，决定中间目录名 `qpi-led-1.0` |
| `QPI_LED_SITE` | `$(BR2_EXTERNAL_QPIBSP_PATH)/package/qpi-led/src` | 源码位于工程内，不需要下载 |
| `QPI_LED_SITE_METHOD` | `local` | 本地目录方式，Buildroot 直接复制到 `$(@D)` |
| `QPI_LED_LICENSE` | `MIT` | 许可证标识，随 `make legal-info` 汇总 |
| `QPI_LED_LICENSE_FILES` | `LICENSE` | 许可证文件位于 `src/` 下 |
| `QPI_LED_BUILD_CMDS` | `$(TARGET_CC) ... -o $(@D)/led-blink $(@D)/led_blink.c` | 用交叉工具链直接编译单文件 |
| `QPI_LED_INSTALL_TARGET_CMDS` | `$(INSTALL) -D -m 0755 ... $(TARGET_DIR)/opt/qpi-demo/led-blink` | 安装到 rootfs 的 `/opt/qpi-demo/led-blink` |

`$(TARGET_CC)` 是 Buildroot 交叉编译器（本板为 aarch64），`$(TARGET_CFLAGS)`、`$(TARGET_LDFLAGS)` 保证与系统库、ABI 一致，因此编译出的程序可以直接在板端运行。程序只使用 `glob`、`signal`、`nanosleep` 等 POSIX 接口，不依赖额外库，所以 `.mk` 中不需要声明依赖。

### 编译产物位置

| 路径 | 内容 |
| --- | --- |
| `output/rockchip_rk3576_quectel_pi_m2/build/qpi-led-1.0/` | 解包与编译的中间目录（含 `led-blink`） |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/led-blink` | 安装进 rootfs 的文件 |
| `output/rockchip_rk3576_quectel_pi_m2/images/` | rootfs 与各分区镜像 |
| `output/firmware/update.img` | 打包后的完整固件 |

修改 `led_blink.c` 后只需增量重编本包，再重新打包：

```bash
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_bsp_project/external \
     qpi-led-rebuild

cd .. && ./build.sh updateimg
```

## 常见问题及解决方案

### menuconfig 中找不到 qpi-led 选项

现象：执行 menuconfig 后未看到 "Quectel Pi M2 BSP demo" 菜单。

解决方案：

- 确认 `BR2_EXTERNAL` 路径指向 `buildroot_bsp_project/external` 且路径正确（注意该目录下必须有 `external.desc`）。
- 确认已先执行对应的 `rockchip_rk3576_quectel_pi_m2_defconfig`，外部树只有在加载 defconfig 后才会被识别。
- 如果更换过工程目录名或路径，请重新执行 defconfig，让 `output/.../.br2-external.mk` 记录新路径。

### 提示 "PWM controller 27330000.pwm not found"

现象：程序启动后立即退出，stderr 打印该信息，退出码为 `1`。

解决方案：程序查找的是 `/sys/devices/platform/27330000.pwm/pwm/pwmchip*`，且要求只匹配到一个节点。可在板端确认：

```bash
ls /sys/class/pwm/
cat /sys/class/pwm/pwmchip0/npwm
```

若没有 `pwmchip0`，说明设备树中 PWM0 节点未使能，请使用官方 M2 SDK 提供的设备树。

### 提示 "failed to configure PWM LED"

现象：程序找到了 PWM 控制器，但属性写入失败并退出。

解决方案：通常是属性写入顺序不对（尤其是 `period` 未最先设置），或该通道已被其他进程占用。确认没有其他程序占用 `pwmchip0` 后重试。

### 程序正常退出但 LED 不闪

现象：程序打印的日志正常，但 USER LED 没有闪烁。

解决方案：请确认硬件版本：官方 M2 板上 `D0407` 由 PWM0_CH0 驱动；自定义底板引脚可能不同。

### 访问 `/sys/class/pwm/**` 提示权限不足

现象：配置 PWM 时提示 `Permission denied`。

解决方案：请以 `root` 运行（官方镜像默认串口登录即为 root）。

### 确认程序是否真的进了镜像

现象：烧录后 `/opt/qpi-demo/led-blink` 不存在。

解决方案：先在编译机上检查 `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/led-blink` 是否存在。若不存在，说明包未被选中或编译未生效，用 `grep BR2_PACKAGE_QPI_LED output/rockchip_rk3576_quectel_pi_m2/.config` 确认配置；若存在但板端没有，说明烧录的固件不是这次打包的结果。

### 烧录后无法启动

现象：烧录完成但板子无法进入系统。

解决方案：确认烧录的是完整 `update.img`（包含 U-Boot、内核、设备树与 rootfs），并确保与板卡及 SDK 版本匹配。

## 技术支持与贡献

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。

欢迎提交 Issue 反馈问题或 Pull Request 贡献代码改进。
