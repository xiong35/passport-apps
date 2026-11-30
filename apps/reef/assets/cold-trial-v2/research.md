# 冷启动试跑研究
日期：2026-11-27。只读仓库 AGENTS.md、cold-start-trial-v2.md、design-standards-v2.md、animal-catalogue-v1.md，以及 imagegen 技能/提示词指南；视觉检查主基准 humpback-scale-v4-refined-ocean.png。未读聊天或历史记忆。

## 尺寸与动作证据
- 公子小丑鱼 *Amphiprion ocellaris*：成体，选定 0.08 m。ADW Physical Description 给出平均长度 80 mm、上限 110 mm；页面没有明确 SL/TL，故保留“来源未区分的 length”，不擅自声称严格全长。S档轴长20逻辑像素，5色、2层、默认1倍。来源：https://animaldiversity.org/accounts/Amphiprion_ocellaris/ （Physical Description）。
- Marcoux & Korsmeyer 2019 原始论文摘要明确本种同时用胸鳍与尾鳍游动；所选短程缓游取这一动作，不制作转向。小幅侧向尾摆与胸鳍划动、稳定前体是像素艺术简化；摘要不提供逐帧相位、滞后或停歇时长，不能称作实测。来源：https://pubmed.ncbi.nlm.nih.gov/30659085/ （Abstract，第2段）；正式论文：https://journals.biologists.com/jeb/article/222/4/jeb191791/20856/Energetics-and-behavior-of-coral-reef-fishes 。选120ms/帧，720ms周期是设计值；不安排停歇，不捏造视频秒数。
- 巨型蝠鲼 *Mobula birostris*：成体、盘宽，选4m。NOAA Framework PDF第2页记成体通常达到约4m盘宽，另有8.8m传闻记录，后者不作本次校准。来源：https://media.fisheries.noaa.gov/2022-09/Giant-Manta-Ray-Framework.pdf 。XL，72逻辑像素、10色、3层、默认2倍。非平均值，标 typical approximate endpoint。
- Fish, SICB meeting abstract “Swimming kinematics of manta rays” 的正文（旧名Manta birostris）直接支持胸鳍振荡、鳍尖近正弦轨迹、鳍可弯曲、躯干少俯仰/升沉。来源：https://sicb.org/abstracts/swimming-kinematics-of-manta-rays-oscillatory-winged-propulsion-by-a-large-pelagic-batoid/ 。头鳍卷起依据NOAA第2页。选500ms/帧、3s循环；小幅鳍缘滞后是艺术简化，未当作来源测值。尾巴不作鳗形主要推进，不加毒刺。

## 逐帧计划（生成前制定）
|k|相位|小丑鱼尾部/胸鳍|蝠鲼双胸鳍|固定部位|
|---|---|---|---|---|
|0|0|中位向近侧/起划|平展上行|头、前躯干、花纹|
|1|1/6|近侧/展开|抬升，后缘略滞后|同上|
|2|2/6|近端转回/收拢|上极附近开始下行|同上|
|3|3/6|中位向远侧/收起|平展下行，后缘略高|同上|
|4|4/6|远端/起划|下极附近|同上|
|5|5/6|返中/半展|向上回程，后缘略低|同上|

相机：小丑鱼朝左微俯侧视；蝠鲼朝上前背斜视。全部六帧无首尾重复。小鱼32×24 cell/96×48图集，蝠鲼96×96 cell/288×192图集。相位、相机、振幅是试跑选择，不是新产品锁定参数。

## 环境
热带浅水无动物底图与透明光效分开。目标120×160，设备显示240×320。D=1，phi=0；T=12s，a(t)=0.10+0.04sin(2πt/12)。0/3/6/9/12秒分别0.10/0.14/0.10/0.06/0.10。普通source-over；PNG alpha只乘一次runtime opacity。省略particles。两物种用分开的观察窗口，不声明同一微栖地；不包含宿主海葵，不是完整生态场景。

## 来源与许可
原始生成图由OpenAI内置ImageGen生成，非下载第三方照片；参考仓库主基准用于视觉校准，其原作者/许可未在本次读取文档中提供，记录为待核实。外部文献仅作事实依据，不复制其图片。试跑未授予第三方资产许可，不宣称生产可用。
