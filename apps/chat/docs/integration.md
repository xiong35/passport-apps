# 接口与存储实现

## 直接音频问答

```mermaid
flowchart LR
    Mic[16 kHz 单声道录音] --> Flash[临时 Flash 分区]
    Flash --> Stream[分块生成 WAV / Base64]
    Stream --> Ark[方舟 Responses API]
    ID[上次 response ID] --> Ark
    Ark --> Screen[中文文字回答]
    Ark --> NVS[最近 10 条回答 + 新 ID]
```

使用用户已在 Web 测试中跑通的 `doubao-seed-2-1-lite-260915`，允许在设备配置页更换兼容模型/接入点 ID。语音直接交给支持音频理解的模型，**不单独接入 ASR 或 TTS**。

固定调用 `POST https://ark.cn-beijing.volces.com/api/v3/responses`，Bearer API Key；输入为 `input_audio.audio_url = data:audio/wav;base64,...`。每轮发送系统 `instructions`、`store:true`、`stream:false`、`thinking.type:disabled`、`max_output_tokens:600`，以及存在时的 `previous_response_id`。

只有 `status:completed`、有效 ID 和非空文字回答才进入持久化。回复正文上限 2047 UTF-8 字节，总响应上限 16 KiB；超长、截断或格式错误会提示并保留原会话。存储失败时仍显示已收到的回答，但明确提示未保存、不推进本地会话引用。

请求构造函数只接收模型 ID 和 response ID，不接收本地历史。代码没有把阅读记录回填到 `input` 的路径。

## 云端暂存边界

始终开启连续对话不等于永久云端记忆。Responses 的暂存存在期限和上下文上限；ID 失效时需使用“新对话”。这里没有自动重发失败请求，也没有后台补传本地回答。没有接入联网搜索工具，不能把模型回答的天气等内容当作已查证的实时信息。

## 设备资源

- ESP32-C3、8 MB Flash、无 PSRAM，使用官方 BSP 与 ESP-IDF **5.5.3**。
- 录音为 16 kHz / 单声道 / 16-bit PCM，最多 20 秒（640,000 字节）。录音前预擦除临时分区，录音中用 2048 字节缓冲写入；开启 I2S IRAM-safe 中断。Flash 写入时是否丢音必须上机验证。
- 上传时虚拟拼接 44 字节 WAV 头，768 字节一块编码 Base64。无需把整段音频或 Base64 放入 RAM。
- 录音完成后挂起音频，再启动 Wi-Fi/TLS。TLS 校验证书和主机名；冷启动先联网 SNTP 校时，失败会提示，不绕过校验。
- TLS 释放后再解析有界 JSON，释放网络后再保存记录。按键回调只发有界事件和原子按压状态，不做网络、音频或 Flash I/O。
- 松开按键或达到 20 秒时自动提交。请求结束（包括失败）擦除录音；启动时也清理临时分区。录音途中断电时，原始数据可能留到下次成功启动清理。
- 断电保存使用 NVS 单个历史 blob，包含版本、10 条回答与最后 ID，以及独立想法缓存、尝试时间和上次姿态。保存新配置前先清除旧 ID；不自动擦除初始化失败的 NVS。

| 分区 | 起点 | 大小 | 用途 |
| --- | --- | --- | --- |
| nvs | 0x9000 | 0x16000 / 88 KiB | Wi-Fi、Key、模型、回答与 ID |
| phy_init | 0x1f000 | 4 KiB | 射频数据 |
| factory | 0x20000 | 0x740000 / 7424 KiB | 单应用固件与中文字库 |
| audio_tmp | 0x760000 | 640 KiB | 预擦除的临时录音 |

无 OTA 分区。合并镜像从 `0x0` 写入，可能重置配置/记录；分段刷写保留数据也要求分区兼容。刷写需另行确认。

配置页在本地 WPA2 热点上使用 HTTP；API Key 保存在设备 NVS，未启用 Flash/NVS 加密，不能视为硬件保险箱。没有把凭据编译进代码、写日志或放入仓库。

具体代码：`firmware/main/chat_*.c`；验证：`firmware/tools/validate.sh`；参考见 [来源清单](references.md)。

## Cubee 结构化回复与想法

正常语音回答的系统指令要求 JSON `{ "text": "简短回答", "expression": "neutral" }`。不是依赖模型专用 JSON Schema 模式；设备验证格式、长度和表达枚举，普通纯文本兼容为平静。原来成功的 Web 实测不能证明新提示词已经在真实设备和模型上验收。

启动和手动想法都使用同一个 Responses 端点和 Key，但请求 `input_text`、`store:false`、`max_output_tokens:180`，没有 `previous_response_id`。输入附加 `esp_random()` 生成的种子，并明确要求种子不重要、只增加变化，禁止在回答中提及种子。这里是提示词中的随机种子，不是假设该模型支持 API 的 `seed` 参数。

每次想法请求发出前都写入 NVS，手动刷新也会推迟下一次自动尝试。重启会遵守自动冷却。v2 快照在同一 blob 中保存正常回答及其 ID、唯一想法、尝试时间、上次姿态。失败保存不推进 ID/姿态；连接失败或生成失败直接显示原因，原有的本地想法缓存继续保留。

设备不运行 3D 引擎。官方 Cubee 模型在开发时导出七表情 × 三姿态的 21 张 96×96 图片，LVGL 原生 ARGB8888 像素常量约 756 KiB Flash。来源、MIT 许可和再生成命令见 [资源文档](../../../firmware/docs/cubee-assets.zh_CN.md)。

从启动器进入「设备设置 → 配网与方舟」。设备会显示热点及其实际 HTTP 地址。网页分别保存 Wi-Fi 和方舟配置，也可以同步浏览器所在设备的时间。单独修改 Wi-Fi 会保留问答的会话 ID 和阅读记录。客户端收到 DHCP 地址后，可以打开同一地址下的 `/health` 检查服务是否可达。该路径只返回 `ok`，不包含配置。出现「没有互联网」提示时需保持连接热点，并用设备显示的 `http://` 地址直接访问。

「设备设置 → 网络连接测试」先验证保存的 Wi-Fi，再通过无凭据的 HTTPS HEAD 请求检查方舟是否可达。只检测连接，无需 API Key。
