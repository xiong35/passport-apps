# 系统架构

一套 ESP32-C3 固件提供三个入口。启动器把实体按键交给当前页面。设备有 8 MB Flash、无 PSRAM，屏幕为 240 × 320。组件编译清单见 [main/CMakeLists.txt](../firmware/main/CMakeLists.txt)。

| 模块 | 职责与实现 |
| --- | --- |
| [启动器](../firmware/main/passport_main.c) | 应用选择、页面切换、屏幕唤醒和按键路由。 |
| [设备设置](../firmware/main/passport_settings.c) | 配网、方舟配置、网络测试、校时和二次确认的数据清除。热点和 HTTP 处理在 [passport_net.c](../firmware/main/passport_net.c)。 |
| [Cubee](../apps/chat/README.md) | 录音写入临时 Flash，再分块上传。阅读历史、云端会话 ID 和一条想法保存在 NVS。 |
| [海洋观察窗](../apps/reef/README.md) | 场景与访客由本机生成。图鉴在 NVS 中持久化。精灵和背景随固件发布。 |
| [板级支持](../firmware/components/bsp/) | 屏幕、按键、音频和电池。各应用共享硬件，通过同一设备时钟读取本地时间。 |

## 离线时钟与存储

- 海洋可以离线观察。设备已有有效时钟时，昼夜和海域继续轮换。时钟待校准时，可通过设置联网校时，或连接设备热点同步浏览器时间。
- Cubee 生成新内容需要 Wi-Fi 和方舟 API Key。设备保存的回答仅供阅读。每次追问通过上次成功回复的 ID 关联云端上下文。
- 固件分区与刷写边界见[固件说明](../firmware/README.zh_CN.md)。[用户说明书](passport-manual.html)介绍配网、游玩与重置。
