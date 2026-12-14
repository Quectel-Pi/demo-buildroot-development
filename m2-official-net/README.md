# Network development

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## Overview

This project is a Buildroot external tree example for the **Quectel Pi M2** board that demonstrates network connectivity:

- Inspect the Ethernet (`eth0`) and Wi-Fi (`wlan0`) state, IP address, default route and DNS.
- Scan for nearby Wi-Fi access points and connect/disconnect through `wpa_cli`.
- Measure link throughput with `iperf3`.

The package `qpi-net` installs the script `/opt/qpi-demo/qpi-net`, which wraps the tools already shipped by the official SDK (`wpa_supplicant` / `wpa_cli`, `iproute2`/BusyBox `ip`, `iperf3`). On the Pi M2 the Wi-Fi module is **FCS960K** and shows up as `wlan0`.

## Resources

### SDK

> Important: the official SDK `RK3576_Linux6.1_BL01_v1.2.0` is **not publicly downloadable**. Please contact Quectel technical support to request it.

### Required SDK packages

| Purpose | Buildroot option | Notes |
| --- | --- | --- |
| Wi-Fi client | `BR2_PACKAGE_WPA_SUPPLICANT`, `BR2_PACKAGE_WPA_SUPPLICANT_CLI` | `wpa_cli` must be enabled |
| IP configuration | `BR2_PACKAGE_IPROUTE2` or BusyBox `ip` | `ip -o addr` is used |
| Throughput test | `BR2_PACKAGE_IPERF3` | Optional, only for `iperf3` commands |
| FCS960K driver/firmware | Provided by the M2 SDK | `wlan0` appears after the Wi-Fi init script |

### Accessories

| Item | Qty | Specification |
| --- | --- | --- |
| Quectel Pi M2 board | 1 | - |
| USB-C power adapter | 1 | 27 W USB Type-C |
| Ethernet cable | 1 | 1 m, gigabit |
| Wi-Fi AP | 1 | 2.4 GHz / 5 GHz |
| PC running `iperf3` (optional) | 1 | For the bandwidth test |

## Project Structure

### Buildroot SDK project structure

```
RK3576_Linux6.1_BL01_v1.2.0/
├── build.sh                    # Build entry: load config, build kernel/rootfs, pack firmware
├── buildroot/                  # Buildroot main directory
│   ├── configs/                # Board defconfigs (incl. rockchip_rk3576_quectel_pi_m2_defconfig)
│   ├── package/                # Built-in Buildroot packages
│   ├── board/                  # Board rootfs overlays and firmware fragments
│   └── output/                 # Build output (.config, build/, target/, images/)
├── kernel-6.1/                 # Linux 6.1 kernel source
├── u-boot/                     # U-Boot source
├── rkbin/                      # Rockchip binaries (DDR, BL31, ...)
├── device/rockchip/            # Board configs, partition tables and packaging scripts
├── tools/                      # Flash/pack tools (windows/RKDevTool, linux/Linux_Upgrade_Tool)
├── docs/                       # Official documentation
└── output/firmware/update.img  # Full firmware image (generated after build)
```

The demo is attached to `buildroot/` as a Buildroot external tree (`BR2_EXTERNAL`) and never modifies files inside the SDK; all related build output is under `buildroot/output/rockchip_rk3576_quectel_pi_m2/`.

### Demo project structure

```
m2-official-net/                      # Demo project root (GitHub repository)
├── README.md                         # English documentation
├── README_zh.md                      # Chinese documentation
├── Quectel_PI_M2_Buildroot_Network.md # This development guide
├── release/
│   └── qpi_m2_net_update.img         # Prebuilt full firmware image
└── external/                         # Buildroot external tree (BR2_EXTERNAL points here)
    ├── external.desc                 # Tree name QPINET and description
    ├── external.mk                   # Includes package/*/*.mk
    ├── Config.in                     # menuconfig entry
    ├── configs/
    │   └── qpi_net.config            # Config fragment: BR2_PACKAGE_QPI_NET=y
    └── package/qpi-net/
        ├── Config.in                 # Package option definition
        ├── qpi-net.mk                # Build/install rules (installs to /opt/qpi-demo/qpi-net)
        └── src/
            ├── qpi-net               # Demo script (wpa_cli / ip / iperf3 wrapper)
            └── LICENSE               # MIT license
```

## Quick Start

