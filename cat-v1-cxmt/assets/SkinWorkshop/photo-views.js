/* Local, optional reference patches for the existing real-photo head. */
window.KuroPhotoViews = (() => {
  'use strict';
  const keys=['left','right','back'], names=['鼻尖朝左','鼻尖朝右','后脑勺'];
  const $=id=>document.getElementById('head-'+id);
  const clamp=(n,min,max)=>Math.min(max,Math.max(min,n));
  const t=s=>window.KuroI18n?.t(s)??s;

  function bind({current,image,changed,notify,level}){
    const panel=$('fit'), preview=$('preview'), crop=$('crop'), editor=$('editor'), file=$('file');
    let idx=0, selection, source, bounds, drag, owner, request=0, frame, draft;
    let model,auto,curve,adjusted,pair;
    const manualTip=$('guide').textContent;
    function write(f,data,profile,slot=idx){
      const key=keys[slot];
      (f.views ||= {})[key]=data;
      if(profile)(f.profiles ||= {})[key]=profile;
      else if(f.profiles){
        delete f.profiles[key];
        if(!Object.keys(f.profiles).length)delete f.profiles;
      }
    }
    const slots=keys.map((key,i)=>{
      const slot=document.createElement('div'), add=document.createElement('button'), remove=document.createElement('button');
      const name=document.createElement('span'), mini=document.createElement('canvas');
      add.type=remove.type='button';
      add.id='head-add-'+key;remove.id='head-remove-'+key;
      mini.width=64;mini.height=96;
      name.textContent=t(names[i]);remove.textContent=t('移除');
      add.append(mini,name);slot.append(add,remove);$('slots').append(slot);
      add.onclick=()=>{
        cancel();idx=i;owner=current();file.value='';file.click();
      };
      remove.onclick=()=>{
        cancel();const f=current()?.photoHead;
        if(!f?.views)return;
        delete f.views[key];
        if(f.profiles){
          delete f.profiles[key];
          if(!Object.keys(f.profiles).length)delete f.profiles;
        }
        if(!Object.keys(f.views).length)delete f.views;
        changed(true);
      };
      return {add,mini,remove};
    });

    function cancel(){
      $('pair-review').hidden=true;$('pair-file').value='';pair=null;
      request++; model=curve=auto=adjusted=null; source=selection=drag=owner=draft=null;
      crop.getContext('2d').clearRect(0,0,crop.width,crop.height);
      for(const id of ['sample','turn'])$(id).getContext('2d').clearRect(0,0,$(id).width,$(id).height);
      editor.hidden=true;file.value='';
      refresh();
    }
    function refresh(){
      cancelAnimationFrame(frame);
      if(panel.open&&!panel.hidden)frame=requestAnimationFrame(()=>paint(0));
    }
    function paint(attempt){
      const head=level()||current();
      if(!head||panel.hidden||!panel.open)return;
      const ctx=preview.getContext('2d'), img=head.face||image(head.png);
      ctx.clearRect(0,0,preview.width,preview.height);
      if(!img){
        if(attempt<80)frame=requestAnimationFrame(()=>paint(attempt+1));
        return;
      }
      const f={noseX:.5,noseY:.62,...head.photoHead};
      if((draft||pair)&&head===owner){
        f.views={...f.views};f.profiles={...f.profiles};
        if(pair)pair.forEach(v=>write(f,v.data,v.profile,v.slot));else write(f,draft,curve);
      }
      const iw=img.naturalWidth||img.width, ih=img.naturalHeight||img.height;
      const scale=Math.min(225/iw,258/ih);
      for(let j=0;j<3;j++){
        const p=window.KuroPhotoHead.pose(img,f,j-1,0);
        const w=iw*scale*p.widthFactor,h=ih*scale;
        ctx.drawImage(p.image,j*300+150-w/2,145-h/2,w,h);
      }
      if(draft&&head===owner){
        const ctx=$('turn').getContext('2d');
        ctx.clearRect(0,0,600,290);
        // The editor can be below the fold. Show the affected turn here too.
        for(let i=0;i<2;i++){
          const pose=idx===2?2*i:idx===0?i:i+1;
          ctx.drawImage(preview,pose*300,0,300,290,i*300,0,300,290);
        }
      }
    }
    function sync(){
      const head=current();
      panel.hidden=!head;
      if(owner && owner!==head)cancel();
      if(!head)return;
      const fit=head.photoHead||{};
      for(const key of ['snout','flat']){
        const slider=$(key);
        slider.value=Math.round(100*(fit[key]??(key==='flat'?0:1)));
        slider.nextElementSibling.value=slider.value+'%';
      }
      let count=0;
      slots.forEach(({add,mini,remove},i)=>{
        const data=fit.views?.[keys[i]];
        const has=typeof data==='string'&&data.length===32768&&!/[^A-Za-z0-9+/]/.test(data);
        remove.hidden=mini.hidden=!has;
        add.classList.toggle('filled',has);
        if(has){
          count++;
          const pixels=Uint8ClampedArray.from(atob(data),c=>c.charCodeAt(0));
          mini.getContext('2d').putImageData(new ImageData(pixels,64,96),0,0);
        }
      });
      $('count').textContent=count+' / 3';
      refresh();
    }
    function writable(){
      const head=current();
      return head.photoHead ||= {version:1,noseX:.5,noseY:.62};
    }
    panel.ontoggle=()=>{if(!panel.open)cancel();else refresh();};
    for(const k of ['snout','flat']){
      const el=$(k);
      el.oninput=()=>{
        if(!current())return;
        writable()[k]=Number(el.value)/100;
        el.nextElementSibling.value=el.value+'%';changed(false);refresh();
      };
      el.onchange=()=>changed(true);
    }
    $('reset').onclick=()=>{
      if(!current())return;
      Object.assign(writable(),{snout:.35,flat:.30});changed(true);
    };

    const pairFile=$('pair-file');
    $('pair').onclick=()=>{cancel();owner=current();pairFile.click();};
    $('pair-cancel').onclick=cancel;
    $('pair-apply').onclick=()=>{
      if(!pair||owner!==current())return;
      const f=writable();pair.forEach(v=>write(f,v.data,v.profile,v.slot));
      cancel();changed(true);preview.scrollIntoView({block:'nearest'});
    };
    pairFile.onchange=async()=>{
      const ticket=++request,front=owner,photos=Array.from(pairFile.files);
      if(!front||!photos.length)return;
      if(photos.length!==2||photos.some(b=>!/^image\/(jpeg|png|webp)$/i.test(b.type))){
        cancel();notify('请选择两张侧照，左右各一张。');return;
      }
      const base=image(front.png),fit={...front.photoHead};
      $('pair-review').hidden=false;$('pair-apply').disabled=true;
      $('pair-status').textContent=t('正在对齐两张侧照…');
      try{
        const proposals=[];
        for(const blob of photos){
          const url=URL.createObjectURL(blob),img=new Image();
          try{
            img.src=url;await img.decode();
            await new Promise(done=>requestAnimationFrame(done));
            if(ticket!==request||front!==current())return;
            const side=base&&window.KuroMultiView.classify(img,base,fit);
            if(!side||proposals.some(x=>x.slot===side.slot)){
              $('pair-status').textContent=t('没有可靠分出左右，原图已保留。请按下方鼻尖方向分别添加。');
              return;
            }
            proposals.push(side);
          }finally{URL.revokeObjectURL(url);}
        }
        pair=proposals;$('pair-apply').disabled=false;
        $('pair-status').textContent=t('已分出左右。请查看上方三视图，应用后将替换两侧补图。');
        refresh();preview.scrollIntoView({block:'nearest'});
      }catch(e){
        if(ticket===request){cancel();notify('图片无法读取，请换成 JPG、PNG 或 WebP。');}
      }
    };
    file.onchange=async()=>{
      const blob=file.files[0],ticket=++request;
      if(!blob||!owner)return;
      if(!/^image\/(jpeg|png|webp)$/i.test(blob.type)){notify('请使用 JPG、PNG 或 WebP 照片。');return;}
      const url=URL.createObjectURL(blob),img=new Image();
      try{
        img.src=url;await img.decode();
        if(ticket!==request||owner!==current())return;
        source=img;
        const scale=Math.min(720/img.naturalWidth,456/img.naturalHeight);
        const w=img.naturalWidth*scale,h=img.naturalHeight*scale;
        bounds={x:(720-w)/2,y:(456-h)/2,w,h};
        const back=idx===2, sw=Math.min((back ? .40 : .19)*w,h*(back ? .35 : .23)),sh=sw*1.5;
        selection={x:bounds.x+[.66,.34,.5][idx]*w-sw/2,y:bounds.y+h*.52-sh/2,w:sw,h:sh};
        $('edit-title').textContent=t(names[idx]);
        $('tip').textContent=t(back?'框住双耳下方的后脑毛发，避开背景和脖子。':'框住靠近耳根、眼睛后方的脸颊毛发，避开眼睛和背景。');
        const base=image(owner.png);
        model=null;
        if(base&&owner.photoHead&&Math.min(w,h)>32){
          model=window.KuroMultiView.prepare(img,bounds,base,owner.photoHead,idx);
        }
        auto=!!model;adjusted=false;
        $('method').hidden=!model;
        editor.hidden=false;
        draw();editor.scrollIntoView({block:'nearest'});
      }catch(e){
        if(ticket===request){cancel();notify('图片无法读取，请换成 JPG、PNG 或 WebP。');}
      }finally{URL.revokeObjectURL(url);file.value='';}
    };
    $('method').onclick=()=>{
      if(!source||!model)return;
      auto=!auto;drag=null;draw();
    };
    function automatic(c,b){
      const back=idx===2,points=model.points.map(({x,y})=>({x:b.x+x*b.w/model.w,y:b.y+y*b.h/model.h}));
      const fit=model.solve();
      crop.setAttribute('aria-label',t('拖动三个点对齐补图'));
      $('tip').textContent=t(back?'蓝点和橙点放在两侧耳根下方的外轮廓，青点放在后颈中央。':'蓝点对准靠近镜头的眼睛，橙点对准鼻尖，青点放在同眼等高的脸颊外缘。');
      $('guide').textContent=t(!fit?'请调整标记位置，或改用手动框选。':!adjusted&&fit.weak?'角度不明确，请拖动标记确认，再应用。':'已对齐首张正脸，可拖动三点微调。');
      $('apply').disabled=!fit||(!adjusted&&fit.weak);
      $('method').textContent=t('手动框选');
      const [a,n,p]=points;
      c.save();c.strokeStyle='white';c.lineWidth=3;c.setLineDash([8,6]);
      c.beginPath();c.moveTo(n.x,n.y);c.lineTo(a.x,a.y);c.lineTo(p.x,p.y);if(back)c.closePath();c.stroke();
      c.setLineDash([]);points.forEach((pt,i)=>window.KuroMultiView.dot(c,pt,['#168fc1','#bf5211','#168574'][i],12));c.restore();
      const ctx=$('sample').getContext('2d');ctx.clearRect(0,0,64,96);
      if(fit){
        curve=fit.profile;
        ctx.putImageData(new ImageData(fit.sample,64,96),0,0);
        draft=btoa(String.fromCharCode(...fit.sample));
      }else{
        draft=curve=null;
        $('turn').getContext('2d').clearRect(0,0,600,290);
      }
      refresh();
    }
    function corners(){
      const {x,y,w,h}=selection;
      return [[x,y],[x+w,y],[x+w,y+h],[x,y+h]];
    }
    function draw(){
      const c=crop.getContext('2d'),b=bounds,s=selection;
      c.clearRect(0,0,720,456);
      c.drawImage(source,b.x,b.y,b.w,b.h);
      if(auto)return automatic(c,b);
      curve=null;
      crop.setAttribute('aria-label',manualTip);
      $('method').textContent=t('自动对齐');
      $('tip').textContent=t(idx===2?'框住双耳下方的后脑毛发，避开背景和脖子。':'框住靠近耳根、眼睛后方的脸颊毛发，避开眼睛和背景。');
      $('guide').textContent=manualTip;$('apply').disabled=false;
      c.fillStyle='rgba(13,10,6,.52)';c.beginPath();c.rect(b.x,b.y,b.w,b.h);c.rect(s.x,s.y,s.w,s.h);c.fill('evenodd');
      c.strokeStyle='#fff';c.lineWidth=3;c.strokeRect(s.x,s.y,s.w,s.h);
      for(const [x,y] of corners()){
        c.beginPath();c.arc(x,y,8,0,Math.PI*2);c.fillStyle='#b45309';c.fill();c.stroke();
      }
      const cv=$('sample');
      const ctx=cv.getContext('2d');
      ctx.clearRect(0,0,64,96);ctx.imageSmoothingQuality='high';
      ctx.drawImage(source,(s.x-b.x)*source.naturalWidth/b.w,(s.y-b.y)*source.naturalHeight/b.h,
          s.w*source.naturalWidth/b.w,s.h*source.naturalHeight/b.h,0,0,64,96);
      draft=btoa(String.fromCharCode(...ctx.getImageData(0,0,64,96).data));
      refresh();
    }
    function pos(e){
      const r=crop.getBoundingClientRect();
      return [(e.clientX-r.left)*720/r.width,(e.clientY-r.top)*456/r.height];
    }
    function move(x,y){
      const b=bounds,s=selection;
      s.x=clamp(x,b.x,b.x+b.w-s.w);s.y=clamp(y,b.y,b.y+b.h-s.h);draw();
    }
    function dragPoint(x,y){
      const b=bounds;
      model.points[drag.i]={x:clamp((x-b.x)*model.w/b.w,0,model.w-1),y:clamp((y-b.y)*model.h/b.h,0,model.h-1)};
      adjusted=true;draw();
    }
    crop.onpointerdown=e=>{
      if(!source||e.button!==0)return;
      const [x,y]=pos(e),s=selection;
      if(auto){
        const d=model.points.map(p=>Math.hypot(bounds.x+p.x*bounds.w/model.w-x,bounds.y+p.y*bounds.h/model.h-y));
        drag={i:d.indexOf(Math.min(...d)),id:e.pointerId};
        crop.setPointerCapture(e.pointerId);e.preventDefault();dragPoint(x,y);return;
      }
      const corner=corners().findIndex(([a,b])=>Math.hypot(x-a,y-b)<Math.min(23,.46*Math.min(s.w,s.h)));
      if(corner<0&&(x<s.x||x>s.x+s.w||y<s.y||y>s.y+s.h))move(x-s.w/2,y-s.h/2);
      drag={x,y,corner,s:{...s},id:e.pointerId};
      crop.setPointerCapture(e.pointerId);e.preventDefault();
    };
    crop.onpointermove=e=>{
      if(!drag||drag.id!==e.pointerId)return;
      const [x,y]=pos(e),{s,corner}=drag,b=bounds;
      if(auto)return dragPoint(x,y);
      if(corner<0)return move(s.x+x-drag.x,s.y+y-drag.y);
      const left=corner===0||corner===3, top=corner<2;
      const min=Math.min(30,b.w*.18,b.h*.18);
      const l=left?clamp(x,b.x,s.x+s.w-min):s.x, r=left?s.x+s.w:clamp(x,s.x+min,b.x+b.w);
      const a=top?clamp(y,b.y,s.y+s.h-min):s.y, z=top?s.y+s.h:clamp(y,s.y+min,b.y+b.h);
      selection={x:l,y:a,w:r-l,h:z-a};draw();
    };
    crop.onpointercancel=crop.onlostpointercapture=crop.onpointerup=()=>{drag=null;};
    crop.onkeydown=e=>{
      if(e.key==='Escape'){e.stopPropagation();cancel();return;}
      const d={ArrowLeft:[-1,0],ArrowRight:[1,0],ArrowUp:[0,-1],ArrowDown:[0,1]}[e.key];
      if(!d||!selection||auto)return;
      e.preventDefault();e.stopPropagation();const n=e.shiftKey?10:1;
      move(selection.x+n*d[0],selection.y+n*d[1]);
    };
    $('cancel').onclick=cancel;
    $('apply').onclick=()=>{
      if(!draft||owner!==current())return;
      if($('apply').disabled)return;
      write(writable(),draft,curve);
      cancel();changed(true);preview.scrollIntoView({block:'nearest'});
    };
    new MutationObserver(()=>{if(panel.closest('aside').hidden)cancel();else refresh();})
      .observe(panel.closest('aside'),{attributes:true,attributeFilter:['hidden']});
    return {sync,refresh};
  }
  return {bind};
})();
