# 海洋观察窗 · 视觉与素材生成规范 v1

> 已由 [v2](design-standards-v2.md) 取代。v1仅保留为历史记录，尤其不能再按单姿态、光束烘焙背景和未量化尺寸的方式制作。

2026-11-27。本轮只做设计和候选原稿，未接入程序、导出设备格式或进行真机验证。

## 1. 视觉基准与确认范围

已认可的基准：humpback-scale-v4-refined-ocean.png。特点是**中等细节的动物、清楚的像素簇、更细的海水纹理、安静而有深度的海洋**。

- 大动物要有近处经过的体量，不能缩成小图标。允许结构和少量明暗层次，不恢复第一版细碎纹理和精细插画质感。
- 小动物必须更小、更简单。不能只在大型动物提示词中替换物种名和尺寸数字。
- 背景像素密度可以高于小动物；用细颗粒、低对比度光束与水层表现，不用粗大横向色带。
- “压迫感”来自体量、距离和缓慢移动，不来自攻击、恐怖表情。
- 确认画风不代表所有新素材都已通过解剖、透明度和生产资源验收。

## 2. 原图尺寸、逻辑像素、显示尺寸分别控制

生成原图是工具输出的大幅 PNG；逻辑像素决定细节预算；屏幕显示尺寸决定动物在 240×320 观察窗中的大小。提示词写了“96 像素”并不代表输出文件真的只有 96 像素宽。

下表为落地目标，需在设备比例中校准；不是声称生成图已精确命中。

| 档位 | 逻辑像素参考 | 默认显示参考 | 细节 |
| --- | --- | --- | --- |
| 鲸、鲸鲨 | 长边约 80–100 格 | 宽 180–216 像素，屏宽的 75%–90% | 8–12 组主色，鳍尾、腹部、关键花纹 |
| 巨型蝠鲼 | 约 64–80 格宽，按体态定高 | 宽 140–190 像素 | 宽轮廓、头鳍、肩部色斑 |
| 公子小丑鱼等小鱼 | 约 16–24 × 10–14 格 | 宽 16–28 像素 | 4–5 组主色，色带、轮廓、小眼点 |
| 本轮海荨麻水母 | 伞宽 10–16 格，全高 24–36 格 | 宽 14–24、高 28–48 像素 | 伞体、口腕、少量触手线 |
| 管眼鱼等特征小生物 | 约 28–40 × 16–24 格 | 宽 28–40 像素 | 正确解剖和少数辨识点 |
| 背景 | 约 120×160 的细像素密度作为生成参考 | 240×320 全屏 | 细颗粒与低对比度水层，中心安静 |

这些是观察设计中的相对尺度，不是把全部自然体长精确等比压进一屏。海荨麻水母的档位不能套给巨型幽灵水母。近看仍可放大，小生物不默认成为铺满屏幕的主角。

大型动物入场、离场可部分越界，完整经过时应有机会看全轮廓。不能为体量而永久截断辨识部位，也不强抢用户正在观察小生物的镜头。

## 3. 动物与背景分开生成

### 动物

- 一张一个具体物种、一只个体、一个姿态；不含名字、UI 或海洋背景。
- 用学名绑定身份。图鉴中的栖地、辨识特征和禁画项优先于视觉美化。
- 大动物可有 3–4 层明确明暗面；小动物优先平涂，省略细鳞、鳍条和玻璃高光。
- 不能只给高精度插画加像素轮廓；交付版需检查规则网格与清晰色块。
- 视角按物种选取。鲸尾、鱼尾、蝠鲼胸鳍、底栖动物的接地关系不能套用同一模板。
- 颜色服从真实物种，不把所有生物染蓝；不加拟人笑脸和夸张眼睛。

### 透明度和发光

- 请求真实 alpha；完整保留鳍、尾、触手。
- 禁止外扩光晕、彩色雾、投影、羽化轮廓和假透明棋盘。
- 半透明组织不等于周围海水发光；水母组织之间的空隙应透明。
- “有 alpha 通道”不等于透明正确。分别放在浅色、深蓝、灰色底上检查脏边、光晕和断裂。
- 本轮多次写明 no glow，仍生成了光晕。此项必须验收，不能把提示词当作结果证明。
- 非发光动物不能因小尺寸难看清而被画成灯泡。发现提示是独立 UI，不烘焙进动物。

### 背景

- 背景不含可收集动物、鱼影、眼睛、文字或 UI。
- 热带浅礁：适量水面光、边缘礁石、少量沙地；中心留空。公子小丑鱼还需要后续匹配正确宿主海葵，当前空背景尚未完成这个生态组合。
- 温带开放水域：大片蓝色水体；不加热带珊瑚，不把海底固定画进所有场景。
- 深海中层：暗水、极少悬浮颗粒；无明亮太阳光束、月亮、海底遗迹或发光植被。观察补光不冒充动物发光。
- 中央约三分之二区域低对比度，颗粒不能铺满全屏；动物对比度高于背景。
- 同一画风不代表背景可以任意互换。按海域、水层、水温和底质组合。
- 真实 12 小时对应游戏一天的方案保留；浅水有日夜色彩变化，深海不硬套正午阳光。

## 4. 可复用提示词

完整实际调用、参考关系、文件和状态见素材目录中的 prompts.json 与 prompt-study.md。下面是制作模板；旧失败提示词只作为试错记录保存。

### 大型动物