### Build the Firmware

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) Load the M2 defconfig and attach this external tree
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-net/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) Enable qpi-net
#    menuconfig -> "Quectel Pi M2 Network demo" -> qpi-net -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-net/external \
     menuconfig

# 3) Build the rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-net/external

# 4) Pack the full firmware and copy it to the demo's release/ directory
#    (this is how the images under release/ are produced)
cd ..
./build.sh updateimg
mkdir -p /path/to/m2-official-net/release
cp output/firmware/update.img \
   /path/to/m2-official-net/release/qpi_m2_net_update.img
```

The firmware is written to `output/firmware/update.img` and copied to `release/qpi_m2_net_update.img`.

> Note: `./build.sh` without a sub-command re-applies the defconfig and clears the external package symbol selected in menuconfig. Build with `make` first, then pack with `./build.sh updateimg`.

### Flash

Transfer `release/qpi_m2_net_update.img` to a Windows PC (scp, USB drive or shared folder), then flash it with the official tool shipped in the SDK (`tools/windows/RKDevTool`). Put the board into Maskrom/Loader mode, open RKDevTool, select `release/qpi_m2_net_update.img` as the firmware file, and start flashing. The board reboots into the new system automatically.

## Usage

```bash
/opt/qpi-demo/qpi-net <command> [args]
```

| Command | Description |
| --- | --- |
| `status` | Show `eth0`/`wlan0` state, IPv4 address, default route and DNS |
| `scan` | Scan and list nearby Wi-Fi access points |
| `wifi <SSID> [password]` | Connect to a Wi-Fi network (omit the password for an open AP) |
| `wifi off` | Disconnect and forget all saved networks |
| `iperf3 -s` | Start the bandwidth test server on the board |
| `iperf3 -c <host>` | Run the bandwidth test client against `<host>` |

### Examples

```bash
# Check the current network state
/opt/qpi-demo/qpi-net status

# Scan for access points
/opt/qpi-demo/qpi-net scan

# Join a WPA2 network, then confirm the IP address
/opt/qpi-demo/qpi-net wifi MyAP 12345678

# Join an open network
/opt/qpi-demo/qpi-net wifi Guest

# Bandwidth test: board as client, PC (192.168.1.100) as server
iperf3 -s                      # on the PC
/opt/qpi-demo/qpi-net iperf3 -c 192.168.1.100
```

## Implementation Notes

- `wifi <SSID> [password]`: the script clears previously saved networks, adds a new one, sets `psk` (or `key_mgmt NONE` for open networks), enables it and calls `wpa_cli save_config`. It then polls `wpa_cli status` for up to 20 s until `wpa_state=COMPLETED`, and waits up to 15 s for DHCP to assign an IPv4 address.
- `wifi off`: removes saved networks, saves the configuration and flushes the `wlan0` address.
- `status`: uses the kernel `operstate` and `ip -4 -o addr`, so it works even when `ifconfig` is not installed.
- All Wi-Fi operations require `wpa_supplicant` to be running on `wlan0`; otherwise the script prints "wpa_supplicant 未运行" and exits.

## FAQ

### "wpa_supplicant 未运行，请先启动 Wi-Fi"

`wpa_supplicant` is not running on `wlan0`. On the official M2 image the Wi-Fi init script (`S37wlan`) starts it; check with:

```bash
ps | grep wpa_supplicant
wpa_cli -i wlan0 ping
```

If `wlan0` does not exist, the FCS960K driver/firmware is not loaded — make sure the Wi-Fi related files from the M2 SDK are present and the init script runs at boot.

### "SSID 无效" or "密码需 8~63 位"

- SSID must be non-empty and quoted correctly; avoid special characters that the shell would interpret.
- WPA/WPA2 passwords must be 8–63 characters. For an open network, omit the password.

### Connected but no IP address

The script reports "已连接，暂未获取 IP" when DHCP times out. Check that a DHCP client (`udhcpc`) runs on `wlan0`, or configure a static address with `ip addr add`.

### `iperf3: not found`

`iperf3` is not installed. Enable `BR2_PACKAGE_IPERF3` in menuconfig and rebuild, or copy a static `iperf3` binary to the board.

### Low throughput

- Prefer 5 GHz and a clean channel; 2.4 GHz is easily interfered with.
- For Ethernet tests, verify the link is gigabit (`cat /sys/class/net/eth0/speed`).
- Run the server on a PC and connect both ends to the same router/switch.

## Support

Please post technical questions on the Quectel official forum; issues and pull requests are also welcome.
