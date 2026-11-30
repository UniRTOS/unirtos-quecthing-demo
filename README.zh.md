# UniRTOS QuecThing Demo

中文 | [English](README.md)

本示例在 EG800ZCN_LG QuecDuino 开发板上接入移远物联网平台，周期上报模拟温度、湿度、光照以及板载 GNSS 接收机输出的 NMEA 数据。应用通过独立的 [QuecThing 组件](https://github.com/UniRTOS/unirtos-quecthing) 调用云端接口。

## 产品配置

打开 Demo 根目录的 [qth_product_config.h](qth_product_config.h)，在 `QIOT_MQTT_PRODUCT_KEY` 和 `QIOT_MQTT_PRODUCT_SECRET` 的双引号里填入云平台产品的 Product Key 和 Product Secret，保存后编译。中国区接入地址已预设。

此文件受 Git 跟踪，提交代码时请保留空值。已有的 `qth_product_config.local.h` 配置仍会优先生效。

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

在 Demo 目录执行以下命令。以后修改业务代码或产品配置，重新执行这一条即可。

```powershell
unirtos-cli build
```

在 QFlash 中选择 `qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg` 烧录，配套下载文件保存在同一目录。

## 上板验证

- 在云平台的「设备运维」中确认设备属于你的产品，并显示在线。订阅成功后，板端日志会出现 `cloud state=8`。
- 新建测试产品时，打开 [eg800z_sensor.json](model/eg800z_sensor.json)，将 `profile.productKey` 填为该产品的 Product Key，在云平台的「功能定义」中导入并发布。已有相同七项属性的产品可跳过导入。默认每 120 秒上报一次，可在「设备属性」查看采样序号和新的温湿度、光照读数。
- GNSS 上报使用接收机的实际输出。日志显示 `NO_FIX` 表示接收机尚未定位。需要额外的 GNSS 物模型属性时，先匹配 [GNSS 属性模板](model/quecaudio_gnss.tsl.template.json)，再打开 `QTH_DEMO_GNSS_PROPERTIES`。

## 目录说明

| 路径 | 用途 |
| --- | --- |
| `env_config.json` | 声明 CLI 构建目标和依赖。 |
| `quecthing_demo.c`、`sensor_sim.c` | 处理云端事件、数据上报和模拟传感器采样。 |
| `boards/quecaudio/` | 启动 GNSS、处理 NMEA，并控制 D2 蜂窝网络指示灯。 |
| `model/` | 提供云端物模型模板。 |
| `menuconfig/`、`cmake/`、`tools/` | 存放 SDK 配置、板级构建规则和工程准备脚本。 |
