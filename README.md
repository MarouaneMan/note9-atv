# Galaxy Note 9 → Android TV box

I turned my old Samsung Galaxy Note 9 into an Android TV box. It runs my own build of LineageOS 20
(Android 13) with the Android TV interface. Video goes to a TV or monitor over USB-C, and the battery is replaced
by a USB-C charger, all in a 3D-printed case.

![The finished box: the phone inside a black 3D-printed case, power and video cables plugged in at the back](docs/case.jpeg)

![The Note 9 running Android TV on a monitor, phone screen off, Samsung remote on the desk](docs/images/setup.jpg)

This repo has everything needed to rebuild the same image from scratch and flash it, plus the battery mod and the case.

## What works

- **TV picture over USB-C.** A USB-C → HDMI or USB-C → DisplayPort cable is all you need.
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
| `tree/`     | New files I added (two new daemons `panel_offd` and `remote_keyd`, their security rules, configs) |
| `manifest/` | The exact list of source code versions my build used                                              |
| `scripts/`  | Download the source, apply the changes, build                                                     |
| `docker/`   | The build environment                                                                             |
| `docs/`     | Build, flash, how it works, known issues                                                          |
| `case/`     | The 3D-printed case, as a Bambu Studio 3MF                                                        |

No Samsung files are included. The closed Samsung drivers come from the public
[TheMuppets](https://github.com/TheMuppets) repositories, downloaded automatically with the source.

## Hardware

### Battery mod: running without a battery

A phone plugged in 24/7 with its battery inside ages the battery fast, and it can swell. So I removed the battery and
the phone now runs straight from a USB-C charger.

![The open phone: battery removed, the battery's own board kept and taped in the bay, a small step-down module and a USB-C PD trigger wired to it](docs/phone.jpeg)

```
USB-C charger ──► PD trigger (9 V) ──► step-down (4.2 V) ──► original battery board ──► phone
```

**The MOSFET bypass.** The battery's small board (kept, it has the connector to the phone) has a protection chip
with MOSFET switches on the – line. With the cell gone, the chip sees 0 V, thinks the battery is dead and opens the
switches, so the phone gets no power. A charger on the phone's port wakes it up, but it locks again after every power
cut. The fix: solder the step-down's – to the board's **P– joint** (where the flex cable is soldered, on the phone
side of the switches) instead of the old cell – tab. The + side has no switch and stays on the cell + tab. Now the
phone boots by itself every time.

**Safety.** The battery's protection is bypassed, so:

- Keep the step-down at 4.0–4.2 V, never above 4.35 V.
- Never plug a charger, or a hub with power passthrough, into the phone's USB-C port while the PD power is on: the
  phone tries to charge the step-down.
- Tape every bare joint (the frame is ground), and use a charger that really gives 9 V over PD.

### The case

The phone lies screen down in a 3D-printed box. The file is
[case/note9_case.3mf](case/note9_case.3mf), ready to open in Bambu Studio.

- **Three pieces:** the box (black, with a red frame around the power port and a yellow one around the video port),
  the snap-on lid with angled vent slots, and a separate power button.
- **Printed on** a Bambu Lab A1 in PETG, with 3 wall loops. Filament slots: 1 black, 2 red, 3 yellow.
- **The power button** goes into its hole from the inside, before the phone. The phone's own button pushes it back out.
- **A fin under the lid** holds the PD trigger against the wall, so it doesn't slide back when you plug the cable in.
- **The red port's position** assumes the PD trigger lies flat at the bottom-right of the battery bay, its USB-C
  against the bottom wall.

Personal project, not affiliated with LineageOS or Samsung.
