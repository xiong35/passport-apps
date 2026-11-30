# 来源与参考

核对日期：2026-11-27。

## 实际复用

- [FoloToy/ai-passport 固定快照](https://github.com/FoloToy/ai-passport/tree/c1edee11d69904eb9ff5040f368ad4980f40eeb5)：BSP、锁定依赖、基础工具、测试和开发文档已复制到 `firmware/`，保留 MIT [许可证](../../../firmware/LICENSE)。下载的 main 快照已逐文件与该提交归档比对一致。不是 Git submodule，也没有修改上游仓库。
- 该快照的 [AGENTS](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/AGENTS.md)、[AI 开发规范](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/development/ai-guide.md)、[硬件指南](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/hardware-design/AI_HARDWARE_DEVELOPMENT_GUIDE.md)、[构建与测试](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/development/engineering/build-and-test.md)、[分区规则](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/development/engineering/firmware-layout.md)、[中文字库](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/development/engineering/lvgl-chinese-fonts.md)约束了本实现。
- [passport-develop](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/skills/passport-develop/SKILL.md)、[passport-setup](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/skills/passport-setup/SKILL.md)、[passport-build](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/skills/passport-build/SKILL.md)用于开发、环境准备、验证；五个官方技能均已安装为本地相对链接。
- [Noto Sans CJK SC](https://github.com/notofonts/noto-cjk/blob/main/Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Regular.otf)，SIL OFL 1.1，用于生成动态中文字体；[来源、哈希、生成命令](../../../firmware/docs/chat-font.zh_CN.md)。

## 接口依据

- [方舟鉴权](https://docs.volcengine.com/docs/ark/base-url-and-authentication?lang=zh)、[API Key](https://docs.volcengine.com/docs/ark/api-key?lang=zh)：设备配置使用方舟 API Key。
- [Responses 使用说明](https://console.volcengine.com/ark/region%3Acn-beijing/docs/responses-api-text-generation)、[上下文管理](https://docs.volcengine.com/docs/ark/context-management?lang=zh)、[音频上下文格式](https://docs.volcengine.com/docs/ark/get-response-context-api?lang=en)：当前音频输入与 response ID 路径；最终请求形状也依据用户成功的本地 Web 测试。
- [ESP-IDF 5.5.3 HTTP/S 客户端](https://docs.espressif.com/projects/esp-idf/en/v5.5.3/esp32c3/api-reference/protocols/esp_http_client.html)：有长度的分块写入和有界响应读取。
- [ESP-IDF 5.5.3 I2S](https://docs.espressif.com/projects/esp-idf/en/v5.5.3/esp32c3/api-reference/peripherals/i2s.html#iram-safe)：Flash 写入期间的 IRAM 中断约束。
- [官方 Wi-Fi 配网参考](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/docs/development/engineering/wifi-provisioning.zh_CN.md)：作为能力参考；本版为便于输入 Key 自行实现 SoftAP 网页配置，没有复用 BLUFI/微信配网界面。

没有复制 Pocket Reef 的代码或美术；深海 App 仍为独立计划。旧文档中的“需要单独 ASR”和“不保存回答”已由本次直接音频问答及 10 条阅读记录方案取代。

## Cubee 角色资产

- [Bible Strong Avatar Lab](https://avatars.bible-strong.app/)；[Cubee 原始模型](https://avatars.bible-strong.app/characters/cubee.avatar.json)。
- [@bible-strong/avatar-core 1.2.0](https://www.npmjs.com/package/@bible-strong/avatar-core/v/1.2.0)，MIT：实际使用其模型与投影渲染，不是手绘仿制。许可证保留在 `firmware/assets/images/cubee/LICENSE`。
- [@resvg/resvg-js 2.6.2](https://www.npmjs.com/package/@resvg/resvg-js/v/2.6.2)：将导出的 SVG 离线转换为 96×96 PNG/ARGB8888。可编辑模型、SVG 与生成器保留在仓库，设备只加载静态像素。
