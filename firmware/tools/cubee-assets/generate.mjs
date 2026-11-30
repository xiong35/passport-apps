import fs from 'node:fs';
import {characterOf,createAvatarEngine,setEngineFace,settlePlayerFace,setEnginePose,engineFrame,renderCharacterFrame,faceNames} from '@bible-strong/avatar-core';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
const base=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'../..');
const out=path.join(base,'assets/images/cubee');
const character=characterOf(JSON.parse(fs.readFileSync(`${out}/cubee.avatar.json`)));
const angles={oblique:[-8,-28,-8],down:[22,12,5],up:[-22,18,-12]};
for(const face of ['neutral','happy','surprised','sad','confused','inspecting','sleepy'])for(const [angle,rotation] of Object.entries(angles)){
 const e=createAvatarEngine({seed:1});setEngineFace(e,face);settlePlayerFace(e.player);setEnginePose(e,{rotation});
 const scene=renderCharacterFrame(character,engineFrame(e));const g=scene.geometry;
 const svg=`<svg xmlns="http://www.w3.org/2000/svg" viewBox="-150 -150 300 300"><defs><clipPath id="head"><path d="${g.headPath}"/></clipPath></defs><g transform="matrix(${scene.transform.join(' ')})"><path d="${g.headPath}" fill="${scene.colors.body}"/><g fill="${scene.colors.eyes}" clip-path="url(#head)">${g.leftVisible?`<path d="${g.leftPath}"/>`:''}${g.rightVisible?`<path d="${g.rightPath}"/>`:''}</g></g></svg>`;
 fs.writeFileSync(`${out}/${face}-${angle}.svg`,svg);
}
import {Resvg} from '@resvg/resvg-js';
const target=out;
const faces=['neutral','happy','surprised','sad','confused','inspecting','sleepy'];
const poses=['oblique','down','up'];
let code='#include "cubee_assets.h"\n';
for(const face of faces)for(const pose of poses){
 const name=`cubee_${face}_${pose}`;
 const svg=fs.readFileSync(`${out}/${face}-${pose}.svg`);
 fs.writeFileSync(`${target}/${face}-${pose}.svg`,svg);
 const rendered=new Resvg(svg,{fitTo:{mode:'width',value:96},font:{loadSystemFonts:false}}).render();
 const rgba=rendered.pixels; const bgra=Buffer.alloc(rgba.length);
 for(let i=0;i<rgba.length;i+=4){bgra[i]=rgba[i+2];bgra[i+1]=rgba[i+1];bgra[i+2]=rgba[i];bgra[i+3]=rgba[i+3];}
 fs.writeFileSync(`${target}/${face}-${pose}.png`,rendered.asPng());
 code+=`static const LV_ATTRIBUTE_MEM_ALIGN uint8_t ${name}_data[] = {\n`;
 for(let i=0;i<bgra.length;i+=24)code+=Array.from(bgra.subarray(i,i+24),x=>'0x'+x.toString(16).padStart(2,'0')).join(',')+',\n';
 code+=`};\nstatic const lv_image_dsc_t ${name} = {.header={.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_ARGB8888,.w=96,.h=96,.stride=384},.data_size=sizeof(${name}_data),.data=${name}_data};\n`;
}
code+='const lv_image_dsc_t *const cubee_images[7][3] = {\n'+faces.map(f=>'{'+poses.map(p=>'&cubee_'+f+'_'+p).join(',')+'}').join(',\n')+'\n};\n';
fs.writeFileSync(`${target}/cubee_assets.c`,code);
fs.writeFileSync(path.join(base,'main/cubee_assets.h'),'#pragma once\n#include "lvgl.h"\nextern const lv_image_dsc_t *const cubee_images[7][3];\n');
console.log('Exported 21 Cubee assets.');
