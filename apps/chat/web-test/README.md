# 本地音频问答测试页

验证“方舟多模态模型直接接收录音，输出文字回答”，以及 `previous_response_id` 连续对话。不需要单独调用语音识别服务。

## 启动

要求 Node.js 22 或更新版本，无第三方依赖，无需安装包。

```sh
npm start
```

打开 `http://127.0.0.1:8787`，建议使用 Chrome。可用 `PORT=8788 npm start` 更换端口。

1. 填入方舟 API Key，确认默认模型 `doubao-seed-2-1-lite-260915` 已开通，或填写有音频输入能力的模型/接入点 ID。
2. 点击开始录音、结束录音，或上传浏览器可解码的音频文件。
3. 可先试听；点击“发送给模型”发起实际付费请求。
4. 查看文字、耗时、token 用量及错误码；继续录音追问，或点“新对话”。

页面输入限制为 0.2～60 秒。浏览器将录音或上传文件转为 16 kHz、单声道、16-bit WAV，再用 data URL 调用 Responses API。默认关闭深度思考，最多 600 输出 token，最长等待 90 秒。当前使用一次性完整文字响应，不是流式文字显示。

## 配置与数据

- 服务只绑定 `127.0.0.1`，固定转发到方舟北京区域 HTTPS 接口，不支持任意目标 URL。
- API Key、音频、回答和会话 ID 不写入本地文件、localStorage 或 sessionStorage；应用不打印请求内容。刷新页面会清除前端状态。
- 只有点击发送才提交录音。Key 用于本地服务向方舟鉴权，不放进模型输入。
- 使用 `store: true` 以支持云端暂存；“新对话”仅断开本地引用，不删除云端历史。官方暂存期限以服务最新说明为准。
- 更换 Key/模型或切换连续对话选项会清除旧会话引用。只有完整回答才推进会话 ID。
- 取消等待不保证云端请求没有计费；应用不会自动重试模型请求。

## 检查

```sh
npm test
```

自动测试使用模拟上游响应，覆盖请求协议、追问、鉴权错误、音频校验、部分回答和网络失败，不消耗真实 Key。它们不能证明真实模型权限、语音识别效果或硬件表现。

## 参考

- [方舟音频理解](https://docs.volcengine.com/docs/ark/audio-understanding?lang=zh)：Responses API 的 `input_audio.audio_url` data URL 格式、音频多轮对话。
- [方舟上下文管理](https://docs.volcengine.com/docs/ark/context-management?lang=zh)：`previous_response_id`。
- [API Key 配置](https://docs.volcengine.com/docs/ark/api-key?lang=zh)。

本页是本地接口验证工具，尚未移植到 AI Passport。早期计划文档中的“独立语音识别”是另一条路线，此工具专门验证直接音频问答。
