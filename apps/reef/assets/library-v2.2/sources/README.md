# 原图和提示词

每种生物使用内置 ImageGen 一次生成完整六帧。四种有定向重试，初稿和重试均保留。背景和光效逐层生成，一共八张。

- [01–10 图鉴研究](a/research.md) · [初始提示词](a/prompts.md) · [蝠鲼复试提示词](a/08-retry-prompt.txt)
- [11–20 图鉴研究](b/research.md) · [初始提示词](b/prompts.md) · [洪堡鱿鱼复试提示词](b/18-retry-prompt.txt)
- [21–30 图鉴研究与相位](c/research.md) · [海荨麻复试提示词](c/25-retry-prompt.txt) · [蜘蛛蟹复试提示词](c/28-retry-prompt.txt)
- 环境使用 env 下的同名 PNG 与 TXT。
- [导出清单](../manifest.json)含每项选中的原图文件名、有效提示词、研究链接和像素测量。

原始 PNG 保持生成文件字节。色键工作底色、原始比例、原始分格和色数与导出文件有差异时，分别查看原图与清单的对应字段。
