# 网络通信

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## 项目简介

本项目是一个基于 Quectel Pi M2 智能主控板的 Buildroot 外部树（br2-external）示例，演示如何在不修改官方 RK3576 SDK 任何文件的前提下，通过外部树机制向 SDK 添加一个网络通信 demo，并编译、打包、烧录出包含该 demo 的完整固件。

示例软件包 `qpi-net` 是一个纯 shell 脚本（BusyBox `/bin/sh`），安装到目标系统的 `/opt/qpi-demo/qpi-net`。脚本封装镜像中已有的工具，提供四类能力：查看以太网 `eth0` 与 Wi-Fi `wlan0` 的状态、IPv4 地址、默认路由与 DNS；扫描附近 Wi-Fi 热点；通过 `wpa_cli` 连接或断开 Wi-Fi；调用 `iperf3` 做链路带宽测试。Pi M2 上的 Wi-Fi 模组为 **FCS960K**，在系统中显示为 `wlan0`。

与 hello demo 不同，本示例没有编译步骤：`qpi-net.mk` 中只有安装命令，没有 `BUILD_CMDS`，因此修改脚本后重编打包即可生效，适合快速验证板端网络命令。

示例涉及的知识点：

- br2-external 三件套（`external.desc`、`external.mk`、`Config.in`）各自的作用；
- 纯脚本类软件包的 `generic-package` 写法（只有 `QPI_NET_INSTALL_TARGET_CMDS`）；
- 通过 `wpa_cli -i wlan0` 控制 `wpa_supplicant`，完成扫描、连接与保存配置；
- 从 sysfs 的 `operstate`、`ip -4 -o addr`、`route -n` 与 `/etc/resolv.conf` 汇总网络状态；
- 用 `iperf3` 做链路带宽测试；
- 脚本如何进入 target rootfs，并随 `update.img` 一起打包。

## 开发资源汇总

### SDK 获取

> 重要：本示例依赖的官方 SDK `RK3576_Linux6.1_BL01_v1.2.0` 不提供公开下载，需要**联系移远技术支持申请获取**。申请通过后，移远会提供 SDK 压缩包及对应版本说明。

### 依赖的 SDK 软件包

本示例不引入额外的库，只使用镜像中已有的命令行工具，需要在 menuconfig 中确认以下选项：

| 用途 | Buildroot 选项 |
| --- | --- |
| Wi-Fi 客户端（`wpa_supplicant` 与 `wpa_cli`） | `BR2_PACKAGE_WPA_SUPPLICANT` + `BR2_PACKAGE_WPA_SUPPLICANT_CLI`，`wpa_cli` 必须启用 |
| IP 地址与路由配置（`ip -4 -o addr`、`ip addr flush`） | `BR2_PACKAGE_IPROUTE2`，或 BusyBox 内置的 `ip` |
| 默认路由查询（`route -n`） | BusyBox 的 `route`，或 `BR2_PACKAGE_NET_TOOLS` |
| 文本处理（`awk`、`sed`、`grep`、`cat`） | BusyBox 默认提供（`BR2_PACKAGE_BUSYBOX`） |
| 带宽测试（`iperf3`） | `BR2_PACKAGE_IPERF3`，可选，只有 `iperf3` 子命令需要 |
| FCS960K 驱动与固件 | 由 M2 SDK 提供，不是 Buildroot 选项；Wi-Fi 初始化脚本运行后才会出现 `wlan0` |
| 示例软件包本身 | `BR2_PACKAGE_QPI_NET`，由本工程的外部树提供 |

未启用 `BR2_PACKAGE_IPERF3` 时，`status`、`scan`、`wifi` 仍可正常使用，只有 `iperf3` 子命令会提示未安装。如需在自己的软件包中依赖其他库，在 `.mk` 中增加 `QPI_NET_DEPENDENCIES = <包名>`，Buildroot 会保证依赖先于本包编译。

### 开发配件清单

