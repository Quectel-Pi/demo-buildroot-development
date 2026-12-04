# 网络通信开发

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## 项目简介

本项目是一个基于 Quectel Pi M2 智能主控板的 Buildroot 外部树示例，演示网络通信能力：

- 查看以太网（`eth0`）与 Wi-Fi（`wlan0`）状态、IP 地址、默认路由与 DNS。
- 扫描附近 Wi-Fi 热点，并通过 `wpa_cli` 连接/断开。
- 使用 `iperf3` 测试链路带宽。

软件包 `qpi-net` 安装脚本 `/opt/qpi-demo/qpi-net`，封装官方 SDK 已内置的工具（`wpa_supplicant` / `wpa_cli`、`iproute2`/BusyBox `ip`、`iperf3`）。Pi M2 上 Wi-Fi 模组为 **FCS960K**，在系统中显示为 `wlan0`。

## 开发资源汇总

### SDK 获取

> 重要：本示例依赖的官方 SDK `RK3576_Linux6.1_BL01_v1.2.0` 不提供公开下载，需要**联系移远技术支持申请获取**。

### 依赖的 SDK 软件包

| 用途 | Buildroot 选项 | 说明 |
| --- | --- | --- |
| Wi-Fi 客户端 | `BR2_PACKAGE_WPA_SUPPLICANT`、`BR2_PACKAGE_WPA_SUPPLICANT_CLI` | 必须启用 `wpa_cli` |
| IP 配置 | `BR2_PACKAGE_IPROUTE2` 或 BusyBox `ip` | 脚本使用 `ip -o addr` |
| 带宽测试 | `BR2_PACKAGE_IPERF3` | 可选，仅 `iperf3` 命令需要 |
| FCS960K 驱动/固件 | 由 M2 SDK 提供 | Wi-Fi 初始化脚本运行后出现 `wlan0` |

### 开发配件清单

| 配件名称 | 数量 | 规格参数 |
| --- | --- | --- |
| Quectel Pi M2 智能主控板 | 1 块 | - |
| USB-C 电源线充电器 | 1 个 | 27W USB Type-C |
| 网线 | 1 根 | 线长 1m；千兆 |
| Wi-Fi 路由器 | 1 个 | 2.4 GHz / 5 GHz |
| 运行 `iperf3` 的 PC（可选） | 1 台 | 用于带宽测试 |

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
m2-official-net/                      # demo 工程根目录（对应 GitHub 仓库）
├── README.md                         # 英文说明
├── README_zh.md                      # 中文说明
├── Quectel_PI_M2_Buildroot_Network.md # 本开发文档
├── release/
│   └── qpi_m2_net_update.img         # 编译好的完整固件
└── external/                         # Buildroot 外部树（BR2_EXTERNAL 指向此处）
    ├── external.desc                 # 树名 QPINET 及描述
    ├── external.mk                   # 引入 package/*/*.mk
    ├── Config.in                     # menuconfig 菜单入口
    ├── configs/
    │   └── qpi_net.config            # 配置片段：BR2_PACKAGE_QPI_NET=y
    └── package/qpi-net/
        ├── Config.in                 # 软件包选项定义
        ├── qpi-net.mk                # 构建与安装规则（安装到 /opt/qpi-demo/qpi-net）
        └── src/
            ├── qpi-net               # demo 脚本（wpa_cli / ip / iperf3 封装）
            └── LICENSE               # MIT 开源协议
```

## 快速上手

### 编译固件

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) 加载 M2 默认配置并挂载外部树
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-net/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) 启用 qpi-net
#    menuconfig -> "Quectel Pi M2 Network demo" -> qpi-net -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-net/external \
     menuconfig

# 3) 编译 rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-net/external

# 4) 打包完整固件并复制到 demo 工程的 release 目录（release 中的镜像即由此生成）
cd ..
./build.sh updateimg
mkdir -p /path/to/m2-official-net/release
cp output/firmware/update.img \
   /path/to/m2-official-net/release/qpi_m2_net_update.img
```

编译完成后，完整固件位于 `output/firmware/update.img`，并已复制为 `release/qpi_m2_net_update.img`。

