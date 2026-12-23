# Android app
Guided capture, room walk, upload to your computer. Built on the shell of [libx](https://github.com/TsukiNi22/libx).

```bash
android/fetch_arcore.sh                 # once: the ARCore library, from Google
build_apk.sh android/app.conf           # script of the libx shell
```

> [!WARNING]
> The APK needs the `AARS` key of the libx shell, missing from libx 0.6.

The room walk uses [Google Play Services for AR](https://play.google.com/store/apps/details?id=com.google.ar.core).
It falls under [Google's Privacy Policy](https://policies.google.com/privacy) and the [ARCore terms](https://developers.google.com/ar/develop/terms).

Without it, the photo modes work the same.
