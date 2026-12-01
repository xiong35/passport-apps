[简体中文](chat-font.zh_CN.md)

# Chat font

Source: https://github.com/notofonts/noto-cjk/blob/main/Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Regular.otf

SHA-256: `2c76254f6fc379fddfce0a7e84fb5385bb135d3e399294f6eeb6680d0365b74b`. Retrieved 2026-11-27. License: [SIL OFL 1.1](../assets/fonts/OFL.txt). Converter: [lv_font_conv 1.5.3](https://github.com/lvgl/lv_font_conv).

```sh
npx lv_font_conv@1.5.3 --font NotoSansCJKsc-Regular.otf \
  --range 0x20-0x7e,0xb7,0x3000-0x303f,0x4e00-0x9fff,0xff00-0xffef \
  --size 16 --bpp 2 --format lvgl \
  --lv-font-name passport_cjk_16 --lv-include lvgl.h \
  -o assets/fonts/passport_cjk_16.c
```

Body text uses the compressed 16 px font with a 31 px line height. The footer uses a 12 px subset. The headers of the [body font](../assets/fonts/passport_cjk_16.c) and [footer font](../assets/fonts/passport_cjk_12.c) record their converter arguments. Run `python3 tools/check_glyphs.py` after editing UI strings. Unsupported characters in dynamic answers display as question marks. The original text is stored.
