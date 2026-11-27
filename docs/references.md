# 参考资料

资料核对日期：2026-11-27。外部接口与项目可能更新，实现前需再次核对。

- [FoloToy AI Passport](https://gitee.com/FoloToy/ai-passport)：硬件能力、最小测试基线、独立应用与 UI 要求。
- [Wi-Fi 配网参考](https://github.com/FoloToy/ai-passport/blob/main/docs/development/engineering/wifi-provisioning.zh_CN.md)：主分支扫描 demo 不等同于完整联网，配网需另行接入。
- [方舟鉴权](https://docs.volcengine.com/docs/ark/base-url-and-authentication?lang=zh)：API Key 和 Access Key 的区别。
- [方舟 Responses API](https://console.volcengine.com/ark/region%3Acn-beijing/docs/responses-api-text-generation)：`previous_response_id` 与服务端暂存限制。
- [Pocket Reef](https://github.com/gmchenn-sys/pocket-reef)：海洋观察与像素生物的灵感来源；不复制其跨屏玩法，也未移植代码或素材。

## 按 App 查看详细来源

- [AI 问答来源表](../apps/chat/docs/references.md)：方舟鉴权、Responses 暂存、上下文管理、语音能力边界与 HTTP/S。
- [深海观察窗来源表](../apps/reef/docs/references.md)：Pocket Reef 的具体说明、运动和交互源码、视觉设计与第三方许可。

产品交互、12 小时昼夜周期、物种权重与图鉴规则是本项目的设计决定，并非外部项目现成功能。图鉴的物种事实介绍尚未编写，选定物种后再补科普资料来源。

本次只编写原创计划并引用资料，没有纳入这些项目的源码、图片或固件。
