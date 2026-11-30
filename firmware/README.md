[简体中文](README.zh_CN.md)

# Passport Chat firmware

ESP32-C3 / 8 MB / ESP-IDF 5.5.3. This derivative implements a dark, Chinese voice-question/text-answer app. It does not yet include Reef or the two-app launcher. Device acceptance is pending.

The compiled entry point is `main/chat_main.c`; the original `main/main.c` and demos remain uncompiled reference/test fixtures. Reused BSP and tools come from [FoloToy/ai-passport](https://github.com/FoloToy/ai-passport/tree/c1edee11d69904eb9ff5040f368ad4980f40eeb5), under [MIT](LICENSE).

Activate ESP-IDF 5.5.3, then run `./tools/validate.sh`. This retains all upstream gates and adds `tools/test-chat.sh` (host compiler with ASan/UBSan; exact SDK cJSON). Build outputs remain ignored. Do not infer device acceptance from a build.

See the [application specification](../apps/chat/docs/product-plan.md), [integration](../apps/chat/docs/integration.md), [acceptance plan](../apps/chat/docs/acceptance.md), [references](../apps/chat/docs/references.md), and [font provenance](docs/chat-font.md).

The partition table differs from upstream: NVS 88 KiB, PHY 4 KiB, factory at `0x20000` (7040 KiB), audio scratch at `0x700000` (1 MiB). Only flash a verified merged image at `0x0` after authorization. It can reset stored settings/answers. No device has been flashed in this implementation task.
