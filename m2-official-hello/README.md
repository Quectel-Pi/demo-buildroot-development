# Hello World

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## Overview

This project is a Buildroot external tree (br2-external) example for the **Quectel Pi M2** board. It shows how to add a custom package to the official RK3576 SDK **without modifying the SDK source tree**, and how to build a complete firmware image that contains that package.

The package `qpi-hello` compiles a small C program `helloworld` and installs it to `/opt/qpi-demo/helloworld` on the target. Running it prints basic system information, which verifies the whole chain: build → package → flash → run.

## Resources

### SDK

> Important: the official SDK `RK3576_Linux6.1_BL01_v1.2.0` is **not publicly downloadable**. Please contact Quectel technical support to request it. After approval, Quectel provides the SDK archive and the matching release notes.

### Accessories

Note: the list below is for reference only; the actual setup may differ (for example, an SSH connection does not need a display).

| Item | Qty | Specification |
| --- | --- | --- |
| Quectel Pi M2 board | 1 | - |
| USB-C power adapter | 1 | 27 W USB Type-C, 1.2 m cable |
| Ethernet cable | 1 | 1 m, gigabit |
| USB-to-serial module (optional) | 1 | For the debug console |
| HDMI display (optional) | 1 | - |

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
m2-official-hello/                    # Demo project root (GitHub repository)
├── README.md                         # English documentation
├── README_zh.md                      # Chinese documentation
├── Quectel_PI_M2_Buildroot_Hello.md  # This development guide
├── release/
│   └── qpi_m2_hello_update.img       # Prebuilt full firmware image
└── external/                         # Buildroot external tree (BR2_EXTERNAL points here)
    ├── external.desc                 # Tree name QPIHELLO and description
    ├── external.mk                   # Includes package/*/*.mk
    ├── Config.in                     # menuconfig entry
    ├── configs/
    │   └── qpi_hello.config          # Config fragment: BR2_PACKAGE_QPI_HELLO=y
    └── package/qpi-hello/
        ├── Config.in                 # Package option definition
        ├── qpi-hello.mk              # Build/install rules (installs to /opt/qpi-demo/helloworld)
        └── src/
            ├── hello.c               # Demo source
            └── LICENSE               # MIT license
```

## Quick Start

### Prerequisites

1. Request the official SDK from Quectel technical support and extract it on a Linux build host (Ubuntu 22.04 x86_64 recommended).
2. Place this project (`m2-official-hello`) anywhere on the build host.
3. Install the SDK build dependencies as described in the SDK release notes.

### Build the Firmware

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) Load the M2 defconfig and attach this external tree
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-hello/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) Enable qpi-hello
#    menuconfig -> "Quectel Pi M2 Hello World demo" -> qpi-hello -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-hello/external \
     menuconfig

# 3) Build the rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-hello/external

# 4) Pack the full firmware and copy it to the demo's release/ directory
#    (this is how the images under release/ are produced)
cd ..
./build.sh updateimg
mkdir -p /path/to/m2-official-hello/release
cp output/firmware/update.img \
   /path/to/m2-official-hello/release/qpi_m2_hello_update.img
```

The firmware is written to `output/firmware/update.img` and copied to `release/qpi_m2_hello_update.img`.

> Note: running `./build.sh` without a sub-command re-applies `rockchip_rk3576_quectel_pi_m2_defconfig`, which clears the external package symbol selected in menuconfig. Build the rootfs with `make` first, then pack with `./build.sh updateimg`.

### Flash

Transfer `release/qpi_m2_hello_update.img` to a Windows PC (scp, USB drive or shared folder), then flash it with the official tool shipped in the SDK (`tools/windows/RKDevTool`). Put the board into Maskrom/Loader mode, open RKDevTool, select `release/qpi_m2_hello_update.img` as the firmware file, and start flashing. The board reboots into the new system automatically.

### Run

Log in to the board and execute:

```bash
/opt/qpi-demo/helloworld
```

Expected output:

```
Hello World from Quectel Pi M2!
This program was built by the official M2 Buildroot SDK.
System: Linux 6.1.xxx
Machine: aarch64
```

## FAQ

### The qpi-hello option is missing in menuconfig

- Make sure `BR2_EXTERNAL` points to `m2-official-hello/external`.
- Make sure the `rockchip_rk3576_quectel_pi_m2_defconfig` step ran before menuconfig. An external tree is only recognized after a defconfig load.

### Build fails because hello.c or LICENSE is missing

Check that `package/qpi-hello/src/` contains both `hello.c` and `LICENSE`.

### The package is not in the firmware after `./build.sh`

`./build.sh` re-runs the defconfig. Either use the two-step flow above (`make` then `./build.sh updateimg`), or append `BR2_PACKAGE_QPI_HELLO=y` to `output/rockchip_rk3576_quectel_pi_m2/.config` and run `make ... olddefconfig` before building.

### The board does not boot after flashing

Make sure you flashed a complete `update.img` (U-Boot + kernel + device tree + rootfs) that matches your board and SDK version.

## Support

Please post technical questions on the Quectel official forum; our support team will follow up. Issues and pull requests are also welcome.
