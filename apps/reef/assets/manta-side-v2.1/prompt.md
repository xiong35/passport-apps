# 蝠鲼侧视六帧 · 修订提示词

使用内置 ImageGen，一次调用生成整组六帧。此稿为 v2 冷启动试跑之后的定向修订，不覆盖原试跑。

```text
Use case: stylized-concept. Asset type: pixel-art game sprite atlas.
Generate ONE image containing exactly SIX successive animation frames of ONE adult giant oceanic manta ray, Mobula birostris, swimming LEFT. Layout exactly 3 equal columns by 2 equal rows, row-major. Landscape canvas aspect ratio 9:4. No labels, borders or grid.
CRITICAL CAMERA: SIDE PROFILE, camera at the same depth as the animal, looking horizontally at its flank, about 10 degrees away from a perfectly lateral view. Head at LEFT, long thin tail at RIGHT. Never overhead, dorsal plan view, frontal, belly-facing or symmetrical wings-spread. Its near pectoral fin is clearly seen lifting ABOVE and sweeping BELOW the thin horizontal body. Far fin is mostly occluded and follows the same physical stroke; no mirrored planar diamond silhouette.
Research basis: manta propulsion uses oscillation of broad flexible pectoral fins with stable torso and little pitching/heaving. Fin tips and trailing edges lag the fin base. Preserve manta anatomy, flattened torso, short cephalic lobes at mouth, thin passive tail. Do not draw a shark, bird, stingray with round disc, or extra fins.
Six equally spaced phases in one smooth cyclic fin stroke:
1 near fin at midline moving upward, slightly curved trailing edge;
2 near fin approaching highest position;
3 near fin near highest position starting downward, trailing edge follows;
4 near fin crosses midline downward;
5 near fin approaching lowest position;
6 near fin near lowest position beginning recovery upward.
Same body anchor, head, size, camera, light and markings in every frame. Torso stays level, tail mostly stable. Not six unrelated poses. Frame 6 connects smoothly to frame 1.
Visual style: deliberate coarse pixel art, restrained moderately detailed large animal. Broad charcoal/navy dorsal body, muted slate-blue highlights, narrow pale underside, clear stepped edges. NO fine scales, smooth gradients, anti-aliasing, airbrush, neon outline, glow, fuzzy halo or cast shadows.
Work as a 288x128 LOGICAL PIXEL atlas, each cell96x64, render at one consistent nearest-neighbor integer enlargement. Visible head-to-tail extent per frame about70-72 logical pixels, maximum fin stroke height52 pixels. Fill each cell substantially while preserving safe transparent margins. Fixed body anchor at cell coordinate(34,32). Ten shared solid colors at most, three major shading levels. Animal is SOLID OPAQUE; only surroundings transparent, crisp binary alpha. This is a large foreground creature intended to occupy about210 of240 screen pixels when its logical shape is displayed at3x; do not miniaturize it or leave excessive whitespace.
No water, seabed, beams, text, numbers, decorations, comparison panels or extra animals. Transparent background.
```
