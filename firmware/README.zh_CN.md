[English](README.md)

# Passport 问答固件

ESP32-C3 / 8 MB Flash / 无 PSRAM / ESP-IDF 5.5.3。第一版为独立深色语音问答，尚未包含深海 App 或双 App 启动器，待真机验收。

实际编译入口为 `main/chat_main.c`；上游 `main/main.c` 和各 demo 只保留为参考及回归测试，不编入问答应用。BSP、依赖和验证工具来自 [FoloToy 固定快照](https://github.com/FoloToy/ai-passport/tree/c1edee11d69904eb9ff5040f368ad4980f40eeb5)，保留 [MIT 许可](LICENSE)。

激活 ESP-IDF 5.5.3 后运行 `./tools/validate.sh`。保留全部官方检查，并增加带 ASan/UBSan 的问答与存储主机测试。产物在忽略的 `build/` 下，合并镜像及对应 ELF 有哈希归档；构建成功不等于真机验收成功。

详见 [交互](../apps/chat/docs/product-plan.md)、[接口与存储](../apps/chat/docs/integration.md)、[验收计划](../apps/chat/docs/acceptance.md)、[参考资料](../apps/chat/docs/references.md)、[中文字库来源](docs/chat-font.zh_CN.md)。

分区已调整为 88 KiB NVS、4 KiB PHY、从 `0x20000` 开始的 7040 KiB 应用和从 `0x700000` 开始的 1 MiB 临时录音区。经验证的合并镜像从 `0x0` 刷入，可能重置设置和阅读记录；刷机仍需用户另行确认。本次没有刷机。
