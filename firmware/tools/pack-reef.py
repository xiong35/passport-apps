#!/usr/bin/env python3
"""Pack the approved RGBA atlas PNGs into aligned LVGL data in flash; requires ffmpeg."""
import argparse
import json
import re
import struct
import subprocess
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('library', type=Path)
parser.add_argument('catalogue', type=Path)
parser.add_argument('output', type=Path)
args = parser.parse_args()
manifest = json.loads((args.library/'manifest.json').read_text())
catalogue = args.catalogue.read_text()
# Keep old catalogue IDs stable while leaving retired assets out of the firmware.
retired_ids = {28}
# The species that use the deep-water foreground treatment. IDs are catalogue IDs.
deep_ids = {9, 10, 12, 18, 19, 20, 26, 27}
habitats = ['tropical-reef', 'surface-margin', 'deep-seafloor']
intros = [
    '它常住在热带浅礁的海葵旁。遇到危险时，海葵能为它提供庇护。',
    '它生活在澳大利亚南部的凉水里。身上的叶片帮它藏进海藻。',
    '它在印度尼西亚邦盖群岛附近的浅水生活。育幼时，雄鱼会护着鱼卵。',
    '银亮的鱼常成群巡游。整群一起转弯时，水里会掠过一片银光。',
    '它常在开阔海域活动。高背鳍和臀鳍协同摆动，能主动游动和下潜。',
    '它在热带外海和近岸水域滤食。皮肤上的斑纹有助于分辨个体。',
    '它生活在温暖的海域。头部前缘有起伏，这是识别它的线索。',
    '它在温暖外海靠胸鳍振荡前进。头旁两片头鳍把含有食物的水导向嘴边。',
    '它在北太平洋中层水域缓慢悬停。透明头罩里的管状眼能转动。',
    '图中是成年雌鱼。它独自在暗水活动，吻部的诱饵把猎物引到嘴边。',
    '它会在不同海域之间迁徙。水里的食物包括磷虾和小鱼。',
    '它会潜入深水觅食。即使在最深处，也需要回到海面换气。',
    '它会在沿岸或外海捕食鱼类。尾鳍上下摆动，需要到海面呼吸。',
    '成年绿海龟常在浅水海草床活动。鳍肢划动后，它会轻轻滑行。',
    '它能够深潜，也会长距离迁徙。旅途中会取食水母等胶质动物。',
    '它在暖水岛礁下觅食。入水靠扁尾游动，上岸后会休息。',
    '它常躲在冷水岩礁的缝隙里。腕足贴着底面移动，也能变色伪装。',
    '它生活在东太平洋。夜间常到较浅的水层活动，白天往往下潜。',
    '它常在含氧很低的深水生活。细丝能收集缓缓下沉的食物碎屑。',
    '它住在较深的热带礁坡。壳内的气室帮它调节浮力，也会喷流移动。',
    '它白天常藏在浅海的沙里。夜里出游时，腹侧微光能帮它伪装。',
    '它常在沙泥底附近游动。两侧的鳍会起伏，体色也能随环境改变。',
    '它在冷水中用翼足轻拍前进。虽然像水母，其实是没有壳的海螺。',
    '它倒悬在海面下，跟着水流漂移。蓝色的腹面朝向天空。',
    '它常见于东北太平洋沿岸。伞部的收缩带动身体，触手随后飘动。',
    '它用栉板上的纤毛游动。观察灯照过来时，栉板可能折出彩色光泽。',
    '深水中曾记录到它的身影。四条带状口腕会随伞部缓慢飘动。',
    None,
    '它常在热带礁区的洞口探头。显眼的眼柄和捕捉附肢都长在前部。',
    '它用腕下的管足贴住礁石爬行。移动很慢，常见的是五条细长腕。',
]
binary = bytearray()
definitions = []
symbol = 'reef_images_bin_start'


def pixels(path, width, height):
    result = subprocess.run(['ffmpeg', '-v', 'error', '-i', str(path), '-frames:v', '1',
                             '-f', 'rawvideo', '-pix_fmt', 'rgba', 'pipe:1'],
                            stdout=subprocess.PIPE, check=True).stdout
    if len(result) != width*height*4:
        raise ValueError(f'{path}: image dimensions differ from manifest')
    return result


def descriptor(name, width, height, data, color, bpp, stride=None):
    binary.extend(b'\x00' * (-len(binary) % 4))
    offset = len(binary)
    binary.extend(data)
    return (
        f'{{.header={{.magic=LV_IMAGE_HEADER_MAGIC,.cf={color},.w={width},.h={height},'
        f'.stride={stride or width*bpp}}},.data_size={len(data)},.data={symbol}+{offset}}}')


def rgb565(rgba):
    return b''.join(struct.pack('<H', ((r>>3)<<11)|((g>>2)<<5)|(b>>3))
                    for r,g,b in zip(rgba[0::4],rgba[1::4],rgba[2::4]))


