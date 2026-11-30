<p align="right"><strong>简体中文</strong> · <a href="cubee-assets.md">English</a></p>

# Cubee 角色资产

Cubee 来自 [Bible Strong Avatar Lab](https://avatars.bible-strong.app/) 的 [原始模型](https://avatars.bible-strong.app/characters/cubee.avatar.json)。导出使用 MIT 授权的 @bible-strong/avatar-core 1.2.0，许可副本见 [LICENSE](../assets/images/cubee/LICENSE)。

## 文件与成本

[资产目录](../assets/images/cubee/) 保留 cubee.avatar.json、21 个 SVG、21 个 96×96 PNG 与 cubee_assets.c。PNG 用于预览；固件编入 C 的 LVGL ARGB8888 常量，字节顺序 BGRA，共 774,144 字节像素，不在设备上运行 3D 引擎。LVGL 透明合成至 RGB565 显示缓冲，不分配完整 21 张图片的 RAM 副本。

表情顺序为 neutral、happy、surprised、sad、confused、inspecting、sleepy；姿态顺序为 oblique、down、up，旋转参数分别为 [-8,-28,-8]、[22,12,5]、[-22,18,-12]。不包含正面或镜像左右侧头。源模型未修改，静止取样并仅保留七种表情；每个新回答选择不同于上次的姿态。

## 再生成

从 firmware 目录运行以下命令，使用锁定的 avatar-core 1.2.0 和 resvg-js 2.6.2。生成器输出与当前编译资产逐字节核对一致。

```sh
cd tools/cubee-assets
npm ci
npm run generate
```

[生成器](../tools/cubee-assets/generate.mjs) 根据保留的源模型导出 SVG、PNG、C 和头文件；更新资产后重新执行完整构建门禁。保留原许可，避免提交 node_modules。
