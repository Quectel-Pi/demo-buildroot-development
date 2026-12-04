# BSP 相关开发

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## 项目简介

本项目是一个基于 Quectel Pi M2 智能主控板的 Buildroot 外部树示例，演示板级（BSP）控制能力：通过 **PWM0** 让板载 USER LED 闪烁。

软件包 `qpi-led` 会编译 C 程序 `led-blink`，安装到 `/opt/qpi-demo/led-blink`。程序通过 Linux PWM sysfs 接口控制 LED，无需额外的内核模块或厂商库。

### 硬件说明

- Pi M2 板载 USER LED（**D0407**）直接连接 SoC 的 **PWM0_CH0**。
- 控制器为 `27330000.pwm`，对应 `/sys/class/pwm/pwmchip0`（`npwm=1`）。
- 该 LED **没有 LED class 节点**，只能通过 PWM sysfs 控制。
- PWM 配置为 5 kHz（`period = 200000 ns`），程序每 500 ms 在 0 与 100% 占空比之间切换。

## 开发资源汇总

### SDK 获取

> 重要：本示例依赖的官方 SDK `RK3576_Linux6.1_BL01_v1.2.0` 不提供公开下载，需要**联系移远技术支持申请获取**。

### 开发配件清单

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
m2-official-bsp/                      # demo 工程根目录（对应 GitHub 仓库）
├── README.md                         # 英文说明
├── README_zh.md                      # 中文说明
├── Quectel_PI_M2_Buildroot_BSP.md    # 本开发文档
├── release/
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

## 快速上手

### 开发准备

1. 联系移远技术支持，申请并解压官方 SDK 到编译机（推荐 Ubuntu 22.04 x86_64）。
2. 将本示例工程 `m2-official-bsp` 放置在编译机上任意位置。

### 编译固件

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) 加载 M2 默认配置并挂载外部树
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-bsp/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) 启用 qpi-led
#    menuconfig -> "Quectel Pi M2 BSP demo" -> qpi-led -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-bsp/external \
     menuconfig

# 3) 编译 rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-bsp/external

# 4) 打包完整固件并复制到 demo 工程的 release 目录（release 中的镜像即由此生成）
cd ..
./build.sh updateimg
mkdir -p /path/to/m2-official-bsp/release
cp output/firmware/update.img \
   /path/to/m2-official-bsp/release/qpi_m2_led_update.img
```

编译完成后，完整固件位于 `output/firmware/update.img`，并已复制为 `release/qpi_m2_led_update.img`。

> 注意：直接执行 `./build.sh`（不带子命令）会重跑 defconfig，清掉 menuconfig 里勾选的外部包符号。请先用 `make` 编出 rootfs，再用 `./build.sh updateimg` 打包。

### 烧录

将 `release` 目录下的 `qpi_m2_led_update.img` 传输到 Windows（scp、U 盘或共享目录均可），使用 SDK 自带的官方烧录工具（`tools/windows/RKDevTool`）烧录：让主控板进入 Maskrom/Loader 模式，打开 RKDevTool，烧录文件选择 `release` 目录下的 `qpi_m2_led_update.img`，执行烧录，完成后主控板自动重启进入系统。

### 运行程序

```bash
/opt/qpi-demo/led-blink
```

板载 USER LED 以 1 Hz 闪烁（亮 500 ms / 灭 500 ms）。按 `Ctrl-C` 停止，程序会关闭 LED、禁用 PWM 通道并 unexport。

预期输出：

```
Blinking Quectel Pi M2 USER LED (PWM0) ... Ctrl-C to stop.
LED stopped.
```

## 实现说明

Rockchip PWM v4 的 sysfs 驱动对写入顺序敏感，程序按以下顺序配置：

1. `export` 通道 0
2. `enable = 0`（避免切换时出现毛刺）
3. `period = 200000`（period 必须最先设置）
4. `polarity = normal`（默认是 `inversed`）
5. `duty_cycle = 200000`（100% 亮度）
6. `enable = 1`

之后通过交替写入 `duty_cycle` 200000 / 0 实现闪烁。退出时写入 `duty_cycle = 0`、`enable = 0` 并 `unexport` 恢复引脚状态。

程序捕获了 `SIGINT` 与 `SIGTERM`，保证异常退出时 LED 也会被正确关闭。

## 常见问题及解决方案

### 提示 "PWM controller 27330000.pwm not found"

程序查找的是 `/sys/devices/platform/27330000.pwm/pwm/pwmchip*`。可在板端确认：

```bash
ls /sys/class/pwm/
cat /sys/class/pwm/pwmchip0/npwm
```

若没有 `pwmchip0`，说明设备树中 PWM0 节点未使能，请使用官方 M2 SDK 提供的设备树。

### 提示 "failed to configure PWM LED"

通常是属性写入顺序不对，或该通道已被其他进程占用。确认没有其他程序占用 `pwmchip0` 后重试。

### 程序正常退出但 LED 不闪

请确认硬件版本：官方 M2 板上 `D0407` 由 PWM0_CH0 驱动；自定义底板引脚可能不同。

### 访问 `/sys/class/pwm/**` 提示权限不足

请以 `root` 运行（官方镜像默认串口登录即为 root）。

## 技术支持与贡献

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。

欢迎提交 Issue 反馈问题或 Pull Request 贡献代码改进。
