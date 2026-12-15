# Network communication

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## Overview

This project is a Buildroot external tree (br2-external) example for the Quectel Pi M2 board. It shows how to add a network demo to the official RK3576 SDK without modifying a single SDK file, and how to build, pack and flash a complete firmware that contains that demo.

The `qpi-net` package is a pure shell script (BusyBox `/bin/sh`) installed to `/opt/qpi-demo/qpi-net` on the target. It wraps the tools already present in the image and offers four capabilities: showing the state, IPv4 address, default route and DNS of Ethernet `eth0` and Wi-Fi `wlan0`; scanning nearby Wi-Fi access points; connecting and disconnecting Wi-Fi through `wpa_cli`; and running `iperf3` throughput tests. On the Pi M2 the Wi-Fi module is **FCS960K**, which shows up as `wlan0`.

Unlike the hello demo, this example has no compile step: `qpi-net.mk` only contains an install command and no `BUILD_CMDS`, so editing the script and repacking is enough — handy for trying network commands on the board.

Topics covered by this example:

- what each of the br2-external files (`external.desc`, `external.mk`, `Config.in`) does;
- the `generic-package` form for a script-only package (only `QPI_NET_INSTALL_TARGET_CMDS`);
- driving `wpa_supplicant` through `wpa_cli -i wlan0` for scanning, connecting and saving the configuration;
- collecting the network state from the sysfs `operstate`, `ip -4 -o addr`, `route -n` and `/etc/resolv.conf`;
- running `iperf3` throughput tests;
- how the script lands in the target rootfs and is packed into `update.img`.

## Development resources

### SDK acquisition

> Important: the official SDK `RK3576_Linux6.1_BL01_v1.2.0` is not publicly downloadable; please **contact Quectel technical support** to apply for it. After approval, Quectel provides the SDK package and the matching version notes.

### Required SDK packages

This example adds no extra library and only uses the command line tools already present in the image; check the following options in menuconfig:

| Purpose | Buildroot option |
| --- | --- |
| Wi-Fi client (`wpa_supplicant` and `wpa_cli`) | `BR2_PACKAGE_WPA_SUPPLICANT` + `BR2_PACKAGE_WPA_SUPPLICANT_CLI`; `wpa_cli` must be enabled |
| IP address and route configuration (`ip -4 -o addr`, `ip addr flush`) | `BR2_PACKAGE_IPROUTE2`, or the BusyBox `ip` applet |
| Default route lookup (`route -n`) | the BusyBox `route` applet, or `BR2_PACKAGE_NET_TOOLS` |
| Text processing (`awk`, `sed`, `grep`, `cat`) | provided by BusyBox by default (`BR2_PACKAGE_BUSYBOX`) |
| Throughput test (`iperf3`) | `BR2_PACKAGE_IPERF3`, optional, only needed by the `iperf3` sub-command |
| FCS960K driver and firmware | provided by the M2 SDK, not a Buildroot option; `wlan0` appears only after the Wi-Fi init script runs |
| The example package itself | `BR2_PACKAGE_QPI_NET`, provided by the external tree of this project |

Without `BR2_PACKAGE_IPERF3`, `status`, `scan` and `wifi` still work; only the `iperf3` sub-command reports that it is missing. To depend on other libraries in your own package, add `QPI_NET_DEPENDENCIES = <package>` to the `.mk`; Buildroot then builds the dependencies first.

### Development accessories

Note: the accessories are for reference only and vary between environments; for example, a remote SSH session does not need a display.

| Accessory | Quantity | Specification |
| --- | --- | --- |
| Quectel Pi M2 board | 1 | - |
| USB-C power adapter | 1 | USB Type-C adapter |
| Ethernet cable | 1 | 1 m, gigabit |
| Wi-Fi AP | 1 | 2.4 GHz / 5 GHz |
| USB-to-serial module (optional) | 1 | to read the debug console log |
| PC running `iperf3` (optional) | 1 | on the same router/switch as the board, for the bandwidth test |

## Project structure

### Buildroot SDK project structure

```
RK3576_Linux6.1_BL01_v1.2.0/
├── build.sh                    # build entry: load config, build kernel/rootfs, pack firmware
├── buildroot/                  # Buildroot main directory
│   ├── configs/                # board defconfigs (incl. rockchip_rk3576_quectel_pi_m2_defconfig)
│   ├── package/                # Buildroot built-in packages
│   ├── board/                  # board rootfs overlay, firmware fragments
│   └── output/                 # build output (.config, build/, target/, images/)
├── kernel-6.1/                 # Linux 6.1 kernel source
├── u-boot/                     # U-Boot source
├── rkbin/                      # Rockchip closed-source firmware (DDR, BL31, etc.)
├── device/rockchip/            # board configs, partition table and packing scripts
├── tools/                      # flashing and packing tools (windows/RKDevTool, linux/Linux_Upgrade_Tool)
├── docs/                       # official documentation
└── output/firmware/update.img  # complete firmware after build (generated)
```