def sprite(rows, width, height):
    # LVGL expects a little-endian RGB565 plane followed by the A8 plane.
    # The alpha stride is exactly half of the (aligned) color stride.
    stride = (width*2+3)&~3
    color = b''.join(rgb565(row).ljust(stride,b'\x00') for row in rows)
    alpha = b''.join(row[3::4].ljust(stride//2,b'\x00') for row in rows)
    return descriptor('sprite',width,height,color+alpha,'LV_COLOR_FORMAT_RGB565A8',2,stride)


def mirror_sprite(rows):
    return [b''.join(row[k:k+4] for k in range(len(row)-4,-1,-4)) for row in rows]


def luma(r,g,b):
    return (54*r+183*g+19*b+128)//256


def highlight_strength(atlas):
    # One threshold per atlas keeps colors from pulsing between frame changes.
    lit = sorted(luma(r,g,b) for r,g,b,a in struct.iter_unpack('4B',atlas) if a>=128)
    q80 = lit[(len(lit)-1)*4//5]
    low = max(52,min(152,q80-24))
    values = []
    for level in range(256):
        t = max(0,min(1,(level-low)/82))
        values.append(0.022+0.59*t*t*(3-2*t))
    return values


def dimmed_sprite(rows, width, height, strengths):
    """A luminance-weighted alpha mask, tinted once by LVGL at draw time."""
    # Pad one pixel to let the softened fringe extend beyond the original
    # shape while keeping its centre aligned with the full-colour frame.
    padded = [[0]*(width+2)]
    padded += [[0]+[round(a*strengths[luma(r,g,b)]) for r,g,b,a in struct.iter_unpack('4B',row)]+[0]
               for row in rows]
    padded.append([0]*(width+2))
    filtered = []
    for y in range(height+2):
        row = bytearray()
        for x in range(width+2):
            coverage = padded[y][x]*32
            for dy,wy in [(-1,1),(0,2),(1,1)]:
                if not 0 <= y+dy < height+2:
                    continue
                for dx,wx in [(-1,1),(0,2),(1,1)]:
                    if 0 <= x+dx < width+2:
                        coverage += padded[y+dy][x+dx]*wx*wy
            row.append((coverage+24)//48)
        filtered.append(row)
    return filtered


def far_mask(atlas, cell_w, cell_h, cell_x, cell_y, x, y, width, height):
    # The device draws A8 in one cool tint. Convert the authored color and
    # alpha to comparable luminance while retaining the one-pixel soft edge.
    # Same tint as reef_app.c. Out-of-cell reads could bleed adjacent phases.
    tint_luma = luma(0x83,0xb7,0xd1)
    rows = []
    for py in range(y-1,y+height+1):
        row = bytearray()
        for px in range(x-1,x+width+1):
            alpha = 0
            if cell_x <= px < cell_x+cell_w and cell_y <= py < cell_y+cell_h:
                start = (py*cell_w*3+px)*4
                r,g,b,a = atlas[start:start+4]
                alpha = min(255,(luma(r,g,b)*a+tint_luma//2)//tint_luma)
            row.append(alpha)
        rows.append(row)
    return rows


def pack_a8(name, rows, width, height):
    stride = (width+3)&~3
    data = b''.join(row.ljust(stride,b'\x00') for row in rows)
    return descriptor(name,width,height,data,'LV_COLOR_FORMAT_A8',1,stride)


def cropped_frame(rows, pixel_bytes):
    # Keep the origin in the original animation canvas for the scaled camera and UI.
    if len(rows)>255 or len(rows[0])//pixel_bytes>255:
        raise ValueError('Animation canvas exceeds 8-bit frame geometry')
    occupied = [(x,y) for y,row in enumerate(rows)
                for x,alpha in enumerate(row[pixel_bytes-1::pixel_bytes]) if alpha]
    if occupied:
        xs,ys = zip(*occupied)
        x0,x1,y0,y1 = min(xs),max(xs)+1,min(ys),max(ys)+1
    else:
        x0,y0,x1,y1 = 0,0,1,1
    cut = [row[x0*pixel_bytes:x1*pixel_bytes] for row in rows[y0:y1]]
    cw,ch = x1-x0,y1-y0
    if pixel_bytes==4:
        image = sprite(cut,cw,ch)
    else:
        image = pack_a8('dimmed',cut,cw,ch)
    return f'{{.image={image},.x={x0},.y={y0},.canvas_w={len(rows[0])//pixel_bytes},.canvas_h={len(rows)}}}'


def light_mask(key, rgba, w, h):
    # Only opacity is sampled from the source. Hue is supplied at render time.
    # Expand to device pixels here to avoid resampling a translucent RGB image.
    width, height = w*2, h*2
    rows = []
    for y in range(height):
        row = bytearray()
        for x in range(width):
            alpha = rgba[((y//2)*w+x//2)*4+3]
            fade = min(x,width-1-x,height-1-y,12)
            row.append((alpha*fade+6)//12)
        rows.append(row)
    points = [(x,y) for y,row in enumerate(rows) for x,alpha in enumerate(row) if alpha]
    if not points:
        raise ValueError(f'{key}: empty light mask')
    x0,y0 = min(x for x,y in points),min(y for x,y in points)
    x1,y1 = max(x for x,y in points)+1,max(y for x,y in points)+1
    width,height = x1-x0,y1-y0
    stride = (width+3)&~3
    cropped = b''.join(bytes(rows[y][x0:x1]).ljust(stride,b'\x00') for y in range(y0,y1))
    image = descriptor(key,width,height,cropped,'LV_COLOR_FORMAT_A8',1,stride)
    return f'{{.image={image},.x={x0},.y={y0}}}'


size_metrics = {
    'source reported body length': '体长', 'body length': '体长',
    'total body length': '全长', 'total length': '全长',
    'fork length': '叉长', 'standard length': '标准体长',
    'standard length excluding fin-ray extensions': '标准体长',
    'disc width': '盘宽', 'disc diameter': '盘径',
    'mantle length': '胴长', 'dorsal mantle length': '背胴长',
    'bell diameter': '伞径', 'arm tip diameter 2r': '腕展',
    'upright height': '直立高度', 'carapace width': '甲宽',
    'standard carapace length': '标准甲长', 'shell length': '壳长',
    'shell height': '壳高', 'outer diameter': '外径',
    'total specimen length': '全长', 'field-observed length': '体长',
    'float crest height': '浮囊冠高', 'float length': '浮囊长',
    'bill-to-tail length': '吻尾长', 'zooid body length': '单体体长',
    'colony length': '群体长度', 'trunk length': '躯干长',
    'adult height without equipment': '身高',
    'hull length': '艇长', 'hull overall length': '艇全长',
    'bottle length': '瓶长', 'husk length': '带壳长度',
    '壳直径': '壳径',
}


def detail_size(animal):
    if animal.get('size_display'):
        return animal['size_display']
    metric = animal['size_metric'].split('（', 1)[0].replace('_', ' ').lower()
    caption = size_metrics.get(metric, metric)
    if not re.fullmatch(r'[\u4e00-\u9fff]+', caption):
        raise ValueError(f'{animal["name"]}: no Chinese caption for {metric}')
    meters = animal['size_m']
    if meters < 0.01:
        amount, unit = meters * 1000, '毫米'
    elif meters < 1:
        amount, unit = meters * 100, '厘米'
    else:
        amount, unit = meters, '米'
    return f'参考{caption} · {amount:g} {unit}'


# The previous library kept a placeholder row for ID 28. The new one omits it.
entries = [a for a in manifest['animals'] if a['id'] not in retired_ids]
ids = [a['id'] for a in entries]
if ids != [i for i in range(1, len(entries)+len(retired_ids)+1) if i not in retired_ids]:
    raise ValueError('Manifest IDs must be in order with only the retired slot omitted')
species_defs = []
for animal in entries:
    i = animal['id']-1
    if len(animal['output_boxes']) != 6 or len(animal['durations_ms']) != 6:
        raise ValueError('Each atlas requires six frame boxes and durations')
    intro = animal.get('description')
    if not intro:
        if i >= len(intros) or not re.search(rf'^### {i+1:02d} · {re.escape(animal["name"])}', catalogue,re.M):
            raise ValueError(f'{animal["name"]}: no catalogue description')
        intro = intros[i]
    size = detail_size(animal)
    w,h = animal['cell']
    atlas = pixels(args.library/animal['sprite'],w*3,h*2)
    far = pixels(args.library/animal['far_sprite'],w*3,h*2) if animal.get('far_sprite') else None
    strengths = highlight_strength(atlas) if far is None and i+1 in deep_ids else None
    boxes = animal['output_boxes']
    x0,y0 = min(b['x'] for b in boxes),min(b['y'] for b in boxes)
    x1,y1 = max(b['x']+b['w'] for b in boxes),max(b['y']+b['h'] for b in boxes)
    frames, mirrors, dimmed, dimmed_mirrors = [], [], [], []
    width, height = x1-x0, y1-y0
    # Directional atlases need a mirrored set because LVGL image zoom is unsigned.
    directional = animal.get('directional', i < 22 or i == 28)
    for frame in range(6):
        x,y = x0+frame%3*w,y0+frame//3*h
        rows = [atlas[(row*w*3+x)*4:(row*w*3+x+width)*4] for row in range(y,y+height)]
        frames.append(cropped_frame(rows,4))
        if directional:
            mirrors.append(cropped_frame(mirror_sprite(rows),4))
        if far is not None or strengths is not None:
            if far is not None:
                cell_x, cell_y = frame%3*w, frame//3*h
                filtered = far_mask(far,w,h,cell_x,cell_y,x,y,width,height)
            else:
                filtered = dimmed_sprite(rows,width,height,strengths)
            dimmed.append(cropped_frame(filtered,1))
            if directional:
                dimmed_mirrors.append(cropped_frame([row[::-1] for row in filtered],1))
    frame_name = f'frames_{i+1:02d}'
    mirror_name = f'mirror_{i+1:02d}' if directional else 'NULL'
    definitions.append(f'static const reef_frame_t {frame_name}[6] = {{\n    '+',\n    '.join(frames)+'\n};')
    if directional:
        definitions.append(f'static const reef_frame_t {mirror_name}[6] = {{\n    '+',\n    '.join(mirrors)+'\n};')
    dimmed_name, dimmed_mirror_name = 'NULL', 'NULL'
    if dimmed:
        dimmed_name = f'dimmed_{i+1:02d}'
        definitions.append(f'static const reef_frame_t {dimmed_name}[6] = {{\n    '+',\n    '.join(dimmed)+'\n};')
    if dimmed_mirrors:
        dimmed_mirror_name = f'dimmed_mirror_{i+1:02d}'
        definitions.append(f'static const reef_frame_t {dimmed_mirror_name}[6] = {{\n    '+',\n    '.join(dimmed_mirrors)+'\n};')
    # Tiny alpha-only silhouettes are cheaper to draw than tinted ARGB atlases.
    mask_name = f'silhouette_{i+1:02d}'
    shrink = max(1, (max(width,height)+33)//34)
    sw, sh = (width+shrink-1)//shrink, (height+shrink-1)//shrink
    stride = (sw+3)&~3
    source = atlas
    rows = [bytes(max(source[(by*w*3+bx)*4+3]
                      for by in range(y0+sy*shrink,min(y1,y0+(sy+1)*shrink))
                      for bx in range(x0+sx*shrink,min(x1,x0+(sx+1)*shrink)))
                  for sx in range(sw)) for sy in range(sh)]
    masks = []
    for reverse in range(2 if directional else 1):
        data = b''.join((row[::-1] if reverse else row).ljust(stride,b'\x00') for row in rows)
        image = descriptor(mask_name,sw,sh,data,'LV_COLOR_FORMAT_A8',1,stride)
        masks.append(f'{{.image={image},.canvas_w={sw},.canvas_h={sh}}}')
    definitions.append(f'static const reef_frame_t {mask_name}[] = {{'+', '.join(masks)+'};')
    string = lambda s: json.dumps(s,ensure_ascii=False)
    duration = ', '.join(map(str,animal['durations_ms']))
    first = boxes[0]
    thumb = ','.join(map(str,(first['x']-x0,first['y']-y0,first['w'],first['h'])))
    species_defs.append(f'    [{i}]={{{string(animal["name"])}, {string(intro)}, '
                        f'{frame_name}, {mirror_name}, {mask_name}, {{{duration}}}, {animal["scale"]}, '
                        f'{str(animal["bottom"]).lower()}, {{{thumb}}}, {dimmed_name}, {dimmed_mirror_name}, {string(size)}}}')

envs = {entry['id']:entry for entry in manifest['environments']}
bg, lights = [], []
for key in habitats + ['daylight-mask','observation-mask']:
    entry = envs[key]
    w,h = entry['output_px']
    rgba = pixels(args.library/entry['path'],w,h)
    if entry['type']=='base':
        bg.append(descriptor(key,w,h,rgb565(rgba),'LV_COLOR_FORMAT_RGB565',2))
    else:
        lights.append(light_mask(key,rgba,w,h))
args.output.mkdir(exist_ok=True,parents=True)
(args.output/'reef_images.bin').write_bytes(binary)
(args.output/'reef_assets.c').write_text(
    '/* Generated by tools/pack-reef.py. */\n#include "reef_assets.h"\n'
    f'extern const uint8_t {symbol}[] asm("_binary_reef_images_bin_start");\n\n'
    +'\n\n'.join(definitions)+'\n\n'
    +'const reef_species_asset_t reef_species[REEF_SPECIES] = {\n'+',\n'.join(species_defs)+'\n};\n'
    +'const lv_image_dsc_t reef_backgrounds[REEF_HABITATS] = {\n    '+',\n    '.join(bg)+'\n};\n'
    +'const reef_light_asset_t reef_lights[2] = {\n    '+',\n    '.join(lights)+'\n};\n',
    encoding='utf-8')
print(f'Packed {len(species_defs)} species, {len(bg)+len(lights)} layers, {len(binary):,} bytes')
