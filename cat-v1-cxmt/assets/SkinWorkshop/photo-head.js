/* The same scanline projector is linked into the Mac renderer. Images never leave this page. */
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

  function pose(img, fit, yaw) {
    const step = Math.round(Math.max(-1, Math.min(1, yaw)) * 64);
    if (!step) return {image:img, widthFactor:1};
    const mod = loadCore();
    const eyes=fit.eyes||[-1,-1,-1,-1], eyeKey=eyes.join(',');
    if (!active || active.eyeKey!==eyeKey || active.img !== img || active.x !== fit.noseX || active.y !== fit.noseY) {
      const scale=Math.min(1,384/Math.max(img.naturalWidth,img.naturalHeight));
      const w=Math.max(2,Math.round(img.naturalWidth*scale)), h=Math.max(2,Math.round(img.naturalHeight*scale));
      const cv=document.createElement('canvas');cv.width=w;cv.height=h;
      const ctx=cv.getContext('2d');ctx.drawImage(img,0,0,w,h);
      const src=Number(mod.__heap_base.value), depth=src+w*h*4, out=depth+w*h*4;
      new Uint8Array(mod.memory.buffer,src,w*h*4).set(ctx.getImageData(0,0,w,h).data);
      mod.cat_photo_depth(src,w,h,fit.noseX,fit.noseY,...eyes,depth);
      active={img,eyeKey,x:fit.noseX,y:fit.noseY,w,h,ow:w+2*Math.ceil(w/8),src,depth,out,frames:new Map()};
    }
    const v=active;
    if (v.frames.has(step)) return v.frames.get(step);
    const radians=step*.40/64;
    mod.cat_photo_yaw(v.src,v.depth,v.w,v.h,Math.sin(radians),Math.cos(radians),fit.eyes?(eyes[1]+eyes[3])*.5:-1,v.out);
    const cv=document.createElement('canvas');cv.width=v.ow;cv.height=v.h;
    const pixels=new Uint8ClampedArray(mod.memory.buffer,v.out,v.ow*v.h*4);
    cv.getContext('2d').putImageData(new ImageData(pixels,v.ow,v.h),0,0);
    const frame={image:cv,widthFactor:v.ow/v.w};
    if (v.frames.size>=8) v.frames.delete(v.frames.keys().next().value);
    v.frames.set(step,frame);
    return frame;
  }
  return {descriptor,pose};
})();
