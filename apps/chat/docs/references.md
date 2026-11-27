# 参考仓库与文档

核对日期：2026-11-27。以下为设计依据，没有复制代码、凭据、图片或音频。

| 来源 | 参考内容 | 适用边界 |
| --- | --- | --- |
| [FoloToy/ai-passport（Gitee）](https://gitee.com/FoloToy/ai-passport) / [GitHub](https://github.com/FoloToy/ai-passport) | 屏幕、按键、音频、网络能力与板级支持层 | `main` 是硬件测试基线，不是现成语音 App |
| [官方 Wi-Fi 配网指南](https://github.com/FoloToy/ai-passport/blob/main/docs/development/engineering/wifi-provisioning.zh_CN.md) | 蓝牙传递 Wi-Fi 配置、联网参考分支 | 不代表我们的配置入口或联网已经实现 |
| [方舟鉴权](https://docs.volcengine.com/docs/ark/base-url-and-authentication?lang=zh) | API Key、Access Key、Base URL | 不用于推断语音产品权限 |
| [方舟 API Key](https://docs.volcengine.com/docs/ark/api-key?lang=zh) | 模型访问凭据与权限范围 | 密钥由用户运行时配置 |
| [Responses API 使用说明](https://console.volcengine.com/ark/region%3Acn-beijing/docs/responses-api-text-generation) | 对话响应、暂存期限与 `previous_response_id` | 有时限、有模型和上下文限制，不是永久记忆 |
| [方舟上下文管理](https://docs.volcengine.com/docs/ark/context-management?lang=zh) | 无状态 Chat 与响应 ID 引用的区别 | 本 App 选择响应 ID 路径 |
| [ESP32-C3 HTTP/S 客户端](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/protocols/esp_http_client.html) | HTTPS 请求、连接和流式读取能力 | 具体 SDK 版本与资源占用仍需验证 |
| [火山语音互动配置](https://docs.volcengine.com/docs/real-time-communication/update-voice-chat?lang=zh) | 语音识别、LLM 与语音合成是可区分的服务能力 | 仅用于理解能力/鉴权边界，尚未选用该 RTC 方案，且本 App 不做 TTS |

需求来自本项目已确定的 App 1 范围；未将任何示例当作可直接刷入的最终实现。
