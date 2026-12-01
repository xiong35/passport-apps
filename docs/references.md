# 项目来源

## 板级支持与工具

- [FoloToy/ai-passport 固定快照](https://github.com/FoloToy/ai-passport/tree/c1edee11d69904eb9ff5040f368ad4980f40eeb5)：BSP、锁定依赖、基础工具、测试和开发文档已复制到 `firmware/`，保留 MIT [许可证](../firmware/LICENSE)。项目在此基线上维护自己的启动器、应用和分区表。
- 该快照的 [AGENTS](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/AGENTS.md)、[AI 开发规范](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/development/ai-guide.md)、[硬件指南](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/hardware-design/AI_HARDWARE_DEVELOPMENT_GUIDE.md)、[构建与测试](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/development/engineering/build-and-test.md)、[分区规则](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/development/engineering/firmware-layout.md)、[中文字库](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/development/engineering/lvgl-chinese-fonts.md)约束了本实现。
- [passport-develop](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/skills/passport-develop/SKILL.md)、[passport-setup](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/skills/passport-setup/SKILL.md)、[passport-build](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/skills/passport-build/SKILL.md)用于开发、环境准备、验证；所需技能源码随固件保存在 [skills](../firmware/skills/)。
- [Noto Sans CJK SC](https://github.com/notofonts/noto-cjk/blob/main/Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Regular.otf)，SIL OFL 1.1，用于生成动态中文字体；[来源、哈希、生成命令](../firmware/docs/chat-font.zh_CN.md)。

## 接口依据

- [方舟鉴权](https://docs.volcengine.com/docs/ark/base-url-and-authentication?lang=zh)、[API Key](https://docs.volcengine.com/docs/ark/api-key?lang=zh)：设备配置使用方舟 API Key。
- [Responses 使用说明](https://console.volcengine.com/ark/region%3Acn-beijing/docs/responses-api-text-generation)、[上下文管理](https://docs.volcengine.com/docs/ark/context-management?lang=zh)、[音频上下文格式](https://docs.volcengine.com/docs/ark/get-response-context-api?lang=en)：当前音频输入与 response ID 路径；最终请求形状也依据用户成功的本地 Web 测试。
- [ESP-IDF 5.5.3 HTTP/S 客户端](https://docs.espressif.com/projects/esp-idf/en/v5.5.3/esp32c3/api-reference/protocols/esp_http_client.html)：有长度的分块写入和有界响应读取。
- [ESP-IDF 5.5.3 I2S](https://docs.espressif.com/projects/esp-idf/en/v5.5.3/esp32c3/api-reference/peripherals/i2s.html#iram-safe)：Flash 写入期间的 IRAM 中断约束。
- [官方 Wi-Fi 配网参考](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/development/engineering/wifi-provisioning.zh_CN.md)：作为能力参考；本版为便于输入 Key 自行实现 SoftAP 网页配置，没有复用 BLUFI/微信配网界面。



## Cubee 角色资产

- [Bible Strong Avatar Lab](https://avatars.bible-strong.app/)；[Cubee 原始模型](https://avatars.bible-strong.app/characters/cubee.avatar.json)。
- [@bible-strong/avatar-core 1.2.0](https://www.npmjs.com/package/@bible-strong/avatar-core/v/1.2.0)，MIT：实际使用其模型与投影渲染，不是手绘仿制。许可证保留在 `firmware/assets/images/cubee/LICENSE`。
- [@resvg/resvg-js 2.6.2](https://www.npmjs.com/package/@resvg/resvg-js/v/2.6.2)：将导出的 SVG 离线转换为 96×96 PNG，再导出固件图层。可编辑模型、SVG 与生成器保留在仓库，设备只加载静态像素。

## 海洋观察与美术

| 来源 | 参考内容 | 我们采用或舍弃的部分 |
| --- | --- | --- |
| [gmchenn-sys/pocket-reef](https://github.com/gmchenn-sys/pocket-reef) | 自然游动的观赏体验，四种字符生物及轻量互动 | 借鉴“生物自己活动”的方向；不采用投食、转身和跨屏为首版玩法 |
| [实现说明](https://github.com/gmchenn-sys/pocket-reef/blob/main/AquariumHome/README.md) | 动画、随机游动、避让、状态保存和跨屏边界 | 用于理解实际功能，不代表可直接移植到 AI Passport |
| [Motion.js](https://github.com/gmchenn-sys/pocket-reef/blob/main/AquariumHome/Motion.js) | 运动轨迹、空间避让、食物追逐的实现 | 参考运动细节；喂食系统不属于我们的范围 |
| [app.js](https://github.com/gmchenn-sys/pocket-reef/blob/main/AquariumHome/app.js) | 页面互动、渲染与浏览器状态 | 参考而非直接复用；我们的交互是实体三键 |
| [DESIGN.md](https://github.com/gmchenn-sys/pocket-reef/blob/main/AquariumHome/DESIGN.md) | 字符像素造型与 Windows 98 页面方向 | 我们选择深海像素生物，不沿用其窗口 UI |
| [第三方声明](https://github.com/gmchenn-sys/pocket-reef/blob/main/THIRD_PARTY_NOTICES.md) | 字体和依赖的许可归属 | 后续若复用需逐项确认；当前无纳入资产 |
| [FoloToy/ai-passport（Gitee）](https://gitee.com/FoloToy/ai-passport) / [GitHub](https://github.com/FoloToy/ai-passport) | 目标屏幕、按键、存储与 RAM 边界 | 目标硬件基线；不是 Pocket Reef 原验证硬件 |


物种尺寸、栖地与运动依据见[素材清单](../apps/reef/assets/library-v3.0/manifest.json)及[首批物种研究](../apps/reef/docs/animal-catalogue-v1.md)。其中的抽取概率是游戏参数。
