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
| **海洋观察窗** | 片刻看海，记下相遇 | 完全离线可玩的深海观察窗，含近岸礁区 / 外海 / 深海三类场景、远近观察、101 条目图鉴收集，以及每 12 小时循环一次的昼夜节律。 | [apps/reef](apps/reef/README.md) |
| **设备设置** | 连接网络与校准时间 | 一键开启热点网页配网（保存 2.4 GHz Wi-Fi 与方舟配置）、联网校时、网络连接测试与清除全部本机数据。 | [firmware/main](firmware/main/passport_settings.c) |

---

## 快速上手

- **给到手直接用**：打开 **[AI Passport 在线用户说明书](https://tos.xiong35.cn/ai-passport/README.html)**（适配手机端分页阅读），包含：
  - [上手指南](https://tos.xiong35.cn/ai-passport/README.html#start)：开机、充电与三键基础操作
  - [配网与校时](https://tos.xiong35.cn/ai-passport/README.html#setup)：热点网页配置 Wi-Fi 与火山方舟 API Key
  - [Cubee 随身问答](https://tos.xiong35.cn/ai-passport/README.html#cubee) / [海洋观察窗](https://tos.xiong35.cn/ai-passport/README.html#reef)：按键速查与玩法说明
  - [常见问题与重置](https://tos.xiong35.cn/ai-passport/README.html#faq)：连网排查与清除本机数据
- **刷机与编译验证**：ESP32-C3 固件源码、校验脚本与设备验收状态见 [firmware/README.md](firmware/README.md)。
- **方舟音频接口调试**：可使用 [本地音频问答测试页](apps/chat/web-test/README.md) 单独验证直接音频输入。

---

## 仓库结构与设计原则

```text
passport-apps/
├── firmware/          # ESP32-C3 + LVGL 9 统一固件源码、字库、像素与角色素材、宿主测试
├── apps/
│   ├── chat/          # Cubee 语音问答产品方案、验收文档与本地 Web 测试页
│   └── reef/          # 海洋观察窗设计文档、美术规范与像素素材库
├── docs/              # 总体产品方案、架构切换、路线图与决策记录
└── assets/            # 公共资产说明
```

- **一套固件、单一运行态**：一个轻量启动器承载多个应用，每次只运行一个 App，不引入动态插件或子仓库。
- **共享底座、独立状态**：网络、时间、显示、按键与音频能力由底座复用，各应用分别维护自身存储与界面状态。
- **面向实体小屏设计**：针对 240×320 竖屏与三键（上 / 确定 / 下）做原生交互，不直接拼接示例固件或沿用硬件测试菜单。

---

## 设计与开发文档

| 文档 | 内容 |
| --- | --- |
| [整体产品方案](docs/product-plan.md) | 两个 App 的核心定位与体验边界 |
| [架构与应用切换](docs/architecture.md) | 启动器、共享能力与模块划分 |
| [仓库与资产组织](docs/repositories.md) | 目录约定与素材归档规范 |
| [实施阶段与验收](docs/roadmap.md) | 里程碑与真机验收清单 |
| [决策与待定事项](docs/decisions.md) | 关键技术取舍与遗留问题 |
| [参考资料](docs/references.md) | 硬件与外部接口参考链接 |

---

> 本仓库为个人探索项目，与 FoloToy 或火山引擎没有官方隶属关系。文档中的性能与可行性说明仅作设计目标，实际表现以真机验证为准。
