[English](chat-font.md)

# 问答中文字库

Source: https://github.com/notofonts/noto-cjk/blob/main/Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Regular.otf

SHA-256: `2c76254f6fc379fddfce0a7e84fb5385bb135d3e399294f6eeb6680d0365b74b`. Retrieved 2026-11-27. License: [SIL OFL 1.1](../assets/fonts/OFL.txt). Converter: [lv_font_conv 1.5.3](https://github.com/lvgl/lv_font_conv).

```sh
npx lv_font_conv@1.5.3 --font NotoSansCJKsc-Regular.otf \
  --range 0x20-0x7e,0x3000-0x303f,0x4e00-0x9fff,0xff00-0xffef \
  --size 16 --bpp 2 --format lvgl \
  --lv-font-name passport_cjk_16 --lv-include lvgl.h \
  -o assets/fonts/passport_cjk_16.c
```

生成的静态位图留在 Flash；启用 `CONFIG_LV_FONT_FMT_TXT_LARGE=y` 和 `CONFIG_LV_USE_FONT_COMPRESSED=y`，由 LVGL 无损解码压缩字形。除 ASCII 电量栏外，应用所有标签均显式使用此字库。包含 21,361 个字形，实际行高 31 像素。覆盖 ASCII、基本中日韩统一汉字和标点，不覆盖所有 Unicode。动态缺字显示 `?`，原回答字节仍保存。固定文案通过字形检查；主机 LVGL 渲染不能替代物理屏幕验收。