The demo is attached to `buildroot/` as a Buildroot external tree (`BR2_EXTERNAL`) and does not modify any SDK file; all build output goes to `buildroot/output/rockchip_rk3576_quectel_pi_m2/`.

### Demo project structure

```
buildroot_network_project/            # demo root (GitHub repository)
├── README.md                         # English documentation
├── README_zh.md                      # Chinese documentation
├── release/                          # firmware output directory (generated by packing)
│   └── qpi_m2_net_update.img         # prebuilt complete firmware
└── external/                         # Buildroot external tree (BR2_EXTERNAL points here)
    ├── external.desc                 # tree name QPINET and description
    ├── external.mk                   # include package/*/*.mk
    ├── Config.in                     # menuconfig menu entry
    ├── configs/
    │   └── qpi_net.config            # config fragment: BR2_PACKAGE_QPI_NET=y
    └── package/qpi-net/
        ├── Config.in                 # package option definition
        ├── qpi-net.mk                # install rules (installs to /opt/qpi-demo/qpi-net)
        └── src/
            ├── qpi-net               # demo script (wpa_cli / ip / iperf3 wrapper)
            └── LICENSE               # MIT license
```

### Key files of the external tree

| File | Purpose |
| --- | --- |
| `external.desc` | declares the tree name `QPINET`; Buildroot derives `BR2_EXTERNAL_QPINET_PATH` and friends from it |
| `external.mk` | `include $(sort $(wildcard $(BR2_EXTERNAL_QPINET_PATH)/package/*/*.mk))`, where Buildroot reads all package rules |
| `Config.in` | menuconfig entry that declares the "Quectel Pi M2 Network demo" menu and `source`s each package `Config.in` |
| `configs/qpi_net.config` | config fragment containing `BR2_PACKAGE_QPI_NET=y` for reuse |
| `package/qpi-net/Config.in` | defines the `BR2_PACKAGE_QPI_NET` option and its help text |
| `package/qpi-net/qpi-net.mk` | defines source location, license and install command |
| `package/qpi-net/src/qpi-net` | the demo script itself, implementing the `status`/`scan`/`wifi`/`iperf3` sub-commands |
| `package/qpi-net/src/LICENSE` | MIT license, collected by `make legal-info` |

## Quick start

### Preparation

1. Contact Quectel technical support to apply for the official SDK `RK3576_Linux6.1_BL01_v1.2.0`.
2. Extract the SDK on the build machine (Ubuntu 22.04 x86_64 recommended).
3. Place this example project `buildroot_network_project` anywhere on the build machine.
4. Install the build dependencies according to the SDK version notes.

### Build firmware

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) Load the M2 default config with the external tree
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_network_project/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) Enable qpi-net
#    menuconfig -> "Quectel Pi M2 Network demo" -> qpi-net -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_network_project/external \
     menuconfig

# 3) Build the rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_network_project/external

# 4) Pack the full firmware and copy it into the demo release directory
cd ..
./build.sh updateimg
mkdir -p /path/to/buildroot_network_project/release
cp output/firmware/update.img \
   /path/to/buildroot_network_project/release/qpi_m2_net_update.img
```

After the build, the full firmware is `output/firmware/update.img`, copied to `release/qpi_m2_net_update.img`.

> Note: running `./build.sh` without a sub-command reloads `rockchip_rk3576_quectel_pi_m2_defconfig` and clears the external package symbols selected in menuconfig. Build the rootfs with `make` first, then pack with `./build.sh updateimg`.

Use the following commands to confirm that the package is recognized and installed into the rootfs:

```bash
# is the external tree recorded
cat output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk

# is the option enabled
grep BR2_PACKAGE_QPI_NET output/rockchip_rk3576_quectel_pi_m2/.config

