[English](chat-font.md)

# 问答中文字库

Source: https://github.com/notofonts/noto-cjk/blob/main/Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Regular.otf

SHA-256: `2c76254f6fc379fddfce0a7e84fb5385bb135d3e399294f6eeb6680d0365b74b`. Retrieved 2026-11-27. License: [SIL OFL 1.1](../assets/fonts/OFL.txt). Converter: [lv_font_conv 1.5.3](https://github.com/lvgl/lv_font_conv).

```sh
npx lv_font_conv@1.5.3 --font NotoSansCJKsc-Regular.otf \
  --range 0x20-0x7e,0xb7,0x3000-0x303f,0x4e00-0x9fff,0xff00-0xffef \
  --size 16 --bpp 2 --format lvgl \
  --lv-font-name passport_cjk_16 --lv-include lvgl.h \
  -o assets/fonts/passport_cjk_16.c
```

正文使用 16 px 压缩字库，行高 31 px。页脚使用独立的 12 px 子集。两个生成文件的头部都保留转换参数，见[正文字库](../assets/fonts/passport_cjk_16.c)和[页脚字库](../assets/fonts/passport_cjk_12.c)。新增固定文案后运行 `python3 tools/check_glyphs.py` 检查覆盖。动态回答缺字时显示问号，本机保留原文。
