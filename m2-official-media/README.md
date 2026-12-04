# Media development

Copyright © Quectel Wireless Solutions Co., Ltd. 2026. All rights reserved.

---

## Overview

This project is a Buildroot external tree example for the **Quectel Pi M2** board that demonstrates audio/video playback.

The package `qpi-media` installs the script `/opt/qpi-demo/qpi-media`, which is a thin, convenient front end for GStreamer:

- **Video**: decoded with **Rockchip MPP** (hardware decoding) and rendered with `kmssink` (direct KMS/DRM, no desktop required) or `waylandsink` (when Weston is running).
- **Audio**: played through the onboard **ES8389** codec, using `pulsesink` when PulseAudio is running, otherwise `alsasink`.

All heavy lifting is done by GStreamer and the Rockchip plugins already provided by the official SDK, so the demo itself has no extra dependencies to build.

## Resources

### SDK

> Important: the official SDK `RK3576_Linux6.1_BL01_v1.2.0` is **not publicly downloadable**. Please contact Quectel technical support to request it.

### Demo Repository

Clone this demo project with git (the repository URL is a placeholder and will be published later):

```bash
sudo apt update
sudo apt install -y git
git clone https://github.com/<GITHUB_REPO>/demo-buildroot-media.git
```

After cloning you get the `demo-buildroot-media` directory; the external tree is at `demo-buildroot-media/m2-official-media/external`. Replace `/path/to/m2-official-media` in the commands below with this actual path.

### Required SDK packages

The official M2 defconfig enables these by default. If they are missing, enable them in `menuconfig`:

| Purpose | Buildroot options |
| --- | --- |
| GStreamer core and tools | `BR2_PACKAGE_GSTREAMER1`, `BR2_PACKAGE_GST1_PLUGINS_BASE`, `BR2_PACKAGE_GST1_PLUGINS_GOOD` |
| Rockchip hardware decode | `BR2_PACKAGE_RK_MPP` |
| Rockchip GStreamer plugins / sinks | `BR2_PACKAGE_GST1_ROCKCHIP` |
| Audio | `BR2_PACKAGE_ALSA_UTILS`, optional `BR2_PACKAGE_PULSEAUDIO` |

### Accessories

| Item | Qty | Specification |
| --- | --- | --- |
| Quectel Pi M2 board | 1 | - |
| USB-C power adapter | 1 | 27 W USB Type-C |
| HDMI display (optional) | 1 | For KMS output |
| Speaker / headphone (optional) | 1 | For audio output |
| Sample media files | - | MP4/H.264, MP3, WAV, etc. |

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
m2-official-media/                    # Demo project root (GitHub repository)
├── README.md                         # English documentation
├── README_zh.md                      # Chinese documentation
├── Quectel_PI_M2_Buildroot_Media.md  # This development guide
├── release/
│   └── qpi_m2_media_update.img       # Prebuilt full firmware image
└── external/                         # Buildroot external tree (BR2_EXTERNAL points here)
    ├── external.desc                 # Tree name QPIMEDIA and description
    ├── external.mk                   # Includes package/*/*.mk
    ├── Config.in                     # menuconfig entry
    ├── configs/
    │   └── qpi_media.config          # Config fragment: BR2_PACKAGE_QPI_MEDIA=y
    └── package/qpi-media/
        ├── Config.in                 # Package option definition
        ├── qpi-media.mk              # Build/install rules (installs to /opt/qpi-demo/qpi-media)
        └── src/
            ├── qpi-media             # Demo script (GStreamer command wrapper)
            └── LICENSE               # MIT license
```

## Quick Start

### Build the Firmware

```bash
cd RK3576_Linux6.1_BL01_v1.2.0/buildroot

# 1) Load the M2 defconfig and attach this external tree
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-media/external \
     rockchip_rk3576_quectel_pi_m2_defconfig

# 2) Enable qpi-media
#    menuconfig -> "Quectel Pi M2 Media demo" -> qpi-media -> y
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-media/external \
     menuconfig

