# UniRTOS QuecThing Demo

English | [中文](README.zh.md)

Connect an EG800ZCN_LG QuecDuino board to QuecThing and report simulated temperature, humidity and light, plus onboard GNSS data.

## Build on Windows

Install Git, Python, UniRTOS CLI and the EC718 toolchain. For board testing, insert a data-enabled SIM and connect the LTE and GNSS antennas.

### 1. Get the demo and prepare the environment

Open PowerShell in the directory where you want to store the project and run:

```powershell
unirtos-cli new -r unirtos-quecthing-demo -v 0.1.0
cd unirtos-quecthing-demo-0.1.0
unirtos-cli env-setup
```

The CLI downloads the SDK and QuecThing component according to `env_config.json` in the demo root. If you have already cloned this demo with Git, run `unirtos-cli env-setup` from the demo directory.

### 2. Configure your product

Open [qth_product_config.h](qth_product_config.h) in the demo root. Fill in `QIOT_MQTT_PRODUCT_KEY` and `QIOT_MQTT_PRODUCT_SECRET` with your product credentials. The China endpoint is preset.

If `qth_product_config.local.h` already exists, edit its credentials instead. Keep product credentials out of Git commits.

For a new test product, set `profile.productKey` in [model/eg800z_sensor.json](model/eg800z_sensor.json), then import and publish it in the product's function definitions.

### 3. Build

Run from the demo directory:

```powershell
unirtos-cli build
```

Run this command again after editing application code or product credentials. If a project update changes the SDK or component version, run `unirtos-cli env-setup`, followed by `unirtos-cli clean` and `unirtos-cli build`.

### 4. Flash and verify

Select the following firmware in QFlash. Its companion download files are in the same directory:

```text
qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg
```

- Check that the device is online in the cloud platform.
- Check the simulated readings and sample sequence in the device properties. The default reporting interval is 120 seconds.
- Check GNSS reports in the device data log. `NO_FIX` means that the receiver has not obtained a position fix.
