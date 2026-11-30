# 方舟语音问答

**按键说话、文字回答、始终开启云端连续对话，设备保存最近 10 条回答供翻看。**

2026-11-27：用户已验证本地 Web 直接音频问答，并授权设备端开发。第一版实现位于 [firmware](../../firmware/README.md)，尚待真机验收。深海 App 与双 App 启动器仍处于方案阶段。

- [设备交互与限制](docs/product-plan.md)
- [接口、存储与资源设计](docs/integration.md)
- [本次实现与构建身份](docs/implementation.md)
- [验证范围与真机验收](docs/acceptance.md)
- [来源与参考](docs/references.md)
- [本地 Web 接口验证工具](web-test/README.md)：保留原测试工具，不代表设备端的最新交互和存储策略。

本地记录不是给模型使用的长期记忆：不会上传历史回答、摘要或偏好。上下文仅由 `previous_response_id` 引用云端暂存。
