import fs from 'node:fs';
import {characterOf,createAvatarEngine,setEngineFace,settlePlayerFace,setEnginePose,engineFrame,renderCharacterFrame} from '@bible-strong/avatar-core';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
const base=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'../..');
const out=path.join(base,'assets/images/cubee');
const character=characterOf(JSON.parse(fs.readFileSync(`${out}/cubee.avatar.json`)));
const angles={oblique:[-10,16,4],down:[16,22,-6],up:[-24,10,8]};
for(const face of ['neutral','happy','surprised','sad','confused','inspecting','sleepy'])for(const [angle,rotation] of Object.entries(angles)){
 const e=createAvatarEngine({seed:1});setEngineFace(e,face);settlePlayerFace(e.player);setEnginePose(e,{rotation});
 const scene=renderCharacterFrame(character,engineFrame(e));const g=scene.geometry;
 const svg=`<svg xmlns="http://www.w3.org/2000/svg" viewBox="-150 -150 300 300"><defs><clipPath id="head"><path d="${g.headPath}"/></clipPath></defs><g transform="matrix(${scene.transform.join(' ')})"><path d="${g.headPath}" fill="${scene.colors.body}"/><g fill="${scene.colors.eyes}" clip-path="url(#head)">${g.leftVisible?`<path d="${g.leftPath}"/>`:''}${g.rightVisible?`<path d="${g.rightPath}"/>`:''}</g></g></svg>`;
 fs.writeFileSync(`${out}/${face}-${angle}.svg`,svg);
}
import {Resvg} from '@resvg/resvg-js';
const faces=['neutral','happy','surprised','sad','confused','inspecting','sleepy'];
const poses=['oblique','down','up'];
let code='#include "cubee_assets.h"\n';
const offsets={};
const bodies=new Map();
for(const face of faces)for(const pose of poses){
 const name=`cubee_${face}_${pose}`;
 const svg=fs.readFileSync(`${out}/${face}-${pose}.svg`);
 const rendered=new Resvg(svg,{fitTo:{mode:'width',value:96},font:{loadSystemFonts:false}}).render();
 const {width,height,pixels:rgba}=rendered;
 const body=bodies.get(pose);
 if(!body) bodies.set(pose,Buffer.from(rgba));
 let x0=width,y0=height,x1=0,y1=0;
 for(let y=0;y<height;y++)for(let x=0;x<width;x++){
  const pixel=4*(y*width+x);
  const changed=body ? rgba.readUInt32LE(pixel)!==body.readUInt32LE(pixel) : rgba[pixel+3]!==0;
  if(!changed)continue;
  x0=Math.min(x0,x);y0=Math.min(y0,y);
  x1=Math.max(x1,x+1);y1=Math.max(y1,y+1);
 }
 if(x0>=x1||y0>=y1)throw new Error(`Empty avatar: ${name}`);
 const w=x1-x0,h=y1-y0;
 const bgra=Buffer.alloc(w*h*4);
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
  const src=4*((y+y0)*width+x+x0),dst=4*(y*w+x);
  // Eye tiles replace the matching opaque rectangle on the neutral pose.
  if(body && rgba[src+3]!==255)throw new Error(`Translucent eye tile: ${name}`);
  bgra[dst]=rgba[src+2];bgra[dst+1]=rgba[src+1];
  bgra[dst+2]=rgba[src];bgra[dst+3]=rgba[src+3];
 }
 offsets[name]=[x0,y0];
 fs.writeFileSync(`${out}/${face}-${pose}.png`,rendered.asPng());
 code+=`static const LV_ATTRIBUTE_MEM_ALIGN uint8_t ${name}_data[] = {\n`;
 for(let i=0;i<bgra.length;i+=24)code+=Array.from(bgra.subarray(i,i+24),x=>'0x'+x.toString(16).padStart(2,'0')).join(',')+',\n';
 code+=`};\nstatic const lv_image_dsc_t ${name} = {.header={.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_ARGB8888,.w=${w},.h=${h},.stride=${w*4}},.data_size=sizeof(${name}_data),.data=${name}_data};\n`;
}
code+='const cubee_image_t cubee_bodies[3] = {\n';
for(const pose of poses){
 const name=`cubee_neutral_${pose}`;
 code+=`    {&${name},${offsets[name].join(',')}},\n`;
}
code+='};\nconst cubee_image_t cubee_eyes[7][3] = {\n';
for(const face of faces){
 const row=poses.map(pose=>{
  if(face==='neutral')return '{0}';
  const name=`cubee_${face}_${pose}`;
  return `{&${name},${offsets[name].join(',')}}`;
 });
 code+='    {'+row.join(',')+'},\n';
}
code+='};\n';
fs.writeFileSync(`${out}/cubee_assets.c`,code);
console.log('Exported three bodies and eighteen eye tiles.');
