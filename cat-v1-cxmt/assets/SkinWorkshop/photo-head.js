/* Shared projector from shared/photo-head.c. Images never leave this page. */
window.KuroPhotoHead = (() => {
  'use strict';
  let core, active;
  function loadCore() {
    if (!core) core = window.createKuroPhotoHeadKernel();
    return core;
  }

  function descriptor(deco, skin, img) {
    if (deco.anchor !== 'face' || skin.renderStyle !== 'standard') return null;
    if (deco.photoHead) return deco.photoHead;
    // Revision 43 used this exact fit, transparent base, and explicit hidden mouth.
    // Usual face stickers and hand-drawn skins must keep their original behaviour.
    const w = img.naturalWidth * deco.scale / 2, h = img.naturalHeight * deco.scale / 2;
    if (deco.offsetX === 0 && deco.rotation === 0 && Math.abs(deco.offsetY - (36-h/2)) < .8 &&
        (Math.abs(w-94) < .8 || Math.abs(h-106) < .8) && skin.partTextures.body &&
        skin.palette.body.a === 0 && skin.palette.earOuter.a === 0 &&
        skin.partTextureOptions.hideDefaultMouth && skin.partTextureOptions.hideDefaultNose) {
      return {noseX:.5,noseY:.62};
    }
    return null;
  }

  function pose(img, fit, yaw, pitch = 0) {
    const step = Math.round(Math.max(-1, Math.min(1, yaw)) * 64);
    const elevation = Math.round(Math.max(-1, Math.min(1, pitch)) * 48);
    const key = step * 97 + elevation;
    if (!step && !elevation) return {image:img, widthFactor:1};
    const mod = loadCore();
    const eyes=fit.eyes||[-1,-1,-1,-1], eyeKey=eyes.join(',');
    const snout=fit.snout??1, flat=fit.flat??0;
    const views=fit.views;
    const geometry=fit.profiles?JSON.stringify(fit.profiles):'';
    if (!active || active.geometry!==geometry || active.snout!==snout || active.flat!==flat ||
        active.left!==views?.left || active.right!==views?.right || active.back!==views?.back ||
        active.eyeKey!==eyeKey || active.img !== img || active.x !== fit.noseX || active.y !== fit.noseY) {
      const iw=img.naturalWidth||img.width, ih=img.naturalHeight||img.height;
      const scale=Math.min(1,384/Math.max(iw,ih));
      const w=Math.max(2,Math.round(iw*scale)), h=Math.max(2,Math.round(ih*scale));
      const cv=document.createElement('canvas');cv.width=w;cv.height=h;
      const ctx=cv.getContext('2d');ctx.drawImage(img,0,0,w,h);
      const src=Number(mod.__heap_base.value), depth=src+w*h*4, out=depth+w*h*4;
      new Uint8Array(mod.memory.buffer,src,w*h*4).set(ctx.getImageData(0,0,w,h).data);
      mod.cat_photo_depth_fit(src,w,h,fit.noseX,fit.noseY,...eyes,snout,flat,depth);
      const ow=w+2*Math.ceil(w/8), atlas=out+ow*h*4;
      const profiles=atlas+3*24576;
      let mask=0;
      for(const [index,name] of ['left','right','back'].entries()){
        const data=views?.[name];
        if(typeof data!=='string'||data.length!==32768||/[^A-Za-z0-9+/]/.test(data))continue;
        const bytes=atob(data);
        const slot=new Uint8Array(mod.memory.buffer,atlas+index*24576,24576);
        for(let i=0;i<slot.length;i++)slot[i]=bytes.charCodeAt(i);
        mask|=1<<index;
        const curve=fit.profiles?.[name];
        if(Array.isArray(curve)&&curve.length===16&&curve.every(v=>Number.isFinite(v)&&v>=.72&&v<=1.28)){
          new Float32Array(mod.memory.buffer,profiles+index*64,16).set(curve);
          mask|=8<<index;
        }
      }
      if(mask&56)mod.cat_photo_relief(src,w,h,fit.eyes?(eyes[1]+eyes[3])*.5:-1,profiles,mask,depth);
      active={img,geometry,eyeKey,x:fit.noseX,y:fit.noseY,w,h,ow,src,depth,out,atlas,mask,
        snout,flat,left:views?.left,right:views?.right,back:views?.back,frames:new Map()};
    }
    const v=active;
    if (v.frames.has(key)) return v.frames.get(key);
    const radians=step*.40/64, vertical=elevation*.26/48;
    mod.cat_photo_yaw_fit(v.src,v.depth,v.w,v.h,Math.sin(radians),Math.cos(radians),fit.eyes?(eyes[1]+eyes[3])*.5:-1,Math.sin(vertical),Math.cos(vertical),v.atlas,v.mask,v.out);
    const cv=document.createElement('canvas');cv.width=v.ow;cv.height=v.h;
    const pixels=new Uint8ClampedArray(mod.memory.buffer,v.out,v.ow*v.h*4);
    cv.getContext('2d').putImageData(new ImageData(pixels,v.ow,v.h),0,0);
    const frame={image:cv,widthFactor:v.ow/v.w};
    if (v.frames.size>=8) v.frames.delete(v.frames.keys().next().value);
    v.frames.set(key,frame);
    return frame;
  }
  // Use the exact renderer camera to find the reference eye and nose.
  function reference(img,fit,yaw){
    const frame=pose(img,{...fit,views:null,profiles:null},yaw,0),v=active;
    const z=new Float32Array(core.memory.buffer,v.depth,v.w*v.h);
    const angle=yaw*.4,cs=Math.cos(angle),sn=Math.sin(angle);
    function map(u,t){
      const x=Math.round(u*(v.w-1)),y=Math.round(t*(v.h-1));
      const d=z[y*v.w+x],f=fit.eyes?2.2*v.w:Infinity;
      const local=(x-(v.w-1)/2)*(1-d/f),scale=1/(1-(d*cs-local*sn)/f);
      const axis=fit.eyes?(fit.eyes[1]+fit.eyes[3])*(v.h-1)*.5:y;
      return {x:(v.ow-1)/2+(local*cs+d*sn)*scale,y:axis+(y-axis)*(1-d/f)*scale};
    }
    const eyes=fit.eyes||[.30,.46,.70,.46];
    const eye=map(...eyes.slice(yaw<0?2:0)),nose=map(fit.noseX,fit.noseY);
    const row=frame.image.getContext('2d').getImageData(0,Math.round(eye.y),v.ow,1).data;
    let rim=yaw<0?v.ow-1:0;
    while(rim>=0&&rim<v.ow&&row[rim*4+3]<192)rim+=yaw;
    return {image:frame.image,eye,nose,rim};
  }
  return {descriptor,pose,reference};
})();
