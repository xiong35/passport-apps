# Cubee 0.2.0 · 实现与验证

2026-11-27。代码已落地到 `/Users/bytedance/my_apps/passport-apps/firmware`。本轮未操作 Git、未发布、未刷写设备；深海 App 和双 App 启动器仍为计划。

## 已实现

- A「层叠纸条」暖灰界面，移除气泡顶部标签、角色旁署名与口号。长回答可滚动，历史有独立入口。
- 七表情：开心、惊讶、难过、困惑、观察、平静、困倦。新回答按语义选择表情，三个固定角度随机避开上次姿态；历史保留原始表情与姿态。
- Web 点击角色 / 设备短按确定，开心 4 秒；首页无操作 60 秒困倦，120 秒熄背光。互动不调用模型。
- 按住确定 0.5 秒，看到提示后说话，松开发送；最长 30 秒。上下滚动、长按下看历史、长按上开设置。首次熄屏按键只唤醒。
- 10 条普通回答 FIFO 持久化；始终续接已有 previous_response_id，不上传本地答案。每轮中文简短、惜字如金，要求 text/expression JSON，未知表情回退平静。
- 启动随机想法最多保存 1 条；每 30 分钟最多尝试一次，失败也计入冷却。最近普通回答优先恢复。独立文字请求不进入普通问答链，无定时付费请求。
- 每次自动想法附加随机种子，明确提示它不重要、仅增加变化，不要解读、复述种子或提及相关内容。种子是提示词内容，不是未经验证的 API seed 参数；不能保证文本永不重复。
- 兼容旧 v1 阅读记录迁移。无存储成功不推进会话引用；错误不自动重复付费请求。

## 验证

| 项目 | 结果 |
| --- | --- |
| Build | PASS：ESP-IDF 5.5.3 / ESP32-C3 完整构建、分区及合并镜像验证 |
| Host tests | PASS：官方门禁，FIFO/UTF-8/响应、模拟 NVS 及迁移故障、流式 WAV 上传、七表情、姿态不重复、30 分钟边界与请求隔离；ASan/UBSan |
| UI | 同一 LVGL 9.5、字体和资源渲染 240×320 页面；Web 实际点击验证开心、困倦、姿态切换及历史恢复 |
| Device tests | NOT RUN：未检测到 Passport USB 串口，本轮未刷写或打开串口 |
| Unverified | 真机按键/录音、Flash 写入丢音、TLS 内存峰值、真实模型 JSON/两轮追问/种子不外露、断电恢复、电量与续航 |

Web 页面使用示例内容，不录音、不请求模型，历史仅为内存演示。此前用户成功的 Web 音频测试不代表新固件已完成实网或硬件验收。固件完整回答上限 2047 UTF-8 字节，总响应 16 KiB；未知字形显示 ?，保存原文不变。设备当前无触摸输入，不运行 3D 引擎。

## 固件身份

应用大小 3,914,960 字节 / 分区 7,208,960 字节；合并镜像 4,046,032 字节。`passport-cubee-0.2.0-full.bin` 从 **0x0** 刷写；不能用应用单独镜像代替。

- full.bin SHA-256：`830e3cb3d51643f45f781654b2edc85cb928329f98488bdabf3c9eb415aca9a2`
- 匹配 ELF SHA-256：`6813b1216ebbf87f354e9e7b5844fd43aa676a3fd83256f528c90faec897adc6`
- `passport-cubee-0.2.0-debug.zip`：匹配的 ELF、MAP、合并/应用/引导/分区镜像、flash_args、原始 manifest。归档及导出文件均已逐项校验。
- 原始档案：`firmware/build/firmware/830e3cb3d51643f45f781654b2edc85cb928329f98488bdabf3c9eb415aca9a2/`。

合并刷写会替换当前玩法，并可能重置设置和记录；保留数据需另行核对兼容分区及分段刷写。当前配置保存在未加密 NVS，配网使用 WPA2 热点上的本地 HTTP。没有把用户 Key、录音、回答编进固件。

## 来源与重建

- [FoloToy/ai-passport 固定提交](https://github.com/FoloToy/ai-passport/tree/c1edee11d69904eb9ff5040f368ad4980f40eeb5)，MIT；采用其 BSP、开发规范、工具与完整门禁 `firmware/tools/validate.sh`。
- [Bible Strong Avatar Lab](https://avatars.bible-strong.app/)，[原始 Cubee 模型](https://avatars.bible-strong.app/characters/cubee.avatar.json)；@bible-strong/avatar-core 1.2.0，MIT。21 张 96×96 图片通过官方模型投影生成，原始模型/SVG/PNG/许可保留在仓库。
- `firmware/tools/cubee-assets/`：锁定 avatar-core 1.2.0、resvg-js 2.6.2，运行 npm ci 和 npm run generate 可复现当前资产。LVGL ARGB8888 常量总计 774,144 字节像素。
- [Noto CJK](https://github.com/notofonts/noto-cjk)，SIL OFL 1.1；字体来源和生成说明保留在仓库。
- [方舟 Responses](https://console.volcengine.com/ark/region%3Acn-beijing/docs/responses-api-text-generation)、[上下文管理](https://docs.volcengine.com/docs/ark/context-management?lang=zh)。模型暂存有期限，previous_response_id 不是永久记忆。

## 下一步真机验证

将设备开机，用支持数据传输的 USB 线连接电脑。需要单独确认刷写这份镜像后，再做按键、配网、两轮语音问答、重启记录及随机想法限频验收。

[passport-build 技能](https://github.com/FoloToy/ai-passport/blob/c1edee11d69904eb9ff5040f368ad4980f40eeb5/skills/passport-build/SKILL.md)要求：“Building or packaging alone does not authorize USB flashing, Git writes, or a release.” 因此本次开发授权不包含刷机。
