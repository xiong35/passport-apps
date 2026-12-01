<p align="right"><a href="cubee-assets.zh_CN.md">简体中文</a> · <strong>English</strong></p>

# Cubee character assets

Cubee comes from [Bible Strong Avatar Lab](https://avatars.bible-strong.app/) and its [original model](https://avatars.bible-strong.app/characters/cubee.avatar.json). Export uses MIT-licensed @bible-strong/avatar-core 1.2.0; see the preserved [LICENSE](../assets/images/cubee/LICENSE).

## Files and cost

The [asset directory](../assets/images/cubee/) retains cubee.avatar.json, 21 SVGs, 21 96-by-96 PNGs, and cubee_assets.c. PNG previews keep the original 96-by-96 canvas. The firmware stores three cropped neutral bases and the changed eye rectangle for each other expression. LVGL layers these ARGB8888 tiles at their original offsets. No 3D engine runs on the device. LVGL composites transparency into the RGB565 display buffer without allocating a RAM copy of all 21 images.

Expression order: neutral, happy, surprised, sad, confused, inspecting, sleepy. Pose order: oblique, down, up; rotation values: [-8,-28,-8], [22,12,5], [-22,18,-12]. No frontal or mirrored left/right poses. The source model is unchanged; exports sample static poses and retain seven expressions. Each new response selects a pose different from the previous one.

## Regeneration

From firmware, run these commands with locked avatar-core 1.2.0 and resvg-js 2.6.2. Regenerated assets were verified byte-for-byte against the compiled assets.

```sh
cd tools/cubee-assets
npm ci
npm run generate
```

The [generator](../tools/cubee-assets/generate.mjs) exports SVG, PNG, C and a header from the retained source model. Run the full gate after updating assets. Retain the original license and do not commit node_modules.
