# BSP related development

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## Overview

This project is a Buildroot external tree example for the **Quectel Pi M2** board that demonstrates board-level (BSP) control: blinking the onboard USER LED through **PWM0**.

The package `qpi-led` builds the C program `led-blink` and installs it to `/opt/qpi-demo/led-blink`. The program drives the LED through the Linux PWM sysfs interface, so no extra kernel module or vendor library is required.

### Hardware background

- On the Pi M2 the onboard USER LED (**D0407**) is a bare LED wired to **PWM0_CH0** of the SoC.
- The controller is `27330000.pwm`, exposed as `/sys/class/pwm/pwmchip0` (`npwm=1`).
- The LED has **no LED class node**, so it must be controlled through the PWM sysfs interface.
- PWM configuration is 5 kHz (`period = 200000 ns`), and the program toggles the duty cycle between 0 and 100 % every 500 ms.

## Resources

### SDK

> Important: the official SDK `RK3576_Linux6.1_BL01_v1.2.0` is **not publicly downloadable**. Please contact Quectel technical support to request it.

### Accessories

| Item | Qty | Specification |
| --- | --- | --- |
| Quectel Pi M2 board | 1 | - |
| USB-C power adapter | 1 | 27 W USB Type-C, 1.2 m cable |
| USB-to-serial module (optional) | 1 | For the debug console |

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
m2-official-bsp/                      # Demo project root (GitHub repository)
├── README.md                         # English documentation
├── README_zh.md                      # Chinese documentation
├── Quectel_PI_M2_Buildroot_BSP.md    # This development guide
├── release/
│   └── qpi_m2_led_update.img         # Prebuilt full firmware image
└── external/                         # Buildroot external tree (BR2_EXTERNAL points here)
    ├── external.desc                 # Tree name QPIBSP and description
    ├── external.mk                   # Includes package/*/*.mk
    ├── Config.in                     # menuconfig entry
    ├── configs/
    │   └── qpi_led.config            # Config fragment: BR2_PACKAGE_QPI_LED=y
    └── package/qpi-led/
        ├── Config.in                 # Package option definition
        ├── qpi-led.mk                # Build/install rules (installs to /opt/qpi-demo/led-blink)
        └── src/
            ├── led_blink.c           # Demo source (LED via PWM sysfs)
            └── LICENSE               # MIT license
```

## Quick Start

### Prerequisites

1. Request and extract the official SDK on a Linux build host (Ubuntu 22.04 x86_64 recommended).
2. Place this project (`m2-official-bsp`) anywhere on the build host.

### Build the Firmware

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) Load the M2 defconfig and attach this external tree
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-bsp/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) Enable qpi-led
#    menuconfig -> "Quectel Pi M2 BSP demo" -> qpi-led -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-bsp/external \
     menuconfig

# 3) Build the rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-bsp/external

# 4) Pack the full firmware and copy it to the demo's release/ directory
#    (this is how the images under release/ are produced)
cd ..
./build.sh updateimg
mkdir -p /path/to/m2-official-bsp/release
cp output/firmware/update.img \
   /path/to/m2-official-bsp/release/qpi_m2_led_update.img
```

The firmware is written to `output/firmware/update.img` and copied to `release/qpi_m2_led_update.img`.

> Note: `./build.sh` without a sub-command re-applies the defconfig and clears the external package symbol selected in menuconfig. Build with `make` first, then pack with `./build.sh updateimg`.

### Flash

Transfer `release/qpi_m2_led_update.img` to a Windows PC (scp, USB drive or shared folder), then flash it with the official tool shipped in the SDK (`tools/windows/RKDevTool`). Put the board into Maskrom/Loader mode, open RKDevTool, select `release/qpi_m2_led_update.img` as the firmware file, and start flashing. The board reboots into the new system automatically.

### Run

```bash
/opt/qpi-demo/led-blink
```

The onboard USER LED blinks at 1 Hz (500 ms on / 500 ms off). Press `Ctrl-C` to stop; the program turns the LED off, disables the PWM channel and unexports it.

Expected output:

```
Blinking Quectel Pi M2 USER LED (PWM0) ... Ctrl-C to stop.
LED stopped.
```

## Implementation Notes

The Rockchip PWM v4 sysfs driver is order-sensitive. The program applies the settings in this order:

1. `export` channel 0
2. `enable = 0` (avoid glitches)
3. `period = 200000` (period must be set first)
4. `polarity = normal` (the default is `inversed`)
5. `duty_cycle = 200000` (100 % brightness)
6. `enable = 1`

Blinking is then done by writing `duty_cycle` 200000 / 0 alternately. On exit, `duty_cycle = 0`, `enable = 0` and `unexport` restore the pin.

`SIGINT` and `SIGTERM` are handled so that the LED is always left in a clean state.

## FAQ

### "PWM controller 27330000.pwm not found"

The program looks for `/sys/devices/platform/27330000.pwm/pwm/pwmchip*`. Check on the board:

```bash
ls /sys/class/pwm/
cat /sys/class/pwm/pwmchip0/npwm
```

If `pwmchip0` is missing, the PWM0 node is disabled in the device tree; use the device tree shipped with the official M2 SDK.

### "failed to configure PWM LED"

Usually caused by writing properties in the wrong order or by an already-exported channel. Make sure no other process owns `pwmchip0`, then re-run.

### The LED does not blink but the program exits normally

Check the LED hardware revision: `D0407` is driven by PWM0_CH0 on the official M2 board. On custom boards the pin may differ.

### Permission denied on `/sys/class/pwm/**`

Run as `root` (the default console on the official image is root).

## Support

Please post technical questions on the Quectel official forum; issues and pull requests are also welcome.