Note：开发配件只是作为参考，不同的开发环境可能会有所差异，例如通过 SSH 远程连接进行开发，可以不使用显示屏。

| 配件名称 | 数量 | 规格参数 |
| --- | --- | --- |
| Quectel Pi M2 智能主控板 | 1 块 | - |
| USB-C 电源线充电器 | 1 个 | USB Type-C 接口充电器 |
| 网线 | 1 根 | 线长 1 m，千兆 |
| Wi-Fi 路由器 | 1 个 | 2.4 GHz / 5 GHz |
| USB 转串口模块（可选） | 1 个 | 用于查看调试串口日志 |
| 运行 `iperf3` 的 PC（可选） | 1 台 | 与板卡接入同一路由器/交换机，用于带宽测试 |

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
buildroot_network_project/            # demo 工程根目录（对应 GitHub 仓库）
├── README.md                         # 英文说明
├── README_zh.md                      # 中文说明
├── release/                          # 固件输出目录（编译打包后生成）
│   └── qpi_m2_net_update.img         # 编译好的完整固件
└── external/                         # Buildroot 外部树（BR2_EXTERNAL 指向此处）
    ├── external.desc                 # 树名 QPINET 及描述
    ├── external.mk                   # 引入 package/*/*.mk
    ├── Config.in                     # menuconfig 菜单入口
    ├── configs/
    │   └── qpi_net.config            # 配置片段：BR2_PACKAGE_QPI_NET=y
    └── package/qpi-net/
        ├── Config.in                 # 软件包选项定义
        ├── qpi-net.mk                # 安装规则（安装到 /opt/qpi-demo/qpi-net）
        └── src/
            ├── qpi-net               # demo 脚本（wpa_cli / ip / iperf3 封装）
            └── LICENSE               # MIT 开源协议
