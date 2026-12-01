# UniRTOS QuecThing Demo

English | [中文](README.zh.md)

## Introduction

This example connects an EG800ZCN_LG QuecDuino board to the Quectel IoT platform over 4G. It demonstrates property reports, cloud control and GNSS location reports.

![EG800ZCN_LG QuecDuino board and antenna connections](media/hardware.jpg)

- **Property reports:** Send simulated temperature, humidity, illuminance and a sample sequence every 120 seconds.
- **Cloud control:** Change the reporting interval or enable and disable periodic reports from the platform.
- **Location reports:** Collect real positioning data from the onboard GNSS receiver and send it through the platform's location channel.

Temperature, humidity and illuminance are simulated in software; external sensors are not required. See the [UniRTOS Documentation Center](https://www.quectel.com.cn/unirtos/docs?docs_page=index.html) for platform development guidance.

## Preparation

Prepare an EG800ZCN_LG QuecDuino board, a data-enabled SIM, LTE and GNSS antennas, a Windows PC and a USB Type-C cable.

Insert the SIM with the power off and connect the antennas according to the board labels. USB supplies power and supports flashing and local debugging; cloud traffic uses the SIM's 4G connection. Place the GNSS antenna outdoors or near a window with a clear view of the sky for positioning tests.

Follow the [UniRTOS Quick Start](https://www.quectel.com.cn/unirtos/docs?docs_page=%E5%BF%AB%E9%80%9F%E4%B8%8A%E6%89%8B/%E5%BF%AB%E9%80%9F%E4%B8%8A%E6%89%8B.html) to install Git, Python, UniRTOS CLI, the EC718 toolchain, USB drivers, QFlash and EPAT.

## Get the project

Open PowerShell in the directory where you want to store the project and run:

```powershell
unirtos-cli new -r unirtos-quecthing-demo -v 0.1.0
cd unirtos-quecthing-demo-0.1.0
unirtos-cli env-setup
```

`new -r` downloads the example, and `-v 0.1.0` selects its version. `env-setup` downloads the SDK and QuecThing component declared in [env_config.json](env_config.json). If you have already cloned this project with Git, run `unirtos-cli env-setup` from the demo directory.

Dependencies are stored under `C:\Users\<username>\.unirtos` by default. After initialization, open the generated `.code-workspace` file in the demo directory to browse the application, SDK and component sources in VS Code.

## Configure the product

1. Sign in to the [Quectel IoT Developer Center](https://iot.quectelcn.com/) and create a test product. Select a standalone device, cellular connectivity and the thing model data format. Obtain its Product Key and Product Secret.
2. Open [config/quecthing_config.h](config/quecthing_config.h), replace the empty strings in the following macros with this product's credentials and save the file. The endpoint defaults to the China region.

   ```c
   #define QIOT_MQTT_PRODUCT_KEY "YOUR_PRODUCT_KEY"
   #define QIOT_MQTT_PRODUCT_SECRET "YOUR_PRODUCT_SECRET"
   ```

3. Open [config/eg800z_sensor.json](config/eg800z_sensor.json) and replace the `profile.productKey` placeholder with the same Product Key. Import and publish the file in the product's function definitions. Verify the seven custom properties: temperature, humidity, illuminance, sample sequence, reporting interval, reporting enable and simulated-data flag.

Product credentials, PDP, the default reporting interval and the GNSS property switch are configured in `config/quecthing_config.h`.

To reuse an existing `qth_product_config.local.h`, move it into `config` and rename it to `quecthing_config.local.h`. Its macros take precedence, and Git ignores the file. Restore credentials and Product Key placeholders to their repository defaults before committing the public configuration or model.

## Build firmware

Run from the demo directory:

```powershell
unirtos-cli build
```

The project already targets `EG800ZCN_LG`. A successful build generates:

```text
qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg
```

Run `build` again after editing application code or credentials. After changing the SDK or component version, run `unirtos-cli env-setup`, `unirtos-cli clean` and `unirtos-cli build` in that order.

## Flash and verify

1. Connect the board to the PC by USB and confirm that the Quectel USB ports appear in Device Manager.
2. In QFlash, select **Load FW Files**, choose the generated `at_command.hbinpkg`, and follow the tool prompts to select the port and complete flashing. Keep its companion download files in the same directory.
3. Restart the board. Confirm that the device is online in the platform's device operations page and that the sample sequence and report time continue to update in device properties.
4. To test cloud control, set `reportInterval` to `30` and observe subsequent reports. Set `reportEnable` to `false` to stop periodic reports. Restore the values to `120` and `true` after testing.

For board logs, load `DBG/comdb.txt` from the same firmware directory in EPAT and search for `[qth-demo]`. `cloud state=8` indicates that the connection is ready for data. `NO_FIX` means the GNSS receiver has not obtained a valid position; check the antenna and satellite reception before checking the cloud map.

## Project layout

```text
unirtos-quecthing-demo-0.1.0/
├─ config/
│  ├─ quecthing_config.h             # Product credentials and runtime configuration
│  ├─ eg800z_sensor.json             # Default seven-property cloud model
│  └─ quecaudio_gnss.tsl.template.json # Optional GNSS property model
├─ src/
│  ├─ quecthing_app.c                # Task entry, connection, reports and downlink handling
│  ├─ quecthing_settings.c/.h         # Assemble runtime settings from configuration
│  └─ sensor_sim.c/.h                # Simulated sensor samples
├─ boards/quecaudio/                 # Onboard GNSS and network indicator
├─ cmake/                            # Board build configuration
├─ menuconfig/                       # Feature configuration
├─ media/                            # Documentation images
├─ tools/                            # Build-time utilities
├─ CMakeLists.txt                    # Application sources and component linkage
├─ env_config.json                  # CLI target, version and dependencies
└─ LICENSE.txt
```

The CLI downloads the QuecThing component to `C:\Users\<username>\.unirtos\libraries\unirtos-quecthing\v0.1.0`. Its API declarations are in `include/Ql_iotApi.h`.

## License

This demo is licensed under the Apache License 2.0; see [LICENSE.txt](LICENSE.txt). The SDK and QuecThing component remain subject to their respective license terms.
