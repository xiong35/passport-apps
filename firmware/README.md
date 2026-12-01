[简体中文](README.zh_CN.md)

# Passport Apps firmware

ESP32-C3 / 8 MB / ESP-IDF 5.5.3. The launcher offers Cubee voice Q&A, the offline Reef observation window, and Device Settings. Device acceptance is pending.

The compiled entry point is `main/passport_main.c`; the original `main/main.c` and demos remain uncompiled reference/test fixtures. Reused BSP and tools come from [FoloToy/ai-passport](https://github.com/FoloToy/ai-passport/tree/c1edee11d69904eb9ff5040f368ad4980f40eeb5), under [MIT](LICENSE).

Activate ESP-IDF 5.5.3, then run `./tools/validate.sh`. This retains all upstream gates and adds `tools/test-chat.sh` (host compiler with ASan/UBSan; exact SDK cJSON). Build outputs remain ignored. Do not infer device acceptance from a build.

See the [application specification](../apps/chat/docs/product-plan.md), [integration](../apps/chat/docs/integration.md), [acceptance plan](../apps/chat/docs/acceptance.md), [references](../apps/chat/docs/references.md), and [font provenance](docs/chat-font.md).

The partition table differs from upstream: NVS 88 KiB, PHY 4 KiB, factory at `0x20000` (7424 KiB), audio scratch at `0x760000` (640 KiB, up to 20 seconds). Only flash a verified merged image at `0x0` after authorization. It can reset stored settings/answers. For an earlier Passport layout, upgrade the application first and the partition table second, preserving the NVS and PHY sectors. Subsequent updates with the same layout can update the application only at `0x20000`.


Reef uses three observation scenes with 101 animated catalogue entries. The first observation starts on the nearshore reef, followed by open sea and deep sea. The scene advances at midnight and noon in device time. While observing, visitors leave through the edges before the scene changes. An upgrade preserves catalogue discoveries and starts a new cycle on the nearshore reef. Up follows the selected visitor, Down returns to the wide view, OK selects the next visitor, holding OK opens the catalogue, holding Down in the 4×4 catalogue grid scrolls two rows per repeat, and holding Up opens the menu to resume observing, open the catalogue, or return to the launcher. Hold OK on Reef in the launcher to keep the display awake during that session. The catalogue stores discovery status in NVS. Unencountered entries show their observation scenes and “???” in place of the introduction. Discovered entries show a reference size and two sentences about habitat or behavior. Reef uses local time (default UTC+8) once the device clock is valid. Device Settings can sync the clock over saved Wi-Fi or from a browser connected to the Passport hotspot. Cubee uses the shared clock and synchronizes it when required for TLS. Reef can run offline with a dim shallow-water palette before that.

The Reef frame data lives in Flash as RGB565 with a separate 8-bit alpha plane; light layers use alpha-only masks. To repack the approved PNGs with ffmpeg installed, run from the repository root:

```sh
python3 firmware/tools/pack-reef.py apps/reef/assets/library-v3.0 \
  apps/reef/docs/animal-catalogue-v1.md /tmp/reef-packed
```

Copy the resulting data to `firmware/assets/images/reef/reef_images.bin` and the descriptor source to `firmware/main/reef_assets.c`.

### Device Settings

Open Device Settings from the launcher. The hotspot page offers three separate actions for Wi-Fi, browser-time synchronization, and Ark credentials. Use the HTTP address on the device screen. Long-press Up to close the hotspot, which also closes after five minutes. Saved credentials take effect when an app next connects.

Choose Network Test in Device Settings to check Wi-Fi and Ark HTTPS reachability. The probe uses an unauthenticated HEAD request and does not call inference.

Clear All Data opens a confirmation screen with Cancel selected. Confirming erases local Wi-Fi and Ark settings, Cubee history, temporary recordings, Reef discoveries and observation progress, and the device clock before restarting. This cannot be undone. Firmware and Ark cloud records are unaffected.
