# Aircon Remote

Switch an aircon on and off from your phone, from anywhere, using an Arduino UNO R4 WiFi with an IR LED.

## Setup video

A 4-minute walkthrough of the whole setup, from parts and wiring to the first test: [docs/setup-guide.mp4](docs/setup-guide.mp4)

## iPhone unlock code

The iPhone version needs a one-time unlock code. To get one, email **[jchamman2014@icloud.com](mailto:jchamman2014@icloud.com?subject=Aircon%20unlock%20code)**.

## Apps

- **Android:** download `AirconRemote.apk` from **Releases** (built automatically by the *Build Android app* workflow).
- **iPhone and Windows:** open https://jeanclaudehamman-ops.github.io/AirconRemote/ and add it to the Home Screen (iPhone) or install it from the browser (Windows).
- **Code Maker (owner only):** https://jeanclaudehamman-ops.github.io/AirconRemote/admin/ makes iPhone unlock codes and can lock, unlock or stop iPhones.

## Arduino

Libraries (Arduino IDE > Library Manager): **IRremote** by Armin Joachimsmeyer and **ArduinoMqttClient** by Arduino.

### 1. Read your remote's codes: `arduino/get_aircon_codes/get_aircon_codes.ino`

Upload it, open the Serial Monitor at 115200 baud and press ON and OFF on the aircon remote.

![IR receiver wiring](arduino/wiring-reader.svg)

### 2. The aircon sender: `arduino/aircon_r4/aircon_r4.ino`

Before uploading, put your own secret topic in `SECRET_TOPIC` (the same one you type into the app) and your remote's codes in the box marked *PUT YOUR AIRCON REMOTE CODES IN HERE*. On first start, join the Wi-Fi **Aircon-Setup** on your phone and open http://192.168.4.1 to enter your home Wi-Fi.

![IR LED and button wiring](arduino/wiring-sender.svg)

## How it works

Phone app -> MQTT broker (broker.emqx.io) -> Arduino -> IR LED -> aircon.
The secret topic is entered in the app settings and in the Arduino sketch; it is not stored in this repository.

## Files

- `arduino/` Arduino sketches and wiring diagrams.
- `.github/workflows/build.yml` builds the Android app.
- `.github/workflows/pages.yml` publishes the iPhone/Windows web app and the Code Maker (run it from the Actions tab).
- `build.gradle`, `settings.gradle`, `gradle.properties` are used by the Android build.
