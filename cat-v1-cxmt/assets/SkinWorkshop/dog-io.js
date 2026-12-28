/*
 * Includes PotePup 0.2.0 zone_tinter.js, the offline parser/validators from
 * skin_pack_loader.js and Store ZIP writer from workshop.js, adapted here
 * for offline Windows use. Copyright (c) 2026 chanke17 and PotePup Contributors.
 * MIT License, see ../DogArt/LICENSE.
 */
(function(global){
"use strict";
var DOG_SIZE=416.0;
var MAX_CACHE_ENTRIES=64;
var VALID_MUZZLE_STYLES={none:true,soft_mask:true,snout_patch:true,bridge_mask:true};
var VALID_BROW_STYLES={none:true,pip_dots:true,arch_brows:true};
var VALID_CHEEK_STYLES={none:true,soft_blush:true,cheek_patch:true};
var FUR_ZONE_KEYS=[
"crown",
"faceBase",
"backSaddle",
"chestBelly",
"hindLeg",
"earsOuter",
"earsInner",
"tailBase",
"tailTip"
];
var PART_ZONES={
core:["faceBase","chestBelly","hindLeg","backSaddle","crown"],
earLeft:["earsOuter","earsInner"],
earRight:["earsOuter","earsInner"],
ear:["earsOuter","earsInner"],
tail:["tailBase","tailTip"]
};
var DEFAULT_DIY_ZONES={
enabled:true,
furZonesBaked:false,
muzzle:{
style:"none",
color:"#2A221F",
bridgeColor:"#463933",
opacity:0.92,
rx:28,
ry:22,
offsetX:0,
offsetY:4,
feather:0.45,
parallax:1.18,
syncLipCover:true
},
brows:{
style:"none",
color:"#E8B474",
size:1.0,
offsetX:0,
offsetY:0,
opacity:0.92
},
cheeks:{
style:"none",
color:"#F29B9B",
size:1.0,
opacity:0.55
},
eyes:{
leftColor:null,
rightColor:null
},
pawSocks:{
enabled:false,
color:"#FFFDF9",
length:0.34
},
furZones:{
crown:{enabled:false,color:"#3B302B",strength:0.85},
faceBase:{enabled:false,color:"#E5B37A",strength:0.85},
backSaddle:{enabled:false,color:"#332925",strength:0.90,depth:0.52},
chestBelly:{enabled:false,color:"#ECC08B",strength:0.85},
hindLeg:{enabled:false,color:"#E4B278",strength:0.85},
earsOuter:{enabled:false,color:"#352B27",strength:0.88},
earsInner:{enabled:false,color:"#E6A98A",strength:0.82},
tailBase:{enabled:false,color:"#352B27",strength:0.88},
tailTip:{enabled:false,color:"#FFF9F0",strength:0.88,ratio:0.38}
}
};
var DEFAULT_ANCHORS={
leftEye:{cx:268.5,cy:74.4,rx:6.75,ry:6.85},
rightEye:{cx:309.3,cy:59.9,rx:6.30,ry:6.55},
muzzleAnchor:{x:303.6,y:86.8,cy:86.8},
neckPivot:{x:282.0,y:144.0},
nearShoulder:{x:258.0,y:274.0},
farShoulder:{x:298.0,y:264.0},
tailPivot:{x:102.0,y:292.0},
bodyBase:{x:206.0,y:356.0}
};
var _cacheOrder=[];
var _cacheMap={};
var _cacheHits=0;
var _cacheMisses=0;
var _objIdCounter=1;
var _imgIds=typeof WeakMap==="function"?new WeakMap():null;
function clamp(v,lo,hi){
return v<lo?lo:v>hi?hi:v;
}
function smoothstep(edge0,edge1,x){
if(Math.abs(edge1-edge0)<1e-6)return x>=edge1?1.0:0.0;
var t=clamp((x-edge0)/(edge1-edge0),0.0,1.0);
return t*t*(3.0-2.0*t);
}
function isObj(v){
return v!==null&&typeof v==="object"&&!Array.isArray(v);
}
function numOr(v,fb,lo,hi){
var n=typeof v==="number"&&Number.isFinite(v)?v:fb;
return clamp(n,lo,hi);
}
function colorOr(v,fb,allowNull){
if(v===null&&allowNull)return null;
if(typeof v!=="string")return fb;
var s=v.trim();
if(/^#(?:[0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/.test(s))return s;
if(/^rgba\(\s*\d{1,3}\s*,\s*\d{1,3}\s*,\s*\d{1,3}\s*,\s*(?:0|1|0?\.\d+|1\.0+)\s*\)$/.test(s))return s;
return fb;
}
function parseColorRgb(col,fallback){
var s=typeof col==="string"?col.trim():"";
if(s.charAt(0)==="#"){
var hex=s.slice(1);
if(hex.length===3){
return[
parseInt(hex.charAt(0)+hex.charAt(0),16)||0,
parseInt(hex.charAt(1)+hex.charAt(1),16)||0,
parseInt(hex.charAt(2)+hex.charAt(2),16)||0
];
}
if(hex.length>=6){
return[
parseInt(hex.slice(0,2),16)||0,
parseInt(hex.slice(2,4),16)||0,
parseInt(hex.slice(4,6),16)||0
];
}
}
var m=/^rgba?\(\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})/.exec(s);
if(m){
return[
clamp(parseInt(m[1],10)||0,0,255),
clamp(parseInt(m[2],10)||0,0,255),
clamp(parseInt(m[3],10)||0,0,255)
];
}
return fallback?parseColorRgb(fallback,null):[220,178,128];
}
function rgbToHex(r,g,b){
var ri=clamp(Math.round(r),0,255);
var gi=clamp(Math.round(g),0,255);
var bi=clamp(Math.round(b),0,255);
return(
"#"+
(ri<16?"0":"")+ri.toString(16)+
(gi<16?"0":"")+gi.toString(16)+
(bi<16?"0":"")+bi.toString(16)
).toUpperCase();
}
function normalizeDiyZones(raw){
if(!isObj(raw))return null;
var dm=DEFAULT_DIY_ZONES.muzzle;
var db=DEFAULT_DIY_ZONES.brows;
var dc=DEFAULT_DIY_ZONES.cheeks;
var dp=DEFAULT_DIY_ZONES.pawSocks;
var df=DEFAULT_DIY_ZONES.furZones;
var rm=isObj(raw.muzzle)?raw.muzzle:{};
var rb=isObj(raw.brows)?raw.brows:{};
var rc=isObj(raw.cheeks)?raw.cheeks:{};
var re=isObj(raw.eyes)?raw.eyes:{};
var rp=isObj(raw.pawSocks)?raw.pawSocks:{};
var rf=isObj(raw.furZones)?raw.furZones:{};
var muzStyle=typeof rm.style==="string"&&VALID_MUZZLE_STYLES[rm.style]?rm.style:dm.style;
var browStyle=typeof rb.style==="string"&&VALID_BROW_STYLES[rb.style]?rb.style:db.style;
var cheekStyle=typeof rc.style==="string"&&VALID_CHEEK_STYLES[rc.style]?rc.style:dc.style;
var furOut={};
for(var i=0;i<FUR_ZONE_KEYS.length;i++){
var zk=FUR_ZONE_KEYS[i];
var defZ=df[zk];
var srcZ=isObj(rf[zk])?rf[zk]:{};
var zEntry={
enabled:typeof srcZ.enabled==="boolean"?srcZ.enabled:defZ.enabled,
color:colorOr(srcZ.color,defZ.color,false),
strength:numOr(srcZ.strength,defZ.strength,0.0,1.0)
};
if(zk==="backSaddle"){
zEntry.depth=numOr(srcZ.depth,defZ.depth,0.0,1.0);
}else if(zk==="tailTip"){
zEntry.ratio=numOr(srcZ.ratio,defZ.ratio,0.0,1.0);
}
furOut[zk]=zEntry;
}
return{
enabled:typeof raw.enabled==="boolean"?raw.enabled:true,
furZonesBaked:raw.furZonesBaked===true,
muzzle:{
style:muzStyle,
color:colorOr(rm.color,dm.color,false),
bridgeColor:colorOr(rm.bridgeColor,dm.bridgeColor,true)||dm.bridgeColor,
opacity:numOr(rm.opacity,dm.opacity,0.0,1.0),
rx:numOr(rm.rx,dm.rx,2.0,160.0),
ry:numOr(rm.ry,dm.ry,2.0,160.0),
offsetX:numOr(rm.offsetX,dm.offsetX,-160.0,160.0),
offsetY:numOr(rm.offsetY,dm.offsetY,-160.0,160.0),
feather:numOr(rm.feather,dm.feather,0.0,1.0),
parallax:numOr(rm.parallax,dm.parallax,0.0,3.0),
syncLipCover:typeof rm.syncLipCover==="boolean"?rm.syncLipCover:dm.syncLipCover
},
brows:{
style:browStyle,
color:colorOr(rb.color,db.color,false),
size:numOr(rb.size,db.size,0.2,4.0),
offsetX:numOr(rb.offsetX,db.offsetX,-120.0,120.0),
offsetY:numOr(rb.offsetY,db.offsetY,-120.0,120.0),
opacity:numOr(rb.opacity,db.opacity,0.0,1.0)
},
cheeks:{
style:cheekStyle,
color:colorOr(rc.color,dc.color,false),
size:numOr(rc.size,dc.size,0.2,4.0),
offsetX:numOr(rc.offsetX,0,-120.0,120.0),
offsetY:numOr(rc.offsetY,0,-120.0,120.0),
opacity:numOr(rc.opacity,dc.opacity,0.0,1.0)
},
eyes:{
leftColor:colorOr(re.leftColor,null,true),
rightColor:colorOr(re.rightColor,null,true)
},
pawSocks:{
enabled:typeof rp.enabled==="boolean"?rp.enabled:dp.enabled,
color:colorOr(rp.color,dp.color,false),
length:numOr(rp.length,dp.length,0.0,1.0)
},
furZones:furOut
};
}
function cloneDefaultDiyZones(){
return normalizeDiyZones(DEFAULT_DIY_ZONES);
}
function hasActiveFurZones(diyZones,partKind,ignoreBakedFlag){
if(!isObj(diyZones)||diyZones.enabled===false)return false;
if(!ignoreBakedFlag&&diyZones.furZonesBaked===true)return false;
var fz=diyZones.furZones;
if(!isObj(fz))return false;
var keys=partKind&&PART_ZONES[partKind]?PART_ZONES[partKind]:FUR_ZONE_KEYS;
for(var i=0;i<keys.length;i++){
var z=fz[keys[i]];
if(isObj(z)&&z.enabled===true&&(z.strength===undefined||Number(z.strength)>0.001)){
return true;
}
}
return false;
}
function fnv1a(str){
var h=0x811c9dc5;
for(var i=0;i<str.length;i++){
h^=str.charCodeAt(i);
h=Math.imul?Math.imul(h,0x01000193):((h*0x01000193)|0);
}
return(h>>>0).toString(16);
}
function fingerprintSource(srcOrImg){
if(typeof srcOrImg==="string"){
var len=srcOrImg.length;
if(len<=192)return fnv1a(srcOrImg);
var mid=len>>1;
var sample=
len+":"+
srcOrImg.slice(0,64)+":"+
srcOrImg.slice(mid-32,mid+32)+":"+
srcOrImg.slice(len-64);
return fnv1a(sample);
}
if(srcOrImg&&typeof srcOrImg==="object"){
if(typeof srcOrImg.src==="string"&&srcOrImg.src.length>0){
return fingerprintSource(srcOrImg.src);
}
if(_imgIds){
var id=_imgIds.get(srcOrImg);
if(!id){
id="obj_"+(_objIdCounter++);
_imgIds.set(srcOrImg,id);
}
return id+"_"+(srcOrImg.width||0)+"x"+(srcOrImg.height||0);
}
}
return"unknown";
}
function computeSignature(imgOrDataUrl,partKind,diyZones,anchors){
var norm=normalizeDiyZones(diyZones);
var srcFp=fingerprintSource(imgOrDataUrl);
var kind=partKind||"core";
if(!norm||norm.enabled===false){
return kind+":"+srcFp+":raw";
}
var keys=PART_ZONES[kind]||FUR_ZONE_KEYS;
var parts=[kind,srcFp];
for(var i=0;i<keys.length;i++){
var k=keys[i];
var z=norm.furZones[k];
if(z&&z.enabled&&z.strength>0.001){
parts.push(
k+"="+z.color.toUpperCase()+"@"+z.strength.toFixed(3)+
(z.depth!==undefined?("d"+z.depth.toFixed(3)):"")+
(z.ratio!==undefined?("r"+z.ratio.toFixed(3)):"")
);
}
}
if(kind==="core"&&isObj(anchors)){
var le=anchors.leftEye||DEFAULT_ANCHORS.leftEye;
var re=anchors.rightEye||DEFAULT_ANCHORS.rightEye;
var np=anchors.neckPivot||DEFAULT_ANCHORS.neckPivot;
var ns=anchors.nearShoulder||DEFAULT_ANCHORS.nearShoulder;
var tp=anchors.tailPivot||DEFAULT_ANCHORS.tailPivot;
var bb=anchors.bodyBase||DEFAULT_ANCHORS.bodyBase;
parts.push(
"anc="+
Math.round(le.cx)+","+Math.round(le.cy)+","+
Math.round(re.cx)+","+Math.round(re.cy)+","+
Math.round(np.x)+","+Math.round(np.y)+","+
Math.round(ns.x)+","+Math.round(ns.y)+","+
Math.round(tp.x)+","+Math.round(tp.y)+","+
Math.round(bb.x)+","+Math.round(bb.y)
);
}
return kind+":"+fnv1a(parts.join("|"));
}
function cachePut(sig,entry){
if(_cacheMap[sig]){
_cacheMap[sig]=entry;
var idx=_cacheOrder.indexOf(sig);
if(idx!==-1)_cacheOrder.splice(idx,1);
_cacheOrder.push(sig);
return;
}
if(_cacheOrder.length>=MAX_CACHE_ENTRIES){
var oldest=_cacheOrder.shift();
if(oldest)delete _cacheMap[oldest];
}
_cacheOrder.push(sig);
_cacheMap[sig]=entry;
}
function cacheGet(sig){
var hit=_cacheMap[sig];
if(!hit)return null;
_cacheHits++;
var idx=_cacheOrder.indexOf(sig);
if(idx!==-1&&idx!==_cacheOrder.length-1){
_cacheOrder.splice(idx,1);
_cacheOrder.push(sig);
}
return hit;
}
function clearCache(){
_cacheOrder.length=0;
_cacheMap={};
}
function getCacheStats(){
return{
entries:_cacheOrder.length,
hits:_cacheHits,
misses:_cacheMisses
};
}
function resolveAnchors(anchors){
var a=isObj(anchors)?anchors:{};
return{
leftEye:isObj(a.leftEye)?a.leftEye:DEFAULT_ANCHORS.leftEye,
rightEye:isObj(a.rightEye)?a.rightEye:DEFAULT_ANCHORS.rightEye,
muzzleAnchor:isObj(a.muzzleAnchor)?a.muzzleAnchor:DEFAULT_ANCHORS.muzzleAnchor,
neckPivot:isObj(a.neckPivot)?a.neckPivot:DEFAULT_ANCHORS.neckPivot,
nearShoulder:isObj(a.nearShoulder)?a.nearShoulder:DEFAULT_ANCHORS.nearShoulder,
farShoulder:isObj(a.farShoulder)?a.farShoulder:DEFAULT_ANCHORS.farShoulder,
tailPivot:isObj(a.tailPivot)?a.tailPivot:DEFAULT_ANCHORS.tailPivot,
bodyBase:isObj(a.bodyBase)?a.bodyBase:DEFAULT_ANCHORS.bodyBase
};
}
function applyWatercolorTint(r,g,b,lum,medLum,targetRgb,targetLum,blendWeight){
if(blendWeight<=0.001)return[r,g,b];
var ratio=lum/Math.max(0.18,medLum);
var shade=clamp(Math.pow(ratio,0.78),0.46,1.34);
var tr=targetRgb[0];
var tg=targetRgb[1];
var tb=targetRgb[2];
var nr,ng,nb;
if(shade<=1.0){
var darkMul=0.30+0.70*shade;
nr=tr*darkMul;
ng=tg*darkMul;
nb=tb*darkMul;
}else{
var lift=Math.min(0.34,(shade-1.0)*0.86)*(0.42+0.58*targetLum);
nr=tr+(255.0-tr)*lift;
ng=tg+(255.0-tg)*lift;
nb=tb+(255.0-tb)*lift;
}
var inv=1.0-blendWeight;
return[
r*inv+nr*blendWeight,
g*inv+ng*blendWeight,
b*inv+nb*blendWeight
];
}
function runCanvasZoneTint(sourceEl,partKind,normZones,anchors,ignoreBakedFlag){
var w=sourceEl.naturalWidth||sourceEl.videoWidth||sourceEl.width||0;
var h=sourceEl.naturalHeight||sourceEl.videoHeight||sourceEl.height||0;
if(!w||!h||typeof document==="undefined"){
return null;
}
var canvas=document.createElement("canvas");
canvas.width=w;
canvas.height=h;
var ctx=canvas.getContext("2d",{willReadFrequently:true});
ctx.clearRect(0,0,w,h);
ctx.drawImage(sourceEl,0,0,w,h);
if(!normZones||!hasActiveFurZones(normZones,partKind,ignoreBakedFlag)){
return canvas;
}
var imgData=ctx.getImageData(0,0,w,h);
var data=imgData.data;
var totalPx=w*h;
var lumArr=new Float32Array(totalPx);
var hist=new Uint32Array(256);
var furSampleCount=0;
var minX=w,maxX=-1,minY=h,maxY=-1;
for(var pIdx=0,off=0;pIdx<totalPx;pIdx++,off+=4){
var a=data[off+3];
if(a<10){
lumArr[pIdx]=-1.0;
continue;
}
var px=pIdx%w;
var py=(pIdx/w)|0;
if(px<minX)minX=px;
if(px>maxX)maxX=px;
if(py<minY)minY=py;
if(py>maxY)maxY=py;
var lum=(0.299*data[off]+0.587*data[off+1]+0.114*data[off+2])/255.0;
lumArr[pIdx]=lum;
if(a>=165&&lum>0.27){
var bin=clamp((lum*255.0)|0,0,255);
hist[bin]++;
furSampleCount++;
}
}
if(maxX<minX||maxY<minY){
return canvas;
}
var medLum=0.78;
if(furSampleCount>16){
var half=furSampleCount>>1;
var acc=0;
for(var hb=0;hb<256;hb++){
acc+=hist[hb];
if(acc>=half){
medLum=clamp(hb/255.0,0.36,0.94);
break;
}
}
}
var bboxW=Math.max(1.0,maxX-minX);
var bboxH=Math.max(1.0,maxY-minY);
var fz=normZones.furZones;
var kind=partKind||"core";
var zoneSpecs={};
var activeKeys=PART_ZONES[kind]||FUR_ZONE_KEYS;
for(var zi=0;zi<activeKeys.length;zi++){
var zk=activeKeys[zi];
var zc=fz[zk];
if(zc&&zc.enabled&&zc.strength>0.001){
var rgb=parseColorRgb(zc.color);
zoneSpecs[zk]={
enabled:true,
rgb:rgb,
lum:(0.299*rgb[0]+0.587*rgb[1]+0.114*rgb[2])/255.0,
strength:clamp(zc.strength,0.0,1.0),
depth:zc.depth!==undefined?clamp(zc.depth,0.0,1.0):0.52,
ratio:zc.ratio!==undefined?clamp(zc.ratio,0.0,1.0):0.38
};
}
}
var anc=resolveAnchors(anchors);
var le=anc.leftEye;
var re=anc.rightEye;
var emx=(le.cx+re.cx)*0.5;
var emy=(le.cy+re.cy)*0.5;
var thEyes=Math.atan2(re.cy-le.cy,re.cx-le.cx);
var eyeUx=Math.cos(thEyes);
var eyeUy=Math.sin(thEyes);
var eyeVx=eyeUy;
var eyeVy=-eyeUx;
var npX=anc.neckPivot.x;
var npY=anc.neckPivot.y;
var nsX=anc.nearShoulder.x;
var nsY=anc.nearShoulder.y;
var tpX=anc.tailPivot.x;
var tpY=anc.tailPivot.y;
var bbX=anc.bodyBase.x;
var bbY=anc.bodyBase.y;
var sp0X=npX-30.0;
var sp0Y=npY+4.0;
var sp1X=tpX+10.0;
var sp1Y=tpY-12.0;
var spDx=sp1X-sp0X;
var spDy=sp1Y-sp0Y;
var spLen=Math.hypot(spDx,spDy)||1.0;
var ventNx=-spDy/spLen;
var ventNy=spDx/spLen;
if(ventNx<0){
ventNx=-ventNx;
ventNy=-ventNy;
}
var tailRootX=minX+bboxW*0.86;
var tailRootY=minY+bboxH*0.68;
var tailMaxDist=Math.hypot(bboxW,bboxH)||1.0;
if(kind==="tail"){
tailMaxDist=1.0;
for(var ty=minY;ty<=maxY;ty+=2){
var rowOff=ty*w;
for(var tx=minX;tx<=maxX;tx+=2){
if(lumArr[rowOff+tx]>=0.0){
var d=Math.hypot(tx-tailRootX,ty-tailRootY);
if(d>tailMaxDist)tailMaxDist=d;
}
}
}
}
var earEdgeDist=null;
var earMaxEdge=1.0;
if(kind==="earLeft"||kind==="earRight"||kind==="ear"){
earEdgeDist=new Float32Array(totalPx);
var INF=1e6;
for(var ei=0;ei<totalPx;ei++){
earEdgeDist[ei]=data[ei*4+3]>=60?INF:0.0;
}
for(var ey=minY;ey<=maxY;ey++){
var rBase=ey*w;
for(var ex=minX;ex<=maxX;ex++){
var idx1=rBase+ex;
var cur=earEdgeDist[idx1];
if(cur===0.0)continue;
if(ex>0&&earEdgeDist[idx1-1]+1.0<cur)cur=earEdgeDist[idx1-1]+1.0;
if(ey>0&&earEdgeDist[idx1-w]+1.0<cur)cur=earEdgeDist[idx1-w]+1.0;
if(ex>0&&ey>0&&earEdgeDist[idx1-w-1]+1.414<cur)cur=earEdgeDist[idx1-w-1]+1.414;
earEdgeDist[idx1]=cur;
}
}
for(var ey2=maxY;ey2>=minY;ey2--){
var rBase2=ey2*w;
for(var ex2=maxX;ex2>=minX;ex2--){
var idx2=rBase2+ex2;
var cur2=earEdgeDist[idx2];
if(cur2===0.0)continue;
if(ex2+1<w&&earEdgeDist[idx2+1]+1.0<cur2)cur2=earEdgeDist[idx2+1]+1.0;
if(ey2+1<h&&earEdgeDist[idx2+w]+1.0<cur2)cur2=earEdgeDist[idx2+w]+1.0;
if(ex2+1<w&&ey2+1<h&&earEdgeDist[idx2+w+1]+1.414<cur2)cur2=earEdgeDist[idx2+w+1]+1.414;
earEdgeDist[idx2]=cur2;
if(cur2>earMaxEdge)earMaxEdge=cur2;
}
}
}
var invW416=DOG_SIZE/w;
var invH416=DOG_SIZE/h;
for(var y=minY;y<=maxY;y++){
var rowIdx=y*w;
var ly=(y+0.5)*invH416;
for(var x=minX;x<=maxX;x++){
var p=rowIdx+x;
var lumP=lumArr[p];
if(lumP<0.0)continue;
var o=p*4;
var alpha=data[o+3];
if(alpha<10)continue;
if(lumP<=0.22)continue;
var furWeight=smoothstep(0.22,0.33,lumP);
if(lumP<0.33&&x>1&&x+2<w&&y>1&&y+2<h){
var lL=lumArr[p-2],lR=lumArr[p+2],lU=lumArr[p-w*2],lD=lumArr[p+w*2];
var nSum=0.0,nCnt=0;
if(lL>=0){nSum+=lL;nCnt++;}
if(lR>=0){nSum+=lR;nCnt++;}
if(lU>=0){nSum+=lU;nCnt++;}
if(lD>=0){nSum+=lD;nCnt++;}
if(nCnt>=3){
var localDrop=(nSum/nCnt)-lumP;
if(localDrop>0.10){
var edgePreserve=smoothstep(0.10,0.22,localDrop);
furWeight*=(1.0-edgePreserve*0.85);
}
}
}
if(furWeight<=0.002)continue;
var cr=data[o];
var cg=data[o+1];
var cb=data[o+2];
if(kind==="core"){
var lx=(x+0.5)*invW416;
var dxEye=lx-emx;
var dyEye=ly-emy;
var uEye=dxEye*eyeUx+dyEye*eyeUy;
var vEye=dxEye*eyeVx+dyEye*eyeVy;
if(zoneSpecs.faceBase){
var headYMask=1.0-smoothstep(npY-6.0,npY+26.0,ly);
var headRad=Math.hypot((lx-(emx-8.0))/86.0,(ly-(emy+18.0))/80.0);
var faceMask=headYMask*(1.0-smoothstep(0.86,1.18,headRad));
if(faceMask>0.002){
var rgbFB=applyWatercolorTint(
cr,cg,cb,lumP,medLum,
zoneSpecs.faceBase.rgb,zoneSpecs.faceBase.lum,
faceMask*zoneSpecs.faceBase.strength*furWeight
);
cr=rgbFB[0];cg=rgbFB[1];cb=rgbFB[2];
}
}
if(zoneSpecs.chestBelly){
var belowHead=smoothstep(npY-4.0,npY+24.0,ly);
var frontAxis=(lx-(bbX+4.0))*0.84+(ly-(npY+62.0))*0.16;
var chestFront=smoothstep(-16.0,26.0,frontAxis);
var notHindFoot=1.0-(1.0-smoothstep(bbX-18.0,bbX+26.0,lx))*smoothstep(nsY+12.0,nsY+42.0,ly);
var chestMask=belowHead*chestFront*notHindFoot;
if(chestMask>0.002){
var rgbCB=applyWatercolorTint(
cr,cg,cb,lumP,medLum,
zoneSpecs.chestBelly.rgb,zoneSpecs.chestBelly.lum,
chestMask*zoneSpecs.chestBelly.strength*furWeight
);
cr=rgbCB[0];cg=rgbCB[1];cb=rgbCB[2];
}
}
if(zoneSpecs.hindLeg){
var hxCenter=tpX*0.42+bbX*0.58;
var hyCenter=bbY-32.0;
var hEll=Math.hypot((lx-hxCenter)/76.0,(ly-hyCenter)/62.0);
var hindLeft=1.0-smoothstep(bbX+14.0,bbX+46.0,lx);
var hindLow=smoothstep(nsY-22.0,nsY+16.0,ly);
var hindMask=hindLeft*hindLow*(1.0-smoothstep(0.82,1.18,hEll));
if(hindMask>0.002){
var rgbHL=applyWatercolorTint(
cr,cg,cb,lumP,medLum,
zoneSpecs.hindLeg.rgb,zoneSpecs.hindLeg.lum,
hindMask*zoneSpecs.hindLeg.strength*furWeight
);
cr=rgbHL[0];cg=rgbHL[1];cb=rgbHL[2];
}
}
if(zoneSpecs.backSaddle){
var saddleDepthPx=24.0+zoneSpecs.backSaddle.depth*114.0;
var ventDist=(lx-sp0X)*ventNx+(ly-sp0Y)*ventNy;
var belowCrown=smoothstep(npY-12.0,npY+16.0,ly);
var aboveHindPaw=1.0-smoothstep(bbY-58.0,bbY-22.0,ly);
var behindThroat=1.0-smoothstep(nsX-2.0,nsX+28.0,lx);
var depthMask=1.0-smoothstep(saddleDepthPx-22.0,saddleDepthPx+18.0,ventDist);
var saddleMask=belowCrown*aboveHindPaw*behindThroat*depthMask;
if(saddleMask>0.002){
var rgbBS=applyWatercolorTint(
cr,cg,cb,lumP,medLum,
zoneSpecs.backSaddle.rgb,zoneSpecs.backSaddle.lum,
saddleMask*zoneSpecs.backSaddle.strength*furWeight
);
cr=rgbBS[0];cg=rgbBS[1];cb=rgbBS[2];
}
}
if(zoneSpecs.crown){
var aboveEyes=smoothstep(0.5,14.5,vEye);
var crownSpan=1.0-smoothstep(48.0,74.0,Math.abs(uEye+6.0));
var aboveNeck=1.0-smoothstep(npY-14.0,npY+8.0,ly);
var crownMask=aboveEyes*crownSpan*aboveNeck;
if(crownMask>0.002){
var rgbCr=applyWatercolorTint(
cr,cg,cb,lumP,medLum,
zoneSpecs.crown.rgb,zoneSpecs.crown.lum,
crownMask*zoneSpecs.crown.strength*furWeight
);
cr=rgbCr[0];cg=rgbCr[1];cb=rgbCr[2];
}
}
}else if(kind==="earLeft"||kind==="earRight"||kind==="ear"){
var eu=(x-minX)/bboxW;
var ev=(y-minY)/bboxH;
var normRim=earEdgeDist?clamp(earEdgeDist[p]/Math.max(6.0,earMaxEdge),0.0,1.0):0.5;
var icx=kind==="earRight"?0.51:0.54;
var icy=0.56;
var innerEll=Math.hypot((eu-icx)/0.27,(ev-icy)/0.31);
var innerConcha=(1.0-smoothstep(0.62,1.08,innerEll))*smoothstep(0.14,0.42,normRim);
if(zoneSpecs.earsOuter){
var outerHollow=zoneSpecs.earsInner?(1.0-innerConcha*0.45):(1.0-innerConcha*0.82);
var outerMask=clamp(outerHollow,0.0,1.0);
if(outerMask>0.002){
var rgbEO=applyWatercolorTint(
cr,cg,cb,lumP,medLum,
zoneSpecs.earsOuter.rgb,zoneSpecs.earsOuter.lum,
outerMask*zoneSpecs.earsOuter.strength*furWeight
);
cr=rgbEO[0];cg=rgbEO[1];cb=rgbEO[2];
}
}
if(zoneSpecs.earsInner&&innerConcha>0.002){
var rgbEI=applyWatercolorTint(
cr,cg,cb,lumP,medLum,
zoneSpecs.earsInner.rgb,zoneSpecs.earsInner.lum,
innerConcha*zoneSpecs.earsInner.strength*furWeight
);
cr=rgbEI[0];cg=rgbEI[1];cb=rgbEI[2];
}
}else if(kind==="tail"){
var distFromRoot=clamp(Math.hypot(x-tailRootX,y-tailRootY)/tailMaxDist,0.0,1.0);
var tipRatio=zoneSpecs.tailTip?clamp(zoneSpecs.tailTip.ratio,0.04,0.96):0.38;
var tipStart=1.0-tipRatio;
var tipMask=smoothstep(Math.max(0.0,tipStart-0.13),Math.min(0.99,tipStart+0.13),distFromRoot);
if(zoneSpecs.tailBase){
var baseMask=zoneSpecs.tailTip?(1.0-tipMask*0.65):1.0;
if(baseMask>0.002){
var rgbTB=applyWatercolorTint(
cr,cg,cb,lumP,medLum,
zoneSpecs.tailBase.rgb,zoneSpecs.tailBase.lum,
baseMask*zoneSpecs.tailBase.strength*furWeight
);
cr=rgbTB[0];cg=rgbTB[1];cb=rgbTB[2];
}
}
if(zoneSpecs.tailTip&&tipMask>0.002){
var rgbTT=applyWatercolorTint(
cr,cg,cb,lumP,medLum,
zoneSpecs.tailTip.rgb,zoneSpecs.tailTip.lum,
tipMask*zoneSpecs.tailTip.strength*furWeight
);
cr=rgbTT[0];cg=rgbTT[1];cb=rgbTT[2];
}
}
data[o]=clamp(Math.round(cr),0,255);
data[o+1]=clamp(Math.round(cg),0,255);
data[o+2]=clamp(Math.round(cb),0,255);
}
}
ctx.putImageData(imgData,0,0);
return canvas;
}
function tintPartToCanvasSync(loadedImgOrCanvas,partKind,diyZones,anchors,options){
if(!loadedImgOrCanvas)return null;
var ignoreBaked=!!(options&&options.ignoreBakedFlag);
var norm=normalizeDiyZones(diyZones);
if(!norm||!hasActiveFurZones(norm,partKind,ignoreBaked)){
return loadedImgOrCanvas;
}
var sig=computeSignature(loadedImgOrCanvas,partKind,norm,anchors);
var cached=cacheGet(sig);
if(cached&&cached.canvas){
return cached.canvas;
}
_cacheMisses++;
var canvas=runCanvasZoneTint(loadedImgOrCanvas,partKind,norm,anchors,ignoreBaked);
if(!canvas)return loadedImgOrCanvas;
cachePut(sig,{canvas:canvas,dataUrl:cached?cached.dataUrl:null});
return canvas;
}
function tintPartImageSync(loadedImgOrCanvas,partKind,diyZones,anchors,options){
if(!loadedImgOrCanvas)return null;
var ignoreBaked=!!(options&&options.ignoreBakedFlag);
var norm=normalizeDiyZones(diyZones);
if(!norm||!hasActiveFurZones(norm,partKind,ignoreBaked)){
if(typeof loadedImgOrCanvas.src==="string"&&loadedImgOrCanvas.src.indexOf("data:image/")===0){
return loadedImgOrCanvas.src;
}
if(typeof loadedImgOrCanvas.toDataURL==="function"){
return loadedImgOrCanvas.toDataURL("image/png");
}
return null;
}
var sig=computeSignature(loadedImgOrCanvas,partKind,norm,anchors);
var cached=cacheGet(sig);
if(cached&&cached.dataUrl){
return cached.dataUrl;
}
_cacheMisses++;
var canvas=(cached&&cached.canvas)||runCanvasZoneTint(loadedImgOrCanvas,partKind,norm,anchors,ignoreBaked);
if(!canvas||typeof canvas.toDataURL!=="function")return null;
var dataUrl=canvas.toDataURL("image/png");
cachePut(sig,{canvas:canvas,dataUrl:dataUrl});
return dataUrl;
}
function tintPartImage(imgOrDataUrl,partKind,diyZones,anchors,options){
if(!imgOrDataUrl)return Promise.resolve(imgOrDataUrl||null);
var ignoreBaked=!!(options&&options.ignoreBakedFlag);
var norm=normalizeDiyZones(diyZones);
if(!norm||!hasActiveFurZones(norm,partKind,ignoreBaked)){
if(typeof imgOrDataUrl==="string")return Promise.resolve(imgOrDataUrl);
if(typeof imgOrDataUrl.src==="string"&&imgOrDataUrl.src.length>0){
return Promise.resolve(imgOrDataUrl.src);
}
if(typeof imgOrDataUrl.toDataURL==="function"){
return Promise.resolve(imgOrDataUrl.toDataURL("image/png"));
}
return Promise.resolve(null);
}
var sig=computeSignature(imgOrDataUrl,partKind,norm,anchors);
var cached=cacheGet(sig);
if(cached&&cached.dataUrl){
return Promise.resolve(cached.dataUrl);
}
if(typeof imgOrDataUrl!=="string"){
if(imgOrDataUrl.complete!==false&&(imgOrDataUrl.naturalWidth||imgOrDataUrl.width)){
return Promise.resolve(tintPartImageSync(imgOrDataUrl,partKind,norm,anchors,options));
}
return new Promise(function(resolve){
imgOrDataUrl.addEventListener("load",function(){
resolve(tintPartImageSync(imgOrDataUrl,partKind,norm,anchors,options));
},{once:true});
imgOrDataUrl.addEventListener("error",function(){
resolve(imgOrDataUrl.src||null);
},{once:true});
});
}
if(typeof Image!=="function"){
return Promise.resolve(imgOrDataUrl);
}
return new Promise(function(resolve){
var img=new Image();
img.decoding="sync";
img.onload=function(){
_cacheMisses++;
var canvas=runCanvasZoneTint(img,partKind,norm,anchors,ignoreBaked);
if(!canvas){
resolve(imgOrDataUrl);
return;
}
var outUrl=canvas.toDataURL("image/png");
cachePut(sig,{canvas:canvas,dataUrl:outUrl});
resolve(outUrl);
};
img.onerror=function(){
resolve(imgOrDataUrl);
};
img.src=imgOrDataUrl;
});
}
function tintSkinParts(partsMap,diyZones,anchors,options){
if(!isObj(partsMap))return Promise.resolve(partsMap);
var norm=normalizeDiyZones(diyZones);
var ignoreBaked=!!(options&&options.ignoreBakedFlag);
if(!norm||!hasActiveFurZones(norm,null,ignoreBaked)){
return Promise.resolve(Object.assign({},partsMap));
}
var keys=["core","tail","earLeft","earRight"];
var out=Object.assign({},partsMap);
return Promise.all(
keys.map(function(k){
if(!partsMap[k])return Promise.resolve();
return tintPartImage(partsMap[k],k,norm,anchors,options).then(function(tintedUrl){
if(tintedUrl)out[k]=tintedUrl;
});
})
).then(function(){
return out;
});
}
function computeSyncedLipCoverColors(muzzleCfg,baseLipColors){
var base=Array.isArray(baseLipColors)&&baseLipColors.length===3
?baseLipColors
:["#FEE9CE","#FEE8CB","#FEE9CC"];
if(!isObj(muzzleCfg)||!muzzleCfg.style||muzzleCfg.style==="none"||muzzleCfg.syncLipCover===false){
return base.slice();
}
var op=clamp(typeof muzzleCfg.opacity==="number"?muzzleCfg.opacity:0.92,0.0,1.0);
if(op<=0.02)return base.slice();
var mRgb=parseColorRgb(muzzleCfg.color,"#2A221F");
var blend=clamp(op*0.96,0.0,0.98);
var out=[];
for(var i=0;i<3;i++){
var bRgb=parseColorRgb(base[i],"#FEE8CB");
var shade=i===1?1.04:(i===2?0.98:0.95);
var tr=clamp(mRgb[0]*shade,0,255);
var tg=clamp(mRgb[1]*shade,0,255);
var tb=clamp(mRgb[2]*shade,0,255);
out.push(
rgbToHex(
bRgb[0]*(1.0-blend)+tr*blend,
bRgb[1]*(1.0-blend)+tg*blend,
bRgb[2]*(1.0-blend)+tb*blend
)
);
}
return out;
}
var api=Object.freeze({
DEFAULT_DIY_ZONES:DEFAULT_DIY_ZONES,
FUR_ZONE_KEYS:Object.freeze(FUR_ZONE_KEYS.slice()),
cloneDefaultDiyZones:cloneDefaultDiyZones,
normalizeDiyZones:normalizeDiyZones,
hasActiveFurZones:hasActiveFurZones,
computeSignature:computeSignature,
tintPartToCanvasSync:tintPartToCanvasSync,
tintPartImageSync:tintPartImageSync,
tintPartImage:tintPartImage,
tintSkinParts:tintSkinParts,
computeSyncedLipCoverColors:computeSyncedLipCoverColors,
clearCache:clearCache,
getCacheStats:getCacheStats
});
global.PotePupZoneTinter=api;
global.PotePup=global.PotePup||{};
global.PotePup.ZoneTinter=api;
})(typeof window!=="undefined"?window:globalThis);

