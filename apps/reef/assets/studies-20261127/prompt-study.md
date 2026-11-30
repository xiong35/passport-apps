# 海洋素材试制 · 提示词与结果记录

2026-11-27。使用内置 ImageGen，保留所有试验以便比较。只有 refined-ocean 座头鲸场景获得画风认可；其他文件不因此成为已通过验收的生产素材。完整机器可读记录见 [prompts.json](prompts.json)。

## 本轮状态

- 小丑鱼、水母第一批：因太大、太细而淘汰；tiny 修订版已生成，光晕仍不合格。
- 管眼鱼第一批：形态不合格，淘汰。新版本使用 MBARI 局部实拍核对头部，全身和最终像素化仍待核对。
- 鲸鲨、蝠鲼、三张独立背景：待用户审阅；透明边缘与精确像素网格仍需生产检查。
- 实拍仅在本机 work 中用于形态参考，不复制进仓库。照片来源：[蒙特雷湾水族馆 / MBARI](https://www.montereybayaquarium.org/animals-the-ocean/animals-a-to-z/barreleye)。
- 生成器的透明背景请求并不能保证没有光晕；PNG 结构检查也不能替代目视验收。

## 实际调用记录

### whale-shark-v1

- 文件：[whale-shark-v1.png](whale-shark-v1.png)
- 状态：rejected
- 参考：无图像参考
- 透明背景请求：是
- 目的：初轮风格探索

~~~text
Use case: scientific-educational.
Asset type: single isolated creature concept for a 240×320 pixel-art ocean observation game, not a scene or UI mockup.
Subject: ONE anatomically credible whale shark, Rhincodon typus, adult, entire animal visible. Broad flat head, terminal mouth at the front, small lateral eyes, five gill slits, paired pectoral and pelvic fins, two dorsal fins, heterocercal tail. Restrained white spots and pale transverse stripes across a blue-grey back, pale underside. No mammal features.
View: nearly lateral, slight elevated three-quarter view, head toward left, tail toward right, level unhurried swimming pose. Leave clear transparent margin around all fins and tail.
Style: refined natural-history pixel illustration. Crisp stepped contours and deliberate square color clusters; simplify into readable broad shapes, approximately a 160-pixel-wide logical sprite presented enlarged. Subtle blue-grey and muted teal, warm ivory spots, 12–16 visually distinct color groups, no black cartoon outline. Soft light from above defines form, no luminous outline.
Background: genuine transparent alpha, absolutely no ocean, floor, shadow, bubbles, particles, labels, border or checkerboard painted into the image.
Constraints: one animal only; no extra fins, no giant cute eyes, no smile, no fantasy bioluminescence, no text, no watermark. This is a still pose to establish a reusable identity, not an animation sheet.
~~~

### manta-v1

- 文件：[manta-v1.png](manta-v1.png)
- 状态：rejected
- 参考：无图像参考
- 透明背景请求：是
- 目的：初轮风格探索

~~~text
Use case: scientific-educational.
Asset type: ONE isolated giant oceanic manta ray (Mobula birostris) still-image master for a 240×320 pixel-art ocean observation game.
Background: genuinely transparent alpha. No sea, ground, shadow, particles, typography or painted checkerboard.
View: elevated oblique dorsal three-quarter view, head pointing toward upper left and slender tail extending toward lower right. Both broad triangular pectoral fins and the entire tail must be visible, uncut, with at least 12% empty margin on every side. Calm swimming pose, slight natural asymmetric fin flex, not a frontal symmetrical icon.
Anatomy: one real Mobula birostris, dark dorsal surface with distinct pale shoulder markings, broad terminal mouth and two cephalic fins. Slender whip-like tail without a venomous sting. Eyes small and lateral. No shark tail, bird wings, invented facial smile or giant eyes. Keep natural proportions.
Style: natural-history pixel illustration, deliberate coarse square clusters, sharp stepped contours, approx 144-pixel-wide logical silhouette presented enlarged. 8–12 broad color groups, sparse selective highlights, clean flat color masses with only 3 value steps per material. Deep desaturated navy dorsal body, muted slate blue reflected light, ivory shoulder markings. No tiny decorative stippling, no smooth airbrush, no dramatic glowing rim or luminous belly. The silhouette must stay legible when small. One specimen, one pose, no animation sheet or extra objects.
~~~

### whale-shark-v2-coarse

- 文件：[whale-shark-v2-coarse.png](whale-shark-v2-coarse.png)
- 状态：superseded-experiment
- 参考：whale-shark-v1
- 透明背景请求：是
- 目的：用户要求更小、更抽象、更像素

~~~text
Edit the referenced whale shark into a MUCH smaller, radically simpler, chunky low-resolution game sprite. The previous image is TOO detailed. Preserve only its species identity and left-facing swimming direction. Redesign all detail.
Target logical sprite: about 48 pixels wide by 24 pixels tall. Draw it as if hand-made on a real 48×24 pixel grid, displayed at a nearest-neighbor integer enlargement so every individual pixel is a big obvious square. Use ONLY 5 flat opaque colors: dark slate outline/shadow, muted teal body, pale blue lit back, cream belly, ivory spots. Large simple rectangular color clusters, hard edges, NO gradients, NO antialiasing, NO painterly texture, NO subpixel details.
Whale shark identity: broad blunt head, one tiny single-square eye, large pectoral fin, triangular main dorsal fin, tiny secondary dorsal bump, uneven forked tail, cream underside. Reduce its entire spot pattern to about 10 separated square marks total. Omit individual gill slits, tiny fin rays, all skin texture and complicated stripes. Mouth only a short dark line, not a huge open illustrated mouth. Natural fish silhouette, not a smiling emoji.
One tiny calm animal only, with its visible bounding box occupying only about 55% of the canvas width and less than 30% of canvas height, surrounded by ample transparent empty space. Visually this should feel like a tiny understated 1990s handheld-game animal, NOT a detailed natural-history illustration, NOT a high-definition illustration with pixel edges.
Genuine transparent background. No labels, no checkerboard painted into image, no water, no floor, no shadow, no particles, no scene.
~~~

### manta-v2-coarse

- 文件：[manta-v2-coarse.png](manta-v2-coarse.png)
- 状态：superseded-experiment
- 参考：whale-shark-v2-coarse
- 透明背景请求：是
- 目的：初轮风格探索

~~~text
Use case: stylized-concept with species-accurate silhouette.
Create ONE extremely simple, tiny low-resolution creature sprite for a 240×320 ocean observer game.
The attached whale shark image is STYLE REFERENCE ONLY: match its chunky square pixels and low detail, but do NOT include any whale shark or copy its anatomy.
Use just 4–5 flat solid colors and deliberately coarse square clusters on a consistent pixel grid. Every feature must be a small count of big square pixels. Hard stair-step edges, no gradients, no antialiasing, no texture, no skin detail, no realistic rendering, no elaborate illustration.
Make the animal SMALL, occupying about 40% of the image width with generous transparent margins. This is an enlarged pixel-art study, but it must look as simple as a tiny 1990s handheld-game sprite. Genuine transparent alpha background, no water, particles, scene, shadow, labels, frame, checkerboard, or extra objects.
Subject: giant oceanic manta ray, Mobula birostris, viewed obliquely from above, head toward upper left, tail toward lower right. Target only about 32×32 logical pixels including tail. Broad triangular wing-like pectoral fins, a squat central body, TWO tiny cephalic lobes beside a short terminal mouth, slender simple trailing tail. Slate/navy upper body, two small cream shoulder marks, one lighter slate highlight cluster. Natural flattened body, no bird anatomy, no cartoon smile, no oversized eyes, no stinging spine. Reduce each shoulder marking to only 2–3 logical pixels, each eye at most one pixel, tail a thin stepped line. No interior decoration. Slightly bend one fin in a relaxed swimming pose. Complete silhouette uncut.
~~~

### sea-nettle-v1-coarse

- 文件：[sea-nettle-v1-coarse.png](sea-nettle-v1-coarse.png)
- 状态：superseded-experiment
- 参考：whale-shark-v2-coarse
- 透明背景请求：是
- 目的：初轮风格探索

~~~text
Use case: stylized-concept with species-accurate silhouette.
Create ONE extremely simple, tiny low-resolution creature sprite for a 240×320 ocean observer game.
The attached whale shark image is STYLE REFERENCE ONLY: match its chunky square pixels and low detail, but do NOT include any whale shark or copy its anatomy.
Use just 4–5 flat solid colors and deliberately coarse square clusters on a consistent pixel grid. Every feature must be a small count of big square pixels. Hard stair-step edges, no gradients, no antialiasing, no texture, no skin detail, no realistic rendering, no elaborate illustration.
Make the animal SMALL, occupying about 40% of the image width with generous transparent margins. This is an enlarged pixel-art study, but it must look as simple as a tiny 1990s handheld-game sprite. Genuine transparent alpha background, no water, particles, scene, shadow, labels, frame, checkerboard, or extra objects.
Subject: Pacific sea nettle jellyfish, Chrysaora fuscescens, in upright side view. Target only about 24×40 logical pixels. A small warm amber dome-shaped bell, scalloped lower bell edge, four pale cream folded oral arms descending from the center, plus several very thin rusty trailing tentacle lines suggested in grouped strands rather than anatomically counting every strand at this scale. Five colors: deep ochre outline, amber, pale peach bell highlight, cream oral arms, muted rust tentacles. Bell about 12 logical pixels wide, with just ONE simple stepped highlight, not internal anatomical structures. The arms and tentacles gently curve downward with consistent pixel steps. Absolutely no face, eyes, smile, fantasy glow, blue neon, rainbow lighting, frills of high detail. Whole bell and every trailing tip visible. It should feel tiny, abstract, quiet. Do not invent tentacle bundles shaped like legs.
~~~

### humpback-v1-medium-coarse

- 文件：[humpback-v1-medium-coarse.png](humpback-v1-medium-coarse.png)
- 状态：superseded-experiment
- 参考：无图像参考
- 透明背景请求：是
- 目的：大型动物提高显示尺度，保持低细节；取消光晕

~~~text
Use case: stylized-concept.
Single isolated low-resolution PIXEL SPRITE for a tiny ocean game. The animal should be moderately large in the composition, filling about 70% of the canvas width, centered with empty transparent margins. INCREASE THE ANIMAL'S DISPLAY SIZE WITHOUT INCREASING DETAIL. About 48×22 logical pixels, enlarged using obvious big square steps. 5 flat colors total. Solid untextured color clusters, no gradients, no antialiasing, no outline halo, no glow, no ambient aura, no blur, no shadow, no watercolor. Every visible part is made from a few big square blocks. Large enough to feel like a big visitor but not a full-screen detailed illustration.
Genuinely transparent background: every pixel outside the hard animal silhouette must be fully transparent. No backlight, no feathered alpha, no haze. No scene, water, bubbles, labels, border, checkerboard, extra animals or decorations.
Quiet natural silhouette, simplified rather than cute or humanized. Whole body and fin tips visible, one still pose, facing LEFT.
Species: humpback whale, Megaptera novaeangliae. Broad elongated dark blue-grey body, gently arched back, small low dorsal fin far back on body, large rounded head with blunt rostrum. A distinctly LONG slender pale pectoral flipper extends down and slightly back, the far-side flipper may be mostly hidden by body. Tail ends in HORIZONTAL two-lobed whale flukes, seen in a slightly elevated side three-quarter view so the fluke is visibly a paddle, NOT an upright fish tail. One tiny one-square eye. Cream narrow belly patch. Flipper edge has only a few coarse steps, not detailed tubercles. Minimal mouth line. No barnacles, skin texture, throat grooves, rows of teeth, blow or water spray. Keep body calm and horizontal, no smiling face. Five colors: dark navy shadow, slate blue body, muted blue highlight, warm pale grey underside/flipper, dark eye.
~~~

### whale-shark-v3-medium-coarse

- 文件：[whale-shark-v3-medium-coarse.png](whale-shark-v3-medium-coarse.png)
- 状态：superseded-experiment
- 参考：无图像参考
- 透明背景请求：是
- 目的：大型动物提高显示尺度，保持低细节；取消光晕

~~~text
Use case: stylized-concept.
Single isolated low-resolution PIXEL SPRITE for a tiny ocean game. The animal should be moderately large in the composition, filling about 70% of the canvas width, centered with empty transparent margins. INCREASE THE ANIMAL'S DISPLAY SIZE WITHOUT INCREASING DETAIL. About 48×22 logical pixels, enlarged using obvious big square steps. 5 flat colors total. Solid untextured color clusters, no gradients, no antialiasing, no outline halo, no glow, no ambient aura, no blur, no shadow, no watercolor. Every visible part is made from a few big square blocks. Large enough to feel like a big visitor but not a full-screen detailed illustration.
Genuinely transparent background: every pixel outside the hard animal silhouette must be fully transparent. No backlight, no feathered alpha, no haze. No scene, water, bubbles, labels, border, checkerboard, extra animals or decorations.
Quiet natural silhouette, simplified rather than cute or humanized. Whole body and fin tips visible, one still pose, facing LEFT.
Species: whale shark, Rhincodon typus, NOT a whale. Broad flat blunt head, short closed terminal mouth line, tiny one-square lateral eye, large near-side pectoral fin angled down, triangular main dorsal fin, tiny second dorsal bump, vertical unequal-lobed fish tail. Muted teal back, cream underside. ONLY TEN ivory square spots across the entire back, spread apart, no stripes, no intricate spotted pattern. Natural length-to-body-height ratio, quietly swimming, slightly elevated lateral view. Omit gill detail and fin-ray detail rather than add tiny strokes. Five solid colors: dark slate, muted teal, pale blue, cream, ivory.
~~~

### humpback-v2-balanced

- 文件：[humpback-v2-balanced.png](humpback-v2-balanced.png)
- 状态：superseded-experiment
- 参考：humpback-v1-medium-coarse
- 透明背景请求：是
- 目的：用户要求比粗像素版稍大、略加细节，仍显著低于初版

~~~text
Edit this creature into the next medium-detail pixel-art iteration. Preserve the species, overall swimming direction and coarse stepped pixel aesthetic. User wants it a LITTLE larger and a LITTLE more detailed than this reference, but far simpler than a polished natural-history illustration.
Target about 64 logical pixels across the whole animal, not 48 and not 160. Clear consistent large square pixel grid. 7 flat colors maximum, 2–3 solid value levels per material. Add only a few helpful silhouette and fin details. No fine texture, no dithering, no smooth gradients, no painterly shading, no antialiasing. Keep a natural quiet animal, not cute, no smile or oversized eyes.
One whole animal in a calm left-facing swimming pose. Moderately large with full silhouette occupying roughly 75% of canvas width, all tips uncropped with transparent margins. Genuine transparent alpha outside the silhouette, clean hard edges with NO glow, NO bloom, NO halo, NO fuzzy edge, NO drop shadow or background. No lettering, bubbles, seabed, water, or extra creatures.
Species Megaptera novaeangliae, humpback whale. Refine the LONG pale pectoral flipper into a slightly narrower tapered paddle with just 2–3 coarse edge bumps, showing its length clearly. Body: broad rounded head, small low dorsal fin in the rear third, tapering tail stock and two horizontally spread tail flukes visible in an elevated lateral three-quarter view. This is a mammal, NOT a fish with an upright tail. Keep one tiny square eye. Add a restrained short mouth line, a narrow cream underside patch and at most 2 short angular throat-fold marks near the lower head. Back in muted slate and blue-grey with one broad flat highlight cluster. No barnacles, no wrinkles, no rows of little dots, no blow spray. Show the far-side fluke enough to read the whale tail plane.
~~~

### whale-shark-v4-balanced

- 文件：[whale-shark-v4-balanced.png](whale-shark-v4-balanced.png)
- 状态：superseded-experiment
- 参考：whale-shark-v3-medium-coarse
- 透明背景请求：是
- 目的：用户要求比粗像素版稍大、略加细节，仍显著低于初版

~~~text
Edit this creature into the next medium-detail pixel-art iteration. Preserve the species, overall swimming direction and coarse stepped pixel aesthetic. User wants it a LITTLE larger and a LITTLE more detailed than this reference, but far simpler than a polished natural-history illustration.
Target about 64 logical pixels across the whole animal, not 48 and not 160. Clear consistent large square pixel grid. 7 flat colors maximum, 2–3 solid value levels per material. Add only a few helpful silhouette and fin details. No fine texture, no dithering, no smooth gradients, no painterly shading, no antialiasing. Keep a natural quiet animal, not cute, no smile or oversized eyes.
One whole animal in a calm left-facing swimming pose. Moderately large with full silhouette occupying roughly 75% of canvas width, all tips uncropped with transparent margins. Genuine transparent alpha outside the silhouette, clean hard edges with NO glow, NO bloom, NO halo, NO fuzzy edge, NO drop shadow or background. No lettering, bubbles, seabed, water, or extra creatures.
Species Rhincodon typus, whale shark, not a mammal. Broad flattened blunt head, tiny lateral eye, terminal mouth a short straight dark line. Rebalance the main dorsal fin so it is lower and naturally triangular rather than a giant sail. Clear near-side pectoral fin, small rear pelvic fin, tiny second dorsal fin, vertical asymmetric forked shark tail. Keep all appendages natural. Muted blue-teal back with about 14–18 separated small square ivory spots total, arranged in loosely staggered rows; at most 2 short broken transverse pale bands, not many stripes. Pale cream underside separated by a simple stepped boundary. A single flat lighter plane on the pectoral fin. Omit individually drawn gill slits rather than invent a wrong count. No grain or tiny speckles.
~~~

### humpback-scale-v3-immersive

- 文件：[humpback-scale-v3-immersive.png](humpback-scale-v3-immersive.png)
- 状态：superseded-experiment
- 参考：humpback-v2-balanced
- 透明背景请求：否
- 目的：用户要求大动物有压迫感；改为完整屏幕中的大屏占比，保留粗像素

~~~text
Use case: ui-mockup / pixel game scene scale test.
Create ONE PORTRAIT 3:4 ocean game screen concept intended for a 240×320 display, shown enlarged with clearly visible coarse square pixels. No device frame, no labels, no text, no UI panels. This is a composition and perceived-scale study, NOT a high-definition underwater painting.
The attached humpback whale is a species and pixel-style reference. Preserve its simplified large square pixel style and approximate detail budget: about 64 logical pixels along the animal, only 6–7 flat muted blue-grey/ivory color groups. No extra surface texture, no realistic shading, no tiny details.
PRIMARY COMPOSITION: a HUGE CLOSE FOREGROUND humpback whale (Megaptera novaeangliae), calmly swimming leftward, fills 86–92 PERCENT of screen width with its body and tail, and roughly 35–42 percent of screen height including the long lowered pectoral flipper. Place it across the upper-middle of the screen. It must feel massive and close, with physical presence, not a tiny decorative fish. The nose is just inside the left screen edge and the fluke almost reaches the right edge; do not leave broad side margins around the whale. Keep the whale's body at roughly the SAME coarse pixel detail as the attached reference, but ENLARGE the pixels and silhouette, rather than generating more detail.
Anatomy: recognizable humpback, elongated body, large blunt head, small posterior dorsal fin, distinctly long pale pectoral flipper, horizontally spread mammalian tail flukes visible obliquely. Tiny eye, minimal mouth line, broad flat body planes, no cartoon smile, no shark tail.
ENVIRONMENT: spare dark desaturated blue coastal open water, no tropical reef, no seabed, no fantasy ruins. Flat stepped horizontal blue value bands suggest gentle light from above. Much darker empty blue below. Only 3 VERY TINY SILVER Pacific sardines in the lower-right distance, together taking no more than 12 percent screen width, each fish about 6–8 screen pixels long; their purpose is to show the immense foreground scale. No other animals. Sparse restrained environmental particles.
All elements deliberately coarse hand-placed pixel-art-looking squares. Calm, weighty, quiet; scale creates presence, NOT aggression or horror. No menacing face. No glow, no bloom, no soft mist, no blur, no smooth gradients, no photorealistic or 3D shading. No text anywhere.
~~~

### humpback-scale-v4-refined-ocean

- 文件：[humpback-scale-v4-refined-ocean.png](humpback-scale-v4-refined-ocean.png)
- 状态：approved-style-reference-only
- 参考：humpback-scale-v3-immersive
- 透明背景请求：否
- 目的：用户要求保持大体量并增加动物细节与海洋像素密度

~~~text
Edit this ocean game scene. Preserve the portrait 3:4 composition, the enormous close foreground humpback whale occupying nearly the screen width, and the tiny distant sardines. The user says this reference is TOO SIMPLIFIED, with whale detail missing and ocean pixels too coarse. Increase pixel resolution and detail moderately while keeping unmistakable pixel art.
MAIN CHANGE 1 — WHALE: redraw the humpback at roughly 96 logical pixels long rather than 48–64. About 8–10 muted natural color groups. Keep large recognizable pixel clusters and crisp stepped contours but use smaller pixels for deliberate details: 3–4 short throat pleat lines only on the underside of the head, a subtly knobbly leading edge on the long pectoral flipper, a clear small eye and mouth corner, four broad stepped shading levels separating back, flank and belly, and a recognizable horizontally spreading tail fluke with a central notch. Natural whale anatomy, long pectoral flipper, low posterior dorsal fin. Do not reduce it to a smooth cartoon sausage. No dense skin texture, no realistic barnacle speckling, no hundreds of detail dots, no extra fins. Keep its powerful near-screen-filling scale and peaceful swimming pose.
MAIN CHANGE 2 — OCEAN: increase the background pixel resolution substantially, approximately a 120×160 logical grid for a 240×320 device view. REMOVE the huge flat horizontal stair-step bands that resemble platforms or terrain. Replace them with rich yet restrained dark ocean atmosphere using many smaller pixel clusters: a few fine broken diagonal shafts of light coming from the upper left, scattered tiny pale-blue suspended particles, distant faint fine-grain water texture, subtle irregular clustered dithering between dark blue depth layers. Upper water muted medium blue, bottom deep navy. Layers should merge into open water, never look like tiled blocks, cliffs or geometric clouds. Background details lower contrast than the whale.
One main large whale only, plus the original 3 very tiny distant Pacific sardines for scale. Dark temperate open coastal ocean, no coral reef, no seabed, no bubbles forming patterns. No UI, text, labels, frame or watermark.
Overall look: refined handcrafted 16-bit pixel game atmosphere, moderate detail, visible square pixels, not minimal 8-bit icon art and not photorealism. Crisp pixel clusters throughout. No airbrushed gradients, bloom, soft blur or painterly rendering. The whale is the high-contrast focal point; delicate environmental pixels support depth without visual noise. This is a revised screen concept, not a production sprite atlas.
~~~

### batch-whale-shark-v1

- 文件：[batch-whale-shark-v1.png](batch-whale-shark-v1.png)
- 状态：candidate-needs-review
- 参考：humpback-scale-v4-refined-ocean
- 透明背景请求：是
- 目的：用户确认的中等细节像素风；跨物种试制

~~~text
Use case: scientific-educational pixel game asset.
The attached approved whale ocean screen is STYLE REFERENCE ONLY: match its refined moderate-detail 16-bit pixel rendering, visible crisp square clusters, stepped silhouette and 3–4 broad shading planes. Do NOT include the whale, ocean, other creatures or scenery from the reference. The user rejected both overly fine natural-history illustration and extremely minimal 5-color icons. Aim between those: readable animal anatomy and selective characteristic details, no dense texture.
Generate ONE isolated complete animal in a natural calm pose. Full body with generous transparent margins, no cropping. True transparent alpha background. Outside the silhouette must be fully transparent: NO halo, bloom, shadow, colored haze, backlight, water, particles, floor, checkerboard or text. Do not use glow to convey transparency. 8–12 visually distinct color groups, no photorealism, no smooth airbrush or vector rendering. Tiny natural eye where appropriate, not an oversized cute face.
Scale instructions describe the logical sprite detail budget, NOT the exported PNG dimensions. Render visibly enlarged pixels. Later this sprite will be displayed in a 240×320 scene; do not fill missing pixels with more detail.
Species: Rhincodon typus, whale shark. Large-animal detail budget about 96×40 logical pixels. Lateral slightly elevated view, swimming left. Broad flattened blunt head, tiny lateral eyes, short terminal mouth, broad pectoral fin, naturally proportioned main dorsal and small second dorsal, correct unequal forked fish tail. Preserve the animal's elongated mass. Blue-grey teal dorsal surface, pale cream underside. Around 20–28 separated ivory square spot clusters in loose rows plus 2–3 subtle broken transverse bands. Spots readable but no hundreds of tiny speckles. Main dorsal fin low enough to look natural, not a sail. No whale flippers or horizontal tail. Make it feel a massive placid visitor when enlarged, without human expression.
~~~

### batch-manta-v1

- 文件：[batch-manta-v1.png](batch-manta-v1.png)
- 状态：candidate-needs-review
- 参考：humpback-scale-v4-refined-ocean
- 透明背景请求：是
- 目的：用户确认的中等细节像素风；跨物种试制

~~~text
Use case: scientific-educational pixel game asset.
The attached approved whale ocean screen is STYLE REFERENCE ONLY: match its refined moderate-detail 16-bit pixel rendering, visible crisp square clusters, stepped silhouette and 3–4 broad shading planes. Do NOT include the whale, ocean, other creatures or scenery from the reference. The user rejected both overly fine natural-history illustration and extremely minimal 5-color icons. Aim between those: readable animal anatomy and selective characteristic details, no dense texture.
Generate ONE isolated complete animal in a natural calm pose. Full body with generous transparent margins, no cropping. True transparent alpha background. Outside the silhouette must be fully transparent: NO halo, bloom, shadow, colored haze, backlight, water, particles, floor, checkerboard or text. Do not use glow to convey transparency. 8–12 visually distinct color groups, no photorealism, no smooth airbrush or vector rendering. Tiny natural eye where appropriate, not an oversized cute face.
Scale instructions describe the logical sprite detail budget, NOT the exported PNG dimensions. Render visibly enlarged pixels. Later this sprite will be displayed in a 240×320 scene; do not fill missing pixels with more detail.
Species: Mobula birostris, giant oceanic manta. Detail budget about 72×56 logical pixels including tail. Elevated oblique dorsal three-quarter view, head toward upper left. Wide naturally triangular pectoral fins with one gently flexing; broad flattened central body, dark navy dorsal coloration, two characteristic pale shoulder patches that do not become decorative stars. Small lateral eyes; TWO short cephalic fins rolled loosely beside the broad terminal mouth, not long horns. Slender complete whip-like tail, no venomous sting. A few lighter slate blue planes give the fins volume. No mottled skin decoration, no bird wings, no shark tail. Prioritize a broad powerful silhouette that feels larger than small reef fish.
~~~

### batch-clownfish-v1

- 文件：[batch-clownfish-v1.png](batch-clownfish-v1.png)
- 状态：rejected
- 参考：humpback-scale-v4-refined-ocean
- 透明背景请求：是
- 目的：用户确认的中等细节像素风；跨物种试制

~~~text
Use case: scientific-educational pixel game asset.
The attached approved whale ocean screen is STYLE REFERENCE ONLY: match its refined moderate-detail 16-bit pixel rendering, visible crisp square clusters, stepped silhouette and 3–4 broad shading planes. Do NOT include the whale, ocean, other creatures or scenery from the reference. The user rejected both overly fine natural-history illustration and extremely minimal 5-color icons. Aim between those: readable animal anatomy and selective characteristic details, no dense texture.
Generate ONE isolated complete animal in a natural calm pose. Full body with generous transparent margins, no cropping. True transparent alpha background. Outside the silhouette must be fully transparent: NO halo, bloom, shadow, colored haze, backlight, water, particles, floor, checkerboard or text. Do not use glow to convey transparency. 8–12 visually distinct color groups, no photorealism, no smooth airbrush or vector rendering. Tiny natural eye where appropriate, not an oversized cute face.
Scale instructions describe the logical sprite detail budget, NOT the exported PNG dimensions. Render visibly enlarged pixels. Later this sprite will be displayed in a 240×320 scene; do not fill missing pixels with more detail.
Species: Amphiprion ocellaris, ocellaris clownfish. Small-animal detail budget about 32×20 logical pixels. Strict side profile swimming left. Orange compact oval body, exactly THREE broad white vertical bands with restrained black borders: behind head, middle of body, and tail base. Correct compact rounded tail, continuous dorsal-fin silhouette, small pectoral fin, tiny dark natural eye. Warm muted orange, burnt orange shadow, cream bands, dark brown borders, no more than about 8 visible color groups. A few deliberate pixels for fin edges; no detailed fin rays, scales or glossy realistic eyes. No smile, no anemone in this asset. Clearly smaller and simpler than the large-animal assets, but match their pixel-cluster style.
~~~

### batch-sea-nettle-v2

- 文件：[batch-sea-nettle-v2.png](batch-sea-nettle-v2.png)
- 状态：rejected
- 参考：humpback-scale-v4-refined-ocean
- 透明背景请求：是
- 目的：用户确认的中等细节像素风；跨物种试制

~~~text
Use case: scientific-educational pixel game asset.
The attached approved whale ocean screen is STYLE REFERENCE ONLY: match its refined moderate-detail 16-bit pixel rendering, visible crisp square clusters, stepped silhouette and 3–4 broad shading planes. Do NOT include the whale, ocean, other creatures or scenery from the reference. The user rejected both overly fine natural-history illustration and extremely minimal 5-color icons. Aim between those: readable animal anatomy and selective characteristic details, no dense texture.
Generate ONE isolated complete animal in a natural calm pose. Full body with generous transparent margins, no cropping. True transparent alpha background. Outside the silhouette must be fully transparent: NO halo, bloom, shadow, colored haze, backlight, water, particles, floor, checkerboard or text. Do not use glow to convey transparency. 8–12 visually distinct color groups, no photorealism, no smooth airbrush or vector rendering. Tiny natural eye where appropriate, not an oversized cute face.
Scale instructions describe the logical sprite detail budget, NOT the exported PNG dimensions. Render visibly enlarged pixels. Later this sprite will be displayed in a 240×320 scene; do not fill missing pixels with more detail.
Species: Chrysaora fuscescens, Pacific sea nettle. Small/medium vertical sprite detail budget about 32×64 logical pixels. Upright side view, rounded amber-brown bell with restrained translucent-looking lighter amber planes, scalloped rim, FOUR cream folded central oral arms and fine rust-colored trailing marginal tentacles. Multiple marginal tentacles can overlap visually at this small scale; do not substitute four generic cartoon legs for the anatomy. Keep the bell diameter modest and long trailing structures delicate. Warm amber/orange/cream palette, the light parts are reflected illumination, NOT emission. Absolutely NO orange aura, luminous rim, bloom or blurred strands. Only animal tissue may have partial alpha; empty spaces between arms are fully transparent. Crisp stepped pixels along every strand; do not form a dense spaghetti mass. One complete animal, all tips uncropped.
~~~

### batch-barreleye-v1

- 文件：[batch-barreleye-v1.png](batch-barreleye-v1.png)
- 状态：rejected
- 参考：humpback-scale-v4-refined-ocean
- 透明背景请求：是
- 目的：用户确认的中等细节像素风；跨物种试制

~~~text
Use case: scientific-educational pixel game asset.
The attached approved whale ocean screen is STYLE REFERENCE ONLY: match its refined moderate-detail 16-bit pixel rendering, visible crisp square clusters, stepped silhouette and 3–4 broad shading planes. Do NOT include the whale, ocean, other creatures or scenery from the reference. The user rejected both overly fine natural-history illustration and extremely minimal 5-color icons. Aim between those: readable animal anatomy and selective characteristic details, no dense texture.
Generate ONE isolated complete animal in a natural calm pose. Full body with generous transparent margins, no cropping. True transparent alpha background. Outside the silhouette must be fully transparent: NO halo, bloom, shadow, colored haze, backlight, water, particles, floor, checkerboard or text. Do not use glow to convey transparency. 8–12 visually distinct color groups, no photorealism, no smooth airbrush or vector rendering. Tiny natural eye where appropriate, not an oversized cute face.
Scale instructions describe the logical sprite detail budget, NOT the exported PNG dimensions. Render visibly enlarged pixels. Later this sprite will be displayed in a 240×320 scene; do not fill missing pixels with more detail.
Species: Macropinna microstoma, barreleye fish. Detail budget about 48×28 logical pixels. Calm lateral three-quarter view, head left. Small dark brown/slate body, clear rounded head shield enclosing TWO green tubular eyes aimed upward. The small dark front-facing spots are nostril/olfactory structures, NOT a second pair of cartoon eyes. Short mouth and restrained small fins help it hover. Transparent head only, NOT a wholly glass body. A few cool grey-green planes suggest head transparency without a thick glass-ball rim. Green tubular eyes are colored anatomy, not luminous neon beams. No headlamp or anglerfish lure, no huge mouth, no friendly smile. Preserve a readable distinction between the domed head shield and compact opaque body.
~~~

### background-tropical-shallows-v1

- 文件：[background-tropical-shallows-v1.png](background-tropical-shallows-v1.png)
- 状态：candidate-needs-review
- 参考：humpback-scale-v4-refined-ocean
- 透明背景请求：否
- 目的：统一像素风，按真实栖地独立背景试制

~~~text
Use case: pixel-game environment asset.
Create one portrait 3:4 background for a 240×320 ocean observation display. The attached approved whale screen is STYLE REFERENCE ONLY. Match its fine deliberate square-pixel clusters, restrained 16-bit atmosphere, dark blue depth, and selective environmental detail. REMOVE ALL animals from the reference. Background ONLY, no whale, fish, jellyfish, animal silhouettes, eyes, text, interface, frame or watermark.
Moderate fine pixel density, approximately a 120×160 logical background grid presented enlarged, crisp stepped pixel clusters, sparse irregular dithering. Fine environmental pixels, not huge block platforms or horizontal banded terraces. Not photorealism, not smooth 3D rendering, not soft airbrushed fog. Keep at least the central 65% of the image low contrast and open for moving creature sprites. Avoid dense high-contrast particles and decorative stars. Background should support the animal, not become the focal subject.
Habitat: shallow tropical Indo-Pacific rocky reef margin, daytime, clear blue-green water. Delicate broken sun shafts enter from upper left, becoming weaker with depth. Subtle mottled pixel light on a narrow pale sand strip at the very bottom. Weathered limestone reef rock silhouettes at the lower corners, restrained muted ochre and cool slate, only small portions of the frame. No animal-shaped corals or anemones: leave a small sheltered lower-left space empty for a separately verified host-anemone asset later. Do not fill the center with rocks. Not an aquarium tank, no glass, toys or bubbles. Colors light turquoise high above blending through pixel clusters to muted deep teal below.
~~~

### background-temperate-open-water-v1

- 文件：[background-temperate-open-water-v1.png](background-temperate-open-water-v1.png)
- 状态：candidate-needs-review
- 参考：humpback-scale-v4-refined-ocean
- 透明背景请求：否
- 目的：统一像素风，按真实栖地独立背景试制

~~~text
Use case: pixel-game environment asset.
Create one portrait 3:4 background for a 240×320 ocean observation display. The attached approved whale screen is STYLE REFERENCE ONLY. Match its fine deliberate square-pixel clusters, restrained 16-bit atmosphere, dark blue depth, and selective environmental detail. REMOVE ALL animals from the reference. Background ONLY, no whale, fish, jellyfish, animal silhouettes, eyes, text, interface, frame or watermark.
Moderate fine pixel density, approximately a 120×160 logical background grid presented enlarged, crisp stepped pixel clusters, sparse irregular dithering. Fine environmental pixels, not huge block platforms or horizontal banded terraces. Not photorealism, not smooth 3D rendering, not soft airbrushed fog. Keep at least the central 65% of the image low contrast and open for moving creature sprites. Avoid dense high-contrast particles and decorative stars. Background should support the animal, not become the focal subject.
Habitat: northeastern Pacific temperate coastal OPEN WATER viewed entirely underwater, daytime. Deep muted blue with a slight blue-green cast. A few fine dim diagonal shafts from the upper-left surface illuminate sparse suspended particles. The bottom two-thirds remain predominantly quiet dark navy water with subtly different low-contrast distant layers. No visible surface horizon, seabed, coral, reef rocks, plants, kelp, wrecks or mountains. This background suits a passing humpback whale or Pacific sea nettle, but DO NOT draw any animals. Preserve a spacious empty middle for a large visitor.
~~~

### background-deep-midwater-v1

- 文件：[background-deep-midwater-v1.png](background-deep-midwater-v1.png)
- 状态：candidate-needs-review
- 参考：humpback-scale-v4-refined-ocean
- 透明背景请求：否
- 目的：统一像素风，按真实栖地独立背景试制

~~~text
Use case: pixel-game environment asset.
Create one portrait 3:4 background for a 240×320 ocean observation display. The attached approved whale screen is STYLE REFERENCE ONLY. Match its fine deliberate square-pixel clusters, restrained 16-bit atmosphere, dark blue depth, and selective environmental detail. REMOVE ALL animals from the reference. Background ONLY, no whale, fish, jellyfish, animal silhouettes, eyes, text, interface, frame or watermark.
Moderate fine pixel density, approximately a 120×160 logical background grid presented enlarged, crisp stepped pixel clusters, sparse irregular dithering. Fine environmental pixels, not huge block platforms or horizontal banded terraces. Not photorealism, not smooth 3D rendering, not soft airbrushed fog. Keep at least the central 65% of the image low contrast and open for moving creature sprites. Avoid dense high-contrast particles and decorative stars. Background should support the animal, not become the focal subject.
Habitat: North Pacific deep mesopelagic midwater observation window around 700 metres. Near-black navy upper and lower regions, very restrained desaturated blue hints of open-water depth. NO visible sunlight shafts, NO bright surface, NO moon, NO glowing sea floor, NO rocks, coral, kelp, vents, ruins, luminous plankton or starry galaxy. A faint diffuse observer-light falloff may reveal a very small number of suspended marine-snow particles in the near field, clearly particulate and NOT organisms, with no visible cone or spotlight fixture. Background has subtle fine pixel texture but remains genuinely dark and low contrast, no hard concentric rings or flat giant blocks. Completely empty central water column for later barreleye/vampire squid assets.
~~~

### batch-clownfish-v2-tiny

- 文件：[batch-clownfish-v2-tiny.png](batch-clownfish-v2-tiny.png)
- 状态：size-detail-revision-needs-review-and-halo-cleanup
- 参考：none
- 透明背景请求：是
- 目的：用户纠正：小生物更小更简化，管眼鱼重新核对真实形态

~~~text
Use case: low-resolution game sprite. Make ONE TINY animal using a genuinely crude low pixel-count silhouette. Not a large detailed specimen illustration. Draw only a few large square pixel blocks, with FOUR or FIVE perfectly flat solid colors. No shading gradients, internal texture, fin rays, realistic eyes, highlights, glow, bloom, halo, shadow, fuzzy edges or decorative marks.
The visible animal must occupy ONLY ABOUT 15 PERCENT OF THE CANVAS WIDTH and remain centered within a LARGE EMPTY TRANSPARENT CANVAS. Do not crop the canvas tightly around the animal. It should look deliberately tiny and understated, like a secondary creature on a 240×320 handheld display. True transparent background, no painted checkerboard, no labels or other objects. All space outside the pixel silhouette has alpha zero.
Subject Amphiprion ocellaris. About 20×12 logical pixels total. Left-facing compact orange oval fish, three simple cream vertical bands with dark brown separating edges, small rounded tail, tiny dorsal bump, one one-pixel dark eye. A pectoral fin may be only a two-pixel darker patch. Use orange, dark orange, cream, dark brown. No facial expression. Each band is one simple block; no scales, no detailed anatomy drawing. Maximum simplicity while keeping the three-band ocellaris pattern.
~~~

### batch-sea-nettle-v3-tiny

- 文件：[batch-sea-nettle-v3-tiny.png](batch-sea-nettle-v3-tiny.png)
- 状态：size-detail-revision-needs-review-and-halo-cleanup
- 参考：none
- 透明背景请求：是
- 目的：用户纠正：小生物更小更简化，管眼鱼重新核对真实形态

~~~text
Use case: low-resolution game sprite. Make ONE TINY animal using a genuinely crude low pixel-count silhouette. Not a large detailed specimen illustration. Draw only a few large square pixel blocks, with FOUR or FIVE perfectly flat solid colors. No shading gradients, internal texture, fin rays, realistic eyes, highlights, glow, bloom, halo, shadow, fuzzy edges or decorative marks.
The visible animal must occupy ONLY ABOUT 15 PERCENT OF THE CANVAS WIDTH and remain centered within a LARGE EMPTY TRANSPARENT CANVAS. Do not crop the canvas tightly around the animal. It should look deliberately tiny and understated, like a secondary creature on a 240×320 handheld display. True transparent background, no painted checkerboard, no labels or other objects. All space outside the pixel silhouette has alpha zero.
Subject Chrysaora fuscescens. About 14×28 logical pixels total. Amber rounded bell about 10 pixels across; 4 short cream slightly wavy oral-arm strokes beneath the bell plus a few much thinner rusty marginal tentacle strokes trailing lower. At this scale the arms may overlap, but do not draw human legs or an octopus. Bell uses ONE amber fill and ONE darker stepped lower rim, no internal radial structures. No face, eyes or luminous light. Amber, dark ochre, cream and muted rust ONLY, no orange glow. Entire jellyfish small, uncut, in the center of the empty transparent canvas.
~~~

### batch-barreleye-v2-anatomy

- 文件：[batch-barreleye-v2-anatomy.png](batch-barreleye-v2-anatomy.png)
- 状态：head-reference-revision-full-anatomy-unverified
- 参考：MBARI photo via Monterey Bay Aquarium (anatomy only)
- 透明背景请求：是
- 目的：用户纠正：小生物更小更简化，管眼鱼重新核对真实形态

~~~text
Use case: scientific-educational small pixel sprite.
Image 1 is a REAL MBARI photograph provided through Monterey Bay Aquarium: use it ONLY to correct the head anatomy and proportions of Macropinna microstoma. Do not copy its photograph texture, lighting, crop or background. It shows just the anterior region; do not invent anatomy based on its cropped border.
Create ONE small restrained pixel-art barreleye with a short blunt snout, small slightly protruding mouth, smoothly rounded TRANSPARENT HEAD SHIELD that is continuous with the head, not a giant spherical glass helmet. Inside that shield are two compact upward-pointing green lens caps over eye structures, not long open green pipes sticking out, not glowing rings or goggles. Small dark spots at the front are olfactory structures, not a cartoon second face.
The compact dark brown/grey body extends behind the head and tapers to a modest translucent tail. Large delicate nearly transparent flat fins help the fish hover; do not draw an oversized rigid triangular dorsal fin or a generic ornate goldfish tail. Natural horizontal hovering pose, lateral slightly three-quarter view facing left, full fish visible. Head shield should not swallow half the body.
Small creature: about 36×18 logical pixel detail budget, 6 flat muted color groups, a few large crisp stepped clusters. It must occupy only ABOUT 22 PERCENT OF CANVAS WIDTH, with lots of empty transparent space. Enough green inside the shield to identify it, no realistic scales, no glass reflections, no elaborate fin-ray stripes. True transparent background with NO surrounding glow, halo, haze, shadow or water. Do not trace the reference photo; draw an independently composed simplified pixel interpretation. This is an anatomy study requiring review, not a fantasy creature.
~~~


