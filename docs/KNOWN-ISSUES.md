# Known issues

## No HD on Netflix, Prime Video and similar apps

These apps protect their HD streams with **Widevine L1**, which runs in a secure part of the phone's chip.
On the Note 9, that secure part only agrees to decrypt video when the phone runs Samsung's own signed software.
On this custom build the apps fall back to **Widevine L3**:
- Netflix plays at 540p,
- Prime Video plays in SD. For HD titles it may first show an "HDMI connection" error; retrying plays it at
  lower quality. Setting Prime's streaming quality to SD avoids the error.

This can't be fixed inside a custom build. YouTube is not affected.

## VLC: no seek bar, OK only pauses

VLC sees the TV as a second screen: it plays the video there and keeps its controls on the phone screen (off, in the
case). The remote works, you just can't see the controls. Fix: in VLC, turn on **Clone mode** (Settings → Video), or
over adb as root:

```
adb shell am force-stop org.videolan.vlc
adb shell sed -i 's|</map>|<boolean name="enable_clone_mode" value="true" />\n</map>|' \
  /data/data/org.videolan.vlc/shared_prefs/org.videolan.vlc_preferences.xml
```
