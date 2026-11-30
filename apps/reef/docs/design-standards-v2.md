# 海洋观察窗 · 素材制作规范 v2.1
2026-11-27。本文取代 v1 中的背景、单姿态生成、尺寸及动画约定；旧图和 v1 只作实验记录。本轮允许设计文档、图片试制与独立验收预览，不修改 App/固件代码，不操作 Git。

## 0. 新执行者从这里开始
1. 读本文与 animal-catalogue-v1.md，确定具体学名、栖地和本次表现的生命阶段。
2. 查真实尺寸与运动证据，写 research.md；再选像素档位，写 manifest.json 和逐帧计划。
3. 一次生成一个物种的一整组连续动作帧，背景底图与周期光效分别生成。
4. 按真实显示尺度播放，检查透明度、帧一致性和循环接缝；失败如实记下，不用提示词代替验收。
5. 记录完整提示词、来源、原图、参考关系与测量结果。未导出/测量的目标字段不能填成实际值。
冷启动试跑任务见 cold-start-trial-v2.md。首次冷启动使用的 v2.0 原文已冻结在 assets/cold-trial-v2/spec-used-v2.0.md；本版新增侧视与占屏规则，不追改旧试跑结论。

## 1. 已确认的风格基准
主基准：[座头鲸与海洋](../assets/studies-20261127/humpback-scale-v4-refined-ocean.png)。
大体量、中等细节、明确的阶梯像素和 3–4 个主要明暗面；背景像素更细，有弱颗粒与深度。小动物不继承大动物的细节密度。
辅助参考：batch-whale-shark-v1.png；旧 batch-manta-v1.png 不再作为视角参考。只取像素风和体形层次，不自动认定解剖或透明边缘合格。其余小型动物旧稿不作为新母版。
主基准为本项目使用内置 ImageGen 生成的研究稿，生成记录及提示词见 ../assets/studies-20261127/prompts.json，不是外部实拍授权素材。
这是视觉校准，不是对旧大幅 PNG 测得了严格网格或色数。以下数值是本次固化的制作约束，必须用新产物验证。

## 2. 按实际大小量化细节

### 2.1 必填尺寸证据
每个物种记录：学名、生命阶段、size_metric、source_size_range、source_size_kind（平均/范围/最大）、reference_size_m、来源 URL 与日期。
reference_size_m 是本次要画的个体尺寸，不能把来源的最大值冒充平均值。应位于可靠来源支持的范围；若只能找到上限，明确标为以已知上限校准，不声称典型。
未查到可靠尺寸或运动证据，先标 blocked-research，不能凭名字“大/小”开画。其余 24 种同样执行此规则；本文不捏造尚未逐一核实的数据。

测量口径：
- 普通鱼、鲸豚、海龟、海蛇：来源定义的全长/体长，明确是否包含尾部；不能混用甲长与全长。
- 蝠鲼：盘宽（展开的胸鳍宽度），不是细尾长度。
- 水母：伞径；栉水母：主体长度。
- 章鱼、鱿鱼：优先胴长/外套膜长；细腕另记 full_extent_m。
- 蟹：甲宽；海星：腕端直径。
细尾、触手、腕可扩大画布范围，不能凭长度给主体加密纹理。尺度压缩用于小屏可读性，不宣称现实等比。

### 2.2 分档表：同一口径的主体特征尺寸 D
边界按表中闭开区间执行。所有尺寸单位 m。B 是主体特征轴的逻辑像素上限，不含额外细长附肢和画布留白。

| 档位 | D | B | 主体外接框最大面积（逻辑像素） | 不透明 RGB 色数上限 | 明暗层次上限 | 默认倍率 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| XS | 0 < D ≤ 0.03 | 12 | 144 | 4 | 1 | 1 |
| S | 0.03 < D ≤ 0.15 | 20 | 400 | 5 | 2 | 1 |
| M | 0.15 < D ≤ 0.50 | 24 | 576 | 6 | 2 | 1 |
| L | 0.50 < D ≤ 2.00 | 40 | 1600 | 8 | 3 | 1 |
| XL | 2.00 < D ≤ 5.00 | 72 | 5184 | 10 | 3 | 2 |
| XXL | D > 5.00 | 96 | 9216 | 12 | 4 | 2 |

面积是上限，不是要求填满方块；按真实纵横比绘制。B 从最接近最大展开姿态的一帧测定，其余帧允许自然缩短，不因透视变化重分档。
色数按全动作组共用调色板统计，透明色不计入 RGB 色数；不是每帧任意换一套颜色。体色斑纹是辨识信息，不增加无意义的装饰像素。S 档眼点通常 1 像素，不画鳞片、鳍条和玻璃反光。
默认显示倍率是整数：大动物 72×2≈144、96×2≈192 像素，保留已确认的压迫感；小鱼约 20 像素、水母伞径约 24 像素。远看/近看只改变镜头倍率，不凭空增加纹理。小动物近看若要独立细节版，必须另建近看资源预算，不能偷偷替换默认素材。

