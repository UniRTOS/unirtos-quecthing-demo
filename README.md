# UniRTOS QuecThing Demo

English | [中文](README.zh.md)

Connect an EG800ZCN_LG QuecDuino board to QuecThing and report simulated temperature, humidity and light alongside NMEA data from the onboard GNSS receiver. The application uses the separate [QuecThing component](https://github.com/UniRTOS/unirtos-quecthing).

## Build on Windows

Install Git, Python, the UniRTOS CLI and the EC718 toolchain. Use a data-enabled SIM for cloud access and connect a GNSS antenna for positioning.

Open PowerShell in a parent directory for both repositories. Clone them side by side and run the setup script once from the demo. It installs the project's SDK and registers the sibling component for the CLI.

```powershell
git clone https://github.com/UniRTOS/unirtos-quecthing.git
git clone https://github.com/UniRTOS/unirtos-quecthing-demo.git
cd unirtos-quecthing-demo
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\prepare.ps1
unirtos-cli env-setup
```

To connect to your product, copy the configuration template once and open your local copy.

```powershell
if (!(Test-Path .\qth_product_config.local.h)) {
    Copy-Item .\qth_product_config.example.h .\qth_product_config.local.h
}
notepad .\qth_product_config.local.h
```

Set `QIOT_MQTT_PRODUCT_KEY` and `QIOT_MQTT_PRODUCT_SECRET` for your product. Git ignores this file. The China endpoint defaults to `mqtts://iot-south.quectelcn.com:8883`. If your product uses another endpoint, set `QIOT_MQTT_REGISTER_URL` in the same file.

Build from the demo directory. Run this command again after changing your local configuration.

```powershell
unirtos-cli build
```

Load `qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg` in QFlash. Keep the accompanying download files in the same directory.

## Verify on the board

- In the QuecThing console, check that the device appears online under your product. The board logs `cloud state=8` after subscription succeeds.
- Use [the sensor model](model/pico_sim_sensor.tsl.template.json) for the demo properties. By default the app reports every 120 seconds. Check the sample sequence and the new readings on the device properties page.
- GNSS uses actual receiver data. A report marked `NO_FIX` means the receiver has not acquired a position yet. For optional GNSS model properties, match [the GNSS model](model/quecaudio_gnss.tsl.template.json) and enable `QTH_DEMO_GNSS_PROPERTIES`.

## Repository layout

| Path | Purpose |
| --- | --- |
| `env_config.json` | CLI build target and dependencies. |
| `quecthing_demo.c`, `sensor_sim.c` | Cloud events, reporting and simulated sensor readings. |
| `boards/quecaudio/` | GNSS startup, NMEA processing and the D2 cellular indicator. |
| `model/` | Cloud property templates. |
| `menuconfig/`, `cmake/`, `tools/` | SDK configuration, board build rules and project setup. |
