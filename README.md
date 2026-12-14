# Aircon Remote

Switch an aircon on and off from your phone, from anywhere, using an Arduino UNO R4 WiFi with an IR LED.

## Apps

- **Android:** download `AirconRemote.apk` from **Releases** (built automatically by the *Build Android app* workflow).
- **iPhone and Windows:** open https://jeanclaudehamman-ops.github.io/AirconRemote/ and add it to the Home Screen (iPhone) or install it from the browser (Windows).
- **Code Maker (owner only):** https://jeanclaudehamman-ops.github.io/AirconRemote/admin/ makes iPhone unlock codes and can lock, unlock or stop iPhones.

## How it works

Phone app -> MQTT broker (broker.emqx.io) -> Arduino -> IR LED -> aircon.
The secret topic is entered in the app settings and in the Arduino sketch; it is not stored in this repository.

## Files

- `.github/workflows/build.yml` builds the Android app.
- `.github/workflows/pages.yml` publishes the iPhone/Windows web app and the Code Maker (run it from the Actions tab).
- `build.gradle`, `settings.gradle`, `gradle.properties` are used by the Android build.
