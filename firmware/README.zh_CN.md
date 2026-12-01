[English](README.md)

# Passport Apps 固件

ESP32-C3 / 8 MB / ESP-IDF 5.5.3。启动器提供 Cubee 语音问答、离线海洋观察窗和设备设置。

项目入口为 [main/passport_main.c](main/passport_main.c)。板级支持层和工具来自 [FoloToy 固定快照](https://github.com/FoloToy/ai-passport/tree/c1edee11d69904eb9ff5040f368ad4980f40eeb5)，沿用 [MIT 许可](LICENSE)。

激活 ESP-IDF 5.5.3 后在本目录运行 `./tools/validate.sh`。它会执行仓库检查、BSP 和应用主机测试，再构建、合并和校验固件。产物保存在 `build/`。

[Cubee](../apps/chat/README.md) · [Reef](../apps/reef/README.md) · [ESP-IDF / BSP](docs/README.zh_CN.md)

分区已调整为 88 KiB NVS、4 KiB PHY、从 `0x20000` 开始的 7424 KiB 应用和从 `0x760000` 开始的 640 KiB 临时录音区（最长 20 秒）。经验证的合并镜像从 `0x0` 刷入，可能重置设置和阅读记录；刷机仍需用户另行确认。从旧版 Passport 布局升级时，先写应用再写分区表，保留 NVS 和 PHY 扇区。后续使用同一布局时，可只更新 `0x20000` 的应用区。

海洋观察窗包含三个观察场景、101 个图鉴条目及详情。首次从珊瑚礁开始，依次轮换到外海和深海，按设备时间每天 00:00 和 12:00 进入下一个场景。持续观察时会等画面中的访客游出后切换。升级后保留旧图鉴的发现记录，并从珊瑚礁开始新一轮。上键近看当前目标，下键回远看，确定键换目标，长按确定打开图鉴，图鉴为 4×4 网格，长按下键每次下移两行，长按上键打开菜单，可继续观察、打开图鉴或直接返回启动器。在启动器选中海洋时长按确定进入，可在这次观察时保持亮屏。图鉴保存在 NVS。尚未相遇的条目也可查看详情，其中显示出现场景和「???」介绍。相遇后显示参考体型和两句栖地或习性说明。游戏时钟默认使用 UTC+8 的设备时间，可在设备设置中联网校时，也可用热点网页同步手机或电脑时间。Cubee 使用同一个设备时钟，并在 TLS 连接需要时补做校时。海洋在时钟待校准时仍可离线使用，浅水显示偏暗配色。

图像只读数据直接放在 Flash。安装 ffmpeg 后，在仓库根目录重新打包：

```sh
python3 firmware/tools/pack-reef.py apps/reef/assets/library-v3.0 \
  apps/reef/docs/animal-catalogue-v1.md /tmp/reef-packed
```

生成的二进制放入 `firmware/assets/images/reef/reef_images.bin`，图像描述源文件放入 `firmware/main/reef_assets.c`。

### 设备设置

从启动器进入设备设置。连接设备屏幕所示的热点，用浏览器打开屏幕所示的 HTTP 地址。网页可分别保存 Wi-Fi、同步当前手机或电脑时间、保存方舟配置。长按上键关闭热点，也会在开启五分钟后自动关闭。配置在应用下次联网时生效。

在设备设置中选择「网络连接测试」，可分别检查 Wi-Fi 和方舟 HTTPS 是否可达。探测使用无凭据的 HEAD 请求，不调用模型。

「清除所有数据」默认选中「取消」。选中「确认清除」后，设备会清除本机 Wi-Fi 和方舟配置、Cubee 记录、临时录音、海洋图鉴与其他观察进度，并重置设备时间后重启。操作不可恢复，固件和方舟端的记录不受影响。
