# Galaxy Note 9 → Android TV box

I turned my old Samsung Galaxy Note 9 into an Android TV box. It runs my own build of LineageOS 20
(Android 13) with the Android TV interface, plugged into a TV or monitor with a single USB-C cable.

![The Note 9 running Android TV on a monitor, phone screen off, Samsung remote on the desk](docs/images/setup.jpg)

This repo has everything needed to rebuild the same image from scratch and flash it.

## What works

- **TV picture over USB-C.** A USB-C → HDMI cable (or a USB-C hub) is all you need. Output is 1080p at 60 Hz.
- **The phone screen turns itself off** while the TV is connected, and comes back when you unplug.
- **Sound on the TV**, and back on the phone speaker when unplugged.
- **Samsung TV remote** (Smart Control 2016, Bluetooth) works like a normal remote, and reconnects after reboots.
- **The TV / monitor goes to standby** when you put the box to sleep with the remote.
- **Google Play Store** (with the MindTheGapps package, see [docs/FLASH.md](docs/FLASH.md)).
- **YouTube** smooth, using the phone's hardware video decoder.
- **adb over Wi-Fi** from boot, since the USB port is taken by the cable.

## What doesn't

- **No HD on Netflix / Prime Video.** Those apps need Widevine L1, which Samsung only allows on its own signed
  software. On this build Netflix plays at 540p and Prime in SD. See [docs/KNOWN-ISSUES.md](docs/KNOWN-ISSUES.md).

## How to use this repo

1. **Build** the image: [docs/BUILD.md](docs/BUILD.md)
2. **Flash** it on the phone: [docs/FLASH.md](docs/FLASH.md)
3. **How it works**, piece by piece: [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md)

## What's in here

| Folder      | Content                                                                                           |
| ----------- | ------------------------------------------------------------------------------------------------- |
| `patches/`  | My changes to existing LineageOS files, one patch per project                                     |
| `tree/`     | New files I added (two new deamons `panel_offd` and `remote_keyd`, their security rules, configs) |
| `manifest/` | The exact list of source code versions my build used                                              |
| `scripts/`  | Download the source, apply the changes, build                                                     |
| `docker/`   | The build environment                                                                             |
| `docs/`     | Build, flash, how it works, known issues                                                          |

No Samsung files are included. The closed Samsung drivers come from the public
[TheMuppets](https://github.com/TheMuppets) repositories, downloaded automatically with the source.

## My setup

- Phone: Galaxy Note 9 SM-N960F (Exynos), bootloader unlocked.
- Screen: a 4K monitor over a USB-C → HDMI cable, running at 1080p60.
- Remote: Samsung Smart Control 2016.

Personal project, not affiliated with LineageOS or Samsung.
