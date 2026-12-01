<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="firmware/assets/images/logo-wordmark-dark.png">
  <source media="(prefers-color-scheme: light)" srcset="firmware/assets/images/logo-wordmark.png">
  <img alt="AI Passport" src="firmware/assets/images/logo-wordmark.png" height="44">
</picture>

# Passport Apps

为 **FoloToy AI Passport**（240×320 竖屏 · 三实体按键）打造的轻量多应用固件：<br>
通过一个掌机风格的启动器，在 **Cubee 随身问答** 与 **海洋观察窗** 之间自由切换。

[📖 在线用户说明书（手机直开）](https://tos.xiong35.cn/ai-passport/README.html) · [📶 配网与方舟指引](https://tos.xiong35.cn/ai-passport/README.html#setup) · [🛠️ 固件说明](firmware/README.md) · [🧭 架构文档](docs/architecture.md)

<br>

<img src="firmware/assets/images/home.jpg" alt="FoloToy AI Passport" width="760">

</div>

---

## 应用一览

| 应用 | 定位 | 核心体验 | 目录 |
| --- | --- | --- | --- |
| **Cubee 随身问答** | 开口问问，陪你聊聊 | 按住确定键说话（最长 20 秒），松开发送至火山方舟获取文字回答；基于 `previous_response_id` 延续暂存上下文，本机保留最近 10 条回答供随时回看。 | [apps/chat](apps/chat/README.md) |
| **海洋观察窗** | 片刻看海，记下相遇 | 完全离线可玩的深海观察窗，含珊瑚礁 / 外海 / 深海三类场景、远近观察、101 条目图鉴收集，以及每 12 小时循环一次的昼夜节律。 | [apps/reef](apps/reef/README.md) |
| **设备设置** | 连接网络与校准时间 | 一键开启热点网页配网（保存 2.4 GHz Wi-Fi 与方舟配置）、联网校时、网络连接测试与清除全部本机数据。 | [firmware/main](firmware/main/passport_settings.c) |

---

## 快速上手

- **给到手直接用**：打开 **[AI Passport 在线用户说明书](https://tos.xiong35.cn/ai-passport/README.html)**或[仓库内的离线单页](docs/passport-manual.html)，包含：
  - [上手指南](https://tos.xiong35.cn/ai-passport/README.html#start)：开机、充电与三键基础操作
  - [配网与校时](https://tos.xiong35.cn/ai-passport/README.html#setup)：热点网页配置 Wi-Fi 与火山方舟 API Key
  - [Cubee 随身问答](https://tos.xiong35.cn/ai-passport/README.html#cubee) / [海洋观察窗](https://tos.xiong35.cn/ai-passport/README.html#reef)：按键速查与玩法说明
  - [常见问题与重置](https://tos.xiong35.cn/ai-passport/README.html#faq)：连网排查与清除本机数据
- **给设备更新固件**：下载[单文件升级页](https://github.com/xiong35/passport-apps/raw/refs/heads/main/docs/passport-update.html)，保存到电脑后用支持串口连接的浏览器打开。页面内含固件和更新日志。
- **刷机与编译验证**：ESP32-C3 固件源码、校验脚本与设备验收状态见 [firmware/README.md](firmware/README.md)。
- **方舟音频接口调试**：可使用 [本地音频问答测试页](apps/chat/web-test/README.md) 单独验证直接音频输入。

---

## 开发与维护

| 要做的事 | 从这里开始 |
| --- | --- |
| 理解启动器、时钟与数据归属 | [系统架构](docs/architecture.md) |
| 调试语音请求或连续对话 | [Cubee](apps/chat/README.md) · [本地音频测试页](apps/chat/web-test/README.md) |
| 修改遇见概率、场景或图鉴 | [海洋观察窗](apps/reef/README.md) |
| 查看或更新动画素材 | [101 条素材预览与清单](apps/reef/assets/library-v3.0/README.md) |
| 构建、测试或打包固件 | [固件开发说明](firmware/README.zh_CN.md) |
| 核对上游实现、授权和研究来源 | [参考资料](docs/references.md) |
