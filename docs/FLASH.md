# Install it on the phone

## ⚠️ First: unlocking the bootloader is permanent

To install any custom system on the Note 9 you must **unlock the bootloader**. Read this before doing it:

- **It wipes the phone.** Everything on it is erased.
- **It blows the Knox fuse, forever.** Knox is Samsung's security chip feature. Unlocking burns a tiny fuse inside
  the processor that can never be reset, not by relocking, not by going back to Samsung's software, not by a
  repair shop. From then on, for the life of the phone:
  - Samsung Pay, Secure Folder and other Knox-based Samsung features stop working,
  - Samsung may refuse warranty repairs.
- **Streaming apps lose HD while you run a custom system.** Netflix, Prime Video and similar apps drop to SD.
  (Going back to Samsung's official software brings HD back; the Knox fuse doesn't affect that.)
- Some banking or payment apps may refuse to run on a custom system.

If that's fine for an old phone you're turning into a TV box, go ahead.

## What you need

- **Galaxy Note 9 SM-N960F** (the Exynos model; other models are different hardware).
- On your PC: `adb` (Android platform-tools) and `heimdall` (flashes Samsung phones over USB).
- From the build: `lineage-20.0-<date>-UNOFFICIAL-crownlte.zip` and `recovery.img`.
- **MindTheGapps** for Android TV (see below), if you want the Google Play Store.
- A USB cable for the install (the TV cable comes after).

### About MindTheGapps (Google Play Store)

LineageOS doesn't include Google's apps: it isn't allowed to ship them.

**MindTheGapps** is the package of Google apps the LineageOS team recommends. You install it once, right after the
system, before the first boot. Take the **Android 13 (13.0.0), arm64, ATV** version — ATV is the Android TV
edition, the normal one is made for phones. Download links: [wiki.lineageos.org/gapps](https://wiki.lineageos.org/gapps/).

## 1. Unlock the bootloader

1. On the phone's original Samsung system: Settings → About phone → Software information → tap **Build number** 7
   times. Then Settings → Developer options → turn on **OEM unlocking**.
2. Turn the phone off. Hold **Volume Down + Bixby** and plug in the USB cable. On the warning screen,
   **long-press Volume Up** to unlock. The phone wipes itself and restarts.

## 2. Install the recovery

The recovery is a small separate system used to install the main one.

1. Turn the phone off. Hold **Volume Down + Bixby** and plug in USB, then press **Volume Up** to continue
   (this is "download mode").
2. On the PC:
   ```bash
   heimdall flash --RECOVERY recovery.img --no-reboot
   ```
3. Go straight to the recovery: hold **Volume Down + Power** until the screen turns off, then immediately hold
   **Volume Up + Bixby + Power** until the LineageOS recovery appears.
   (If the phone boots Samsung's system instead, it replaces the recovery: redo this step.)

## 3. Install the system and Google apps

In the LineageOS recovery:

1. **Factory reset → Format data / factory reset**, confirm.
2. **Apply update → Apply from ADB**, then on the PC:
   ```bash
   adb sideload lineage-20.0-*-UNOFFICIAL-crownlte.zip
   ```
3. **Advanced → Reboot to recovery**, then **Apply update → Apply from ADB** again:
   ```bash
   adb sideload MindTheGapps-13.0.0-arm64-ATV-*.zip
   ```
   Say **Yes** to the signature warning (my build isn't signed by LineageOS).
4. **Reboot system now.** The first boot takes a few minutes.

## 4. First setup

1. Go through the Android TV setup on the phone screen (Wi-Fi, Google account). The screen is already sideways,
   ready for the TV.
2. Pair the remote: Settings → Remotes & accessories → Add accessory, then hold **Back + Play/Pause** on the
   remote for about 5 seconds.
3. Unplug the USB cable and connect the TV cable. The picture appears on the TV and the phone screen turns off.

From now on you can reach the box over Wi-Fi: `adb connect <phone-ip>:5555`. The first time, accept the prompt
on the TV.

## Updating later

When you build a new version, you don't need to wipe anything. With the phone on USB:

```bash
adb reboot sideload-auto-reboot
adb sideload lineage-20.0-*-UNOFFICIAL-crownlte.zip
```

The phone installs it and restarts by itself. Your apps and settings stay.
