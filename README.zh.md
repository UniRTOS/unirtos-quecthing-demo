# UniRTOS QuecThing Demo

中文 | [English](README.md)

## 项目介绍

本示例基于 EG800ZCN_LG QuecDuino 开发板，通过 4G 接入移远物联网平台，演示属性上报、云端控制和 GNSS 定位上报。

![EG800ZCN_LG QuecDuino 开发板及天线连接](media/hardware.jpg)

- **属性上报**：每 120 秒上报一次模拟温度、湿度、光照和采样序号。
- **云端控制**：在平台调整上报间隔，或开启、关闭周期上报。
- **定位上报**：通过板载 GNSS 接收机采集真实定位数据，上报到平台的设备定位通道。

温度、湿度和光照由软件模拟，无需外接传感器。完整平台开发说明见 [UniRTOS 文档中心](https://www.quectel.com.cn/unirtos/docs?docs_page=index.html)。

## 开发准备

准备 EG800ZCN_LG QuecDuino 开发板、可正常上网的 SIM 卡、LTE 和 GNSS 天线，以及 Windows 电脑和 USB Type-C 线。

断电插卡，按开发板丝印接好 LTE、GNSS 天线。USB 用于供电、烧录和本地调试，设备通过 SIM 卡的 4G 网络连接云端。验证定位时，将 GNSS 天线放到室外或靠窗、天空开阔的位置。

软件环境按 [UniRTOS 快速上手](https://www.quectel.com.cn/unirtos/docs?docs_page=%E5%BF%AB%E9%80%9F%E4%B8%8A%E6%89%8B/%E5%BF%AB%E9%80%9F%E4%B8%8A%E6%89%8B.html) 准备，包括 Git、Python、UniRTOS CLI、EC718 工具链、USB 驱动、QFlash 和 EPAT。

## 获取工程

在存放工程的文件夹打开 PowerShell，执行：

```powershell
unirtos-cli new -r unirtos-quecthing-demo -v 0.1.0
cd unirtos-quecthing-demo-0.1.0
unirtos-cli env-setup
```

`new -r` 下载示例，`-v 0.1.0` 指定示例版本；`env-setup` 根据 [env_config.json](env_config.json) 自动下载 SDK 和 QuecThing 组件。已通过 Git 下载本工程的用户，直接在 Demo 目录执行 `unirtos-cli env-setup`。

依赖默认保存在 `C:\Users\<用户名>\.unirtos`。环境初始化后，可打开 Demo 目录生成的 `.code-workspace` 文件，在 VS Code 中查看应用、SDK 和组件源码。

## 配置产品

1. 登录 [移远物联网开发者中心](https://iot.quectelcn.com/)，创建用于本次测试的产品。选择单品设备、蜂窝联网和物模型数据格式，取得该产品的 Product Key 和 Product Secret。
2. 打开 [config/quecthing_config.h](config/quecthing_config.h)，将以下两个宏的空字符串填写为当前产品的 PK、PS，保存文件。接入地址默认使用中国区。

   ```c
   #define QIOT_MQTT_PRODUCT_KEY "YOUR_PRODUCT_KEY"
   #define QIOT_MQTT_PRODUCT_SECRET "YOUR_PRODUCT_SECRET"
   ```

3. 打开 [config/eg800z_sensor.json](config/eg800z_sensor.json)，将 `profile.productKey` 的占位符替换为同一个 PK，在产品的「功能定义」中导入并发布。确认包含温度、湿度、光照、采样序号、上报间隔、周期上报开关和模拟数据标志七项自定义属性。

产品信息、PDP、默认上报周期和 GNSS 属性开关都在 `config/quecthing_config.h` 中修改。

如需沿用旧工程的 `qth_product_config.local.h`，将它移到 `config` 目录并改名为 `quecthing_config.local.h`。该文件中的宏优先生效，且已被 Git 忽略。提交公共配置和物模型前，将产品凭据和 PK 占位符恢复为仓库中的默认值。

## 编译固件

在 Demo 目录执行：

```powershell
unirtos-cli build
```

工程已配置目标型号 `EG800ZCN_LG`，成功后在以下位置生成固件：

```text
qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg
```

修改业务代码或产品信息后，重新执行 `build`。切换 SDK 或组件版本后，依次执行 `unirtos-cli env-setup`、`unirtos-cli clean` 和 `unirtos-cli build`。

## 烧录与运行验证

1. 通过 USB 将开发板连接到电脑，在设备管理器中确认 Quectel USB 端口。
2. 打开 QFlash，通过 **Load FW Files** 选择上面的 `at_command.hbinpkg`，按工具提示选择端口并完成烧录。配套下载文件保存在同一目录。
3. 重启开发板，在云平台「设备运维」中确认设备在线，在「设备属性」中观察采样序号和上报时间持续更新。
4. 验证下行时，将 `reportInterval` 设置为 `30`，观察后续上报间隔；将 `reportEnable` 设置为 `false`，周期上报应停止。测试后恢复为 `120` 和 `true`。

查看板端日志时，在 EPAT 加载同一固件目录下的 `DBG/comdb.txt`，搜索 `[qth-demo]`。`cloud state=8` 表示进入数据就绪状态；`NO_FIX` 表示 GNSS 尚未获得有效定位，确认天线和卫星信号后再检查云端地图。

## 工程目录

```text
unirtos-quecthing-demo-0.1.0/
├─ config/
│  ├─ quecthing_config.h             # 产品信息与运行参数，主要配置入口
│  ├─ eg800z_sensor.json             # 默认七项属性的云端物模型
│  └─ quecaudio_gnss.tsl.template.json # 可选 GNSS 扩展物模型
├─ src/
│  ├─ quecthing_app.c                # 任务入口、连云、上报与下行处理
│  ├─ quecthing_settings.c/.h         # 将配置整理成运行参数
│  └─ sensor_sim.c/.h                # 模拟温湿度和光照
├─ boards/quecaudio/                 # 板载 GNSS 与网络指示灯
├─ cmake/                            # 板级编译配置
├─ menuconfig/                       # 功能开关
├─ media/                            # 文档图片
├─ tools/                            # 构建时使用的工具
├─ CMakeLists.txt                    # 应用源文件与组件链接
├─ env_config.json                  # CLI 的型号、版本和依赖配置
└─ LICENSE.txt
```

QuecThing 组件由 CLI 下载到 `C:\Users\<用户名>\.unirtos\libraries\unirtos-quecthing\v0.1.0`，API 声明位于其 `include/Ql_iotApi.h`。

## 许可证

本 Demo 使用 Apache License 2.0，见 [LICENSE.txt](LICENSE.txt)。SDK 和 QuecThing 组件遵循各自的许可条款。