# is the script installed in the target directory
ls -l output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-net
```

### Flash

Copy `release/qpi_m2_net_update.img` to Windows (scp, USB drive or a shared folder), then use the official flashing tool shipped with the SDK (`tools/windows/RKDevTool`): put the board into Maskrom/Loader mode, open RKDevTool, select the image in `release`, and start flashing. The board reboots into the system when done.

## Usage

Run on the board after login:

```bash
/opt/qpi-demo/qpi-net <command> [args]
```

With no argument it behaves like `status`; an unknown sub-command prints the usage and exits with a non-zero status.

| Command | Description |
| --- | --- |
| `status` | show `eth0`/`wlan0` state, IPv4 address, current SSID, default route and DNS |
| `scan` | scan and list nearby Wi-Fi access points (`wpa_cli scan`, then `scan_results` after 3 s) |
| `wifi <SSID> [password]` | connect to a Wi-Fi network, omit the password for an open AP |
| `wifi off` | disconnect and forget all saved networks, and flush the `wlan0` address |
| `iperf3 -s` | start the bandwidth test server on the board (Ctrl+C to stop) |
| `iperf3 -c <host>` | run the bandwidth test client against `<host>` |

Expected output of `status` (addresses, SSID, gateway and DNS vary with the network):

```
eth0: up  192.168.1.50/24
wlan0: up  192.168.1.60/24
wifi: 已连接 MyAP
route: default via 192.168.1.1
dns: 192.168.1.1
```

Meaning of each line:

| Output line | Description |
| --- | --- |
| `eth0: up 192.168.1.50/24` | interface `operstate` and the IPv4 address from `ip -4 -o addr`; `no IP` when there is none |
| `eth0: not found` | the interface does not exist under `/sys/class/net/`, so the kernel does not know this name |
| `wifi: 已连接 MyAP` | current SSID read from the `ssid=` line of `wpa_cli -i wlan0 status`; the line is omitted when not connected |
| `route: default via 192.168.1.1` | default gateway taken from the `0.0.0.0` line of `route -n` |
| `dns: 192.168.1.1` | `nameserver` entries of `/etc/resolv.conf` |

The messages printed by the script are Chinese, as in the sample above.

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

# Disconnect and forget the saved networks
/opt/qpi-demo/qpi-net wifi off

# Bandwidth test: board as client, PC (192.168.1.100) as server
iperf3 -s                      # on the PC
/opt/qpi-demo/qpi-net iperf3 -c 192.168.1.100
```

## Implementation notes

### How the external tree is found

- `make` is called with `BR2_EXTERNAL=<path>`, and that path must contain `external.desc`;
- Buildroot reads `name: QPINET` from `external.desc` and generates variables such as `BR2_EXTERNAL_QPINET_PATH`, the absolute path of the external tree;
- `Config.in` pulls the menu in with `source "$BR2_EXTERNAL_QPINET_PATH/package/qpi-net/Config.in"`, and `external.mk` pulls the rules in with `$(sort $(wildcard $(BR2_EXTERNAL_QPINET_PATH)/package/*/*.mk))`;
- the result is written to `output/rockchip_rk3576_quectel_pi_m2/.br2-external.mk`, so later `make` runs in the same output directory reuse it even without `BR2_EXTERNAL`; therefore **re-run defconfig after changing the directory or path**.

### Build and install rules

`qpi-net.mk` uses the `generic-package` infrastructure; since the script needs no compilation, there is only an install step:

| Item | Value | Description |
| --- | --- | --- |
| `QPI_NET_VERSION` | `1.0` | version, decides the intermediate directory name `build/qpi-net-1.0/` |
| `QPI_NET_SITE` | `$(BR2_EXTERNAL_QPINET_PATH)/package/qpi-net/src` | source lives in the project, nothing to download |
| `QPI_NET_SITE_METHOD` | `local` | local directory mode, copied into `$(@D)` |
| `QPI_NET_LICENSE` | `MIT` | license identifier, collected by `make legal-info` |
| `QPI_NET_LICENSE_FILES` | `LICENSE` | license file, located in `src/` |
| `QPI_NET_INSTALL_TARGET_CMDS` | `$(INSTALL) -D -m 0755 $(@D)/qpi-net $(TARGET_DIR)/opt/qpi-demo/qpi-net` | installs to `/opt/qpi-demo/` of the rootfs with the executable bit set |

The script is interpreted by the BusyBox `/bin/sh` on the board and needs no cross toolchain, so it runs right after installation.

### How the sub-commands work

- `status`: checks whether `/sys/class/net/eth0` and `/sys/class/net/wlan0` exist, reads `operstate` plus the 4th column (address/prefix) of `ip -4 -o addr show dev <if>`, uses the `ssid=` line of `wpa_cli -i wlan0 status` to tell whether Wi-Fi is connected, then extracts the default gateway from `route -n` and the DNS servers from `/etc/resolv.conf`; it works even when `ifconfig` is not installed.
- `scan`: first runs `wpa_cli -i wlan0 ping` to make sure `wpa_supplicant` is running, then `scan`, sleeps 3 s and prints `scan_results`.
- `wifi <SSID> [password]`: the same `need_wpa` check, then `remove_network all` to clear saved networks, `add_network` for a new one and set `ssid`; with a password it sets `psk`, without one it sets `key_mgmt NONE`; then `enable_network` and `save_config`. The connect phase polls for up to 20 s until `wpa_state=COMPLETED`, then waits up to 15 s for DHCP to assign an IPv4 address and finally prints `status` once.
- `wifi off`: `remove_network all` + `save_config`, plus `ip addr flush dev wlan0` to clear the address.
- `iperf3`: first checks the binary with `command -v iperf3`, then passes `-s` (server) or `-c <host>` (client) through to `iperf3`; any other argument prints the usage and exits.

