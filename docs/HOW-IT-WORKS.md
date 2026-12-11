# How it works

Each section: the problem, then what I changed to fix it. File paths are in
`device/samsung/exynos9810-common/` unless written otherwise.

---

## Android TV instead of the phone interface

**Problem.** LineageOS for the Note 9 is built as a phone. A TV needs the Android TV interface: big tiles,
everything usable with a remote.

**Fix.** The build uses LineageOS's Android TV product instead of the phone one. I also turned off a LineageOS TV
setting that forces a 1920x1080 screen size: on the Note 9's tall portrait screen it squeezed the interface into
a thin band. The screen size is set by `configs/display_settings.xml` instead.

The phone's screen is portrait, but a TV is landscape. So the build starts with auto-rotate off and the screen
turned sideways. These are only the starting values for a fresh install, so they also come back after a factory
reset.

Files: `device/samsung/crownlte/lineage_crownlte.mk`, `configs/display_settings.xml`,
`overlay/frameworks/base/packages/SettingsProvider/res/values/defaults.xml`.

---

## Picture on the TV

**Problem.** The Note 9 sends video out of its USB-C port as DisplayPort. A USB-C → HDMI cable converts it for the
TV. Left alone, the phone picks a resolution on its own, which wasn't always a good one.

**Fix.** At boot the output is set to 1920x1080 at 60 Hz, through a setting in Samsung's DisplayPort driver.

**Problem 2.** DisplayPort over USB-C can use up to 4 data lanes. With a plain USB-C → DP cable that had one bad
lane, there was no picture at all and the phone screen stayed on: the driver kept failing to set up the link and
never tried with fewer lanes.

**Fix.** At boot the driver is also told to use 2 lanes at 2.7 Gb/s each. That's enough for 1080p60, which is
what a USB hub with video gives anyway. The catch: no 4K60, even with a good cable.

File: `configs/init/init.samsungexynos9810.rc`.

---

## The phone screen turns off by itself: `panel_offd`

**Problem.** With the TV connected, the phone's own screen stays on, showing the same picture. That wastes power
and wears the screen. And every time Android wakes up, it turns the phone screen back on.

**Fix.** `panel_offd` is a small deamon we made that runs in the background. It watches two things:

- is the TV cable plugged in?
- is Android awake or asleep?

When the TV is plugged in and Android is awake, it turns the phone screen off. When you unplug the TV, it turns the
phone screen back on. It doesn't check in a loop: it sleeps until the system tells it something changed, so it
uses no battery.

Files: `panel_offd/` (deamon), `sepolicy/vendor/panel_offd.te` (its security permissions).

---

## The TV goes to standby, also `panel_offd`

**Problem.** When you put the box to sleep with the remote, Android turns off the phone screen but **keeps sending a
black picture to the TV**. The TV still sees a signal, so it never goes to standby. TVs can be told to sleep
through HDMI-CEC, but the phone's DisplayPort output doesn't have it.

**Fix.** DisplayPort has its own "go to sleep" message for the screen. Samsung's driver has a hidden switch that
sends it. `panel_offd` uses it:

- box goes to sleep → tells the TV/monitor to sleep → it goes to standby,
- box wakes up → tells it to wake up → the picture comes back.

(I first tried simply cutting the video output. The TV did go to standby, but the picture never came back on
wake without unplugging the cable. The sleep message doesn't have that problem.)

Same files as above.

**DisplayPort monitors (kernel patch).** With a plain USB-C → DisplayPort cable, the sleep message alone wasn't
enough. The phone kept sending a black picture after it, so the monitor stayed on with a black screen. Once the
picture stops, the monitor goes to standby, but first it unplugs and replugs itself once ("HPD" signal). The stock
driver treats that as a new monitor: it turns the link back on and wakes the monitor, the box sends the sleep message
again, and it loops. The patch in the DisplayPort driver (`displayport_drv.c`):

- box goes to sleep → sleep message, then stop the picture,
- while asleep → if the monitor replugs itself, only note it,
- box wakes up → if it replugged, do the normal plug now; if not, wake it as before and restart the picture.

File: `patches/kernel_samsung_exynos9810.patch`.

---

## Sound on the TV

**Problem.** The sound goes out through the same DisplayPort connection, as a separate Samsung audio device.
Android didn't know that device existed, so the sound stayed on the phone speaker.

**Fix.**

- The audio configuration declares that device as "HDMI Out".
- Android's code that detects plugged-in audio devices (`WiredAccessoryManager`) now also listens to Samsung's
  "TV connected / disconnected" signal for that device.

Result: plug the TV and the sound moves to it, unplug and it comes back to the phone speaker.

Files: `configs/audio/`, `system.prop`, and in `frameworks/base`: `services/core/java/com/android/server/WiredAccessoryManager.java`.

---

## The Samsung remote: `remote_keyd`

**Problem.** The Samsung Smart Control 2016 is a Bluetooth TV remote made for Samsung TVs. It connects to the
phone, but its buttons send a Samsung-specific message that Android doesn't understand, so nothing happens when
you press them.

**Fix.** `remote_keyd` is a second small deamon we made. It reads the remote's raw messages, works out which
button is pressed and when it's released, and passes them to Android as normal remote buttons (arrows, OK, Back,
Home, volume, play/pause…).

Files: `remote_keyd/` (deamon and its button map), `sepolicy/vendor/remote_keyd.te`, `configs/init/ueventd.rc`.

---

## The remote reconnects after a reboot

**Problem.** After every reboot the remote stopped working and had to be paired again. For privacy, Android
connects to Bluetooth devices from a random address that changes every time Bluetooth starts. This old remote
only accepts the exact address it was paired with, so after a reboot it ignored the phone.

**Fix.** The build turns that Bluetooth privacy feature off, so the phone always uses its real address and the
remote recognises it.

File: `system.prop`.

---

## Smooth YouTube

**Problem.** YouTube picks the AV1 video format when the device says it can play it. The Note 9 can only decode
AV1 in software, which used more than a full processor core and wasn't smooth.

**Fix.** The AV1 decoder is removed from the list of available decoders. YouTube then uses VP9, which the
Note 9's chip decodes in hardware.

File: `configs/media_codecs_c2.xml`.

---

## Security keys service

Samsung's security key service (keymaster) is started with the same user and permissions as on Samsung's own
software. I changed this while trying to get HD streaming (Widevine L1) working, that didn't succeed, but the
change does no harm and the build was tested with it, so it stays.

File: `configs/init/init.keymaster-override.rc`.

---

## adb over Wi-Fi from boot

**Problem.** Once the TV cable is in, the USB port is taken, and adb over Wi-Fi switched itself off at every
reboot.

**Fix.** The build turns adb over Wi-Fi on at boot (port 5555). A new PC still has to be accepted on the TV
the first time.

File: `system.prop`.

---

## Small fix: volume icons

The Android TV volume popup was missing an icon size for a portrait screen. Added a default.

File: `frameworks/base/packages/SystemUI/res/values-television/dimens.xml`.
