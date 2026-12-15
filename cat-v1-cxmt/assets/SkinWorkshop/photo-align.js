/* Original-photo stage. The same homography drives the browser preview
   and the source pixels passed to face, fur and body fitting. */
window.KuroPhotoAlign=(()=>{
  'use strict';
  const clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
  const corrected=new WeakSet();
  const defaults=()=>({turns:0,roll:0,vertical:0,horizontal:0});
  const tr=s=>window.KuroI18n?.t(s)??s;
  // WebKit may stop scheduling animation frames while the editor is behind
  // another window. A requested image conversion is work, not an animation.
  // Keep the normal preview cadence and yield through a task when occluded.
  const frame=()=>new Promise(resolve=>{
    if (document.hidden) {setTimeout(resolve,0);return;}
    const id=requestAnimationFrame(()=>{clearTimeout(timer);resolve();});
    const timer=setTimeout(()=>{cancelAnimationFrame(id);resolve();},120);
  });

  function projection(w,h,{turns,roll,vertical,horizontal}){
    const a=(roll-turns*90)*Math.PI/180;
    const clean=n=>Math.abs(n)<1e-10?0:n;
    const c=clean(Math.cos(a)),s=clean(Math.sin(a));
    const rw=Math.abs(w*c)+Math.abs(h*s),rh=Math.abs(h*c)+Math.abs(w*s);
    // Correct in the viewer's axes, even after a quarter turn. A positive
    // denominator at all four corners keeps combined adjustments invertible.
    const px=horizontal*.56/(50*rw),py=vertical*.56/(50*rh);
    let l=Infinity,r=-Infinity,t=Infinity,b=-Infinity;
    for(const u of [-w/2,w/2])for(const v of [-h/2,h/2]){
      const x=c*u-s*v,y=s*u+c*v,d=1+px*x+py*y;
      l=Math.min(l,x/d);r=Math.max(r,x/d);t=Math.min(t,y/d);b=Math.max(b,y/d);
    }
    return {w,h,c,s,px,py,l,t,width:r-l,height:b-t};
  }

  // Inverse sampling has no cracks between triangles. Resample just once,
  // at confirmation, and always from the original decoded photograph.
  async function bake(img,settings,valid){
    if(!Object.values(settings).some(Boolean))return img;
    const iw=img.naturalWidth,ih=img.naturalHeight;
    const limit=(w,h)=>Math.min(1,4096/Math.max(w,h),Math.sqrt(10000000/(w*h)));
    const inputScale=limit(iw,ih);
    const w=Math.max(1,Math.round(iw*inputScale)),h=Math.max(1,Math.round(ih*inputScale));
    const p=projection(w,h,settings),scale=limit(p.width,p.height);
    const out=document.createElement('canvas');corrected.add(out);
    out.width=Math.max(1,Math.round(p.width*scale));out.height=Math.max(1,Math.round(p.height*scale));
    const W=out.width,H=out.height,ctx=out.getContext('2d');
    if(!p.px&&!p.py){
      ctx.scale(W/p.width,H/p.height);ctx.translate(-p.l,-p.t);
      ctx.transform(p.c,p.s,-p.s,p.c,0,0);ctx.imageSmoothingQuality='high';
      ctx.drawImage(img,-w/2,-h/2,w,h);
      return out;
    }
    const src=document.createElement('canvas');src.width=w;src.height=h;
    const input=src.getContext('2d',{willReadFrequently:true});input.imageSmoothingQuality='high';
    input.drawImage(img,0,0,w,h);
    const from=input.getImageData(0,0,w,h).data;
    src.width=src.height=1;
    const result=ctx.createImageData(W,H),to=result.data;
    let start=performance.now();
    for(let row=0;row<H;row++){
      if(!(row%48)&&performance.now()-start>16){
        await frame();if(!valid())return null;start=performance.now();
      }
      const y=p.t+(row+.5)*p.height/H;
      for(let col=0;col<W;col++){
        const x=p.l+(col+.5)*p.width/W,den=1-p.px*x-p.py*y;
        if(den<=0)continue;
        const u=(p.c*x+p.s*y)/den+w/2,v=(p.c*y-p.s*x)/den+h/2;
        if(u<0||u>=w||v<0||v>=h)continue;
        const sx=Math.max(0,u-.5),sy=Math.max(0,v-.5),ix=Math.floor(sx),iy=Math.floor(sy);
        const i=(iy*w+ix)*4,j=4*(row*W+col),dx=ix+1<w?4:0,dy=iy+1<h?4*w:0;
        const fx=sx-ix,fy=sy-iy;
        for(let k=0;k<4;k++){
          const n=i+k;
          const top=from[n]+fx*(from[n+dx]-from[n]);
          const bottom=from[n+dy]+fx*(from[n+dy+dx]-from[n+dy]);
          to[j+k]=top+fy*(bottom-top);
        }
      }
    }
    ctx.putImageData(result,0,0);
    return out;
  }

  function bind(onApply){
    const get=k=>document.getElementById('align-'+k);
    const modal=document.getElementById('photo-align'),stage=get('stage'),surface=get('photo');
    const guide=get('frame'),lines=get('lines'),slider=get('range'),next=get('next');
    const options=Array.from(modal.querySelectorAll('[data-correction]'));
    const help={
      roll:'把十字线拖到两眼之间，旋转照片，让双眼落在同一条横线上。',
      vertical:'仰拍或俯拍时，调节额头和下巴的宽窄，让脸型更自然。',
      horizontal:'调整左右脸的大小，让鼻梁顺着竖线。侧脸太多时建议换正面照。'
    };
    let active='roll',draft=null,config,drag,scheduled,busy=false,serial=0;
    // Pin the user-placed guide to the same pixel between the eyes while
    // adjusting perspective. The two lines themselves stay level and plumb.
    let pivot=null,view=null;
    function pin(x,y){
      if(!view)return;
      const p=view,u=p.l+x*p.width,v=p.t+y*p.height,d=1-p.px*u-p.py*v;
      if(d<=0)return;
      const a=(p.c*u+p.s*v)/d,b=(p.c*v-p.s*u)/d;
      if(Math.abs(a)>p.w/2||Math.abs(b)>p.h/2)return;
      pivot={a,b};cross(x,y);
    }
    function layout(){
      if(!draft||!modal.open)return;
      const img=draft.img;
      const m=projection(img.naturalWidth,img.naturalHeight,config);
      view=m;
      if(pivot){
        const u=m.c*pivot.a-m.s*pivot.b,v=m.s*pivot.a+m.c*pivot.b,d=1+m.px*u+m.py*v;
        cross((u/d-m.l)/m.width,(v/d-m.t)/m.height);
      }
      const sw=stage.clientWidth,sh=stage.clientHeight,zoom=Math.min((sw-18)/m.width,(sh-18)/m.height);
      if(zoom<=0)return;
      const width=zoom*m.width,height=zoom*m.height,left=(sw-width)/2,top=(sh-height)/2;
      const f=m.w/surface.width,g=m.h/surface.height;
      const x0=(m.s*m.h-m.c*m.w)/2,y0=-(m.s*m.w+m.c*m.h)/2;
      // CSS matrix3d is column-major. Project around the source centre, then
      // translate the projected rectangle with layout so it fits without cropping.
      const mat=[
        zoom*m.c*f,zoom*m.s*f,0,(m.px*m.c+m.py*m.s)*f,
        -zoom*m.s*g,zoom*m.c*g,0,(-m.px*m.s+m.py*m.c)*g,
        0,0,1,0,
        zoom*x0,zoom*y0,0,1+m.px*x0+m.py*y0
      ];
      Object.assign(surface.style,{left:(left-zoom*m.l)+'px',top:(top-zoom*m.t)+'px',transform:'matrix3d('+mat.join(',')+')'});
      Object.assign(guide.style,{width:width+'px',height:height+'px',left:left+'px',top:top+'px'});
    }
    function queue(){cancelAnimationFrame(scheduled);scheduled=requestAnimationFrame(layout);}
    new ResizeObserver(queue).observe(stage);
    function mode(key){
      active=key;
      const rot=key==='roll';
      slider.min=rot?-45:-50;slider.max=rot?45:50;slider.step=rot?.1:1;
      slider.value=config[key];
      slider.setAttribute('aria-label',options.find(b=>b.dataset.correction===key).querySelector('strong').textContent);
      get('tip').textContent=tr(help[key]);
      render();
    }
    function render(){
      for(const btn of options){
        const k=btn.dataset.correction,value=config[k];
        btn.setAttribute('aria-pressed',String(active===k));
        const out=btn.querySelector('output');
        out.value=(value>0?'+':'')+value+(k==='roll'?'°':'');
        if(active===k)slider.setAttribute('aria-valuetext',out.value);
      }
      get('minus').disabled=busy||slider.valueAsNumber<=+slider.min;
      get('plus').disabled=busy||slider.valueAsNumber>=+slider.max;
      get('reset').disabled=busy||!Object.values(config).some(Boolean);
      queue();
    }
    function cross(x,y){
      guide.style.setProperty('--guide-x',clamp(x,0,1)*100+'%');
      guide.style.setProperty('--guide-y',clamp(y,0,1)*100+'%');
    }
    function grid(show){
      lines.hidden=!show;guide.classList.toggle('guides-on',show);
      get('grid').setAttribute('aria-pressed',String(show));
    }
    function position(e){
      const box=guide.getBoundingClientRect();
      pin((e.clientX-box.x)/box.width,(e.clientY-box.y)/box.height);
    }
    guide.onpointerdown=e=>{
      if(e.button||drag!=null||busy)return;
      drag=e.pointerId;guide.setPointerCapture(drag);grid(true);position(e);
    };
    guide.onpointermove=e=>{if(e.pointerId===drag)position(e);};
    guide.onlostpointercapture=guide.onpointercancel=guide.onpointerup=()=>{drag=null;};
    guide.onkeydown=e=>{
      const deltas={ArrowUp:[0,-1],ArrowDown:[0,1],ArrowRight:[1,0],ArrowLeft:[-1,0]};
      const d=deltas[e.key];if(!d||busy)return;
      e.preventDefault();grid(true);
      const getValue=k=>parseFloat(guide.style.getPropertyValue('--guide-'+k))/100;
      const n=e.shiftKey?10:1;
      pin(getValue('x')+n*d[0]/guide.clientWidth,getValue('y')+n*d[1]/guide.clientHeight);
    };
    get('grid').onclick=()=>grid(lines.hidden);
    get('turn').onclick=()=>{config.turns=(config.turns+1)%4;render();};
    get('reset').onclick=()=>{config=defaults();pivot=null;cross(.5,.5);mode('roll');};
    for(const b of options)b.onclick=()=>mode(b.dataset.correction);
    slider.oninput=()=>{config[active]=slider.valueAsNumber;render();};
    get('minus').onclick=()=>{slider.stepDown();slider.oninput();};
    get('plus').onclick=()=>{slider.stepUp();slider.oninput();};
    function lock(value){
      busy=value;modal.setAttribute('aria-busy',String(value));
      for(const el of modal.querySelectorAll('button,input'))if(el!==get('cancel'))el.disabled=value;
    }
    function close(){
      serial++;draft=null;drag=null;cancelAnimationFrame(scheduled);
      surface.width=surface.height=1;modal.close();
    }
    get('cancel').onclick=close;
    modal.oncancel=e=>{e.preventDefault();close();};
    modal.onkeydown=e=>{
      e.stopPropagation();
      if(e.key==='Enter'&&e.target===slider){e.preventDefault();next.click();}
    };
    modal.ondragover=modal.ondrop=e=>e.preventDefault();
    next.onclick=async()=>{
      if(busy||!draft)return;
      const task=++serial,valid=()=>serial===task;
      const {img,name,previous}=draft,values={...config};
      if(previous&&Object.keys(values).every(k=>values[k]===previous[k])){close();return;}
      lock(true);get('tip').textContent=tr('正在校正整张照片…');
      let result;
      try{
        await frame();if(!valid())return;
        result=await bake(img,values,valid);
      }catch(e){
        if(valid()){lock(false);render();get('tip').textContent=tr('处理失败，请使用较小的图片重试。');}
        return;
      }
      if(!valid()||!result)return;
      close();
      onApply({img,name,values},result,!!previous);
    };
    function open(img,name,previous=null){
      serial++;draft={img,name,previous};config=previous?{...previous}:defaults();
      const scale=Math.min(1,1600/Math.max(img.naturalWidth,img.naturalHeight));
      surface.width=Math.max(1,Math.round(img.naturalWidth*scale));
      surface.height=Math.max(1,Math.round(img.naturalHeight*scale));
      const ctx=surface.getContext('2d');ctx.imageSmoothingQuality='high';
      ctx.drawImage(img,0,0,surface.width,surface.height);
      pivot=null;lock(false);cross(.5,.5);grid(true);mode('roll');modal.showModal();layout();
    }
    return {open};
  }
  return {bind,yieldFrame:frame,isCorrected:image=>corrected.has(image)};
})();
