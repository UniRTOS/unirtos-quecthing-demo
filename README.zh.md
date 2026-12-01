# UniRTOS QuecThing Demo

中文 | [English](README.md)

在 EG800ZCN_LG QuecDuino 开发板上接入移远物联网平台，上报模拟温度、湿度、光照和板载 GNSS 数据。

## 在 Windows 上编译

准备 Git、Python、UniRTOS CLI 和 EC718 工具链，插入能上网的 SIM 卡并连接 GNSS 天线。

### 1. 下载并准备工程

在 PowerShell 中执行。

```powershell
git clone https://github.com/UniRTOS/unirtos-quecthing.git
git clone https://github.com/UniRTOS/unirtos-quecthing-demo.git
cd unirtos-quecthing-demo
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\prepare.ps1
unirtos-cli env-setup
```

更新任一仓库后，重新运行准备脚本和 `unirtos-cli env-setup`。

### 2. 配置产品

打开 Demo 根目录的 [qth_product_config.h](qth_product_config.h)，填写产品的 `QIOT_MQTT_PRODUCT_KEY` 和 `QIOT_MQTT_PRODUCT_SECRET`。中国区接入地址已预设。

如果目录中已有 `qth_product_config.local.h`，在该文件中填写产品信息。提交 Git 时请保留产品密钥为空。

新建测试产品时，填写 [model/eg800z_sensor.json](model/eg800z_sensor.json) 中的 `profile.productKey`，然后在产品的「功能定义」中导入并发布。

### 3. 编译

在 Demo 目录执行。

```powershell
unirtos-cli build
```

修改业务代码或产品信息后，重新执行此命令。

### 4. 烧录与验证

在 QFlash 中选择以下固件，配套下载文件保存在同一目录。

```text
qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg
```

- 在云平台「设备运维」中确认设备在线。
- 在「设备属性」中查看温度、湿度、光照和采样序号更新，默认每 120 秒上报一次。
- 在设备数据日志中查看 GNSS 上报。`NO_FIX` 表示接收机尚未定位。