```

### 外部树关键文件说明

| 文件 | 作用 |
| --- | --- |
| `external.desc` | 声明树名 `QPINET`，Buildroot 据此生成 `BR2_EXTERNAL_QPINET_PATH` 等变量 |
| `external.mk` | `include $(sort $(wildcard $(BR2_EXTERNAL_QPINET_PATH)/package/*/*.mk))`，所有软件包规则从这里被 Buildroot 读取 |
| `Config.in` | menuconfig 的菜单入口，定义菜单 "Quectel Pi M2 Network demo" 并 `source` 各软件包的 `Config.in` |
| `configs/qpi_net.config` | 配置片段，内容为 `BR2_PACKAGE_QPI_NET=y`，便于批量复用 |
| `package/qpi-net/Config.in` | 定义 `BR2_PACKAGE_QPI_NET` 选项及其帮助文本 |
| `package/qpi-net/qpi-net.mk` | 定义源码位置、许可证与安装命令 |
| `package/qpi-net/src/qpi-net` | demo 脚本本体，实现 `status`/`scan`/`wifi`/`iperf3` 四个子命令 |
| `package/qpi-net/src/LICENSE` | MIT 开源协议，随 `make legal-info` 汇总 |

## 快速上手

### 开发准备

1. 联系移远技术支持，申请官方 SDK `RK3576_Linux6.1_BL01_v1.2.0`。
2. 将 SDK 解压到编译机（推荐 Ubuntu 22.04 x86_64）。
3. 将本示例工程 `buildroot_network_project` 放置在编译机上任意位置。
4. 按 SDK 版本说明安装编译依赖。

### 编译固件

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) 加载 M2 默认配置并挂载外部树
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_network_project/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) 启用 qpi-net
#    menuconfig -> "Quectel Pi M2 Network demo" -> qpi-net -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_network_project/external \
     menuconfig

# 3) 编译 rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_network_project/external

# 4) 打包完整固件并复制到 demo 工程的 release 目录（release 中的镜像即由此生成）
cd ..
./build.sh updateimg
mkdir -p /path/to/buildroot_network_project/release
cp output/firmware/update.img \
   /path/to/buildroot_network_project/release/qpi_m2_net_update.img
```

编译完成后，完整固件位于 `output/firmware/update.img`，并已复制为 `release/qpi_m2_net_update.img`。

> 注意：直接执行 `./build.sh`（不带子命令）会重新加载 `rockchip_rk3576_quectel_pi_m2_defconfig`，从而清掉 menuconfig 里勾选的外部包符号。请先用 `make` 编出 rootfs，再用 `./build.sh updateimg` 打包。

编译前后可以用以下命令确认软件包已被 Buildroot 识别并安装进 rootfs：

```bash
# 外部树是否被记录
cat output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk

# 配置项是否已打开
grep BR2_PACKAGE_QPI_NET output/rockchip_rk3576_quectel_pi_m2/.config

# 脚本是否已安装进 target 目录
ls -l output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-net
```

### 烧录

将 `release` 目录下的 `qpi_m2_net_update.img` 传输到 Windows（scp、U 盘或共享目录均可），使用 SDK 自带的官方烧录工具（`tools/windows/RKDevTool`）烧录：让主控板进入 Maskrom/Loader 模式，打开 RKDevTool，烧录文件选择 `release` 目录下的 `qpi_m2_net_update.img`，执行烧录，完成后主控板自动重启进入系统。

## 使用方式

登录系统后执行：

```bash
/opt/qpi-demo/qpi-net <命令> [参数]
```

不带任何参数时等同 `status`；无法识别的子命令会打印用法并以非 0 状态退出。

| 命令 | 说明 |
| --- | --- |
| `status` | 显示 `eth0`/`wlan0` 状态、IPv4 地址、当前 SSID、默认路由与 DNS |
| `scan` | 扫描并列出附近 Wi-Fi 热点（`wpa_cli scan` 后等待 3 秒再取 `scan_results`） |
| `wifi <SSID> [密码]` | 连接 Wi-Fi，开放网络省略密码 |
| `wifi off` | 断开并忘记所有已保存网络，同时清空 `wlan0` 地址 |
| `iperf3 -s` | 在板端启动带宽测试服务端（Ctrl+C 停止） |
| `iperf3 -c <host>` | 以客户端方式对 `<host>` 做带宽测试 |

`status` 的预期输出（IP、SSID、网关与 DNS 随网络环境不同而变化）：

```
eth0: up  192.168.1.50/24
wlan0: up  192.168.1.60/24
wifi: 已连接 MyAP
route: default via 192.168.1.1
dns: 192.168.1.1
```

输出含义：

| 输出行 | 说明 |
| --- | --- |
| `eth0: up 192.168.1.50/24` | 接口 `operstate` 与 `ip -4 -o addr` 取到的 IPv4 地址，无地址时显示 `no IP` |
| `eth0: not found` | 该接口在 `/sys/class/net/` 下不存在，接口名不被内核识别 |
| `wifi: 已连接 MyAP` | 从 `wpa_cli -i wlan0 status` 的 `ssid=` 行读取当前 SSID，未连接时该行不输出 |
| `route: default via 192.168.1.1` | 由 `route -n` 中目的地址为 `0.0.0.0` 的一行得到默认网关 |
| `dns: 192.168.1.1` | `/etc/resolv.conf` 中的 `nameserver` 条目 |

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

# 断开并忘记已保存网络
/opt/qpi-demo/qpi-net wifi off

# 带宽测试：板端作客户端，PC（192.168.1.100）作服务端
iperf3 -s                      # 在 PC 上执行
/opt/qpi-demo/qpi-net iperf3 -c 192.168.1.100
```

## 实现说明

### 外部树如何被识别

- `make` 时通过 `BR2_EXTERNAL=<路径>` 指定外部树，该路径下必须有 `external.desc`；
- Buildroot 读取 `external.desc` 中的 `name: QPINET`，生成 `BR2_EXTERNAL_QPINET_PATH`（指向外部树的绝对路径）等变量；
- `Config.in` 用 `source "$BR2_EXTERNAL_QPINET_PATH/package/qpi-net/Config.in"` 引入菜单，`external.mk` 用 `$(sort $(wildcard $(BR2_EXTERNAL_QPINET_PATH)/package/*/*.mk))` 引入构建规则；
- 解析结果写入 `output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk`，同一输出目录后续 `make` 即使不传 `BR2_EXTERNAL` 也会沿用该记录；因此**更换了目录或路径后必须重新执行 defconfig**。

### 构建与安装规则

`qpi-net.mk` 采用 `generic-package` 模板，由于脚本不需要编译，只有安装步骤：

| 项目 | 值 | 说明 |
| --- | --- | --- |
| `QPI_NET_VERSION` | `1.0` | 版本号，决定中间目录名 `build/qpi-net-1.0/` |
| `QPI_NET_SITE` | `$(BR2_EXTERNAL_QPINET_PATH)/package/qpi-net/src` | 源码位于工程内，不需要下载 |
| `QPI_NET_SITE_METHOD` | `local` | 本地目录方式，Buildroot 直接复制到 `$(@D)` |
| `QPI_NET_LICENSE` | `MIT` | 许可证标识，随 `make legal-info` 汇总 |
| `QPI_NET_LICENSE_FILES` | `LICENSE` | 许可证文件，位于 `src/` 目录 |
| `QPI_NET_INSTALL_TARGET_CMDS` | `$(INSTALL) -D -m 0755 $(@D)/qpi-net $(TARGET_DIR)/opt/qpi-demo/qpi-net` | 以可执行权限安装到 rootfs 的 `/opt/qpi-demo/` |

脚本由板端 BusyBox 的 `/bin/sh` 解释执行，不依赖交叉工具链编译，因此安装后即可运行。

### 子命令的实现

- `status`：依次检查 `/sys/class/net/eth0`、`/sys/class/net/wlan0` 是否存在，读取 `operstate` 与 `ip -4 -o addr show dev <if>` 的第 4 列（地址/前缀），再用 `wpa_cli -i wlan0 status` 的 `ssid=` 判断 Wi-Fi 是否已连接，最后从 `route -n` 提取默认网关、从 `/etc/resolv.conf` 提取 DNS；即使镜像里没有 `ifconfig` 也能工作。
- `scan`：先 `wpa_cli -i wlan0 ping` 确认 `wpa_supplicant` 在运行，再 `scan`，`sleep 3` 后输出 `scan_results`。
- `wifi <SSID> [密码]`：同样是 `need_wpa` 检查，然后 `remove_network all` 清空已保存网络，`add_network` 新建并设置 `ssid`；带密码时设置 `psk`，不带密码时设置 `key_mgmt NONE`；随后 `enable_network` 并 `save_config`。连接阶段最多轮询 20 秒等待 `wpa_state=COMPLETED`，成功后最多再等 15 秒让 DHCP 分配 IPv4 地址，最后调用一次 `status` 打印结果。
- `wifi off`：`remove_network all` + `save_config`，并执行 `ip addr flush dev wlan0` 清空地址。
- `iperf3`：先用 `command -v iperf3` 检查命令是否存在，再按 `-s`（服务端）或 `-c <host>`（客户端）透传给 `iperf3`，其他参数打印用法并退出。

所有 Wi-Fi 操作都要求 `wlan0` 上的 `wpa_supplicant` 正在运行，否则脚本会提示「wpa_supplicant 未运行」并退出。

### 编译产物位置

| 路径 | 内容 |
| --- | --- |
| `output/rockchip_rk3576_quectel_pi_m2/build/qpi-net-1.0/` | 复制过来的源码目录（含 `qpi-net`） |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-net` | 安装进 rootfs 的脚本 |
| `output/rockchip_rk3576_quectel_pi_m2/images/` | rootfs 与各分区镜像 |
| `output/firmware/update.img` | 打包后的完整固件 |