# 3) Build the rootfs
make O=output/rockchip_rk3576_quectel_pi_m2 \
     BR2_EXTERNAL=/path/to/m2-official-media/external

# 4) Pack the full firmware and copy it to the demo's release/ directory
#    (this is how the images under release/ are produced)
cd ..
./build.sh updateimg
mkdir -p /path/to/m2-official-media/release
cp output/firmware/update.img \
   /path/to/m2-official-media/release/qpi_m2_media_update.img
```

The firmware is written to `output/firmware/update.img` and copied to `release/qpi_m2_media_update.img`.

> Note: `./build.sh` without a sub-command re-applies the defconfig and clears the external package symbol selected in menuconfig. Build with `make` first, then pack with `./build.sh updateimg`.

### Flash

Transfer `release/qpi_m2_media_update.img` to a Windows PC (scp, USB drive or shared folder), then flash it with the official tool shipped in the SDK (`tools/windows/RKDevTool`). Put the board into Maskrom/Loader mode, open RKDevTool, select `release/qpi_m2_media_update.img` as the firmware file, and start flashing. The board reboots into the new system automatically.

## Usage

```bash
/opt/qpi-demo/qpi-media <command> [args]
```

| Command | Description |
| --- | --- |
| `info` | List ALSA sound cards and DRM display connectors |
| `test` | Play a 5 s test pattern and a 3 s 440 Hz tone |
| `play <file>` | Play an audio/video file (auto-detected) |
| `audio <file>` | Play audio only |
| `video <file>` | Play video (and its audio track) |
| `stop` | Stop the running `gst-launch-1.0` playback |

### Examples

```bash
# Check what audio/video devices are available
/opt/qpi-demo/qpi-media info

# Verify the pipeline without any media file
/opt/qpi-demo/qpi-media test

# Play a 1080p H.264 MP4
/opt/qpi-demo/qpi-media play /data/sample.mp4

# Play background music only
/opt/qpi-demo/qpi-media audio /data/music.mp3

# Stop playback
/opt/qpi-demo/qpi-media stop
```

## Implementation Notes

- The script sources `/etc/profile.d/gst.sh` (shipped by the SDK) so the Rockchip GStreamer plugin path is set.
- **Video sink selection**: if `$WAYLAND_DISPLAY` is set, or a Wayland socket exists under `${XDG_RUNTIME_DIR:-/run/xdg}`, `waylandsink` is used; otherwise `kmssink` drives the display directly. This means the demo works both on the base console image and on a Weston image.
- **Audio sink selection**: `pulsesink` when `/run/pulse/native` exists or `pulseaudio` is running, otherwise `alsasink`.
- Playback uses `playbin`, so containers/codecs are chosen automatically by the installed GStreamer plugins and MPP.
- `stop` kills the `gst-launch-1.0` process, which is handy when a file loops or the terminal is detached.

## FAQ

### "no element gst-launch-1.0" or "playbin not found"

The GStreamer tools or base plugins are not in the image. Enable `BR2_PACKAGE_GST1_PLUGINS_BASE` (and `BR2_PACKAGE_GSTREAMER1`) in menuconfig and rebuild.

### Video does not appear but audio plays

- Without Weston, `kmssink` needs an active DRM connector. Run `qpi-media info` and check that the HDMI connector is `connected`.
- With Weston running, make sure `WAYLAND_DISPLAY` is exported in the terminal that runs the demo.

### Audio goes to the wrong device

Check `qpi-media info` for the card list. Use `alsamixer` to select/unmute the ES8389 output, or set the default sink with PulseAudio (`pactl set-default-sink ...`).

### Playback is slow / CPU usage is high

Make sure the Rockchip MPP plugins are installed; otherwise the file is decoded in software. Also verify the file uses a supported codec (H.264/H.265 are hardware-decoded).

### A file plays but exits immediately

The container/codec may be unsupported by the installed plugins. Try an MP4/H.264 file first to validate the pipeline.

## Support

Please post technical questions on the Quectel official forum; issues and pull requests are also welcome.