(function(global){
"use strict";
var SCHEMA_VERSION=1;
var LIMITS=Object.freeze({
maxImageBytes:2*1024*1024,
maxPackBytes:8*1024*1024,
maxManifestBytes:512*1024,
maxImageDimension:2048,
maxZipEntries:64,
maxDepth:20,
maxStorageBytes:4*1024*1024,
maxStoredPacks:16,
canvasSize:416,
stageWidth:540,
stageHeight:472,
builtinBreeds:Object.freeze(["golden","samoyed","husky","malamute","jack_russell","shepherd"]),
reservedKbThemes:Object.freeze(["cream","espresso","sakura","mint","default","warm_cream","builtin"])
});
var STORAGE_PREFIX="potepup_custom_v1:";
var STORAGE_INDEX_KEY=STORAGE_PREFIX+"index";
var ID_REGEX=/^[a-z0-9_-]{2,32}$/;
var HEX_COLOR_REGEX=/^#(?:[0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/;
var RGBA_COLOR_REGEX=/^rgba\(\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(0|1|0?\.\d+|1\.0+)\s*\)$/;
var DATA_IMAGE_REGEX=/^data:image\/(png|webp);base64,([A-Za-z0-9+/=\r\n]+)$/;
var POISON_KEYS={["__proto__"]:true,constructor:true,prototype:true};
var VALID_SIZE_CLASSES={S:true,M:true,L:true};
var VALID_EYE_STYLES={bean:true,almond:true,almond_whale:true};
var VALID_RGB_MODES={off:true,static:true,breathe:true,wave:true,reactive:true,rainbow:true};
var VALID_DIY_MUZZLE_STYLES={none:true,soft_mask:true,snout_patch:true,bridge_mask:true};
var VALID_DIY_BROW_STYLES={none:true,pip_dots:true,arch_brows:true};
var VALID_DIY_CHEEK_STYLES={none:true,soft_blush:true,cheek_patch:true};
var VALID_DIY_FUR_ZONES={
crown:true,faceBase:true,backSaddle:true,chestBelly:true,hindLeg:true,
earsOuter:true,earsInner:true,tailBase:true,tailTip:true
};
var FORBIDDEN_PATTERNS=[
{code:"EXTERNAL_URL",re:/\bhttps?:\/\//i,label:"external HTTP(S) URL"},
{code:"EXTERNAL_URL",re:/\bftp:\/\//i,label:"external FTP URL"},
{code:"EXTERNAL_URL",re:/\bfile:\/\//i,label:"local file:// URL"},
{code:"EXTERNAL_URL",re:/^\s*\/\//,label:"protocol-relative URL"},
{code:"SCRIPT_INJECTION",re:/\bjavascript\s*:/i,label:"javascript: URI"},
{code:"SCRIPT_INJECTION",re:/\bvbscript\s*:/i,label:"vbscript: URI"},
{code:"SCRIPT_INJECTION",re:/data\s*:\s*(?:text\/html|application\/javascript|text\/javascript)/i,label:"executable data: URI"},
{code:"SVG_FORBIDDEN",re:/data\s*:\s*image\/svg\+xml/i,label:"data:image/svg+xml URI"},
{code:"XSS_TAG",re:/<\s*\/?\s*(?:script|iframe|object|embed|svg|style|link|meta)\b/i,label:"disallowed HTML/SVG tag"},
{code:"XSS_HANDLER",re:/\bon[a-z]{2,20}\s*=/i,label:"inline event handler"},
{code:"CSS_INJECTION",re:/\bexpression\s*\(/i,label:"CSS expression()"},
{code:"CSS_INJECTION",re:/@import\b/i,label:"CSS @import"}
];
var B64_ALPHABET="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
var B64_LOOKUP=new Uint8Array(256);
for(var bi=0;bi<256;bi++)B64_LOOKUP[bi]=255;
for(var bj=0;bj<B64_ALPHABET.length;bj++)B64_LOOKUP[B64_ALPHABET.charCodeAt(bj)]=bj;
function pushErr(errors,code,path,message){
errors.push({code:code,path:path,message:message});
}
function isPlainObject(v){
return v!==null&&typeof v==="object"&&!Array.isArray(v);
}
function isFiniteNum(v){
return typeof v==="number"&&Number.isFinite(v);
}
function hasOwn(obj,key){
return Object.prototype.hasOwnProperty.call(obj,key);
}
function bytesToBase64(bytes){
var out=[];
var len=bytes.length;
for(var i=0;i<len;i+=3){
var b0=bytes[i];
var b1=i+1<len?bytes[i+1]:0;
var b2=i+2<len?bytes[i+2]:0;
var n=(b0<<16)|(b1<<8)|b2;
out.push(
B64_ALPHABET[(n>>>18)&63],
B64_ALPHABET[(n>>>12)&63],
i+1<len?B64_ALPHABET[(n>>>6)&63]:"=",
i+2<len?B64_ALPHABET[n&63]:"="
);
}
return out.join("");
}
function base64ToBytes(b64){
var clean=b64.replace(/\s+/g,"");
if(clean.length===0||clean.length%4!==0)return null;
var pad=0;
if(clean.endsWith("=="))pad=2;
else if(clean.endsWith("="))pad=1;
var outLen=(clean.length/4)*3-pad;
if(outLen>LIMITS.maxImageBytes+4)return null;
var out=new Uint8Array(outLen);
var p=0;
for(var i=0;i<clean.length;i+=4){
var c0=B64_LOOKUP[clean.charCodeAt(i)];
var c1=B64_LOOKUP[clean.charCodeAt(i+1)];
var ch2=clean.charCodeAt(i+2);
var ch3=clean.charCodeAt(i+3);
var c2=ch2===61?0:B64_LOOKUP[ch2];
var c3=ch3===61?0:B64_LOOKUP[ch3];
if(c0===255||c1===255||c2===255||c3===255)return null;
var triple=(c0<<18)|(c1<<12)|(c2<<6)|c3;
if(p<outLen)out[p++]=(triple>>>16)&255;
if(p<outLen)out[p++]=(triple>>>8)&255;
if(p<outLen)out[p++]=triple&255;
}
return out;
}
function readU32BE(u8,off){
return((u8[off]<<24)|(u8[off+1]<<16)|(u8[off+2]<<8)|u8[off+3])>>>0;
}
function readU32LE(u8,off){
return(u8[off]|(u8[off+1]<<8)|(u8[off+2]<<16)|(u8[off+3]<<24))>>>0;
}
function readU16LE(u8,off){
return u8[off]|(u8[off+1]<<8);
}
function asciiAt(u8,off,len){
var s="";
for(var i=0;i<len;i++)s+=String.fromCharCode(u8[off+i]);
return s;
}
function utf8Decode(u8){
if(typeof TextDecoder==="function"){
return new TextDecoder("utf-8",{fatal:false}).decode(u8);
}
var out="";
for(var i=0;i<u8.length;i++)out+=String.fromCharCode(u8[i]);
return out;
}
function utf8ByteLength(str){
if(typeof TextEncoder==="function"){
return new TextEncoder().encode(str).length;
}
return str.length*2;
}
function safeParseJson(rawText,errors,label){
var loc=label||"$";
if(typeof rawText!=="string"){
pushErr(errors,"INVALID_JSON",loc,"Expected UTF-8 JSON string.");
return null;
}
if(rawText.indexOf("\0")!==-1){
pushErr(errors,"NULL_BYTE",loc,"JSON contains forbidden null byte.");
return null;
}
try{
// Bound the tree before JSON.parse allocates objects. Match DogJSON's
// rejection of duplicate keys, including duplicate escaped spellings.
const levels=[];
let nodes=0;
for(let i=0;i<rawText.length;++i){
    const ch=rawText[i];
    if(ch==='"'){
        const start=i;
        while(++i<rawText.length&&rawText[i]!=='"')if(rawText[i]==='\\')++i;
        let j=i+1;
        while(j<rawText.length&&/\s/.test(rawText[j]))++j;
        if(rawText[j]===":"){
            if(i-start>512||!levels.length)throw Error("Invalid key");
            const key=JSON.parse(rawText.slice(start,i+1)),seen=levels[levels.length-1];
            if(seen.has(key))throw Error("Duplicate key");
            seen.add(key);
        }
    }else if(ch==="{"||ch==="["){
        if(levels.length>=20)throw Error("Too many levels");
        levels.push(new Set());
    }else if(ch==="}"||ch==="]")levels.pop();
    else if((ch===":"||ch===",")&&++nodes>16000)throw Error("Too many fields");
}
var parsed=JSON.parse(rawText,function(key,value){
if(hasOwn(POISON_KEYS,key)){
var e=new Error('Forbidden prototype-pollution key "'+key+'"');
e.code="PROTOTYPE_POLLUTION";
throw e;
}
return value;
});
if(!isPlainObject(parsed)){
pushErr(errors,"INVALID_ROOT",loc,"Top-level JSON must be an object.");
return null;
}
return parsed;
}catch(err){
if(err&&err.code==="PROTOTYPE_POLLUTION"){
pushErr(errors,"PROTOTYPE_POLLUTION",loc,err.message);
}else{
pushErr(errors,"INVALID_JSON",loc,"Invalid JSON: "+(err&&err.message?err.message:String(err)));
}
return null;
}
}
function isStrictColor(value){
if(typeof value!=="string"||value.length>48)return false;
if(HEX_COLOR_REGEX.test(value))return true;
var m=RGBA_COLOR_REGEX.exec(value);
if(!m)return false;
var r=Number(m[1]);
var g=Number(m[2]);
var b=Number(m[3]);
var a=Number(m[4]);
return r>=0&&r<=255&&g>=0&&g<=255&&b>=0&&b<=255&&Number.isFinite(a)&&a>=0&&a<=1;
}
function validateColorField(value,fieldPath,errors,nullable){
if(value===null&&nullable)return;
if(!isStrictColor(value)){
pushErr(
errors,
"INVALID_COLOR",
fieldPath,
"Color must be strict #RGB, #RRGGBB, #RRGGBBAA, or rgba(r,g,b,a)."
);
}
}
function validateColorOrGradient(value,fieldPath,errors,optional){
if(value===undefined&&optional)return;
if(typeof value==="string"){
validateColorField(value,fieldPath,errors,false);
return;
}
if(Array.isArray(value)&&value.length>=2&&value.length<=5){
for(var i=0;i<value.length;i++){
validateColorField(value[i],fieldPath+"["+i+"]",errors,false);
}
return;
}
pushErr(errors,"INVALID_COLOR",fieldPath,"Expected strict color string or 2-5 stop color array.");
}
function validateNum(value,min,max,fieldPath,errors,optional){
if(value===undefined&&optional)return;
if(!isFiniteNum(value)||value<min||value>max){
pushErr(errors,"OUT_OF_RANGE",fieldPath,"Expected number in ["+min+", "+max+"].");
}
}
function validatePoint(pt,xMin,xMax,yMin,yMax,fieldPath,errors,nullable){
if(pt===null&&nullable)return;
if(!isPlainObject(pt)){
pushErr(errors,"INVALID_ANCHOR",fieldPath,"Expected point object { x, y }.");
return;
}
validateNum(pt.x,xMin,xMax,fieldPath+".x",errors,false);
validateNum(pt.y,yMin,yMax,fieldPath+".y",errors,false);
}
function validateEye(eye,fieldPath,errors){
if(!isPlainObject(eye)){
pushErr(errors,"INVALID_ANCHOR",fieldPath,"Expected eye object { cx, cy, rx, ry }.");
return;
}
validateNum(eye.cx,0,LIMITS.canvasSize,fieldPath+".cx",errors,false);
validateNum(eye.cy,0,LIMITS.canvasSize,fieldPath+".cy",errors,false);
validateNum(eye.rx,1,60,fieldPath+".rx",errors,false);
validateNum(eye.ry,1,60,fieldPath+".ry",errors,false);
validateNum(eye.pupilR,0.5,40,fieldPath+".pupilR",errors,true);
validateNum(eye.irisScaleX,0.2,2.5,fieldPath+".irisScaleX",errors,true);
validateNum(eye.irisScaleY,0.2,2.5,fieldPath+".irisScaleY",errors,true);
validateNum(eye.tiltDeg,-60,60,fieldPath+".tiltDeg",errors,true);
}
function validatePlacement(pl,fieldPath,errors,nullable){
if((pl===null||pl===undefined)&&nullable)return;
if(!isPlainObject(pl)){
pushErr(errors,"INVALID_PLACEMENT",fieldPath,"Expected placement object { x, y, w, h, cx, cy }.");
return;
}
validateNum(pl.x,-200,600,fieldPath+".x",errors,false);
validateNum(pl.y,-200,600,fieldPath+".y",errors,false);
validateNum(pl.w,1,500,fieldPath+".w",errors,false);
validateNum(pl.h,1,500,fieldPath+".h",errors,false);
validateNum(pl.cx,-200,600,fieldPath+".cx",errors,false);
validateNum(pl.cy,-200,600,fieldPath+".cy",errors,false);
validateNum(pl.rotDeg,-180,180,fieldPath+".rotDeg",errors,true);
}
function validateSafeRelativePath(relPath,fieldPath,errors,allowManifest){
if(typeof relPath!=="string"||relPath.length===0||relPath.length>240){
pushErr(errors,"INVALID_PATH",fieldPath,"Asset path must be a non-empty relative path.");
return null;
}
if(relPath.indexOf("\0")!==-1||relPath.indexOf("\\")!==-1){
pushErr(errors,"PATH_TRAVERSAL",fieldPath,"Path contains forbidden null byte or backslash.");
return null;
}
if(relPath.charAt(0)==="/"||relPath.charAt(0)==="~"||/^[A-Za-z]:/.test(relPath)){
pushErr(errors,"PATH_TRAVERSAL",fieldPath,"Absolute or home-relative paths are forbidden.");
return null;
}
if(/^[a-zA-Z][a-zA-Z0-9+.-]*:/.test(relPath)){
pushErr(errors,"EXTERNAL_URL",fieldPath,"URI schemes are forbidden in relative paths.");
return null;
}
var segs=relPath.split("/");
for(var i=0;i<segs.length;i++){
if(segs[i]===""||segs[i]==="."||segs[i]===".."){
pushErr(errors,"PATH_TRAVERSAL",fieldPath,"Path traversal or invalid segment rejected.");
return null;
}
}
var lower=relPath.toLowerCase();
if(!allowManifest&&!lower.endsWith(".png")&&!lower.endsWith(".webp")){
pushErr(errors,"INVALID_IMAGE_EXT",fieldPath,"Only .png and .webp files are allowed.");
return null;
}
return segs.join("/");
}
function inspectImageBytes(u8,expectedFormat){
if(!(u8 instanceof Uint8Array)||u8.length===0){
return{ok:false,code:"EMPTY_IMAGE",message:"Image buffer is empty."};
}
if(u8.length>LIMITS.maxImageBytes){
return{ok:false,code:"IMAGE_TOO_LARGE",message:"Image exceeds 2 MB limit."};
}
if(
u8.length>=33&&
u8[0]===0x89&&u8[1]===0x50&&u8[2]===0x4e&&u8[3]===0x47&&
u8[4]===0x0d&&u8[5]===0x0a&&u8[6]===0x1a&&u8[7]===0x0a
){
if(expectedFormat&&expectedFormat!=="png"){
return{ok:false,code:"FORMAT_MISMATCH",message:"Image magic is PNG, expected "+expectedFormat+"."};
}
var ihdrLen=readU32BE(u8,8);
var ihdrType=asciiAt(u8,12,4);
if(ihdrLen!==13||ihdrType!=="IHDR"){
return{ok:false,code:"INVALID_PNG",message:"PNG missing valid IHDR chunk."};
}
var width=readU32BE(u8,16);
var height=readU32BE(u8,20);
var bitDepth=u8[24];
var colorType=u8[25];
var comp=u8[26];
var filt=u8[27];
var interlace=u8[28];
if(
(colorType!==0&&colorType!==2&&colorType!==3&&colorType!==4&&colorType!==6)||
(bitDepth!==1&&bitDepth!==2&&bitDepth!==4&&bitDepth!==8&&bitDepth!==16)||
comp!==0||filt!==0||interlace>1
){
return{ok:false,code:"INVALID_PNG",message:"Invalid PNG IHDR parameters."};
}
if(width<1||height<1||width>LIMITS.maxImageDimension||height>LIMITS.maxImageDimension){
return{
ok:false,
code:"IMAGE_DIMENSIONS_EXCEEDED",
message:"PNG dimensions "+width+"x"+height+" exceed 2048x2048."
};
}
var offset=8;
var hasTRNS=false;
var hasIDAT=false;
var hasIEND=false;
while(offset+12<=u8.length){
var cLen=readU32BE(u8,offset);
var cType=asciiAt(u8,offset+4,4);
var next=offset+12+cLen;
if(cLen>0x7fffffff||next>u8.length){
return{ok:false,code:"INVALID_PNG",message:"Truncated PNG chunk."};
}
if(cType==="acTL" || crc32(u8.subarray(offset+4,next-4))!==readU32BE(u8,next-4))
return{ok:false,code:"INVALID_PNG",message:"Animated or damaged PNG."};
if(cType==="tRNS")hasTRNS=true;
if(cType==="IDAT")hasIDAT=true;
if(cType==="IEND"){
hasIEND=true;
break;
}
offset=next;
}
if(!hasIDAT||!hasIEND){
return{ok:false,code:"INVALID_PNG",message:"PNG missing IDAT or IEND chunk."};
}
if(colorType!==4&&colorType!==6&&!hasTRNS){
return{ok:false,code:"MISSING_ALPHA",message:"PNG must include an alpha/transparency channel."};
}
return{ok:true,format:"png",width:width,height:height,bytes:u8.length,hasAlpha:true};
}
if(u8.length>=20&&asciiAt(u8,0,4)==="RIFF"&&asciiAt(u8,8,4)==="WEBP"){
if(expectedFormat&&expectedFormat!=="webp"){
return{ok:false,code:"FORMAT_MISMATCH",message:"Image magic is WebP, expected "+expectedFormat+"."};
}
var chunk=asciiAt(u8,12,4);
var w=0;
var h=0;
var alpha=false;
if(chunk==="VP8X"){
if(u8.length<30)return{ok:false,code:"INVALID_WEBP",message:"Truncated WebP VP8X header."};
if(u8[20]&2)return{ok:false,code:"INVALID_WEBP",message:"Animated WebP is not a part."};
alpha=(u8[20]&0x10)!==0;
w=1+(u8[24]|(u8[25]<<8)|(u8[26]<<16));
h=1+(u8[27]|(u8[28]<<8)|(u8[29]<<16));
}else if(chunk==="VP8L"){
if(u8.length<25||u8[20]!==0x2f){
return{ok:false,code:"INVALID_WEBP",message:"Invalid WebP VP8L header."};
}
w=1+(u8[21]|((u8[22]&0x3f)<<8));
h=1+(((u8[22]&0xc0)>>6)|(u8[23]<<2)|((u8[24]&0x0f)<<10));
alpha=true;
}else if(chunk==="VP8 "){
return{ok:false,code:"MISSING_ALPHA",message:"Lossy WebP without VP8X+ALPH has no alpha channel."};
}else{
return{ok:false,code:"INVALID_WEBP",message:"Unsupported WebP chunk."};
}
if(w<1||h<1||w>LIMITS.maxImageDimension||h>LIMITS.maxImageDimension){
return{
ok:false,
code:"IMAGE_DIMENSIONS_EXCEEDED",
message:"WebP dimensions "+w+"x"+h+" exceed 2048x2048."
};
}
if(!alpha){
return{ok:false,code:"MISSING_ALPHA",message:"WebP image lacks alpha channel."};
}
return{ok:true,format:"webp",width:w,height:h,bytes:u8.length,hasAlpha:true};
}
return{ok:false,code:"INVALID_IMAGE_MAGIC",message:"Invalid or spoofed image magic bytes."};
}
function scanSecurityTree(node,fieldPath,errors,depth,allowImagePredicate){
if(depth>LIMITS.maxDepth){
pushErr(errors,"MAX_DEPTH",fieldPath,"Object nesting exceeds limit.");
return;
}
if(typeof node==="string"){
if(node.indexOf("\0")!==-1){
pushErr(errors,"NULL_BYTE",fieldPath,"String contains forbidden null byte.");
return;
}
var isImageField=allowImagePredicate&&allowImagePredicate(fieldPath);
if(/^\s*data\s*:/i.test(node)){
if(!isImageField){
pushErr(errors,"FORBIDDEN_DATA_URI",fieldPath,"data: URIs are only allowed on image part fields.");
return;
}
if(!DATA_IMAGE_REGEX.test(node)){
pushErr(errors,"UNSAFE_DATA_URI",fieldPath,"Only base64 data:image/png or data:image/webp URIs are allowed.");
return;
}
return;
}
for(var i=0;i<FORBIDDEN_PATTERNS.length;i++){
if(FORBIDDEN_PATTERNS[i].re.test(node)){
pushErr(errors,FORBIDDEN_PATTERNS[i].code,fieldPath,"Rejected forbidden "+FORBIDDEN_PATTERNS[i].label+".");
}
}
return;
}
if(Array.isArray(node)){
for(var a=0;a<node.length;a++){
scanSecurityTree(node[a],fieldPath+"["+a+"]",errors,depth+1,allowImagePredicate);
}
return;
}
if(isPlainObject(node)){
var keys=Object.keys(node);
for(var k=0;k<keys.length;k++){
var key=keys[k];
if(hasOwn(POISON_KEYS,key)){
pushErr(errors,"PROTOTYPE_POLLUTION",fieldPath+"."+key,'Forbidden key "'+key+'".');
continue;
}
scanSecurityTree(node[key],fieldPath+"."+key,errors,depth+1,allowImagePredicate);
}
}
}
function validateInlineImageUri(uri,fieldPath,errors){
if(typeof uri!=="string"||uri.length===0){
pushErr(errors,"MISSING_PART",fieldPath,"Part image must be a base64 PNG/WebP data URI.");
return null;
}
var m=DATA_IMAGE_REGEX.exec(uri);
if(!m){
if(/\.\./.test(uri)||uri.charAt(0)==="/"||uri.indexOf("\\")!==-1){
pushErr(errors,"PATH_TRAVERSAL",fieldPath,"Path traversal or unresolved file path rejected.");
}else if(/^\s*https?:\/\//i.test(uri)){
pushErr(errors,"EXTERNAL_URL",fieldPath,"External image URLs are strictly forbidden.");
}else{
pushErr(errors,"UNSAFE_DATA_URI",fieldPath,"Part must be base64 data:image/png or data:image/webp URI.");
}
return null;
}
var format=m[1].toLowerCase();
var bytes=base64ToBytes(m[2]);
if(!bytes){
pushErr(errors,"IMAGE_TOO_LARGE",fieldPath,"Invalid base64 payload or image exceeds 2 MB limit.");
return null;
}
var info=inspectImageBytes(bytes,format);
if(!info.ok){
pushErr(errors,info.code,fieldPath,info.message);
return null;
}
return info;
}
function deepCloneSafe(val){
if(val===null||typeof val!=="object")return val;
if(Array.isArray(val))return val.map(deepCloneSafe);
var out={};
var keys=Object.keys(val);
for(var i=0;i<keys.length;i++){
var k=keys[i];
if(!hasOwn(POISON_KEYS,k))out[k]=deepCloneSafe(val[k]);
}
return out;
}
function validateDiyZones(diy,fieldPath,errors){
if(diy===undefined||diy===null)return null;
if(!isPlainObject(diy)){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath,"diyZones must be a plain object.");
return null;
}
if(diy.enabled!==undefined&&typeof diy.enabled!=="boolean"){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".enabled","diyZones.enabled must be boolean.");
}
if(diy.furZonesBaked!==undefined&&typeof diy.furZonesBaked!=="boolean"){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".furZonesBaked","diyZones.furZonesBaked must be boolean.");
}
if(diy.muzzle!==undefined&&diy.muzzle!==null){
if(!isPlainObject(diy.muzzle)){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".muzzle","diyZones.muzzle must be an object.");
}else{
var mz=diy.muzzle;
if(mz.style!==undefined&&(typeof mz.style!=="string"||!hasOwn(VALID_DIY_MUZZLE_STYLES,mz.style))){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".muzzle.style","Invalid muzzle.style.");
}
if(mz.color!==undefined)validateColorField(mz.color,fieldPath+".muzzle.color",errors,false);
if(mz.bridgeColor!==undefined)validateColorField(mz.bridgeColor,fieldPath+".muzzle.bridgeColor",errors,true);
validateNum(mz.opacity,0,1,fieldPath+".muzzle.opacity",errors,true);
validateNum(mz.rx,2,160,fieldPath+".muzzle.rx",errors,true);
validateNum(mz.ry,2,160,fieldPath+".muzzle.ry",errors,true);
validateNum(mz.offsetX,-160,160,fieldPath+".muzzle.offsetX",errors,true);
validateNum(mz.offsetY,-160,160,fieldPath+".muzzle.offsetY",errors,true);
validateNum(mz.feather,0,1,fieldPath+".muzzle.feather",errors,true);
validateNum(mz.parallax,0,3,fieldPath+".muzzle.parallax",errors,true);
if(mz.syncLipCover!==undefined&&typeof mz.syncLipCover!=="boolean"){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".muzzle.syncLipCover","syncLipCover must be boolean.");
}
}
}
if(diy.brows!==undefined&&diy.brows!==null){
if(!isPlainObject(diy.brows)){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".brows","diyZones.brows must be an object.");
}else{
var br=diy.brows;
if(br.style!==undefined&&(typeof br.style!=="string"||!hasOwn(VALID_DIY_BROW_STYLES,br.style))){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".brows.style","Invalid brows.style.");
}
if(br.color!==undefined)validateColorField(br.color,fieldPath+".brows.color",errors,false);
validateNum(br.size,0.2,4.0,fieldPath+".brows.size",errors,true);
validateNum(br.offsetX,-120,120,fieldPath+".brows.offsetX",errors,true);
validateNum(br.offsetY,-120,120,fieldPath+".brows.offsetY",errors,true);
validateNum(br.opacity,0,1,fieldPath+".brows.opacity",errors,true);
}
}
if(diy.cheeks!==undefined&&diy.cheeks!==null){
if(!isPlainObject(diy.cheeks)){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".cheeks","diyZones.cheeks must be an object.");
}else{
var ck=diy.cheeks;
if(ck.style!==undefined&&(typeof ck.style!=="string"||!hasOwn(VALID_DIY_CHEEK_STYLES,ck.style))){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".cheeks.style","Invalid cheeks.style.");
}
if(ck.color!==undefined)validateColorField(ck.color,fieldPath+".cheeks.color",errors,false);
validateNum(ck.size,0.2,4.0,fieldPath+".cheeks.size",errors,true);
validateNum(ck.offsetX,-120,120,fieldPath+".cheeks.offsetX",errors,true);
validateNum(ck.offsetY,-120,120,fieldPath+".cheeks.offsetY",errors,true);
validateNum(ck.opacity,0,1,fieldPath+".cheeks.opacity",errors,true);
}
}
if(diy.eyes!==undefined&&diy.eyes!==null){
if(!isPlainObject(diy.eyes)){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".eyes","diyZones.eyes must be an object.");
}else{
if(diy.eyes.leftColor!==undefined)validateColorField(diy.eyes.leftColor,fieldPath+".eyes.leftColor",errors,true);
if(diy.eyes.rightColor!==undefined)validateColorField(diy.eyes.rightColor,fieldPath+".eyes.rightColor",errors,true);
}
}
if(diy.pawSocks!==undefined&&diy.pawSocks!==null){
if(!isPlainObject(diy.pawSocks)){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".pawSocks","diyZones.pawSocks must be an object.");
}else{
var ps=diy.pawSocks;
if(ps.enabled!==undefined&&typeof ps.enabled!=="boolean"){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".pawSocks.enabled","pawSocks.enabled must be boolean.");
}
if(ps.color!==undefined)validateColorField(ps.color,fieldPath+".pawSocks.color",errors,false);
validateNum(ps.length,0,1,fieldPath+".pawSocks.length",errors,true);
}
}
if(diy.furZones!==undefined&&diy.furZones!==null){
if(!isPlainObject(diy.furZones)){
pushErr(errors,"INVALID_DIY_ZONES",fieldPath+".furZones","diyZones.furZones must be an object.");
}else{
var fKeys=Object.keys(diy.furZones);
for(var i=0;i<fKeys.length;i++){
var fk=fKeys[i];
var fPath=fieldPath+".furZones."+fk;
if(!hasOwn(VALID_DIY_FUR_ZONES,fk)){
pushErr(errors,"INVALID_DIY_ZONES",fPath,'Unknown furZones key "'+fk+'".');
continue;
}
var fz=diy.furZones[fk];
if(!isPlainObject(fz)){
pushErr(errors,"INVALID_DIY_ZONES",fPath,"Fur zone entry must be an object.");
continue;
}
if(fz.enabled!==undefined&&typeof fz.enabled!=="boolean"){
pushErr(errors,"INVALID_DIY_ZONES",fPath+".enabled","enabled must be boolean.");
}
if(fz.color!==undefined)validateColorField(fz.color,fPath+".color",errors,false);
validateNum(fz.strength,0,1,fPath+".strength",errors,true);
if(fk==="backSaddle")validateNum(fz.depth,0,1,fPath+".depth",errors,true);
if(fk==="tailTip")validateNum(fz.ratio,0,1,fPath+".ratio",errors,true);
}
}
}
return diy;
}
function validateSkinPack(pack){
var errors=[];
var warnings=[];
var imageStats={};
if(!isPlainObject(pack)){
pushErr(errors,"INVALID_ROOT","$","Skin pack must be a plain object.");
return{valid:false,kind:"skin",errors:errors,warnings:warnings,normalized:null};
}
scanSecurityTree(pack,"$",errors,0,function(fp){
return fp.indexOf("$.parts.")===0||fp.indexOf("$.frisbee.poses.")===0;
});
if(pack.schemaVersion!==SCHEMA_VERSION){
pushErr(errors,"INVALID_SCHEMA_VERSION","$.schemaVersion","schemaVersion must be 1.");
}
if(pack.packType!==undefined&&pack.packType!=="skin"){
pushErr(errors,"INVALID_PACK_TYPE","$.packType",'packType must be "skin".');
}
if(typeof pack.id!=="string"||!ID_REGEX.test(pack.id)){
pushErr(errors,"INVALID_ID","$.id","id must match ^[a-z0-9_-]{2,32}$.");
}else if(LIMITS.builtinBreeds.indexOf(pack.id)!==-1){
pushErr(errors,"BUILTIN_ID_COLLISION","$.id",'id "'+pack.id+'" collides with a built-in breed.');
}
if(typeof pack.name!=="string"||pack.name.trim().length===0||pack.name.length>64){
pushErr(errors,"INVALID_NAME","$.name","name must be a non-empty string (<= 64 chars).");
}
if(pack.badgeColor!==undefined){
validateColorField(pack.badgeColor,"$.badgeColor",errors,false);
}
if(typeof pack.sizeClass!=="string"||!hasOwn(VALID_SIZE_CLASSES,pack.sizeClass)){
pushErr(errors,"INVALID_SIZE_CLASS","$.sizeClass",'sizeClass must be "S", "M", or "L".');
}
var compEyeStyle=isPlainObject(pack.components)?pack.components.eyeStyle:undefined;
var resolvedEyeStyle=pack.eyeStyle!==undefined?pack.eyeStyle:compEyeStyle;
if(typeof resolvedEyeStyle!=="string"||!hasOwn(VALID_EYE_STYLES,resolvedEyeStyle)){
pushErr(errors,"INVALID_EYE_STYLE","$.eyeStyle",'eyeStyle must be "bean", "almond", or "almond_whale".');
}else if(pack.eyeStyle!==undefined&&compEyeStyle!==undefined&&pack.eyeStyle!==compEyeStyle){
pushErr(errors,"EYE_STYLE_MISMATCH","$.components.eyeStyle","components.eyeStyle must match eyeStyle.");
}
if(pack.irisColor!==undefined){
validateColorField(pack.irisColor,"$.irisColor",errors,true);
}
if(isPlainObject(pack.components)&&pack.components.irisColor!==undefined){
validateColorField(pack.components.irisColor,"$.components.irisColor",errors,true);
}
if(!isPlainObject(pack.proportions)){
pushErr(errors,"MISSING_FIELD","$.proportions","proportions object is required.");
}else{
var pr=pack.proportions;
validateNum(pr.bodyScale,0.4,1.8,"$.proportions.bodyScale",errors,false);
validateNum(pr.headScale,0.5,1.8,"$.proportions.headScale",errors,false);
validateNum(pr.pawWidthScale,0.5,1.8,"$.proportions.pawWidthScale",errors,false);
validateNum(pr.fluffiness,0,1.5,"$.proportions.fluffiness",errors,false);
validateNum(pr.maxReachNear,80,360,"$.proportions.maxReachNear",errors,false);
validateNum(pr.maxReachFar,80,360,"$.proportions.maxReachFar",errors,false);
if(pr.bodyOffset!==undefined)validatePoint(pr.bodyOffset,-200,200,-200,200,"$.proportions.bodyOffset",errors,false);
if(pr.mouseOffset!==undefined)validatePoint(pr.mouseOffset,-120,120,-120,120,"$.proportions.mouseOffset",errors,false);
validateNum(pr.legStrokeScale,0.5,2.0,"$.proportions.legStrokeScale",errors,true);
}
var hasEarLeft=false;
var hasEarRight=false;
var totalBytes=0;
if(!isPlainObject(pack.parts)){
pushErr(errors,"MISSING_FIELD","$.parts","parts object is required.");
}else{
if(pack.parts.core===undefined||pack.parts.core===null){
pushErr(errors,"MISSING_CORE","$.parts.core","parts.core is strictly required.");
}else{
var coreInfo=validateInlineImageUri(pack.parts.core,"$.parts.core",errors);
if(coreInfo){imageStats.core=coreInfo;totalBytes+=coreInfo.bytes;}
}
if(pack.parts.tail===undefined||pack.parts.tail===null){
pushErr(errors,"MISSING_TAIL","$.parts.tail","parts.tail is strictly required.");
}else{
var tailInfo=validateInlineImageUri(pack.parts.tail,"$.parts.tail",errors);
if(tailInfo){imageStats.tail=tailInfo;totalBytes+=tailInfo.bytes;}
}
if(pack.parts.earLeft!==undefined&&pack.parts.earLeft!==null){
hasEarLeft=true;
var elInfo=validateInlineImageUri(pack.parts.earLeft,"$.parts.earLeft",errors);
if(elInfo){imageStats.earLeft=elInfo;totalBytes+=elInfo.bytes;}
}
if(pack.parts.earRight!==undefined&&pack.parts.earRight!==null){
hasEarRight=true;
var erInfo=validateInlineImageUri(pack.parts.earRight,"$.parts.earRight",errors);
if(erInfo){imageStats.earRight=erInfo;totalBytes+=erInfo.bytes;}
}
}
if(pack.frisbee!==undefined&&pack.frisbee!==null){
if(!isPlainObject(pack.frisbee)){
pushErr(errors,"INVALID_FIELD","$.frisbee","frisbee must be an object.");
}else{
validateNum(pack.frisbee.refWidth,32,1024,"$.frisbee.refWidth",errors,true);
if(pack.frisbee.poses!==undefined){
if(!isPlainObject(pack.frisbee.poses)){
pushErr(errors,"INVALID_FIELD","$.frisbee.poses","frisbee.poses must be an object.");
}else{
var poseKeys=Object.keys(pack.frisbee.poses);
for(var pi=0;pi<poseKeys.length;pi++){
var pk=poseKeys[pi];
if(!ID_REGEX.test(pk)){
pushErr(errors,"INVALID_POSE_NAME","$.frisbee.poses."+pk,"Invalid pose key.");
continue;
}
var poseInfo=validateInlineImageUri(pack.frisbee.poses[pk],"$.frisbee.poses."+pk,errors);
if(poseInfo)totalBytes+=poseInfo.bytes;
}
}
}
}
}
if(totalBytes>LIMITS.maxPackBytes){
pushErr(errors,"PACK_TOO_LARGE","$.parts","Total decoded image bytes exceed 8 MB pack limit.");
}
if(!isPlainObject(pack.anchors)){
pushErr(errors,"MISSING_FIELD","$.anchors","anchors object is required.");
}else{
var a=pack.anchors;
validatePoint(a.tailPivot,-50,466,-50,466,"$.anchors.tailPivot",errors,false);
validatePoint(a.bodyBase,0,416,100,466,"$.anchors.bodyBase",errors,false);
validatePoint(a.neckPivot,40,380,20,320,"$.anchors.neckPivot",errors,false);
validatePoint(a.nearShoulder,40,400,80,416,"$.anchors.nearShoulder",errors,false);
validatePoint(a.farShoulder,40,416,80,416,"$.anchors.farShoulder",errors,false);
validatePoint(a.leftEarPivot,0,416,0,416,"$.anchors.leftEarPivot",errors,!hasEarLeft);
validatePoint(a.rightEarPivot,0,416,0,416,"$.anchors.rightEarPivot",errors,!hasEarRight);
validateEye(a.leftEye,"$.anchors.leftEye",errors);
validateEye(a.rightEye,"$.anchors.rightEye",errors);
validatePoint(a.muzzleAnchor,0,416,0,416,"$.anchors.muzzleAnchor",errors,false);
validatePoint(a.nearRestStage,0,LIMITS.stageWidth,0,LIMITS.stageHeight,"$.anchors.nearRestStage",errors,false);
validatePoint(a.farRestStage,0,LIMITS.stageWidth,0,LIMITS.stageHeight,"$.anchors.farRestStage",errors,false);
if(a.noseGeom!==undefined&&a.noseGeom!==null)validateEye(a.noseGeom,"$.anchors.noseGeom",errors);
}
if(!isPlainObject(pack.palette)){
pushErr(errors,"MISSING_FIELD","$.palette","palette object is required.");
}else{
var reqPal=[
"ink","furPrimary","furSecondary","furShade","furHighlight",
"maskLight","legPrimary","legShade","earInner","nose",
"tongueTop","tongueBottom","oralCavity","eyeFill"
];
for(var ci=0;ci<reqPal.length;ci++){
validateColorField(pack.palette[reqPal[ci]],"$.palette."+reqPal[ci],errors,false);
}
if(pack.palette.eyeAccent!==undefined){
validateColorField(pack.palette.eyeAccent,"$.palette.eyeAccent",errors,true);
}
if(pack.palette.irisColor!==undefined){
validateColorField(pack.palette.irisColor,"$.palette.irisColor",errors,true);
}
}
if(!isPlainObject(pack.physics)){
pushErr(errors,"MISSING_FIELD","$.physics","physics object is required.");
}else{
var ph=pack.physics;
if(!isPlainObject(ph.earSpring)){
pushErr(errors,"MISSING_FIELD","$.physics.earSpring","physics.earSpring is required.");
}else{
validateNum(ph.earSpring.omega,2,40,"$.physics.earSpring.omega",errors,false);
validateNum(ph.earSpring.zeta,0.5,3.0,"$.physics.earSpring.zeta",errors,false);
validateNum(ph.earSpring.maxDeg,0,45,"$.physics.earSpring.maxDeg",errors,false);
validateNum(ph.earSpring.pitchDroopGain,-10,10,"$.physics.earSpring.pitchDroopGain",errors,false);
}
if(!isPlainObject(ph.tail)){
pushErr(errors,"MISSING_FIELD","$.physics.tail","physics.tail is required.");
}else{
validateNum(ph.tail.idleHz,0.1,5,"$.physics.tail.idleHz",errors,false);
validateNum(ph.tail.fastHz,0.5,12,"$.physics.tail.fastHz",errors,false);
validateNum(ph.tail.idleAmpDeg,0,45,"$.physics.tail.idleAmpDeg",errors,false);
validateNum(ph.tail.fastAmpDeg,0,60,"$.physics.tail.fastAmpDeg",errors,false);
validateNum(ph.tail.skewRatio,0,1,"$.physics.tail.skewRatio",errors,false);
}
if(!isPlainObject(ph.head)){
pushErr(errors,"MISSING_FIELD","$.physics.head","physics.head is required.");
}else{
validateNum(ph.head.maxYawDeg,0,45,"$.physics.head.maxYawDeg",errors,false);
validateNum(ph.head.maxPitchDownDeg,0,45,"$.physics.head.maxPitchDownDeg",errors,false);
validateNum(ph.head.maxPitchUpDeg,0,45,"$.physics.head.maxPitchUpDeg",errors,false);
validateNum(ph.head.rollGain,0,30,"$.physics.head.rollGain",errors,false);
validateNum(ph.head.typingRollGain,0,20,"$.physics.head.typingRollGain",errors,false);
}
if(!isPlainObject(ph.personality)){
pushErr(errors,"MISSING_FIELD","$.physics.personality","physics.personality is required.");
}else{
validateNum(ph.personality.closedSmileLift,-5,5,"$.physics.personality.closedSmileLift",errors,false);
validateNum(ph.personality.idlePantMinSec,0,10000,"$.physics.personality.idlePantMinSec",errors,false);
validateNum(ph.personality.idlePantMaxSec,0,10000,"$.physics.personality.idlePantMaxSec",errors,false);
validateNum(ph.personality.idlePantDurSec,0,30,"$.physics.personality.idlePantDurSec",errors,false);
if(typeof ph.personality.idleEarTwitch!=="boolean"){
pushErr(errors,"INVALID_FIELD","$.physics.personality.idleEarTwitch","Must be boolean.");
}
if(typeof ph.personality.earSweepOnExcite!=="boolean"){
pushErr(errors,"INVALID_FIELD","$.physics.personality.earSweepOnExcite","Must be boolean.");
}
validateNum(ph.personality.heavyPawSquash,0.5,2.0,"$.physics.personality.heavyPawSquash",errors,false);
}
}
if(!isPlainObject(pack.placements)){
pushErr(errors,"MISSING_FIELD","$.placements","placements object is required.");
}else{
validatePlacement(pack.placements.tail,"$.placements.tail",errors,false);
validatePlacement(pack.placements.earLeft,"$.placements.earLeft",errors,!hasEarLeft);
validatePlacement(pack.placements.earRight,"$.placements.earRight",errors,!hasEarRight);
}
if(!isPlainObject(pack.neckWarp)){
pushErr(errors,"MISSING_FIELD","$.neckWarp","neckWarp { yTop, yBot } is required.");
}else{
validateNum(pack.neckWarp.yTop,0,LIMITS.canvasSize,"$.neckWarp.yTop",errors,false);
validateNum(pack.neckWarp.yBot,0,LIMITS.canvasSize,"$.neckWarp.yBot",errors,false);
if(isFiniteNum(pack.neckWarp.yTop)&&isFiniteNum(pack.neckWarp.yBot)&&pack.neckWarp.yTop>=pack.neckWarp.yBot){
pushErr(errors,"INVALID_NECK_WARP","$.neckWarp","neckWarp.yTop must be less than neckWarp.yBot.");
}
}
if(!Array.isArray(pack.nearMaskY)||pack.nearMaskY.length!==2){
pushErr(errors,"MISSING_FIELD","$.nearMaskY","nearMaskY must be [yStart, yEnd].");
}else{
validateNum(pack.nearMaskY[0],0,LIMITS.canvasSize,"$.nearMaskY[0]",errors,false);
validateNum(pack.nearMaskY[1],0,LIMITS.canvasSize,"$.nearMaskY[1]",errors,false);
if(isFiniteNum(pack.nearMaskY[0])&&isFiniteNum(pack.nearMaskY[1])&&pack.nearMaskY[0]>=pack.nearMaskY[1]){
pushErr(errors,"INVALID_NEAR_MASK","$.nearMaskY","nearMaskY[0] must be less than nearMaskY[1].");
}
}
if(!isPlainObject(pack.mouth)){
pushErr(errors,"MISSING_FIELD","$.mouth","mouth object is required.");
}else{
var m=pack.mouth;
var mKeys=["lx","ly","mx","my","rx","ry","tipX","tipY","tonguePivotX","tonguePivotY"];
for(var mi=0;mi<mKeys.length;mi++){
validateNum(m[mKeys[mi]],0,LIMITS.canvasSize,"$.mouth."+mKeys[mi],errors,false);
}
if(!Array.isArray(m.lipCoverColors)||m.lipCoverColors.length!==3){
pushErr(errors,"INVALID_MOUTH","$.mouth.lipCoverColors","lipCoverColors must contain 3 strict colors.");
}else{
for(var li=0;li<3;li++){
validateColorField(m.lipCoverColors[li],"$.mouth.lipCoverColors["+li+"]",errors,false);
}
}
}
if(pack.headphoneSpec!==undefined&&pack.headphoneSpec!==null){
if(!isPlainObject(pack.headphoneSpec)){
pushErr(errors,"INVALID_FIELD","$.headphoneSpec","headphoneSpec must be an object.");
}else{
validateNum(pack.headphoneSpec.uCenter,-120,120,"$.headphoneSpec.uCenter",errors,false);
validateNum(pack.headphoneSpec.vCup,-120,120,"$.headphoneSpec.vCup",errors,false);
validateNum(pack.headphoneSpec.halfSpan,20,160,"$.headphoneSpec.halfSpan",errors,false);
validateNum(pack.headphoneSpec.archV,10,160,"$.headphoneSpec.archV",errors,false);
}
}
if(pack.diyZones!==undefined&&pack.diyZones!==null){
validateDiyZones(pack.diyZones,"$.diyZones",errors);
}
var normalized=null;
if(errors.length===0){
normalized=deepCloneSafe(pack);
var tinter=global.PotePupZoneTinter||(global.PotePup&&global.PotePup.ZoneTinter);
if(normalized.diyZones&&tinter&&typeof tinter.normalizeDiyZones==="function"){
const baked=normalized.diyZones.furZonesBaked;
normalized.diyZones=tinter.normalizeDiyZones(normalized.diyZones);
normalized.diyZones.furZonesBaked=baked!==false;
}
normalized.packType="skin";
normalized.eyeStyle=resolvedEyeStyle;
normalized.components=Object.assign(
{
earType:hasEarRight?"custom_dual":(hasEarLeft?"custom_single":"custom_none"),
tailType:"custom",
faceMaskType:"none",
chestFluffType:"soft",
eyeStyle:resolvedEyeStyle,
browDots:false
},
isPlainObject(normalized.components)?normalized.components:{}
);
normalized.components.eyeStyle=resolvedEyeStyle;
var resolvedIrisColor=
normalized.irisColor||
(normalized.components&&normalized.components.irisColor)||
(normalized.palette&&normalized.palette.irisColor)||
(resolvedEyeStyle==="almond"?"#9E531D":null);
if(resolvedIrisColor){
normalized.irisColor=resolvedIrisColor;
normalized.components.irisColor=resolvedIrisColor;
normalized.palette.irisColor=resolvedIrisColor;
}
if(normalized.anchors.muzzleAnchor.cy===undefined){
normalized.anchors.muzzleAnchor.cy=normalized.anchors.muzzleAnchor.y;
}
}
return{
valid:errors.length===0,
kind:"skin",
errors:errors,
warnings:warnings,
images:imageStats,
totalImageBytes:totalBytes,
normalized:normalized
};
}
function validateKbThemePack(pack){
var errors=[];
var warnings=[];
if(!isPlainObject(pack)){
pushErr(errors,"INVALID_ROOT","$","Keyboard theme pack must be a plain object.");
return{valid:false,kind:"kb",errors:errors,warnings:warnings,normalized:null};
}
scanSecurityTree(pack,"$",errors,0,function(){return false;});
if(pack.schemaVersion!==SCHEMA_VERSION){
pushErr(errors,"INVALID_SCHEMA_VERSION","$.schemaVersion","schemaVersion must be 1.");
}
if(pack.packType!==undefined&&pack.packType!=="keyboard-theme"){
pushErr(errors,"INVALID_PACK_TYPE","$.packType",'packType must be "keyboard-theme".');
}
if(typeof pack.id!=="string"||!ID_REGEX.test(pack.id)){
pushErr(errors,"INVALID_ID","$.id","id must match ^[a-z0-9_-]{2,32}$.");
}else if(LIMITS.reservedKbThemes.indexOf(pack.id)!==-1){
pushErr(errors,"BUILTIN_ID_COLLISION","$.id",'id "'+pack.id+'" collides with a reserved theme.');
}
if(typeof pack.name!=="string"||pack.name.trim().length===0||pack.name.length>64){
pushErr(errors,"INVALID_NAME","$.name","name must be a non-empty string (<= 64 chars).");
}
if(!isPlainObject(pack.case)){
pushErr(errors,"MISSING_FIELD","$.case","case object is required.");
}else{
validateColorOrGradient(pack.case.top,"$.case.top",errors,false);
validateColorOrGradient(pack.case.wallLeft,"$.case.wallLeft",errors,false);
validateColorOrGradient(pack.case.wallFront,"$.case.wallFront",errors,false);
validateColorField(pack.case.border,"$.case.border",errors,false);
if(pack.case.feet!==undefined)validateColorField(pack.case.feet,"$.case.feet",errors,false);
if(pack.case.usbPort!==undefined)validateColorField(pack.case.usbPort,"$.case.usbPort",errors,false);
}
if(!isPlainObject(pack.plate)){
pushErr(errors,"MISSING_FIELD","$.plate","plate object is required.");
}else{
validateColorOrGradient(pack.plate.fill,"$.plate.fill",errors,false);
if(pack.plate.border!==undefined)validateColorField(pack.plate.border,"$.plate.border",errors,false);
}
if(!isPlainObject(pack.keycaps)){
pushErr(errors,"MISSING_FIELD","$.keycaps","keycaps object is required.");
}else{
var groups=["alpha","mod","accent","space"];
var capKeys=["top","topLit","leftWall","frontWall","wallLit","legend","legendLit"];
for(var gi=0;gi<groups.length;gi++){
var gn=groups[gi];
var g=pack.keycaps[gn];
if(g===undefined&&gn==="space")continue;
if(!isPlainObject(g)){
pushErr(errors,"MISSING_FIELD","$.keycaps."+gn,"keycaps."+gn+" is required.");
continue;
}
for(var cki=0;cki<capKeys.length;cki++){
validateColorField(g[capKeys[cki]],"$.keycaps."+gn+"."+capKeys[cki],errors,false);
}
if(g.hi!==undefined)validateColorField(g.hi,"$.keycaps."+gn+".hi",errors,false);
}
}
if(!isPlainObject(pack.rgb)){
pushErr(errors,"MISSING_FIELD","$.rgb","rgb object is required.");
}else{
if(typeof pack.rgb.defaultMode!=="string"||!hasOwn(VALID_RGB_MODES,pack.rgb.defaultMode)){
pushErr(errors,"INVALID_RGB_MODE","$.rgb.defaultMode","Invalid rgb.defaultMode.");
}
validateColorField(pack.rgb.glowColor,"$.rgb.glowColor",errors,false);
if(pack.rgb.glowSecondary!==undefined)validateColorField(pack.rgb.glowSecondary,"$.rgb.glowSecondary",errors,false);
validateNum(pack.rgb.brightness,0,1,"$.rgb.brightness",errors,true);
validateNum(pack.rgb.speed,0.1,5,"$.rgb.speed",errors,true);
}
if(!isPlainObject(pack.mouse)){
pushErr(errors,"MISSING_FIELD","$.mouse","mouse object is required.");
}else{
validateColorOrGradient(pack.mouse.top,"$.mouse.top",errors,false);
validateColorOrGradient(pack.mouse.skirt,"$.mouse.skirt",errors,false);
validateColorOrGradient(pack.mouse.wheel,"$.mouse.wheel",errors,false);
validateColorField(pack.mouse.border,"$.mouse.border",errors,false);
if(pack.mouse.aura!==undefined)validateColorField(pack.mouse.aura,"$.mouse.aura",errors,false);
}
if(pack.bubbles!==undefined){
if(!isPlainObject(pack.bubbles)){
pushErr(errors,"INVALID_FIELD","$.bubbles","bubbles must be an object.");
}else{
var bGroups=["alpha","mod","accent","mouse"];
var bKeys=["face","skirt","stroke","text","hi"];
for(var bg=0;bg<bGroups.length;bg++){
var bo=pack.bubbles[bGroups[bg]];
if(bo===undefined)continue;
if(!isPlainObject(bo)){
pushErr(errors,"INVALID_FIELD","$.bubbles."+bGroups[bg],"Bubble group must be an object.");
continue;
}
for(var bk=0;bk<bKeys.length;bk++){
if(bo[bKeys[bk]]!==undefined){
validateColorOrGradient(bo[bKeys[bk]],"$.bubbles."+bGroups[bg]+"."+bKeys[bk],errors,false);
}
}
}
}
}
var normalized=null;
if(errors.length===0){
normalized=deepCloneSafe(pack);
normalized.packType="keyboard-theme";
if(!normalized.keycaps.space){
normalized.keycaps.space=deepCloneSafe(normalized.keycaps.alpha);
}
}
return{
valid:errors.length===0,
kind:"kb",
errors:errors,
warnings:warnings,
normalized:normalized
};
}
function detectPackKind(obj){
if(!isPlainObject(obj))return"unknown";
if(obj.packType==="keyboard-theme")return"kb";
if(obj.packType==="skin")return"skin";
if(obj.keycaps&&obj.case&&obj.plate)return"kb";
if(obj.parts||obj.anchors||obj.placements||obj.neckWarp)return"skin";
return"unknown";
}
function readFileAsArrayBuffer(file){
if(file&&typeof file.arrayBuffer==="function"){
return file.arrayBuffer();
}
return new Promise(function(resolve,reject){
if(typeof FileReader!=="function"){
reject(new Error("FileReader unavailable."));
return;
}
var fr=new FileReader();
fr.onload=function(){resolve(fr.result);};
fr.onerror=function(){reject(fr.error||new Error("Failed to read file."));};
fr.readAsArrayBuffer(file);
});
}
function inflateRawAsync(u8,maxBytes){
if(typeof DecompressionStream!=="function"){
return Promise.reject(new Error("Browser lacks DecompressionStream('deflate-raw') for compressed ZIP entries; use Store ZIP or JSON bundle."));
}
var ds=new DecompressionStream("deflate-raw");
var writer=ds.writable.getWriter();
writer.write(u8);
writer.close();
var reader=ds.readable.getReader();
var chunks=[];
var total=0;
function pump(){
return reader.read().then(function(res){
if(res.done){
var out=new Uint8Array(total);
var off=0;
for(var i=0;i<chunks.length;i++){
out.set(chunks[i],off);
off+=chunks[i].length;
}
return out;
}
var val=res.value;
total+=val.length;
if(total>maxBytes){
return reader.cancel().then(function(){
throw new Error("Decompressed entry exceeds safe byte limit.");
});
}
chunks.push(val);
return pump();
});
}
return pump();
}
function parseZipOffline(u8){
var errors=[];
if(u8.length<22){
pushErr(errors,"INVALID_ZIP","$","Archive too small to be a valid ZIP.");
return Promise.resolve({entries:null,errors:errors});
}
if(u8.length>LIMITS.maxPackBytes){
pushErr(errors,"PACK_TOO_LARGE","$","Archive exceeds 8 MB limit.");
return Promise.resolve({entries:null,errors:errors});
}
var maxComment=Math.min(65535,u8.length-22);
var eocd=-1;
for(var off=u8.length-22;off>=u8.length-22-maxComment;off--){
if(readU32LE(u8,off)===0x06054b50){
eocd=off;
break;
}
}
if(eocd===-1){
pushErr(errors,"INVALID_ZIP","$","ZIP EOCD record not found.");
return Promise.resolve({entries:null,errors:errors});
}
var totalEntries=readU16LE(u8,eocd+10);
var cdSize=readU32LE(u8,eocd+12);
var cdOffset=readU32LE(u8,eocd+16);
if(totalEntries>LIMITS.maxZipEntries){
pushErr(errors,"ZIP_TOO_MANY_ENTRIES","$","Archive exceeds max entry limit ("+LIMITS.maxZipEntries+").");
return Promise.resolve({entries:null,errors:errors});
}
if(cdOffset+cdSize>eocd){
pushErr(errors,"INVALID_ZIP","$","ZIP Central Directory out of bounds.");
return Promise.resolve({entries:null,errors:errors});
}
var specs=[];
var ptr=cdOffset;
var totalUncomp=0;
for(var i=0;i<totalEntries;i++){
if(ptr+46>cdOffset+cdSize||readU32LE(u8,ptr)!==0x02014b50){
pushErr(errors,"INVALID_ZIP","$","Corrupted ZIP central directory entry.");
return Promise.resolve({entries:null,errors:errors});
}
var versionMadeBy=readU16LE(u8,ptr+4), crc=readU32LE(u8,ptr+16);
var flags=readU16LE(u8,ptr+8);
var method=readU16LE(u8,ptr+10);
var compSize=readU32LE(u8,ptr+20);
var uncompSize=readU32LE(u8,ptr+24);
var nameLen=readU16LE(u8,ptr+28);
var extraLen=readU16LE(u8,ptr+30);
var commentLen=readU16LE(u8,ptr+32);
var extAttr=readU32LE(u8,ptr+38);
var localOff=readU32LE(u8,ptr+42);
var rawName=utf8Decode(u8.subarray(ptr+46,ptr+46+nameLen));
ptr+=46+nameLen+extraLen+commentLen;
var unixMode=(extAttr>>>16)&0o170000;
if((versionMadeBy>>>8)===3&&unixMode===0o120000){
pushErr(errors,"SYMLINK_FORBIDDEN",rawName,"Symlink entry forbidden in .potepup archive.");
continue;
}
if(rawName.endsWith("/")){
if(rawName.indexOf("..")!==-1||rawName.charAt(0)==="/"||rawName.indexOf("\\")!==-1){
pushErr(errors,"PATH_TRAVERSAL",rawName,"Disallowed directory path inside archive.");
}
continue;
}
var isManifest=rawName==="manifest.json";
var safeName=validateSafeRelativePath(rawName,"zip:"+rawName,errors,isManifest);
if(!safeName)continue;
if((flags&1)!==0){
pushErr(errors,"ENCRYPTED_ZIP",safeName,"Encrypted ZIP entries are not supported.");
continue;
}
if(method!==0&&method!==8){
pushErr(errors,"UNSUPPORTED_COMPRESSION",safeName,"Unsupported compression method "+method+".");
continue;
}
var maxEntry=isManifest?LIMITS.maxManifestBytes:LIMITS.maxImageBytes;
if(uncompSize>maxEntry){
pushErr(errors,"IMAGE_TOO_LARGE",safeName,"Archive entry exceeds byte limit.");
continue;
}
totalUncomp+=uncompSize;
if(totalUncomp>LIMITS.maxPackBytes){
pushErr(errors,"PACK_TOO_LARGE",safeName,"Uncompressed archive exceeds 8 MB limit.");
return Promise.resolve({entries:null,errors:errors});
}
if(localOff+30>u8.length||readU32LE(u8,localOff)!==0x04034b50){
pushErr(errors,"INVALID_ZIP",safeName,"Invalid local file header.");
continue;
}
var lNameLen=readU16LE(u8,localOff+26);
var lExtraLen=readU16LE(u8,localOff+28);
var dStart=localOff+30+lNameLen+lExtraLen;
var dEnd=dStart+compSize;
if(dEnd>cdOffset || utf8Decode(u8.subarray(localOff+30,localOff+30+lNameLen))!==rawName ||
readU16LE(u8,localOff+6)!==flags || readU16LE(u8,localOff+8)!==method ||
specs.some(function(s){return s.name.toLowerCase()===safeName.toLowerCase() || (localOff<s.end && dEnd>s.start);})) {
pushErr(errors,"INVALID_ZIP",safeName,"Compressed data out of bounds.");
continue;
}
specs.push({name:safeName,method:method,slice:u8.subarray(dStart,dEnd),maxEntry:uncompSize,crc:crc,start:localOff,end:dEnd});
}
if(errors.length>0){
return Promise.resolve({entries:null,errors:errors});
}
var map=Object.create(null);
function checked(sp,bytes) {
if(bytes.length!==sp.maxEntry || crc32(bytes)!==sp.crc) pushErr(errors,"INVALID_ZIP",sp.name,"Incorrect length or CRC.");
else map[sp.name]=bytes;
}
var chain=Promise.resolve();
specs.forEach(function(sp){
chain=chain.then(function(){
if(sp.method===0){
checked(sp,sp.slice);
return;
}
return inflateRawAsync(sp.slice,sp.maxEntry).then(function(inflated){
checked(sp,inflated);
},function(err){
pushErr(errors,"ZIP_DECOMPRESS_ERROR",sp.name,err&&err.message?err.message:String(err));
});
});
});
return chain.then(function(){
return{entries:errors.length===0?map:null,errors:errors};
});
}
function normalizeDroppedName(file){
var raw=(file&&(file.webkitRelativePath||file.relativePath||file.name))||"";
raw=String(raw).replace(/\\/g,"/");
return raw;
}
function resolvePartFilesIntoManifest(manifest,binaryMap,errors){
var cloned=deepCloneSafe(manifest);
var totalImageBytes=0;
function resolveOne(val,fieldPath){
if(typeof val!=="string")return val;
if(/^\s*data\s*:/i.test(val))return val;
var safeRel=validateSafeRelativePath(val,fieldPath,errors,false);
if(!safeRel)return val;
var bytes=hasOwn(binaryMap,safeRel)?binaryMap[safeRel]:null;
if(!bytes){
var base=safeRel.split("/").pop();
if(hasOwn(binaryMap,base))bytes=binaryMap[base];
}
if(!bytes){
pushErr(errors,"MISSING_ASSET_FILE",fieldPath,'Dropped files missing referenced image "'+safeRel+'".');
return val;
}
var expectedFmt=safeRel.toLowerCase().endsWith(".webp")?"webp":"png";
var info=inspectImageBytes(bytes,expectedFmt);
if(!info.ok){
pushErr(errors,info.code,fieldPath,info.message);
return val;
}
totalImageBytes+=bytes.length;
if(totalImageBytes>LIMITS.maxPackBytes){
pushErr(errors,"PACK_TOO_LARGE",fieldPath,"Combined image bytes exceed 8 MB pack limit.");
return val;
}
var mime=info.format==="webp"?"image/webp":"image/png";
return"data:"+mime+";base64,"+bytesToBase64(bytes);
}
if(isPlainObject(cloned.parts)){
var partKeys=["core","tail","earLeft","earRight"];
for(var i=0;i<partKeys.length;i++){
var pk=partKeys[i];
if(cloned.parts[pk]!==undefined&&cloned.parts[pk]!==null){
cloned.parts[pk]=resolveOne(cloned.parts[pk],"$.parts."+pk);
}
}
}
if(isPlainObject(cloned.frisbee)&&isPlainObject(cloned.frisbee.poses)){
var poseKeys=Object.keys(cloned.frisbee.poses);
for(var j=0;j<poseKeys.length;j++){
var fk=poseKeys[j];
cloned.frisbee.poses[fk]=resolveOne(cloned.frisbee.poses[fk],"$.frisbee.poses."+fk);
}
}
return cloned;
}
function parseDroppedFiles(fileList){
var files=[];
if(fileList&&typeof fileList.length==="number"){
for(var i=0;i<fileList.length;i++){
if(fileList[i])files.push(fileList[i]);
}
}
var sourceFiles=files.map(function(f){return String(f.name||"");});
if(files.length===0){
var emptyErrs=[{code:"NO_FILES",path:"$",message:"No files were provided."}];
return Promise.resolve({ok:false,kind:"invalid",pack:null,validation:{valid:false,errors:emptyErrs,warnings:[]},sourceFiles:[],errors:emptyErrs});
}
var totalRawSize=0;
for(var s=0;s<files.length;s++){
totalRawSize+=Number(files[s].size||0);
}
if(totalRawSize>LIMITS.maxPackBytes){
var sizeErrs=[{code:"PACK_TOO_LARGE",path:"$",message:"Dropped files exceed 8 MB total pack limit."}];
return Promise.resolve({ok:false,kind:"invalid",pack:null,validation:{valid:false,errors:sizeErrs,warnings:[]},sourceFiles:sourceFiles,errors:sizeErrs});
}
if(files.length===1){
var single=files[0];
var nameLower=String(single.name||"").toLowerCase();
return readFileAsArrayBuffer(single).then(function(ab){
var u8=new Uint8Array(ab);
var isZip=u8.length>=4&&readU32LE(u8,0)===0x04034b50;
if(isZip||nameLower.endsWith(".zip")){
return parseZipOffline(u8).then(function(zipRes){
if(zipRes.errors.length>0||!zipRes.entries){
return{
ok:false,
kind:"invalid",
pack:null,
validation:{valid:false,errors:zipRes.errors,warnings:[]},
sourceFiles:sourceFiles,
errors:zipRes.errors
};
}
var mBytes=zipRes.entries["manifest.json"];
var errs=[];
if(!mBytes){
pushErr(errs,"MISSING_MANIFEST","$","ZIP archive must contain manifest.json at root.");
return{ok:false,kind:"invalid",pack:null,validation:{valid:false,errors:errs,warnings:[]},sourceFiles:sourceFiles,errors:errs};
}
var manifest=safeParseJson(utf8Decode(mBytes),errs,"manifest.json");
if(!manifest){
return{ok:false,kind:"invalid",pack:null,validation:{valid:false,errors:errs,warnings:[]},sourceFiles:sourceFiles,errors:errs};
}
const declared=new Set(["manifest.json",...Object.values(manifest.parts||{}),...Object.values(manifest.frisbee?.poses||{})]);
if(Object.keys(zipRes.entries).some(name=>!declared.has(name)))pushErr(errs,"INVALID_ZIP","$","Unreferenced file.");
var bundled=resolvePartFilesIntoManifest(manifest,zipRes.entries,errs);
if(errs.length>0){
return{ok:false,kind:"skin",pack:null,validation:{valid:false,errors:errs,warnings:[]},sourceFiles:sourceFiles,errors:errs};
}
var val=validateSkinPack(bundled);
return{
ok:val.valid,
kind:val.valid?"skin":"invalid",
pack:val.normalized,
validation:val,
sourceFiles:sourceFiles,
errors:val.errors
};
});
}
var parseErrs=[];
var obj=safeParseJson(utf8Decode(u8),parseErrs,single.name||"$");
if(!obj){
return{
ok:false,
kind:"invalid",
pack:null,
validation:{valid:false,errors:parseErrs,warnings:[]},
sourceFiles:sourceFiles,
errors:parseErrs
};
}
var detected=nameLower.endsWith(".potepup-kb")?"kb":detectPackKind(obj);
if(detected==="kb"){
var kbVal=validateKbThemePack(obj);
return{
ok:kbVal.valid,
kind:kbVal.valid?"kb":"invalid",
pack:kbVal.normalized,
validation:kbVal,
sourceFiles:sourceFiles,
errors:kbVal.errors
};
}
if(detected==="skin"){
var skinVal=validateSkinPack(obj);
return{
ok:skinVal.valid,
kind:skinVal.valid?"skin":"invalid",
pack:skinVal.normalized,
validation:skinVal,
sourceFiles:sourceFiles,
errors:skinVal.errors
};
}
var unkErrs=[{code:"UNKNOWN_PACK_TYPE",path:"$",message:"Unrecognized JSON pack format."}];
return{
ok:false,
kind:"invalid",
pack:null,
validation:{valid:false,errors:unkErrs,warnings:[]},
sourceFiles:sourceFiles,
errors:unkErrs
};
});
}
var manifestFile=null;
var imageFiles=[];
for(var fi=0;fi<files.length;fi++){
var f=files[fi];
var baseName=String(f.name||"").split("/").pop().toLowerCase();
if(baseName==="manifest.json"){
manifestFile=f;
}else if(baseName.endsWith(".png")||baseName.endsWith(".webp")){
imageFiles.push(f);
}
}
if(!manifestFile){
var noManErrs=[{code:"MISSING_MANIFEST",path:"$",message:"Multi-file drop must include manifest.json."}];
return Promise.resolve({
ok:false,
kind:"invalid",
pack:null,
validation:{valid:false,errors:noManErrs,warnings:[]},
sourceFiles:sourceFiles,
errors:noManErrs
});
}
var errs=[];
var binaryMap={};
var manifestRel=normalizeDroppedName(manifestFile);
var rootPrefix="";
var slashIdx=manifestRel.lastIndexOf("/");
if(slashIdx!==-1){
rootPrefix=manifestRel.slice(0,slashIdx+1);
}
var readPromises=imageFiles.map(function(imgFile){
if(Number(imgFile.size||0)>LIMITS.maxImageBytes){
pushErr(errs,"IMAGE_TOO_LARGE",String(imgFile.name||"image"),"Image file exceeds 2 MB limit.");
return Promise.resolve();
}
return readFileAsArrayBuffer(imgFile).then(function(ab){
var u8=new Uint8Array(ab);
var rel=normalizeDroppedName(imgFile);
if(rootPrefix&&rel.indexOf(rootPrefix)===0){
rel=rel.slice(rootPrefix.length);
}
if(rel.indexOf("..")!==-1||rel.charAt(0)==="/"){
pushErr(errs,"PATH_TRAVERSAL",rel,"Dropped filename contains forbidden path traversal.");
return;
}
binaryMap[rel]=u8;
var base=rel.split("/").pop();
if(!hasOwn(binaryMap,base))binaryMap[base]=u8;
});
});
return Promise.all(readPromises).then(function(){
return readFileAsArrayBuffer(manifestFile);
}).then(function(mAb){
if(mAb.byteLength>LIMITS.maxManifestBytes){
pushErr(errs,"MANIFEST_TOO_LARGE","manifest.json","manifest.json exceeds 512 KB limit.");
}
if(errs.length>0){
return{ok:false,kind:"skin",pack:null,validation:{valid:false,errors:errs,warnings:[]},sourceFiles:sourceFiles,errors:errs};
}
var manifest=safeParseJson(utf8Decode(new Uint8Array(mAb)),errs,"manifest.json");
if(!manifest){
return{ok:false,kind:"skin",pack:null,validation:{valid:false,errors:errs,warnings:[]},sourceFiles:sourceFiles,errors:errs};
}
var bundled=resolvePartFilesIntoManifest(manifest,binaryMap,errs);
if(errs.length>0){
return{ok:false,kind:"skin",pack:null,validation:{valid:false,errors:errs,warnings:[]},sourceFiles:sourceFiles,errors:errs};
}
var val=validateSkinPack(bundled);
return{
ok:val.valid,
kind:val.valid?"skin":"invalid",
pack:val.normalized,
validation:val,
sourceFiles:sourceFiles,
errors:val.errors
};
});
}
const CRC_TBL=new Uint32Array(256);
for(let i=0;i<256;i++){
let c=i;
for(let k=0;k<8;k++)c=(c&1)?(0xedb88320^(c>>>1)):(c>>>1);
CRC_TBL[i]=c>>>0;
}
function crc32(u8){
let c=0xffffffff;
for(let i=0;i<u8.length;i++)c=CRC_TBL[(c^u8[i])&0xff]^(c>>>8);
return(c^0xffffffff)>>>0;
}
const u16=(a,o,v)=>{a[o]=v&255;a[o+1]=(v>>>8)&255;};
const u32=(a,o,v)=>{a[o]=v&255;a[o+1]=(v>>>8)&255;a[o+2]=(v>>>16)&255;a[o+3]=(v>>>24)&255;};
function buildZipStore(files){
const enc=new TextEncoder(),locals=[],cds=[];
let off=0,cdLen=0;
for(const f of files){
const nb=enc.encode(f.name),db=f.data instanceof Uint8Array?f.data:enc.encode(String(f.data)),crc=crc32(db);
const lh=new Uint8Array(30+nb.length);
u32(lh,0,0x04034b50);u16(lh,4,20);u16(lh,6,0x0800);u32(lh,14,crc);u32(lh,18,db.length);u32(lh,22,db.length);u16(lh,26,nb.length);lh.set(nb,30);
const cd=new Uint8Array(46+nb.length);
u32(cd,0,0x02014b50);u16(cd,4,20);u16(cd,6,20);u16(cd,8,0x0800);u32(cd,16,crc);u32(cd,20,db.length);u32(cd,24,db.length);u16(cd,28,nb.length);u32(cd,42,off);cd.set(nb,46);
locals.push(lh,db);cds.push(cd);off+=lh.length+db.length;cdLen+=cd.length;
}
const eocd=new Uint8Array(22);
u32(eocd,0,0x06054b50);u16(eocd,8,files.length);u16(eocd,10,files.length);u32(eocd,12,cdLen);u32(eocd,16,off);
const out=new Uint8Array(off+cdLen+22);
let p=0;
locals.forEach((b)=>{out.set(b,p);p+=b.length;});
cds.forEach((b)=>{out.set(b,p);p+=b.length;});
out.set(eocd,p);
return out;
}
function dataUriToBytes(uri){
const m=/^data:image\/(png|webp);base64,([A-Za-z0-9+/=\r\n]+)$/.exec(uri||"");
if(!m)return null;
const bin=atob(m[2].replace(/\s+/g,"")),u8=new Uint8Array(bin.length);
for(let i=0;i<bin.length;i++)u8[i]=bin.charCodeAt(i);
return{ext:m[1].toLowerCase(),bytes:u8};
}
// Windows bridge. Work on copies only. Never dereference a path outside a
// dropped file list, write an archive entry to disk, or load remote media.
const zones=global.PotePupZoneTinter, MiB=1024*1024;
const clone=v=>structuredClone(v);
const pieces=["core","tail","earLeft","earRight"];
const localKeys=["_draftID","_projectVersion","_studioBase","_studioParts","_studioBlank","_studioEyes","_studioSock","_studioColors","_peek"];
const labels=(zh,en)=>document.documentElement.lang==="en"?en:zh;
function requireThat(ok,zh,en) {
    if(!ok) throw Error(labels(zh,en));
}
function checked(result) {
    if(!result.valid && !result.ok) {
        const issue=result.errors?.[0];
        throw Error(labels("犬包检查未通过 ","Invalid pack ")+(issue?.path||"")+" "+(issue?.message||""));
    }
    return result.normalized||result.pack;
}
function publicData(obj) {
    return Object.fromEntries(Object.entries(obj).filter(([k])=>!k.startsWith("_")));
}
const fieldLimits={name:64,nameEn:256,author:256,id:32};
function fieldIssue(p,key) {
    const v=p[key]??"",n=fieldLimits[key];
    if(typeof v!=="string"||v.length>n)return labels("请使用不超过 "+n+" 个 UTF-16 单位的文本。","Use text up to "+n+" UTF-16 units.");
    if(key==="id"){
        if(!/^[a-z0-9_-]{2,32}$/.test(v))return labels("ID 需为 2–32 位小写字母、数字、下划线或连字符。","Use 2–32 lowercase letters, digits, _ or -.");
        if(["__proto__","constructor","prototype"].includes(v)||
            (p.keycaps?LIMITS.reservedKbThemes:LIMITS.builtinBreeds).includes(v))
            return labels("这个 ID 已由系统保留，请换一个。","Reserved ID. Please choose another.");
    }else if(key==="name"&&!v.trim())return labels("请填写名称。","A name is required.");
    if(/[<>\x00-\x1f\x7f\\]|:\/\//.test(v))return labels("请用单行纯文字，去掉链接、尖括号和反斜杠。","Remove links, line breaks, angle brackets and backslashes.");
    if(/[\ud800-\udfff]/u.test(v))return labels("有不完整的字符，请重新输入。","Please retype the incomplete character.");
    return "";
}
function metadata(p) {
    for(const key of Object.keys(fieldLimits)){
        const issue=fieldIssue(p,key);
        if(issue)throw Object.assign(Error(key+" · "+issue),{field:key});
    }
}
function validate(p,draft=false) {
    metadata(p);
    let raw=publicData(p);
    if(p.keycaps)return checked(validateKbThemePack(raw));
    if(draft&&(!p.parts.core||!p.parts.tail)) {
        const base=global.SangouDogPacks[0];
        raw.parts={...p.parts,core:p.parts.core||base.parts.core,tail:p.parts.tail||base.parts.tail};
    }
    const normalized=checked(validateSkinPack(raw));
    if(draft) normalized.parts=p.parts;
    return normalized;
}
async function decode(uri) {
    const img=new Image();
    img.src=uri;
    await img.decode();
    return img;
}
function canvas(w,h) {
    const c=document.createElement("canvas");c.width=w;c.height=h;
    return c.getContext("2d",{willReadFrequently:true});
}
async function imagePNG(uri,replacement=false,budget={bytes:0,pixels:0}) {
    const errors=[];
    const info=validateInlineImageUri(uri,"parts",errors);
    if(!info)checked({errors});
    budget.pixels+=info.width*info.height;
    requireThat(budget.pixels<=16*MiB,"分件总像素过多。","Too many pixels in this pack.");
    const img=await decode(uri);
    requireThat(img.naturalWidth===info.width&&img.naturalHeight===info.height,"图片尺寸不符。","Image dimension mismatch.");
    {
        const ctx=canvas(info.width,info.height);
        ctx.drawImage(img,0,0);
        {
            const bytes=ctx.getImageData(0,0,info.width,info.height).data;
            let clear=false,ink=false;
            for(let i=3;i<bytes.length&&!(clear&&ink);i+=4) {
                if(bytes[i]<32)clear=true;if(bytes[i]>96)ink=true;
            }
            requireThat(clear&&ink,"分件需要同时包含图案与透明背景。","Include artwork and a transparent background.");
        }
        if(replacement||info.format==="webp")uri=ctx.canvas.toDataURL("image/png");
    }
    const size=dataUriToBytes(uri).bytes.length;
    budget.bytes+=size;
    requireThat(size<=2*MiB&&budget.bytes<=8*MiB,"转 PNG 后单件须 ≤ 2 MB，总计 ≤ 8 MB。","Converted PNG parts must be ≤ 2 MB each and ≤ 8 MB total.");
    return uri;
}
async function normalizeImages(p) {
    const budget={bytes:0,pixels:0};
    for(const group of [p.parts,p.frisbee?.poses]) {
        for(const k of Object.keys(group||{})) {
            requireThat(group===p.parts?pieces.includes(k):ID_REGEX.test(k),"未知分件。","Unknown image part.");
            if(group[k]!=null)group[k]=await imagePNG(group[k],false,budget);
        }
    }
    return p;
}
async function replacement(file) {
    if(file.size>2*MiB)throw Error(labels("分件超过 2 MB。","Part exceeds 2 MB."));
    const bytes=new Uint8Array(await file.arrayBuffer()),info=inspectImageBytes(bytes);
    if(!info.ok)throw Error(info.message);
    return imagePNG("data:image/"+info.format+";base64,"+bytesToBase64(bytes),true);
}
function validLocalFields(p) {
    requireThat(Object.keys(p).every(k=>!k.startsWith("_")||localKeys.includes(k)),"未知犬稿字段。","Unknown project field.");
    for(const [key,n] of Object.entries(p._peek||{})) {
        const range=key==="headScale"?[.8,1.15]:key==="neckY"?[-20,20]:[-12,12];
        requireThat(["headScale","neckY","headX","headY","nearX","nearY","farX","farY"].includes(key)&&
            Number.isFinite(n)&&n>=range[0]&&n<=range[1],"趴姿参数超出范围。","Invalid edge pose.");
    }
    for(const k of Object.keys(p._studioParts||{}))requireThat(pieces.includes(k),"未知分件。","Unknown image part.");
    const issue=[];
    validateDiyZones({furZones:p._studioColors||{},eyes:p._studioEyes||{},pawSocks:p._studioSock||{}},"$._studio",issue);
    if(issue.length)checked({errors:issue});
}
async function project(raw) {
    requireThat(raw?.sangouDogProject===1&&isPlainObject(raw.pack)&&!raw.pack.keycaps,"不是可编辑的犬稿。","Expected an editable dog project.");
    const p=raw.pack;
    validLocalFields(p);validate(p,true);
    delete p._draftID;delete p._projectVersion;
    if(p._studioBase) {
        requireThat(!p._studioBase._studioBase&&!p._studioBase.keycaps,"犬稿原图无效。","Invalid original in project.");
        validate(p._studioBase);
        await normalizeImages(p._studioBase);
    }
    await normalizeImages(p);
    if(p._studioParts)await normalizeImages({parts:p._studioParts});
    if(!p._studioBase) p._studioBase=clone(publicData(p));
    p._studioParts??={};
    p._studioColors??={};
    return p;
}
async function read(files) {
    requireThat(files.length&&files.length<=64,"请选择犬包或分件目录。","Choose a pack or a manifest with its parts.");
    if(files.length===1&&files[0].name.toLowerCase().endsWith(".json")) {
        requireThat(files[0].size<=36*MiB,"文件超过 36 MB。","File exceeds 36 MB.");
        const errors=[];
        const obj=safeParseJson(await files[0].text(),errors,"$");
        if(errors.length)checked({errors});
        if(obj?.sangouDogProject!==undefined)return {kind:"project",pack:await project(obj)};
    }
    const parsed=await parseDroppedFiles(files);
    const pack=checked(parsed);
    const filename=(files[0]?.name||"").toLowerCase();
    if(files.length===1)requireThat(parsed.kind==="kb"?!/\.potepup(\.json)?$/.test(filename):!filename.endsWith(".potepup-kb"),
        "犬包类型与文件名不符。","Pack type and filename do not match.");
    requireThat(!Object.keys(pack).some(k=>k.startsWith("_")),"标准犬包不可含原稿字段。","Studio fields require an editable project.");
    metadata(pack);
    if(parsed.kind==="kb")return {kind:"keyboard",pack};
    await normalizeImages(pack);
    if(pack.diyZones?.furZonesBaked===false&&pack.diyZones.enabled!==false&&zones.hasActiveFurZones(pack.diyZones)) {
        pack._studioBase=clone(pack);
        pack._studioColors=clone(pack.diyZones.furZones);
        await compose(pack);
    }
    return {kind:"skin",pack};
}
async function compose(p) {
    const source={...(p._studioBase?.parts||p.parts),...p._studioParts};
    const diy=p.diyZones??={};
    const recipe=p._studioColors||{};
    if(Object.keys(recipe).length)diy.furZones=clone(recipe);
    else if(p._studioBase?.diyZones?.furZones)diy.furZones=clone(p._studioBase.diyZones.furZones);
    else delete diy.furZones;
    const active=diy.enabled!==false&&Object.values(recipe).some(z=>z.enabled);
    p.parts=active?await zones.tintSkinParts(source,{enabled:true,furZones:recipe},p.anchors,{ignoreBakedFlag:true}):source;
    diy.furZonesBaked=true;
    return p;
}
function output(p,ext) {
    const draft=ext==="sangou-dog-project.json";
    validate(p,draft);
    let data;
    if(draft) {
        validLocalFields(p);
        const pack=clone(p);
        delete pack._projectVersion;delete pack._draftID;
        data=JSON.stringify({sangouDogProject:1,pack});
    } else {
        const pack=clone(publicData(p));
        if(!pack.keycaps) {
            const diy=pack.diyZones??={};
            diy.furZonesBaked=true;
            if(diy.enabled!==false)pack.mouth.lipCoverColors=zones.computeSyncedLipCoverColors(diy.muzzle,pack.mouth.lipCoverColors);
        }
        if(ext==="potepup") {
            const files=[];
            for(const [folder,group] of [["parts",pack.parts],["frisbee",pack.frisbee?.poses]]) {
                for(const k of Object.keys(group||{}).sort()) {
                    if(!group[k])continue;
                    const image=dataUriToBytes(group[k]);
                    const name=folder+"/"+k+"."+image.ext;
                    files.push({name,data:image.bytes});group[k]=name;
                }
            }
            files.unshift({name:"manifest.json",data:JSON.stringify(pack)});
            data=buildZipStore(files);
        } else data=JSON.stringify(pack);
    }
    // Device names are unavailable on Windows even with an extension.
    const stem=/^(con|prn|aux|nul|com[1-9]|lpt[1-9])$/i.test(p.id)?"dog_"+p.id:p.id;
    const file=new File([data],stem+"."+ext,{type:ext==="potepup"?"application/zip":"application/json"});
    requireThat(file.size<=(draft?36:8)*MiB,"文件过大，请缩小分件。","File is too large. Reduce part size.");
    return file;
}
function partFile(skin,key){
    const part=dataUriToBytes(skin.parts[key]);
    return new File([part.bytes],"dog-"+key+"."+part.ext,{type:"image/"+part.ext});
}
function download(file) {
    const a=document.createElement("a"),url=URL.createObjectURL(file);
    a.href=url;a.download=file.name;a.click();
    setTimeout(()=>URL.revokeObjectURL(url),30000);
}
global.DogIO={clone,pieces,publicData,read,replacement,compose,validate,metadata,fieldIssue,fieldLimits,output,partFile,download,decode,canvas};
})(window);
