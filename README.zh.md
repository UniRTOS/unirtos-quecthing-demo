# UniRTOS QuecThing Demo

中文 | [English](README.md)

本示例在 EG800ZCN_LG QuecDuino 开发板上接入移远物联网平台，周期上报模拟温度、湿度、光照以及板载 GNSS 接收机输出的 NMEA 数据。应用通过独立的 [QuecThing 组件](https://github.com/UniRTOS/unirtos-quecthing) 调用云端接口。

## 在 Windows 上编译

准备 Git、Python、UniRTOS CLI 和 EC718 工具链。上板连云需要能上网的 SIM 卡，实测定位需要接好 GNSS 天线。

在用于存放两个仓库的父目录打开 PowerShell，执行以下命令。首次运行准备脚本时，它会安装工程使用的 SDK，并把同级组件登记给 CLI。

```powershell
git clone https://github.com/UniRTOS/unirtos-quecthing.git
git clone https://github.com/UniRTOS/unirtos-quecthing-demo.git
cd unirtos-quecthing-demo
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\prepare.ps1
unirtos-cli env-setup
```

首次连云时，复制配置模板并打开本地配置文件。已有的配置会保留。

```powershell
if (!(Test-Path .\qth_product_config.local.h)) {
    Copy-Item .\qth_product_config.example.h .\qth_product_config.local.h
}
notepad .\qth_product_config.local.h
```

填写自己产品的 `QIOT_MQTT_PRODUCT_KEY` 和 `QIOT_MQTT_PRODUCT_SECRET`。Git 会忽略这份本地配置。中国区默认使用 `mqtts://iot-south.quectelcn.com:8883`。产品使用其他接入点时，可以在同一文件设置 `QIOT_MQTT_REGISTER_URL`。

在 Demo 目录执行以下命令。以后修改业务代码或产品配置，重新执行这一条即可。

```powershell
unirtos-cli build
```

在 QFlash 中选择 `qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg` 烧录，配套下载文件保存在同一目录。

## 上板验证

- 在云平台的「设备运维」中确认设备属于你的产品，并显示在线。订阅成功后，板端日志会出现 `cloud state=8`。
- 按[模拟传感器物模型](model/pico_sim_sensor.tsl.template.json)配置属性。默认每 120 秒上报一次，可在「设备属性」查看采样序号和新的温湿度、光照读数。
- GNSS 上报使用接收机的实际输出。日志显示 `NO_FIX` 表示接收机尚未定位。需要额外的 GNSS 物模型属性时，先匹配 [GNSS 属性模板](model/quecaudio_gnss.tsl.template.json)，再打开 `QTH_DEMO_GNSS_PROPERTIES`。

## 目录说明

| 路径 | 用途 |
| --- | --- |
| `env_config.json` | 声明 CLI 构建目标和依赖。 |
| `quecthing_demo.c`、`sensor_sim.c` | 处理云端事件、数据上报和模拟传感器采样。 |
| `boards/quecaudio/` | 启动 GNSS、处理 NMEA，并控制 D2 蜂窝网络指示灯。 |
| `model/` | 提供云端物模型模板。 |
| `menuconfig/`、`cmake/`、`tools/` | 存放 SDK 配置、板级构建规则和工程准备脚本。 |
