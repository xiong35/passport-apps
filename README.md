# Passport Apps

在 FoloToy AI Passport 上，通过一个轻量启动器切换两个 App：**方舟语音问答**与**深海观察窗**。

当前阶段：**第一版设备端语音问答已通过编译及主机测试，待真机验收。** [固件入口](firmware/README.md)。深海观察窗及双 App 启动器仍为计划，尚未完成真机验证。

## 两个 App

| App | 核心体验 | 目录 |
| --- | --- | --- |
| 方舟语音问答 | 按键说话、文字回答，通过 `previous_response_id` 延续暂存对话，最近 10 条回答仅供本地阅读 | [apps/chat](apps/chat/README.md) |
| 深海观察窗 | 生物自然来往、三档缩放、观察收集图鉴，以及每 12 小时循环一次的昼夜节律 | [apps/reef](apps/reef/README.md) |

## 总体方案

- 一个启动器，一套最终固件；多个 App 共存，每次只运行一个。
- 共用网络、时间、屏幕、按键和音频等基础能力，应用分别管理自身状态。
- App 子目录用于存放各自的计划、素材及将来的模块实现，不代表设备可以动态安装独立固件。
- 不把已有示例固件直接拼接，也不沿用官方硬件测试菜单作为产品界面。
- 初始提交为文档与资产目录规范；现新增 [本地音频问答测试页](apps/chat/web-test/README.md)，用于验证方舟直接音频输入。问答设备端实现现位于 `firmware/`；深海美术与集成启动器尚未开始。

## 文档入口

- [整体产品方案](docs/product-plan.md)
- [架构与应用切换](docs/architecture.md)
- [仓库与资产组织](docs/repositories.md)
- [实施阶段与验收](docs/roadmap.md)
- [决策与待定事项](docs/decisions.md)
- [参考资料](docs/references.md)

仓库是个人探索项目，与 FoloToy 或火山引擎没有官方隶属关系。文档中的性能与可行性是设计目标，不代替真机验证。