### 2.3 已试制物种的校准记录
下面的“选定尺寸”是本项目个体设定，不是新的生物学结论。

| 物种 | 尺寸来源事实 | 本次选定尺寸与口径 | 档位/B/颜色 | 默认显示 |
| --- | --- | --- | --- | --- |
| 公子小丑鱼 Amphiprion ocellaris | ADW 平均约 8 cm、上限约 11 cm | 0.08 m 体长 | S / 20 / 5 | 约20 px长 |
| 小口管眼鱼 Macropinna microstoma | MBARI 上限15 cm | 0.15 m 全长，以已知上限校准 | S / 20 / 5 | 约20 px长；头部细节在近看观察 |
| 太平洋海荨麻 Chrysaora fuscescens | 研究报告成熟伞径平均约25 cm、伸展触手约1 m | 0.25 m 伞径；附肢约1 m单列 | M / 24 / 6 | 伞径约24 px；全高目标≤72 px |
| 巨型蝠鲼 Mobula birostris | NOAA恢复资料成年盘宽约4 m，另有更大记录 | 4 m盘宽 | XL / 72 / 10 | 默认近景轮廓180–216 px宽，占屏75%–90%；3倍整数显示，固定侧视 |
| 鲸鲨 Rhincodon typus | Georgia Aquarium给出约5.5–9.8 m平均长度范围 | 7 m全长 | XXL / 96 / 12 | 约192 px长 |
| 座头鲸 Megaptera novaeangliae | NOAA体长上限约18 m；本版成体设定15 m | 15 m全长，设定值，非均值 | XXL / 96 / 12 | 约192 px长 |

