# 接口与会话设计

## 处理链路

```mermaid
flowchart LR
    Mic[按键录音] --> ASR[语音识别服务]
    ASR --> Text[问题文字]
    Text --> Ark[方舟 Responses API]
    Context[临时 previous_response_id] --> Ark
    Ark --> Screen[文字回答]
    Ark --> Context
```

设备可直接访问服务；本项目不要求自建后端或持久化记忆服务。若所选语音接口在该设备上的协议或资源成本过高，应先验证或更换方案，不先假定需要搭建服务器。

## 方舟调用

- 建议使用方舟 **API Key**，不是把火山云 Access Key ID 当作同一种密钥。
- 北京区域常用 Base URL：`https://ark.cn-beijing.volces.com/api/v3`；具体模型和账号区域在接入时核对。
- 使用 `POST /responses`，配置受支持的模型 ID 或接入点。
- 鉴权格式：`Authorization: Bearer <API_KEY>`。
- 首轮提交本次问题；追问携带上次响应的 `previous_response_id`。
- 需要服务端暂存才能引用历史；根据当前接口配置 `store` 并校验模型支持情况。
- 系统角色/回答长度要求按实际 API 规则在每轮明确提供，不假设所有指令都会由引用自动继承。

这是字段级设计，不是已经验证的请求代码。具体流式事件、错误格式、长度限制与模型特性在实现前再核对。

## 暂存不等于永久记忆

截至 2026-11-27，官方 Responses API 文档说明默认存储 3 天，可通过 `expire_at` 调整，最长 7 天。模型上下文和存储条数也有限制，使用响应 ID 不代表无限历史或免费推理。

响应 ID 失效或上下文达到上限时，提示用户开始新对话；不偷偷改用自建长期记忆。失败请求不能覆盖最后一个有效会话引用。部分响应、流式中断以及截断时是否接受新 ID，需依据最终状态与界面实际展示内容制定明确策略。

## 语音识别是独立依赖

普通方舟文本问答接口不自动完成麦克风输入识别。需要选择支持当前设备接入的语音识别服务，明确凭据、音频格式、采样率、流式或短录音提交方式。

当前不固定语音服务的 SDK 或鉴权字段，也不直接套用手机端 SDK。应优先验证设备能够执行的网络协议、缓冲策略、HTTPS/音频并用时的内存。语音合成不在范围内。

## 最小资源策略

- 限制单次录音、问题和回答的长度，具体数值以真机验证为准。
- 尽可能分块处理音频与响应，不在 RAM 中累计无限音频和完整历史。
- 网络与音频工作不能阻塞界面；退出时停止录音、取消请求并释放缓冲。
- 凭据在运行时配置，不写进 Git、日志或演示截图；普通 Flash 存储不应被描述为硬件级安全保管。

## 直接参考

- [方舟 Base URL 与鉴权](https://docs.volcengine.com/docs/ark/base-url-and-authentication?lang=zh)
- [方舟 API Key 配置](https://docs.volcengine.com/docs/ark/api-key?lang=zh)
- [Responses 文本生成、暂存与使用说明](https://console.volcengine.com/ark/region%3Acn-beijing/docs/responses-api-text-generation)
- [上下文管理](https://docs.volcengine.com/docs/ark/context-management?lang=zh)
- [ESP32-C3 HTTP/S 客户端](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/protocols/esp_http_client.html)

官方 `stable` 文档可能随版本更新，编译环境版本确定后需使用匹配版本的文档。