修改 `qpi-net` 脚本后只需增量重编本包，再重新打包：

```bash
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_network_project/external \
     qpi-net-rebuild

cd .. && ./build.sh updateimg
```

由于 `local` 方式的源码是在解包阶段复制到 `build/qpi-net-1.0/` 的，如果改动后重新打包仍得到旧脚本，先执行 `qpi-net-dirclean` 清除中间目录，再正常 `make`。

## 常见问题及解决方案

### menuconfig 中找不到 qpi-net 选项

现象：执行 menuconfig 后未看到 "Quectel Pi M2 Network demo" 菜单。

解决方案：

- 确认 `BR2_EXTERNAL` 路径指向 `buildroot_network_project/external` 且路径正确（注意该目录下必须有 `external.desc`）。
- 确认已先执行对应的 `rockchip_rk3576_quectel_pi_m2_defconfig`，外部树只有在加载 defconfig 后才会被识别。
- 如果更换过工程目录名或路径，请重新执行 defconfig，让 `output/.../.br2-external.mk` 记录新路径。

### 执行 `./build.sh` 后固件里没有该脚本

现象：烧录后 `/opt/qpi-demo/qpi-net` 不存在。

解决方案：`./build.sh`（不带子命令）会重跑 defconfig，覆盖 menuconfig 的勾选。按上文分两步执行（先 `make`，再 `./build.sh updateimg`）；或把 `BR2_PACKAGE_QPI_NET=y` 追加到 `output/rockchip_rk3576_quectel_pi_m2/.config` 后执行 `make ... olddefconfig` 再编译。也可先在编译机上检查 `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-net` 是否存在。