~~~text
Use case: species-accurate pixel-game creature asset.
Reference: approved whale screen ONLY for pixel style and shading.
Subject: ONE [scientific name], [anatomical markers and natural pose].
Logical detail budget: about [80–100] pixels along the long axis.
Refined moderate-detail 16-bit pixel clusters, crisp stepped silhouette,
3–4 broad shading planes, 8–12 main color groups, selective species markings.
Screen role: a close large visitor occupying about 75–90% of a 240-pixel-wide scene.
Do not increase tiny texture just because the animal is physically large.
Complete specimen on genuine transparent alpha, all tips visible.
No ocean, text, glow, halo, blur, shadow, extra animals, cartoon face or dense microtexture.
Anatomical exclusions: [specific errors to avoid].
~~~

### 小型动物

~~~text
Use case: TINY low-resolution game sprite, NOT a detailed specimen illustration.
Subject: ONE [scientific name], [2–3 essential identifying features].
Logical grid: only [e.g. 20×12] pixels; secondary creature in a 240×320 scene.
Use 4–5 flat colors and a few deliberate square clusters. Eye at most one pixel.
Omit scales, fin rays, internal structures and realistic highlights.
Keep [essential color bands / body outline / arm arrangement].
Animal occupies a small area within a generous transparent canvas.
True alpha; no glow, aura, haze, shadow, gradients, text or decoration.
Do not apply the large-animal detail standard.
~~~

画布中的占比只是帮助模型理解“小”，不是最终显示尺寸。应按紧包围盒与目标屏幕检查；不能靠缩小精细大图来假装完成简化。

### 背景

~~~text
Standalone portrait 3:4 pixel-ocean background for a 240×320 display.
Reference: approved ocean screen for environmental pixel density only.
Habitat: [region / water layer / temperature / substrate].
Fine pixel clusters, subtle irregular dithering, restrained particles,
low-contrast depth layers; central 65% quiet and open for creatures.
Lighting: [daylight in shallow water OR no solar shafts in deep midwater].
No animals or silhouettes, text, UI, frame, fantasy ruins or decorative stars.
No giant horizontal block bands, photorealism, blur or dense high-contrast noise.
~~~

### 单项纠偏

~~~text
Preserve [species / pose / composition / approved style].
Change ONLY [specific defect].
Keep [approved size and detail budget] unchanged.
Use [primary-source reference] only for [named anatomical region].
Do not copy the photograph's background, texture, lighting or crop.
~~~

解剖错误先查真实影像，不继续堆形容词。管眼鱼修订使用 MBARI 的局部实拍核对头罩和眼睛；这不能证明全身已经核验。

## 5. 本轮试错与结论

| 阶段 | 反馈或观察 | 结论 |
| --- | --- | --- |
| 初版鲸鲨、蝠鲼 | 太清晰、太精细 | 淘汰精细插画加像素边缘的方向 |
| 极简小鲸鲨 | 风格改善，大动物仍小 | 显示尺度与细节预算分开 |
| 简化大鲸鱼场景 | 体量有了，但动物和海洋细节不足 | 大动物中等细节、海水细像素 |
| refined-ocean 座头鲸场景 | 用户确认“这个不错” | 作为画风和构图基准 |
| 批量小丑鱼、水母 | 用户认为太大、太精细 | 淘汰；用独立的小型模板重试 |
| 批量管眼鱼第一版 | 用户认为不符合实际 | 淘汰；实拍辅助重新绘制 |
| 多张透明候选 | 仍有光晕、模糊色边 | 仅作候选，不标记可用精灵 |

小型修订版与管眼鱼修订版还需用户确认。背景、鲸鲨和蝠鲼的新试图同样不自动等于已获认可。

## 6. 动画、命名和验收

先定静态母版，再制作同一形象的动作。画布、锚点、体长、花纹、色板、视角需稳定；不逐帧独立生成后直接拼接。帧数按动作和设备资源确定，不统一强制为 4 或 8 帧。自然摆鳍、摆尾和位移即可，不加入点击讨好或追逐玩法。

文件名包含物种/栖地、版本、用途。记录完整提示词、生成工具、参考来源、修改原因、审核状态。提示词不能保证逐像素复现。大幅原图不得直接全尺寸解码到设备；色深、压缩、内存和帧率另行测量。

每份候选必须检查：

1. 学名与身体结构；参考不足的部分标记待核对。
2. 放入 240×320 看大小；不能只看聊天中放大的独立原图。
3. 大小动物分级；小动物不细碎，背景不抢主体。
4. 无光晕、脏边、假透明；细触手、尾部不断裂。
5. 栖地与日夜搭配正确；图鉴和观察窗使用一致形象。
6. 实际网格、色板和设备资源通过验证后，才升级为生产资产。

本轮工具为内置 ImageGen。第三方实拍仅作科学核对，不随生成资产发布，不宣称其为原创照片或自由许可素材。本轮没有做程序或 Git 修改。

## 7. 来源与实验记录

- [30 种动物图鉴](animal-catalogue-v1.md)：各物种资料和生态约束。
- [MBARI · 管眼鱼](https://www.mbari.org/animal/barreleye-fish/)：透明头罩、可转动管状眼、平展鳍与悬停。
- [蒙特雷湾水族馆 · Barreleye](https://www.montereybayaquarium.org/animals-the-ocean/animals-a-to-z/barreleye)：本轮头部核对所用 MBARI 实拍来源。
- [全部试图与实际提示词](../assets/studies-20261127/prompt-study.md)。