> 注意：直接执行 `./build.sh`（不带子命令）会重跑 defconfig，清掉 menuconfig 里勾选的外部包符号。请先用 `make` 编出 rootfs，再用 `./build.sh updateimg` 打包。

### 烧录

将 `release` 目录下的 `qpi_m2_net_update.img` 传输到 Windows（scp、U 盘或共享目录均可），使用 SDK 自带的官方烧录工具（`tools/windows/RKDevTool`）烧录：让主控板进入 Maskrom/Loader 模式，打开 RKDevTool，烧录文件选择 `release` 目录下的 `qpi_m2_net_update.img`，执行烧录，完成后主控板自动重启进入系统。

## 使用方式

```bash
/opt/qpi-demo/qpi-net <命令> [参数]
```

| 命令 | 说明 |
| --- | --- |
| `status` | 显示 `eth0`/`wlan0` 状态、IPv4 地址、默认路由与 DNS |
| `scan` | 扫描并列出附近 Wi-Fi 热点 |
| `wifi <SSID> [密码]` | 连接 Wi-Fi（开放网络省略密码） |
| `wifi off` | 断开并忘记所有已保存网络 |
| `iperf3 -s` | 在板端启动带宽测试服务端 |
| `iperf3 -c <host>` | 以客户端方式对 `<host>` 做带宽测试 |

### 示例

```bash
# 查看当前网络状态
/opt/qpi-demo/qpi-net status

# 扫描热点
/opt/qpi-demo/qpi-net scan

# 连接 WPA2 网络并确认 IP
/opt/qpi-demo/qpi-net wifi MyAP 12345678

# 连接开放网络
/opt/qpi-demo/qpi-net wifi Guest

# 带宽测试：板端作客户端，PC（192.168.1.100）作服务端
iperf3 -s                      # 在 PC 上执行
/opt/qpi-demo/qpi-net iperf3 -c 192.168.1.100
```

## 实现说明

- `wifi <SSID> [密码]`：先清空已保存网络，新增一个网络并设置 `psk`（开放网络用 `key_mgmt NONE`），使能后执行 `wpa_cli save_config`；随后轮询 `wpa_cli status` 最多 20 秒，直到 `wpa_state=COMPLETED`，再等待 DHCP 分配 IPv4 地址，最多 15 秒。
- `wifi off`：删除已保存网络、保存配置，并清空 `wlan0` 地址。
- `status`：读取内核 `operstate` 与 `ip -4 -o addr`，即使没有 `ifconfig` 也能工作。
- 所有 Wi-Fi 操作都要求 `wlan0` 上的 `wpa_supplicant` 正在运行，否则脚本会提示「wpa_supplicant 未运行」并退出。

## 常见问题及解决方案

### 提示 "wpa_supplicant 未运行，请先启动 Wi-Fi"

`wlan0` 上的 `wpa_supplicant` 未运行。官方 M2 镜像由 Wi-Fi 初始化脚本（`S37wlan`）启动，可这样确认：

```bash
ps | grep wpa_supplicant
wpa_cli -i wlan0 ping
```

若没有 `wlan0`，说明 FCS960K 驱动/固件未加载，请确认 M2 SDK 中 Wi-Fi 相关文件存在且开机脚本正常执行。

### 提示 "SSID 无效" 或 "密码需 8~63 位"

- SSID 不能为空，且需正确引用，避免 shell 会解释的特殊字符。
- WPA/WPA2 密码长度需 8~63 位；开放网络请省略密码。

### 已连接但未获取 IP

DHCP 超时后脚本会提示「已连接，暂未获取 IP」。请确认 `wlan0` 上有 DHCP 客户端（`udhcpc`）运行，或使用 `ip addr add` 配置静态地址。

### 提示 `iperf3: not found`

镜像未安装 `iperf3`。在 menuconfig 中启用 `BR2_PACKAGE_IPERF3` 后重编，或拷贝一个静态编译的 `iperf3` 到板端。

### 带宽偏低

- 优先使用 5 GHz 与干净信道；2.4 GHz 易受干扰。
- 以太网测试时确认链路为千兆（`cat /sys/class/net/eth0/speed`）。
- 服务端放在 PC 上，并让两端接入同一路由器/交换机。

## 技术支持与贡献

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。

欢迎提交 Issue 反馈问题或 Pull Request 贡献代码改进。
