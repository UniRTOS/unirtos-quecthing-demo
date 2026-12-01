# UniRTOS QuecThing Demo

English | [中文](README.zh.md)

Connect an EG800ZCN_LG QuecDuino board to QuecThing and report simulated temperature, humidity and light, plus onboard GNSS data.

## Build on Windows

Install Git, Python, UniRTOS CLI and the EC718 toolchain. Insert a data-enabled SIM and connect a GNSS antenna.

### 1. Download and prepare

Run in PowerShell.

```powershell
git clone https://github.com/UniRTOS/unirtos-quecthing.git
git clone https://github.com/UniRTOS/unirtos-quecthing-demo.git
cd unirtos-quecthing-demo
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\prepare.ps1
unirtos-cli env-setup
```

After updating either repository, run the preparation script and `unirtos-cli env-setup` again.

### 2. Configure your product

Open [qth_product_config.h](qth_product_config.h) in the demo root. Fill in `QIOT_MQTT_PRODUCT_KEY` and `QIOT_MQTT_PRODUCT_SECRET` with your product credentials. The China endpoint is preset.

If `qth_product_config.local.h` already exists, edit its credentials instead. Keep product credentials out of Git commits.

For a new test product, set `profile.productKey` in [model/eg800z_sensor.json](model/eg800z_sensor.json), then import and publish it in the product's function definitions.

### 3. Build

Run from the demo directory.

```powershell
unirtos-cli build
```

Run this command again after editing application code or product credentials.

### 4. Flash and verify

In QFlash, select the following firmware and keep its accompanying download files in the same directory.

```text
qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg
```

- Check that the device appears online in the QuecThing console.
- Check for updated temperature, humidity, light and sample sequence in the device properties. The default report interval is 120 seconds.
- Check GNSS data in the device data logs. `NO_FIX` indicates that the receiver has not acquired a position.
