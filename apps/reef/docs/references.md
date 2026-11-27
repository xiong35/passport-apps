# 参考仓库与文档

核对日期：2026-11-27。当前只引用链接和总结设计启发，没有复制上游代码或素材。

| 来源 | 参考内容 | 我们采用或舍弃的部分 |
| --- | --- | --- |
| [gmchenn-sys/pocket-reef](https://github.com/gmchenn-sys/pocket-reef) | 自然游动的观赏体验，四种字符生物及轻量互动 | 借鉴“生物自己活动”的方向；不采用投食、转身和跨屏为首版玩法 |
| [实现说明](https://github.com/gmchenn-sys/pocket-reef/blob/main/AquariumHome/README.md) | 动画、随机游动、避让、状态保存和跨屏边界 | 用于理解实际功能，不代表可直接移植到 AI Passport |
| [Motion.js](https://github.com/gmchenn-sys/pocket-reef/blob/main/AquariumHome/Motion.js) | 运动轨迹、空间避让、食物追逐的实现 | 参考运动细节；喂食系统不属于我们的范围 |
| [app.js](https://github.com/gmchenn-sys/pocket-reef/blob/main/AquariumHome/app.js) | 页面互动、渲染与浏览器状态 | 参考而非直接复用；我们的交互是实体三键 |
| [DESIGN.md](https://github.com/gmchenn-sys/pocket-reef/blob/main/AquariumHome/DESIGN.md) | 字符像素造型与 Windows 98 页面方向 | 我们选择深海像素生物，不沿用其窗口 UI |
| [第三方声明](https://github.com/gmchenn-sys/pocket-reef/blob/main/THIRD_PARTY_NOTICES.md) | 字体和依赖的许可归属 | 后续若复用需逐项确认；当前无纳入资产 |
| [FoloToy/ai-passport（Gitee）](https://gitee.com/FoloToy/ai-passport) / [GitHub](https://github.com/FoloToy/ai-passport) | 目标屏幕、按键、存储与 RAM 边界 | 目标硬件基线；不是 Pocket Reef 原验证硬件 |

## 原版与本项目的区别

Pocket Reef 原版重点是字符鱼缸、点击喂食与手机跨屏，并未据此确认本项目的三档缩放、图鉴或昼夜节律。本项目自行设计深海观察体验，不能将这些计划标注为上游已实现功能。

原版说明中的 ESP32-S3、PSRAM 和 240×240 环境，也不能代替目标 AI Passport 的资源验证。未来参考具体源码时应记录所采用的提交版本，而不是依赖始终变化的 `main`。

图鉴科普文本尚未编写，最终物种名录确定后，应补充可靠的物种资料来源。游戏出现权重不作为生态事实引用。
