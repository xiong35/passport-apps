[简体中文](chat-font.zh_CN.md)

# Chat font

Source: https://github.com/notofonts/noto-cjk/blob/main/Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Regular.otf

SHA-256: `2c76254f6fc379fddfce0a7e84fb5385bb135d3e399294f6eeb6680d0365b74b`. Retrieved 2026-11-27. License: [SIL OFL 1.1](../assets/fonts/OFL.txt). Converter: [lv_font_conv 1.5.3](https://github.com/lvgl/lv_font_conv).

```sh
npx lv_font_conv@1.5.3 --font NotoSansCJKsc-Regular.otf \
  --range 0x20-0x7e,0x3000-0x303f,0x4e00-0x9fff,0xff00-0xffef \
  --size 16 --bpp 2 --format lvgl \
  --lv-font-name passport_cjk_16 --lv-include lvgl.h \
  -o assets/fonts/passport_cjk_16.c
```

Generated static bitmaps stay in Flash. Enable `CONFIG_LV_FONT_FMT_TXT_LARGE=y` and `CONFIG_LV_USE_FONT_COMPRESSED=y` for native lossless bitmap decoding; all app labels explicitly select this font except the ASCII battery indicator. The converter includes 21,361 glyphs; line height is 31 pixels. The requested ranges cover ASCII, basic CJK and punctuation, not all Unicode. Unsupported dynamic glyphs become visible `?`; original answer bytes remain stored. Firmware glyph checks cover fixed literals; host LVGL rendering checks layout, not the physical display.
