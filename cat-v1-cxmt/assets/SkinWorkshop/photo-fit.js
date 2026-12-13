/* Local cat-photo framing. Guide points use fractions of the original image. */
(function (global) {
  'use strict';
  const clamp = (x, lo, hi) => Math.max(lo, Math.min(hi, x));
  function canvas(w, h) {
    const c = document.createElement('canvas');
    c.width = Math.max(1, Math.round(w)); c.height = Math.max(1, Math.round(h));
    return c;
  }
  function scan(image) {
    const iw = image.naturalWidth || image.width, ih = image.naturalHeight || image.height;
    const hits = [];
    // A 24px classifier window runs over successively smaller grayscale images.
    for (let size = 224; size >= 28; size /= 1.16) {
      const w = Math.round(iw * size / Math.max(iw, ih)), h = Math.round(ih * size / Math.max(iw, ih));
      if (Math.min(w, h) < 24) break;
      const c = canvas(w, h), ctx = c.getContext('2d', {willReadFrequently:true});
      ctx.drawImage(image, 0, 0, w, h);
      const data = ctx.getImageData(0, 0, w, h).data;
      const stride = w + 1, sum = new Float64Array(stride*(h+1)), sq = new Float64Array(sum.length);
      for (let y=0; y<h; y++) {
        let s=0, ss=0;
        for (let x=0; x<w; x++) {
          const i=(y*w+x)*4, lum=Math.round(.299*data[i]+.587*data[i+1]+.114*data[i+2]);
          s+=lum; ss+=lum*lum;
          const j=(y+1)*stride+x+1; sum[j]=sum[j-stride]+s; sq[j]=sq[j-stride]+ss;
        }
      }
      const rect=(a,i,width,height)=>a[i]-a[i+width]-a[i+height*stride]+a[i+height*stride+width];
      for(let y=0;y<=h-24;y+=2) for(let x=0;x<=w-24;x+=2) {
        const start=y*stride+x, norm=start+stride+1;
        const total=rect(sum,norm,22,22);
        const sd=Math.sqrt(Math.max(0,484*rect(sq,norm,22,22)-total*total));
        if(sd<484*7) continue;
        let pass=true;
        for (const [threshold,trees] of global.KuroCatFaceStages) {
          let score=0;
          for(const tree of trees) {
            let value=0;
            for(let j=3;j<tree.length;j+=5) value+=tree[j+4]*rect(sum,start+tree[j]+tree[j+1]*stride,tree[j+2],tree[j+3]);
            score+=value<tree[0]*sd ? tree[1] : tree[2];
          }
          if(score < threshold-1e-5){pass=false;break;}
        }
        if(pass)hits.push({x:x/w,y:y/h,w:24/w,h:24/h});
      }
    }
    // Agreement across positions/scales filters isolated false detections.
    let best=null, bestScore=0;
    for(const box of hits){
      const group=hits.filter(b=>Math.abs(b.x+b.w/2-box.x-box.w/2)<box.w*.23 &&
        Math.abs(b.y+b.h/2-box.y-box.h/2)<box.h*.23 && b.w>box.w*.63 && b.w<box.w*1.58);
      const score=group.length*Math.sqrt(box.w);
      if(group.length<3 || score<=bestScore)continue;
      bestScore=score;best={};
      for(const k of ['x','y','w','h'])best[k]=group.reduce((v,b)=>v+b[k],0)/group.length;
    }
    return best;
  }

  function cascadeBox(image) {
    const plain=scan(image);
    if(plain)return plain;
    // A close-up can extend beyond the frame. Give the classifier a margin and allow a tilted head.
    const iw=image.naturalWidth||image.width,ih=image.naturalHeight||image.height;
    const scale=224/Math.max(iw,ih), width=iw*scale, height=ih*scale;
    const side=Math.ceil(Math.hypot(width,height)*1.15);
    for(const angle of [0,-.28,.28]){
      const c=canvas(side,side),ctx=c.getContext('2d');
      ctx.fillStyle='#888';ctx.fillRect(0,0,side,side);
      ctx.translate(side/2,side/2);ctx.rotate(angle);
      ctx.drawImage(image,-width/2,-height/2,width,height);
      const b=scan(c);
      if(!b)continue;
      const dx=(b.x+b.w/2-.5)*side,dy=(b.y+b.h/2-.5)*side,co=Math.cos(angle),si=Math.sin(angle);
      const cx=.5+(co*dx+si*dy)/width,cy=.5+(-si*dx+co*dy)/height;
      const bw=b.w*side/width,bh=b.h*side/height;
      if(cx>.03&&cx<.97&&cy>.03&&cy<.97) return {x:cx-bw/2,y:cy-bh/2,w:bw,h:bh};
    }
    return null;
  }
  // Pair dark pupils surrounded by an iris and a lighter outer fur ring. Search
  // over radii as close-up portraits often fall outside the cascade's scales.
  function locateEyes(image, box) {
    const iw=image.naturalWidth||image.width, ih=image.naturalHeight||image.height;
    const scale=Math.min(1,256/Math.max(iw,ih)), thumb=canvas(iw*scale,ih*scale);
    const w=thumb.width,h=thumb.height,ctx=thumb.getContext('2d',{willReadFrequently:true});
    ctx.drawImage(image,0,0,w,h);
    const pix=ctx.getImageData(0,0,w,h).data, gray=new Uint8Array(w*h);
    for(let i=0;i<gray.length;i++) gray[i]=Math.round(.299*pix[4*i]+.587*pix[4*i+1]+.114*pix[4*i+2]);
    // Empty corners from perspective correction are outside the photograph.
    // Black padding would otherwise look like a pupil or a sharp ear edge.
    if(global.KuroPhotoAlign?.isCorrected(image))for(let i=0;i<gray.length;i++)if(pix[4*i+3]<180)gray[i]=153;
    const sample=(x,y)=>gray[clamp(y|0,0,h-1)*w+clamp(x|0,0,w-1)];
    const dirs=Array.from({length:16},(_,i)=>[Math.cos(i*Math.PI/8),Math.sin(i*Math.PI/8)]);
    const rect=box||{x:0,y:0,w:1,h:1};
    const width=rect.w*w, height=rect.h*h;
    const candidates=[];
    for(let r=Math.max(2,width*(box?.047:.019));r<=width*(box?.16:.105);r*=1.24) {
      const step=Math.max(1,Math.round(r*.19)), hits=[];
      const x0=Math.max(r,Math.floor((rect.x+rect.w*.09)*w)), x1=Math.min(w-r,(rect.x+rect.w*.91)*w);
      const y0=Math.max(r,Math.floor((rect.y+rect.h*(box?.20:.12))*h)),y1=Math.min(h-r,(rect.y+rect.h*(box?.66:.84))*h);
      for(let y=y0;y<y1;y+=step) for(let x=x0;x<x1;x+=step) {
        const c=sample(x,y), near=(sample(x-r*.23,y)+sample(x+r*.23,y)+sample(x,y-r*.23)+sample(x,y+r*.23))*.25;
        const center=.2*c+.8*near; if(center>151)continue;
        let iris=0,outer=0,support=0;
        for(const [dx,dy] of dirs) {
          const a=sample(x+.71*r*dx,y+.71*r*dy);
          const b=sample(x+1.45*r*dx,y+1.45*r*dy);
          iris+=Math.min(65,a-center);outer+=Math.min(105,b-center);
          if(b>center+17) support++;
        }
        const score=(.30*iris+.70*outer)/16+support*2.2;
        if(score>53&&support>=10)hits.push({x,y,r,score});
      }
      hits.sort((a,b)=>b.score-a.score);
      const top=[];
      for(const p of hits){if(!top.some(q=>Math.hypot(q.x-p.x,q.y-p.y)<r*.9))top.push(p);if(top.length===36)break;}
      candidates.push(...top);
    }
    let best=null,bestScore=0;
    for(const l of candidates)for(const r of candidates) {
      const dx=r.x-l.x,dy=r.y-l.y, radius=(l.r+r.r)/2, ratio=dx/radius;
      if(dx<width*(box?.22:.12)||dx>width*(box?.68:.63)||Math.abs(dy)>dx*.29 ||
         ratio<3.3||ratio>8.4||Math.max(l.r,r.r)>Math.min(l.r,r.r)*1.42)continue;
      const cx=(l.x+r.x)/2,cy=(l.y+r.y)/2;
      const midpoint=sample(cx,cy), surround=midpoint-(sample(l.x,l.y)+sample(r.x,r.y))*.5;
      const score=.60*Math.min(l.score,r.score)+.4*(l.score+r.score)/2
        +.18*clamp(surround,-60,100)-12*Math.abs(Math.log(ratio/5.2))
        -20*Math.abs(dy)/dx-18*Math.abs(cx/w-(rect.x+rect.w*.5))/rect.w
        -16*Math.abs(cy/h-(rect.y+rect.h*(box?.43:.45)))/rect.h;
      if(score>bestScore){bestScore=score;best=[l,r];}
    }
    if(!best||bestScore<(box?63:87))return null;
    return fitEyeRims(pix,w,h,best).map(p=>({x:p.x/w,y:p.y/h,rx:p.r/w,ry:p.r/h}));
  }

  // Fit the dark eyelid rim, not the darkest pixel (often an off-centre pupil).
  function fitEyeRims(pix,w,h,initial) {
    const at=(x,y)=>{const i=4*(clamp(Math.round(y),0,h-1)*w+clamp(Math.round(x),0,w-1));return (.30*pix[i]+.59*pix[i+1]+.11*pix[i+2]);};
    const gap=initial[1].x-initial[0].x;
    return initial.map(eye=>{
      let best=eye, score=-Infinity;
      for(let r=gap*.135;r<=gap*.257;r+=Math.max(1,gap*.017)){
        for(let x=eye.x-gap*.145;x<=eye.x+gap*.145;x+=1.5)for(let y=eye.y-gap*.115;y<=eye.y+gap*.115;y+=1.5){
          let ring=0,count=0;
          for(let k=0;k<20;k++){
            const dx=Math.cos(k*Math.PI/10),dy=Math.sin(k*Math.PI/10)*.94;
            const rim=at(x+dx*r,y+dy*r),inner=at(x+dx*r*.80,y+dy*r*.80),outer=at(x+dx*r*1.21,y+dy*r*1.21);
            const strength=Math.min(72,outer-rim)+.55*Math.min(50,inner-rim);
            ring+=clamp(strength,-30,88);if(strength>18)count++;
          }
          const s=ring/20+count*.85-10*Math.hypot(x-eye.x,y-eye.y)/gap;
          if(s>score){score=s;best={x,y,r};}
        }
      }
      return best;
    });
  }
  function earTips(image,frame) {
    const iw=image.naturalWidth||image.width,ih=image.naturalHeight||image.height;
    const c=canvas(iw*240/Math.max(iw,ih),ih*240/Math.max(iw,ih)),ctx=c.getContext('2d',{willReadFrequently:true});
    ctx.drawImage(image,0,0,c.width,c.height);const pix=ctx.getImageData(0,0,c.width,c.height).data;
    const aligned=global.KuroPhotoAlign?.isCorrected(image);
    const at=(x,y)=>{const i=4*(clamp(Math.round(y),0,c.height-1)*c.width+clamp(Math.round(x),0,c.width-1));
      if(aligned && pix[i+3]<192)return NaN;
      return (.30*pix[i]+.59*pix[i+1]+.11*pix[i+2]);};
    const span=(frame.eyeR.x-frame.eyeL.x)*c.width;
    for(const side of [-1,1]){
      const key=side<0?'tipL':'tipR', guess=frame[key], ex=guess.x*c.width,ey=guess.y*c.height;
      let best=0,tip=null;
      for(let y=Math.max(1,ey-span*.30);y<Math.min(c.height-1,ey+span*.25);y+=1.5)
        for(let x=Math.max(1,ex-span*.41);x<Math.min(c.width-1,ex+span*.41);x+=1.5){
          if(aligned && !Number.isFinite(at(x,y-span*.045)))continue;
          // Trace both edges of an asymmetric pinna. A dark stripe through
          // the pinna only matches one boundary and cannot define its tip.
          for(const tilt of [.18,.53,.90])for(const spread of [.40,.64]){
            let sumA=0,sumB=0;
            for(const fraction of [.055,.11,.20,.30,.40]){
              const v=fraction*span,cx=x-side*tilt*v,cy=y+v;
              const half=v*spread,delta=Math.max(1.5,v*.25);
              const lx=cx-half,rx=cx+half;
              sumA+=clamp(at(lx-delta,cy)-at(lx+delta,cy),-40,75);
              sumB+=clamp(at(rx+delta,cy)-at(rx-delta,cy),-40,75);
            }
            const score=(Math.min(sumA,sumB)*.70+Math.max(sumA,sumB)*.30)/5-8*Math.hypot(x-ex,y-ey)/span;
            if(score>best){best=score;tip={x:x/c.width,y:y/c.height};}
          }
        }
      if(best>15)frame[key]=tip;
      const ear=frame[key],eye=frame[side<0?'eyeL':'eyeR'],outer=frame[side<0?'outerL':'outerR'];
      outer.x=clamp(ear.x*.76+eye.x*.24+side*.065*span/c.width,0,1);
      const inner=frame[side<0?'innerL':'innerR'];
      inner.y=clamp(inner.y+.065*span/c.height,0,1);
    }
  }

  function eyeFrame(image, eyes) {
    const [l,r]=eyes, dx=r.x-l.x, dy=r.y-l.y;
    const iw=image.naturalWidth||image.width,ih=image.naturalHeight||image.height;
    const mx=(l.x+r.x)/2,my=(l.y+r.y)/2;
    const pose=(u,v)=>({x:clamp(mx+dx*u-dy*ih/iw*v,0,1),y:clamp(my+dy*u+dx*iw/ih*v,0,1)});
    const coords=[[-.97,-.30],[-.87,-.99],[-.37,-.53],[-.02,-.51],[.35,-.53],[.78,-1.02],[.94,-.31],
      [1.12,.39],[.86,.93],[.05,1.24],[-.77,.96],[-1.10,.38],[-.60,1.36],[.64,1.36],[.61,2.58],[-.55,2.58]];
    const frame={};[...headKeys,...bodyKeys].forEach((key,i)=>frame[key]=pose(...coords[i]));
    frame.eyeL=l;frame.eyeR=r;frame.nose=pose(.04,.42);
    return frame;
  }
  // Pink skin near the midsagittal line is a better landmark than the centre
  // of a bounding box, particularly on a tilted or upturned face.
  function fitNose(image, points) {
    const iw=image.naturalWidth||image.width,ih=image.naturalHeight||image.height;
    const s=192/Math.max(iw,ih),c=canvas(iw*s,ih*s),ctx=c.getContext('2d',{willReadFrequently:true});
    ctx.drawImage(image,0,0,c.width,c.height);const d=ctx.getImageData(0,0,c.width,c.height).data;
    const l=points.eyeL,r=points.eyeR, dx=(r.x-l.x)*c.width,dy=(r.y-l.y)*c.height;
    const mx=(l.x+r.x)*c.width/2,my=(l.y+r.y)*c.height/2;
    let total=0,sx=0,sy=0;
    for(let y=0;y<c.height;y++)for(let x=0;x<c.width;x++){
      const u=((x-mx)*dx+(y-my)*dy)/(dx*dx+dy*dy),v=(-(x-mx)*dy+(y-my)*dx)/(dx*dx+dy*dy);
      if(Math.abs(u)>.29||v<.20||v>.70)continue;
      const i=(y*c.width+x)*4,red=d[i],green=d[i+1],blue=d[i+2];
      const weight=Math.max(0,Math.min(red-green-12,blue-green+8,red-blue-4))*(1-Math.min(.9,3*u*u+2*(v-.43)**2));
      total+=weight;sx+=weight*x;sy+=weight*y;
    }
    if(total>dx*dx*.16)points.nose={x:sx/total/c.width,y:sy/total/c.height};
  }

  function detect(image) {
    const box=cascadeBox(image), eyes=locateEyes(image,box)||(!box?null:locateEyes(image,null));
    if(!eyes)return box;
    const frame=eyeFrame(image,eyes);fitNose(image,frame);earTips(image,frame);
    frame.crown.y=clamp(frame.crown.y+.10*(eyes[1].x-eyes[0].x)*(image.naturalWidth||image.width)/(image.naturalHeight||image.height),0,1);
    return box ? {...box, frame} : {x:frame.cheekL.x,y:frame.crown.y,w:frame.cheekR.x-frame.cheekL.x,h:frame.chin.y-frame.crown.y,frame};
  }
  const headKeys=['outerL','tipL','innerL','crown','innerR','tipR','outerR','cheekR','jawR','chin','jawL','cheekL'];
  const bodyKeys=['shoulderL','shoulderR','pawR','pawL'];
  const labels={eyeL:'照片左眼',eyeR:'照片右眼',nose:'鼻尖',outerL:'左耳根外侧',tipL:'左耳尖',innerL:'左耳根内侧',crown:'头顶',innerR:'右耳根内侧',tipR:'右耳尖',outerR:'右耳根外侧',cheekR:'右脸颊',jawR:'右下颌',chin:'下巴',jawL:'左下颌',cheekL:'左脸颊',shoulderL:'左肩',shoulderR:'右肩',pawR:'右前爪',pawL:'左前爪'};
  function guides(box) {
    if(box.frame)return box.frame;
    const points={};
    const at=(x,y)=>({x:clamp(box.x+x*box.w,0,1),y:clamp(box.y+y*box.h,0,1)});
    const positions=[[.06,.35],[.05,-.12],[.30,.16],[.50,.12],[.70,.16],[.95,-.12],[.94,.35],
      [.99,.57],[.80,.82],[.5,.96],[.20,.82],[.01,.57],[.24,1.03],[.76,1.03],[.73,1.88],[.27,1.88]];
    [...headKeys,...bodyKeys].forEach((k,i)=>points[k]=at(...positions[i]));
    points.nose = at(.50,.56);
    points.eyeL=at(.30,.41);points.eyeR=at(.70,.41);
    return points;
  }
  // Three user landmarks define an affine frame even when the cat is leaning.
  function fromLandmarks(first,second,chin) {
    const [left,right]=first.x<second.x?[first,second]:[second,first];
    const mx=(left.x+right.x)/2,my=(left.y+right.y)/2;
    const dx=right.x-left.x,dy=right.y-left.y,vx=chin.x-mx,vy=chin.y-my;
    if(Math.abs(dx*vy-dy*vx)<.001)return null;
    const model=guides({x:.2,y:.15,w:.5,h:.35});
    for(const [k,p] of Object.entries(model)){
      const u=((p.x-.2)/.5-.5)/.90,v=((p.y-.15)/.35+.12)/1.08;
      model[k]={x:clamp(mx+dx*u+vx*v,0,1),y:clamp(my+dy*u+vy*v,0,1)};
    }
    return model;
  }
  function outline(ctx, points) {
    ctx.beginPath();points.forEach(([x,y],i)=>i?ctx.lineTo(x,y):ctx.moveTo(x,y));ctx.closePath();
  }
  function display(ctx,points,L,body,active) {
    ctx.save();ctx.lineJoin='round';ctx.lineWidth=1.6;
    const draw=(keys,color)=>{
      const xy=keys.map(k=>[L.ox+points[k].x*L.dw,L.oy+points[k].y*L.dh]);
      outline(ctx,xy);ctx.fillStyle=color+'20';ctx.fill();ctx.strokeStyle=color;ctx.stroke();
      for(const [i,[x,y]] of xy.entries()){
        ctx.beginPath();ctx.arc(x,y,keys[i]===active?5:3.4,0,2*Math.PI);
        ctx.fillStyle=color;ctx.fill();ctx.strokeStyle='#36281e';ctx.lineWidth=1;ctx.stroke();
      }
    };
    if(body)draw(bodyKeys,'#64dddd');draw(headKeys,'#ffab54');
    for(const key of ['eyeL','eyeR']){
      const p=points[key];ctx.beginPath();ctx.arc(L.ox+p.x*L.dw,L.oy+p.y*L.dh,5,0,2*Math.PI);
      ctx.strokeStyle='#202427';ctx.lineWidth=3;ctx.stroke();ctx.strokeStyle='#89edef';ctx.lineWidth=1.5;ctx.stroke();
    }
    const nx=L.ox+points.nose.x*L.dw, ny=L.oy+points.nose.y*L.dh;
    ctx.beginPath();ctx.moveTo(nx-5,ny);ctx.lineTo(nx+5,ny);ctx.moveTo(nx,ny-5);ctx.lineTo(nx,ny+5);
    ctx.strokeStyle='#36281e';ctx.lineWidth=3;ctx.stroke();ctx.strokeStyle='#ffda68';ctx.lineWidth=1.5;ctx.stroke();
    ctx.restore();
  }
  function closest(points,L,x,y,body) {
    let best=null, distance=13;
    for(const k of body?['eyeL','eyeR','nose',...headKeys,...bodyKeys]:['eyeL','eyeR','nose',...headKeys]){
      const p=points[k],d=Math.hypot(x-(L.ox+p.x*L.dw),y-(L.oy+p.y*L.dh));
      if(d<distance){best=k;distance=d;}
    }
    return best;
  }

  // Search narrowly to either side of each guide segment for a local color edge.
  // Endpoints stay pinned. A continuity cost keeps a single stripe from pulling the outline inward.
  function furBoundary(image, contour, width) {
    const iw=image.naturalWidth||image.width, ih=image.naturalHeight||image.height;
    const k=Math.min(1,400/Math.max(iw,ih)), c=canvas(iw*k,ih*k);
    const ctx=c.getContext('2d',{willReadFrequently:true});
    ctx.drawImage(image,0,0,c.width,c.height);
    const data=ctx.getImageData(0,0,c.width,c.height).data;
    const aligned=global.KuroPhotoAlign?.isCorrected(image);
    const sample=(x,y)=>(clamp(Math.round(y*k),0,c.height-1)*c.width+clamp(Math.round(x*k),0,c.width-1))*4;
    const radius=Math.max(1,Math.min(7,Math.round(width*k*.045))), states=radius*2+1, path=[];
    for(let i=0;i<contour.length;i++){
      const a=contour[i],b=contour[(i+1)%contour.length],dx=b[0]-a[0],dy=b[1]-a[1];
      const len=Math.hypot(dx,dy);
      if(len<1)continue;
      const nx=-dy/len/k, ny=dx/len/k, steps=Math.max(2,Math.ceil(len*k/3));
      let cost=Array(states).fill(Infinity);cost[radius]=0;
      const history=[];
      for(let j=1;j<=steps;j++){
        const row=[],parent=[],t=j/steps;
        for(let s=0;s<states;s++){
          const off=s-radius,x=a[0]+dx*t+nx*off,y=a[1]+dy*t+ny*off;
          const i1=sample(x+nx*1.3,y+ny*1.3),i2=sample(x-nx*1.3,y-ny*1.3);
          const edge=aligned&&(data[i1+3]<180||data[i2+3]<180)?0:Math.min(100,(Math.abs(data[i1]-data[i2])+Math.abs(data[i1+1]-data[i2+1])+Math.abs(data[i1+2]-data[i2+2]))/3);
          let best=Infinity,previous=s;
          for(let p=Math.max(0,s-2);p<=Math.min(states-1,s+2);p++){
            const v=cost[p]+7*Math.abs(s-p);
            if(v<best){best=v;previous=p;}
          }
          row[s]=best-edge+2.8*Math.abs(off);parent[s]=previous;
        }
        history.push(parent);cost=row;
      }
      let s=radius;const seg=[];
      for(let j=steps;j>0;j--){
        s=history[j-1][s];const t=(j-1)/steps;
        seg.push([a[0]+dx*t+nx*(s-radius),a[1]+dy*t+ny*(s-radius)]);
      }
      path.push(...seg.reverse());
    }
    return path.length>2?path:contour;
  }

  // Keep the traced fur contour in source pixels. Dragging only changes the
  // projection, never repeats detection, coat generation or PNG encoding.
  function portraitProjector(image,points) {
    const iw=image.naturalWidth||image.width,ih=image.naturalHeight||image.height;
    const px=k=>[points[k].x*iw,points[k].y*ih];
    const vertices=headKeys.map(px);
    // Round cheeks and the jaw into the neck while retaining the sharp pinnae.
    const shape=[];
    for(let i=0;i<vertices.length;i++){
      const p=vertices[i],prev=vertices[(i+vertices.length-1)%vertices.length],next=vertices[(i+1)%vertices.length];
      if(i<7){shape.push(p);continue;}
      const a=p.map((v,k)=>v*.70+prev[k]*.30),b=p.map((v,k)=>v*.70+next[k]*.30);
      for(let j=0;j<=5;j++){const t=j/5;shape.push(p.map((v,k)=>(1-t)**2*a[k]+2*t*(1-t)*v+t*t*b[k]));}
    }
    const outlinePoints=furBoundary(image,shape,Math.max(...shape.map(p=>p[0]))-Math.min(...shape.map(p=>p[0])));
    return (angleDegrees,size=320)=>{
      // Work in original pixels so levelling also works on portrait and landscape photos.
      const angle=angleDegrees*Math.PI/180;
      const cs=Math.cos(angle), sn=Math.sin(angle);
      const turn=([u,v])=>[u*cs-v*sn,u*sn+v*cs];
      const rotated=outlinePoints.map(turn);
      const xs=rotated.map(p=>p[0]),ys=rotated.map(p=>p[1]);
      const x=Math.min(...xs),y=Math.min(...ys),width=Math.max(2,Math.max(...xs)-x),height=Math.max(2,Math.max(...ys)-y);
      const scale=Math.min(size/width,size/height);
      const face=canvas(width*scale,height*scale),ctx=face.getContext('2d');
      ctx.save();
      ctx.scale(face.width/width,face.height/height);
      ctx.translate(-x,-y);
      ctx.rotate(angle);
      outline(ctx,outlinePoints);
      ctx.clip();
      ctx.drawImage(image,0,0,iw,ih);
      ctx.restore();
      const visualScale=Math.min(94/width,106/height);
      const location=key=>{
        const [u,v]=turn(px(key));
        return [clamp((u-x)/width,0,1),clamp((v-y)/height,0,1)];
      };
      const [noseX,noseY]=location('nose');
      const photoHead={version:1,noseX,noseY,snout:.35,flat:.30,eyes:['eyeL','eyeR'].flatMap(location)};
      return {face,photoHead,width,height,offsetY:36-height*visualScale/2,scale:2*width*visualScale/face.width};
    };
  }

  function makePhotoParts(image,points,body,angleDegrees=0) {
    const iw=image.naturalWidth||image.width,ih=image.naturalHeight||image.height;
    const px=k=>[points[k].x*iw,points[k].y*ih];
    const project=portraitProjector(image,points);
    const {face,photoHead,width,height,offsetY,scale}=project(angleDegrees);
    const encoded=c=>c.toDataURL('image/png').split(',')[1];
    const faceDeco={photoHead,_label:'照片头部与双耳',anchor:'face',png:encoded(face),rotation:0,offsetX:0,offsetY,scale};

    const swatch=(c,u,v)=>{
      const s=9,a=canvas(s,s),ctx=a.getContext('2d',{willReadFrequently:true});
      ctx.drawImage(c,u*c.width-c.width*.035,v*c.height-c.height*.035,Math.max(1,c.width*.07),Math.max(1,c.height*.07),0,0,s,s);
      const d=ctx.getImageData(0,0,s,s).data, colors=[];
      for(let i=0;i<d.length;i+=4)if(d[i+3]>150)colors.push([d[i],d[i+1],d[i+2]]);
      if(!colors.length)return null;
      const rgb=[0,1,2].map(k=>colors.map(a=>a[k]).sort((a,b)=>a-b)[Math.floor(colors.length/2)]);
      return '#'+rgb.map(v=>v.toString(16).padStart(2,'0')).join('').toUpperCase();
    };
    const chest=canvas(160,170),cc=chest.getContext('2d');
    // Sample a quadrilateral by horizontal strips so leaning cats and unequal paw positions retain their markings.
    function strip(out,topL,topR,botL,botR) {
      const context=out.getContext('2d'), ow=out.width,oh=out.height;
      const mix=(a,b,t)=>[a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t];
      for(let row=0;row<oh;row++){
        const t=row/oh,a=mix(topL,botL,t),b=mix(topR,botR,t);
        const next=mix(topL,botL,(row+1)/oh), dx=(b[0]-a[0])/ow,dy=(b[1]-a[1])/ow;
        const ux=next[0]-a[0],uy=next[1]-a[1],det=dx*uy-dy*ux;
        if(Math.abs(det)<1e-5)continue;
        context.save();context.beginPath();context.rect(0,row,ow,1);context.clip();
        context.setTransform(uy/det,-dy/det,-ux/det,dx/det,(ux*a[1]-uy*a[0])/det,row+(dy*a[0]-dx*a[1])/det);
        context.drawImage(image,0,0,iw,ih);context.restore();
      }
    }
    const [sl,sr,pr,pl]=bodyKeys.map(px);
    const topWidth=Math.hypot(sr[0]-sl[0],sr[1]-sl[1]);
    const bottomWidth=Math.hypot(pr[0]-pl[0],pr[1]-pl[1]);
    const depthX=(pl[0]+pr[0]-sl[0]-sr[0])/2, depthY=(pl[1]+pr[1]-sl[1]-sr[1])/2;
    const area=Math.abs((sr[0]-sl[0])*depthY-(sr[1]-sl[1])*depthX);
    const texturedBody=body && Math.min(topWidth,bottomWidth)>2 && area>topWidth*3;
    if(texturedBody)strip(chest,...['shoulderL','shoulderR','pawL','pawR'].map(px));
    // Pick an observed fur colour near the median, keeping patterned cats away from a single dark stripe.
    const furSamples=[[.48,.33],[.36,.39],[.61,.38],[.23,.65],[.76,.67]].map(([u,v])=>swatch(face,u,v)).filter(Boolean);
    const channel=(hex,k)=>parseInt(hex.slice(k,k+2),16);
    const distance=(a,b)=>[1,3,5].reduce((sum,k)=>sum+Math.abs(channel(a,k)-channel(b,k)),0);
    const score=color=>furSamples.reduce((sum,other)=>sum+distance(color,other),0);
    const fur=furSamples.length ? furSamples.reduce((best,c)=>score(c)<score(best)?c:best) : '#A39280';
    let neckFur=fur;
    if (!texturedBody) {
      const cx=points.chin.x*iw, top=points.chin.y*ih+height*.03;
      const patchWidth=Math.min(width*.27,2*cx,2*(iw-cx));
      const patchHeight=Math.min(height*.30,ih-top);
      let neckPatch;
      if (patchWidth>=5 && patchHeight>=Math.max(5,height*.09)) {
        neckPatch=canvas(48,64);
        neckPatch.getContext('2d').drawImage(image,cx-patchWidth/2,top,patchWidth,patchHeight,0,0,48,64);
        neckFur=swatch(neckPatch,.5,.25)||fur;
      }
      cc.fillStyle=neckFur;
      cc.fillRect(0,0,chest.width,chest.height);
      if (neckPatch) {
        cc.save();cc.globalAlpha=.65;cc.drawImage(neckPatch,0,0,chest.width,chest.height);cc.restore();
      }
      const flank=cc.createLinearGradient(0,0,chest.width,0);
      flank.addColorStop(0,'rgba(38,27,22,.12)');flank.addColorStop(.42,'rgba(38,27,22,0)');
      flank.addColorStop(.64,'rgba(38,27,22,0)');flank.addColorStop(1,'rgba(38,27,22,.11)');
      cc.fillStyle=flank;cc.fillRect(0,0,chest.width,chest.height);
    }
    const torso=swatch(chest,.5,.5)||fur;
    photoHead.neckFur=texturedBody?(swatch(chest,.5,.10)||torso):neckFur;
    // Canonical input for the existing editable vector extractor; all pixels outside the selected cat stay transparent.
    const vector=canvas(256,299),vc=vector.getContext('2d');
    vc.drawImage(chest,52,155,152,141);
    vc.drawImage(face,40,10,176,158);
    const thumbs={};
    // Upper alpha follows a rounded pair of shoulders with the neck extending
    // behind the chin. A full rectangle exposes the old moving jaw cut-out.
    const bodyTexture=canvas(160,170),bc=bodyTexture.getContext('2d');
    bc.beginPath();bc.moveTo(0,170);bc.lineTo(0,115);
    bc.bezierCurveTo(15,84,27,75,40,65);bc.bezierCurveTo(49,57,49,39,61,36);
    bc.bezierCurveTo(72,33,88,33,99,36);bc.bezierCurveTo(111,39,111,57,120,65);
    bc.bezierCurveTo(133,75,145,84,160,115);bc.lineTo(160,170);bc.closePath();bc.clip();
    bc.drawImage(chest,18,0,124,132,0,0,160,170);thumbs.body=encoded(bodyTexture);
    const armColors={};
    for (const [key,shoulder,otherShoulder,paw,otherPaw] of [
      ['leftArm',sl,sr,pl,pr], ['rightArm',sr,sl,pr,pl]
    ]) {
      if (!texturedBody) {
        armColors[key]=Array(4).fill(neckFur);
        continue;
      }
      // Follow each leg from its own shoulder to the paw tip. A leaning leg need
      // not occupy the outer edge of the chest atlas at every height.
      const along=(a,b,t)=>[clamp(a[0]+t*(b[0]-a[0]),0,iw-1),clamp(a[1]+t*(b[1]-a[1]),0,ih-1)];
      const leg=canvas(52,160);
      const top=[along(shoulder,otherShoulder,.00),along(shoulder,otherShoulder,.21)];
      const foot=[along(paw,otherPaw,-.08),along(paw,otherPaw,.10)];
      if(key==='rightArm'){top.reverse();foot.reverse();}
      strip(leg,...top,...foot);
      const atlas=canvas(192,72),g=atlas.getContext('2d');
      g.translate(0,atlas.height);g.rotate(-Math.PI/2);
      g.drawImage(leg,0,0,atlas.height,atlas.width);
      thumbs[key]=encoded(atlas);
      armColors[key]=[.18,.49,.82,.95].map(t=>swatch(leg,.5,t)||torso);
    }
    return {vector,faceDeco,thumbs,torso,fur,face,texturedBody,armColors,neckFur,project};
  }
  function refineManual(image,frame) {
    const box={x:Math.min(frame.cheekL.x,frame.cheekR.x),y:Math.min(frame.tipL.y,frame.tipR.y),w:Math.abs(frame.cheekL.x-frame.cheekR.x),h:frame.chin.y-Math.min(frame.tipL.y,frame.tipR.y)};
    const eyes=locateEyes(image,box);
    if(eyes){[frame.eyeL,frame.eyeR]=eyes;fitNose(image,frame);}
    return frame;
  }
  global.KuroPhotoFit={detect,refineManual,guides,fromLandmarks,display,closest,labels,makePhotoParts};
})(window);