### 提示 "wpa_supplicant 未运行，请先启动 Wi-Fi"

现象：执行 `scan`、`wifi`、`wifi off` 时脚本立即报该错误并退出。

解决方案：`wlan0` 上的 `wpa_supplicant` 未运行。官方 M2 镜像由 Wi-Fi 初始化脚本（`S37wlan`）启动，可这样确认：

```bash
ps | grep wpa_supplicant
wpa_cli -i wlan0 ping
```

若没有 `wlan0`，说明 FCS960K 驱动/固件未加载，请确认 M2 SDK 中 Wi-Fi 相关文件存在且开机脚本正常执行。

### 提示 "SSID 无效" 或 "密码需 8~63 位"

现象：`wifi <SSID> [密码]` 在设置网络参数时报错退出。

解决方案：

- SSID 不能为空，且需正确引用，避免 shell 会解释的特殊字符。
- WPA/WPA2 密码长度需 8~63 位；开放网络请省略密码。

### 已连接但未获取 IP

现象：脚本提示「已连接，暂未获取 IP」，`status` 中 `wlan0` 显示 `no IP`。

解决方案：DHCP 超时（脚本最多等 15 秒）。请确认 `wlan0` 上有 DHCP 客户端（`udhcpc`）运行，或使用 `ip addr add` 配置静态地址。

### 提示 `iperf3: not found` 或 "未安装 iperf3"

现象：执行 `iperf3` 子命令时报错退出。

解决方案：镜像未安装 `iperf3`。在 menuconfig 中启用 `BR2_PACKAGE_IPERF3` 后重编，或拷贝一个静态编译的 `iperf3` 到板端。

### 带宽偏低

现象：`iperf3 -c` 测得的速率明显低于链路规格。

解决方案：

- 优先使用 5 GHz 与干净信道；2.4 GHz 易受干扰。
- 以太网测试时确认链路为千兆（`cat /sys/class/net/eth0/speed`）。
- 服务端放在 PC 上，并让两端接入同一路由器/交换机。

### 烧录后无法启动

现象：烧录完成但板子无法进入系统。

解决方案：确认烧录的是完整 `update.img`（包含 U-Boot、内核、设备树与 rootfs），并确保与板卡及 SDK 版本匹配。

## 技术支持与贡献

如在使用过程中遇到问题，欢迎在移远官方论坛提交技术咨询，我们的技术支持团队将及时为您解答。

欢迎提交 Issue 反馈问题或 Pull Request 贡献代码改进。