来源：
- [ADW 小丑鱼](https://animaldiversity.org/accounts/Amphiprion_ocellaris/)
- [MBARI 管眼鱼](https://www.mbari.org/animal/barreleye-fish/)
- [海荨麻研究](https://pmc.ncbi.nlm.nih.gov/articles/PMC4848628/)
- [NOAA 蝠鲼恢复资料](https://media.fisheries.noaa.gov/2022-09/Giant-Manta-Ray-Framework.pdf)
- [Georgia Aquarium 鲸鲨](https://www.georgiaaquarium.org/resource-center/deep-dive/whale-sharks/)
- [NOAA 座头鲸](https://www.fisheries.noaa.gov/species/humpback-whale)
资料存在个体、测法和地区差异时，记录差异，不挑最大的数字为增加像素找理由。

### 2.4 侧视与实际占屏（v2.1）
- 所有游动精灵默认水平侧视；需要特殊视角的物种单独声明，禁止自行改俯视。蝠鲼锁定与身体同深度的侧视，允许约10°斜侧以分开近远侧胸鳍；不得使用正面或俯视展开双翼图。
- 巨型蝠鲼仍按4m盘宽归XL，最多10色/3层，不因画大改变实际尺寸或细节等级。默认近景采用3倍整数显示；头至尾的可见轮廓目标180–216px，占240px屏宽的75%–90%。画布留白不计入占屏比例，远景可以更小。
- 侧视投影轴与原始盘宽不是同一长度。manifest分别记录 size_metric=disc_width、projected_axis=head_to_tail、logical_visible_width_target=60..72、display_scale=3，不能用透视投影倒推现实尺寸。
- 先检查主体是否有压迫感，再检查细尾是否虚增宽度：完整轮廓占屏达标但躯干过小也不通过。不可将每帧单独拉伸到相同宽度。
- 胸鳍做背腹方向振荡，近鳍遮挡远鳍，薄躯干保持水平；尾部被动跟随，不能误画成扇尾鱼或鸟翼。
- 新蝠鲼六帧修订单独保存于 assets/manta-side-v2.1/；它不属于原冷启动试跑。

## 3. 背景分层与周期光效

### 3.1 必须拆开
- base.png：不透明底图，仅水体固有色调、远近层次和静态地形；不得烘焙光晕、亮光束、波光、动物或UI。
- light.png：透明光效层，只有环境光晕/光束/波光遮罩，不带水色底、地形或动物。默认与 base 同一逻辑画布120×160，设备按2倍显示到240×320。
- 可选 particles：独立悬浮颗粒层，不贴进动物；试跑可先不做。
- sprite：动物自身；不得把环境光晕当成身体发光。
- UI：聚焦与记录提示，单独最上层。

合成顺序：base → 环境light → 远景/近景sprite → 可选前景颗粒 → UI。默认环境light在动物下方，避免把非发光动物的轮廓染成光晕。真实生物发光若有证据，可另设emission层，不与环境light混用。

底图可以有低对比度深浅色层，但不能把一张含明显光束的旧图仅改名为base。关闭light后光束/光晕必须消失，底图与动物本身仍清楚可见。

### 3.2 周期与合成约定
以下是艺术节律，不宣称为自然海水精确周期：
- 浅水周期 T=12 s，a(t)=D×[0.16+0.115×sin(2πt/T+φ)]。日间 D=1 时，运行时不透明度在 0.045–0.275 之间连续变化。
- D是昼夜亮度包络：夜0.1、黎明/黄昏0.4、白天1，阶段间平滑插值；游戏昼夜仍按真实12 h对应一天。
- time t 为实时时间或持久时钟差，退出/进入不强制从最亮相位重播。试跑可使用预览的连续时钟。
- 深海中层：太阳光效层省略或D=0；如展示观察补光，另标observation_light，不套用明亮日照。补光以 24 秒为周期轻微变化，不透明度在 0.027–0.063 之间。
- 遮罩M(x,y)存于PNG alpha，色彩存于RGB。最终alpha=A_png×a(t)，普通source-over合成：Cout=Cfx×alpha+Cbase×(1-alpha)。颜色不得再乘一次PNG alpha以免变黑边。试跑报告说明所用合成模式。
- 原稿遮罩允许半透明；设备导出时建议8级alpha（0,36,73,109,146,182,219,255），是设备预算而非生成图已满足。节律透明度不反复量化成8级，以免跳变。
- 浅水光束随周期左右缓移，240px 画面最大偏移 ±6px。光层两侧留足延伸空间，海面场景只在水线下显示日照光束。深水补光位置固定。

需展示三态：仅base、仅light的透明预览、base+light在t=0/3/6/9/12秒。后者必须看到逐渐变化并平滑接回。

## 4. 先调研运动，再一次生成整组sprite

### 4.1 research.md 必填
每个动作至少一个本物种的原始研究、科研机构/水族馆资料或其真实影像，且资料必须实际支持所选动作。记录URL、具体段落/图号或视频时间段、事实摘要及适用物种；只有体长资料不算运动证据。
可以使用分类群证据，但必须说明适用范围与本物种差异；运动关键点不确定时选已证实的简单动作，不能伪造某秒的视频观察。
记录：推进部位、运动平面、身体稳定部位、附肢相位滞后、自然停歇、所选姿态与不该发生的变化。
自然运动事实与艺术简化分开：播放周期、振幅和帧数是设计值，除非来源有明确测量，不写成动物固定频率。
例如研究显示蝠鲼主要胸鳍振荡推进且躯干相对稳定，不能把它画成全身左右扭动的鳗形运动。[SICB研究摘要](https://sicb.org/abstracts/swimming-kinematics-of-manta-rays-oscillatory-winged-propulsion-by-a-large-pelagic-batoid/)

### 4.2 一次生成的含义
**每个物种、每个动作周期，一次ImageGen调用生成整张连续帧图集。** 不逐帧分别调用，不用几张随机姿态冒充连续动作，不拼不同个体。失败时整体重生成该动作组；单帧修补只可作为后续明确记录的修订，不能掩盖原始连续性失败。
一张图集只含同一物种、同一个体、一个动作，6帧为本轮默认；不足以表达时8帧并说明原因。六帧按3列×2行、从左到右再下一行排列；不把首帧重复成第六帧以制造停顿。
相位φk=k/N，k=0…N-1；末帧连接下一周期首帧。像素姿态变化遵循research中推进方向，漂移路径独立于帧内变形。需要停歇的自然动作可设非等时帧，记录durations_ms。
每帧计划先写表：序号/相位/主推进部位位置/次要附肢状态/哪些位置固定/持续时间。

### 4.3 一致性和画布
- 同一相机、朝向、光照、色板、固定身体锚点；禁止帧间缩放、物种变形、头部花纹漂移和器官增减。
- 保持全组统一cell尺寸。取所有帧完整轮廓联合包围盒，四边至少留2个逻辑像素；长触手不能越进相邻cell。
- 不画网格线、序号、文字和装饰边框。图集外与cell留白透明；固定间距由manifest声明。
- 图集目标像素尺寸是cell_w×cols、cell_h×rows。生成大图只是raw；若未落到严格整数网格与调色板，只能标raw-layout-candidate。
- 基础动物alpha默认0/255，透明组织可用4级（0,85,170,255）；不得把外扩雾当透明组织。
- 小鱼示例：cell32×24，3×2图集96×48，主体长≤20；侧视大蝠鲼示例：cell96×64，图集288×128；侧视投影主轴（头至尾）目标60–72逻辑px，完整胸鳍行程高≤52逻辑px，长尾保留在联合包围盒内。盘宽仍是分档的生物学口径，不能把侧视头尾轴当成实测盘宽。例子是待验证预算，不得强行挤压自然比例。

### 4.4 必备提示词
~~~text
Create ONE sprite atlas in ONE image-generation call: SAME [scientific name],
SAME individual, SAME scale, SAME SIDE-PROFILE camera at body depth (not overhead), SAME lighting, six successive frames
of ONE researched [action] cycle. Layout exactly 3 columns × 2 rows, row-major.
[Insert sourced movement facts; separate them from artistic simplifications.]
Frame phases: 0, 1/6, 2/6, 3/6, 4/6, 5/6. [Insert explicit per-frame pose plan.]
[Insert real size metric and chosen size, pixel tier, body-axis cap, cell size,
shared palette cap, fixed body anchor, permitted appendage motion.]
Keep head/body identity and markings constant. Do not translate the body between cells.
No repeated endpoint, no unrelated poses, no extra species or limbs.
Transparent surroundings, no halo, water, shadow, labels, grid lines or numbers.
Pixel style: approved reference, but enforce the chosen size-tier detail budget.
~~~

base提示词必须含：background only, NO light shafts/halo/caustics baked in, static low-contrast water/terrain, no animals/UI。
light提示词必须含：transparent overlay ONLY, no water-colored background/terrain/animals, shared canvas and coordinates, restrained pixel light mask for periodic opacity.
不把“光晕禁止”误读成环境light也不许存在；禁止的是动物外扩光晕和底图烘焙。

## 5. Manifest最小字段与验收
每个sprite记录：
scientific_name、life_stage、size_metric、source_size_kind、source_size_range、reference_size_m、source_urls、tier、body_axis_px_target、body_bbox_area_max、palette_max、display_scale、frame_count、columns、rows、cell_px_target、anchor_px、durations_ms、phase_plan、movement_evidence、raw_image、actual_image_px、measurement_status、prompt、references、review。
背景记录base/light独立文件、目标120×160、实际尺寸、合成顺序/模式、周期/透明度范围/昼夜D、是否深海观察补光。

验收必须区分“目标/测得/目视/未测”：
- 文件结构：真实尺寸、alpha是否存在、行列/帧数可否按统一cell分割。
- 标准化后数值：主体轴/外接框、共享不透明RGB色数、alpha级数；raw未标准化不得填通过。
- 连续性：固定身体参考点帧间漂移≤1逻辑像素（有研究依据的身体起伏例外需先声明）；稳定部位尺度变化≤5%；花纹与器官数量不变。
- 循环：至少播放3圈检查N-1→0，没有反向关节、瞬移、附肢消失；静态总览不能代替播放。
- 背景：关light不残留光束；仅light不包含水色底或地形；12s周期无跳切。深海无太阳光层。
- 屏幕：240×320实际逻辑尺寸检查大小分级；相邻大小类不能因画布留白被缩成同样大小。
- 对照浅/深/灰底检查脏边和halo。仅有RGBA不能判定合格。
raw轮廓预览统一记录alpha≥128阈值、源cell与显示cell尺寸；同时检查alpha>0外扩雾。阈值测量只作诊断，不能算清边或标准化。
raw生成未满足目标是生成失败或后处理待办，不自动说明spec不清楚；报告分开列出规范缺口、工具不遵循、物种研究不足和验收未完成。

## 6. 发布边界
所有试图、提示词、研究和验收报告落盘；第三方参考实拍不作为自有游戏素材发布。这里不锁定固件解码器、压缩、FPS或总资源容量。试跑预览可写独立HTML/必要脚本，不能借此修改正式App或操作Git。

浅水的昼夜差异同时体现在水体色调和日照强度。深水中层和深海海底保持固定配色。生物像素轮廓用相邻的体色和明暗块形成，避免连续黑色外描边，眼和局部阴影可保留深色。

## 7. 完整素材批次

[完整素材库](../assets/library-v2.2/index.html)与[验收记录](../assets/library-v2.2/review.md)由本规范导出。原图可使用不与物种颜色冲突的纯色工作底，成品须输出本规范要求的 alpha。工作底和原图字节保留在来源目录，不能把原图视为已通过的透明素材。每项的目标、实测、目视记录和未验证指标随清单归档。
