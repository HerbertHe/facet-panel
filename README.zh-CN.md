# FACET Panel（折光）

面向 **Guition 晶彩智能 JC3248W535（ESP32-S3，3.5 英寸 480×320 横屏）** 的本地 Home Assistant 智能家居面板，使用 ESPHome、ESP-IDF 与 LVGL，采用深色背景、深蓝直角 Metro 磁贴风格。

[English README](README.md) · [完整 GPIO 配置](docs/hardware.md) · [FACET Manager（HACS）](https://github.com/HerbertHe/ha-facet-panel) · [同步协议](docs/manager-protocol.md)

| 首页 | 家庭 |
| --- | --- |
| ![首页示意](docs/screenshots/home.png) | ![家庭示意](docs/screenshots/family.png) |
| 房间 | 天气实况 |
| ![房间示意](docs/screenshots/rooms.png) | ![天气示意](docs/screenshots/weather.png) |

| 通知列表 | 通知详情 |
| --- | --- |
| ![通知列表示意](docs/screenshots/notice-list.png) | ![通知详情示意](docs/screenshots/notice.png) |

以上为使用真实字体、图标和虚构数据绘制的原生尺寸界面示意，不是实机照片，不包含任何真实家庭信息。

## 硬件规格

| 项目 | 配置 |
| --- | --- |
| 开发板 | JC3248W535 / JC3248W535C（斑梨电子等有售） |
| 主控 | ESP32-S3-WROOM-1，双核最高 240MHz，Wi-Fi / BLE |
| 存储 | 16MB Flash、8MB Octal PSRAM |
| LCD | 3.5 英寸 320×480，AXS15231B QSPI，RGB565，横向显示 480×320 |
| 触控 | 电容触控，I²C GPIO4/8 |
| 背光 | GPIO1 PWM |
| 音频 | I²S GPIO2/42/41，接板载音频电路 |
| TF 卡 | 板载接口，当前固件未启用 |

[厂家规格书](https://www.guition.com/icms/upload/fb081940d6fc11f09850077a33e1404f/FTPData/UEditor/file/2026121/1768961095054/JC3248W535%20Specifications-EN.pdf) · [LCD 完整引脚映射](docs/hardware.md)

## 功能

- 时间、公历、农历、天气、室内温湿度与 CO₂，天气预警详情及逐日、昼夜、逐小时预报。
- 从 HA 区域动态同步设备，支持收藏、场景及 HAIR 实体按钮；灯光、风扇、窗帘开合/叶片旋转、空调及媒体控制按实际实体能力展示。
- 加密 Native API、OTA、mDNS 自动发现、热点与 DPP 快速配网、Improv 串口配网。
- ESPHome 蓝牙代理（3 个连接槽），可显示 HA 米家 Mesh 集成状态，不是独立米家或乐鑫 Mesh 网关。
- I²S 触控音及通知音、背光调节、息屏、网络诊断，支持配置 3D 家庭页面二维码。
- 7592 个中文字形及符号覆盖，4bpp 字形无损压缩、PSRAM 缓存和原生抗锯齿图标，减少固件占用。

## 安装

1. 核对板型号和 PCB 版本：16MB Flash、Octal PSRAM、AXS15231B QSPI LCD、AXS15231 I²C 触控。其他型号不可直接通刷。
2. 安装 ESPHome 2026.11.2；从项目根目录执行 `python3 tools/init_secrets.py`，生成独享的 API key、OTA 密码、配网热点和二维码。**不要提交 secrets.yaml 或包含真实凭据的固件。**
3. `esphome config facet-panel.yaml` 验证配置，`esphome compile facet-panel.yaml` 编译；首次 USB 接入后 `esphome run facet-panel.yaml`，选正确串口。建议先备份旧固件。
4. 配网后在 HA 中添加 ESPHome，填写本地 API 加密密钥，允许设备执行 HA actions；在配置向导绑定天气、温湿度与 CO₂ 实体。
5. 推荐安装配套的 [ha-facet-panel（FACET Manager）](https://github.com/HerbertHe/ha-facet-panel)，在 HA 管理界面选择面板与显示的设备、房间、场景、快捷操作和通知。固件 0.2.0-beta.6 支持 v2 目录协议；不需要新容器、令牌或 TF 卡。旧版 package 仍可用，但两者不能同时同步。若采用旧版方式，将 `home-assistant/facet_rooms.yaml` 放到 HA packages 目录。在 HA 开发者工具 → 动作中找到自己面板对应的 `esphome.设备前缀_catalog_begin`，修改 package 内 `panel_prefix`（仅填写设备前缀）。启用 packages、检查 HA 配置，再重载自动化或重启。多块面板分别使用独立 automation ID、alias 和 prefix。
6. 后续保留自己的密钥，执行 `esphome upload facet-panel.yaml --device <设备名>.local` OTA。详细配置、构建说明和性能数据见英文 README。

Manager 自动识别 QWeather Pro 室外天气及预警信息；未安装时显示不可用，不凭空制造预报。旧版家居 package 仍兼容其原有天气选择逻辑。3D 家庭 URL 在 YAML substitutions 中配置。当前版本不包含 TF 卡与 Ethernet 支持。

## 0.2.0 Beta 优化

- 目录分片具备数量、顺序和完整性校验；失败保留上次完整数据。目录与环境无变化时不重建页面，操作反馈仍正常对账。
- 时钟与预警/天气滚动增量更新，LCD 将同一轮局部刷新合并为一帧完整传输，避免反复发送 300KB；不使用不受支持的屏幕局部窗口刷新。40ms UI 更新周期与实机性能日志便于后续测量。
- 尚未首次执行的场景、HAIR 按钮即使 HA 状态为 `unknown` 仍能点击；其他状态未知的设备和所有明确离线的实体仍不可控制。
- 区分 HA 接受、已发送、状态已确认和未确认；窗帘移动中不当成功，停止键可中断等待中的同一窗帘命令。IR/RF 或场景不虚报实际动作成功。
- 配套插件可向面板发通知；面板保存在内存中的最近 20 条消息，不强行跳页、不自动播报。家庭铃铛打开最近通知列表，支持上下滑动，点击条目左侧标题/摘要打开详情，右侧独立播放按钮仅在 TTS 就绪时显示并触发该条播报，不自动播报或跳详情。通知入口仅在家庭页面右上角保留铃铛，首页天气布局保持完整，不额外占用磁贴；室内温度、湿度及 CO₂ 由 Manager 分别配置，未配置或不可用显示 --，旧版向导订阅仍可兼容；扬声器展示可用状态、请求、已接受、失败或未确认，不虚报实机播报。

[协议与迁移说明](docs/manager-protocol.md) 中列出上报字段、兼容策略及性能测试方法。目前只声明已实现并构建的功能，实际触摸速度及全面实机验证按后续版本进度完成。

## 许可

项目源码使用 GPL-3.0-only；Tabler 图标为 MIT，字体及派生字体数据为 SIL OFL 1.1。详见 [第三方资源许可](THIRD_PARTY.md)。