All Wi-Fi operations require `wpa_supplicant` to be running on `wlan0`; otherwise the script prints "wpa_supplicant 未运行" and exits.

### Build output locations

| Path | Content |
| --- | --- |
| `output/rockchip_rk3576_quectel_pi_m2/build/qpi-net-1.0/` | the copied source directory (contains `qpi-net`) |
| `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-net` | the script installed into the rootfs |
| `output/rockchip_rk3576_quectel_pi_m2/images/` | rootfs and partition images |
| `output/firmware/update.img` | packed complete firmware |

After editing the `qpi-net` script, rebuild only this package and pack again:

```bash
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/buildroot_network_project/external \
     qpi-net-rebuild

cd .. && ./build.sh updateimg
```

With the `local` site method the source is copied into `build/qpi-net-1.0/` during the extract step, so if the repacked firmware still contains the old script, run `qpi-net-dirclean` to drop the intermediate directory and then a normal `make`.

## FAQ

### The qpi-net option is missing from menuconfig

Symptom: the "Quectel Pi M2 Network demo" menu does not appear in menuconfig.

Solution:

- Make sure `BR2_EXTERNAL` points to `buildroot_network_project/external` and that the path is correct (the directory must contain `external.desc`).
- Make sure the matching `rockchip_rk3576_quectel_pi_m2_defconfig` was run first; the external tree is only recognized after that.
- If the project directory was renamed or moved, run defconfig again so that `output/.../.br2-external.mk` records the new path.

### The script is missing from the firmware after running `./build.sh`

Symptom: `/opt/qpi-demo/qpi-net` does not exist on the board after flashing.

Solution: `./build.sh` (without a sub-command) reloads the defconfig and overwrites the menuconfig selection. Follow the two-step flow above (`make` first, then `./build.sh updateimg`); alternatively append `BR2_PACKAGE_QPI_NET=y` to `output/rockchip_rk3576_quectel_pi_m2/.config`, run `make ... olddefconfig`, then build. You can also check on the build machine whether `output/rockchip_rk3576_quectel_pi_m2/target/opt/qpi-demo/qpi-net` exists.

### "wpa_supplicant is not running" is printed

Symptom: `scan`, `wifi` and `wifi off` fail immediately with this message.

Solution: `wpa_supplicant` is not running on `wlan0`. On the official M2 image the Wi-Fi init script (`S37wlan`) starts it; check with:

```bash
ps | grep wpa_supplicant
wpa_cli -i wlan0 ping
```

If `wlan0` does not exist, the FCS960K driver/firmware is not loaded — make sure the Wi-Fi related files from the M2 SDK are present and the init script runs at boot.

### "invalid SSID" or "password must be 8-63 characters" is printed

Symptom: `wifi <SSID> [password]` fails while setting the network parameters.

Solution:

- SSID must be non-empty and quoted correctly; avoid special characters that the shell would interpret.
- WPA/WPA2 passwords must be 8–63 characters. For an open network, omit the password.

### Connected but no IP address

Symptom: the script reports that Wi-Fi is connected but no IP address has been obtained yet, and `status` shows `no IP` for `wlan0`.

Solution: DHCP timed out (the script waits at most 15 s). Check that a DHCP client (`udhcpc`) runs on `wlan0`, or configure a static address with `ip addr add`.

### `iperf3: not found` or "iperf3 is not installed"

Symptom: the `iperf3` sub-command fails.

Solution: `iperf3` is not installed. Enable `BR2_PACKAGE_IPERF3` in menuconfig and rebuild, or copy a static `iperf3` binary to the board.

### Low throughput

Symptom: the rate measured by `iperf3 -c` is well below the link capability.

Solution:

- Prefer 5 GHz and a clean channel; 2.4 GHz is easily interfered with.
- For Ethernet tests, verify the link is gigabit (`cat /sys/class/net/eth0/speed`).
- Run the server on a PC and connect both ends to the same router/switch.

### The board does not boot after flashing

Symptom: flashing completes but the board does not enter the system.

Solution: make sure the complete `update.img` was flashed (with U-Boot, kernel, device tree and rootfs) and that it matches the board and SDK version.

## Support and contribution

If you encounter any problems during use, feel free to submit a technical inquiry on the official Quectel forum; our technical support team will respond as soon as possible.

Issues and Pull Requests are welcome to improve this project.
