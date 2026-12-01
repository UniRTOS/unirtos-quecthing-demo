# UniRTOS QuecThing Demo

中文 | [English](README.md)

在 EG800ZCN_LG QuecDuino 开发板上接入移远物联网平台，上报模拟温度、湿度、光照和板载 GNSS 数据。

## 在 Windows 上编译

准备 Git、Python、UniRTOS CLI 和 EC718 工具链。上板时插入能上网的 SIM 卡并连接 LTE、GNSS 天线。

### 1. 获取 Demo 并准备环境

在存放工程的文件夹打开 PowerShell，执行：

```powershell
unirtos-cli new -r unirtos-quecthing-demo -v 0.1.0
cd unirtos-quecthing-demo-0.1.0
unirtos-cli env-setup
```

CLI 根据 Demo 根目录的 `env_config.json` 自动下载 SDK 和 QuecThing 组件。已经通过 Git 下载本工程的用户，在 Demo 目录执行 `unirtos-cli env-setup` 即可。

### 2. 配置产品

打开 Demo 根目录的 [qth_product_config.h](qth_product_config.h)，填写产品的 `QIOT_MQTT_PRODUCT_KEY` 和 `QIOT_MQTT_PRODUCT_SECRET`。中国区接入地址已预设。

如果目录中已有 `qth_product_config.local.h`，在该文件中填写产品信息。提交 Git 时请保留产品密钥为空。

新建测试产品时，填写 [model/eg800z_sensor.json](model/eg800z_sensor.json) 中的 `profile.productKey`，然后在产品的「功能定义」中导入并发布。

### 3. 编译

在 Demo 目录执行：

```powershell
unirtos-cli build
```

修改业务代码或产品信息后，重新执行此命令。如果更新工程后修改了 SDK 或组件版本，先重新执行 `unirtos-cli env-setup`，再执行 `unirtos-cli clean` 和 `unirtos-cli build`。

### 4. 烧录与验证

在 QFlash 中选择以下固件，配套下载文件保存在同一目录：

```text
qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg
```

- 在云平台「设备运维」中确认设备在线。
- 在「设备属性」中查看温度、湿度、光照和采样序号更新，默认每 120 秒上报一次。
- 在设备数据日志中查看 GNSS 上报。`NO_FIX` 表示接收机尚未定位。
