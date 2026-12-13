/* Local photo-to-coat fitting. All coordinates are image fractions in the UI.
   No background service. Only the finished, articulated part maps are exported. */
(function (global) {
  'use strict';
  const clamp=(x,lo,hi)=>Math.max(lo,Math.min(hi,x));
  const unit=x=>clamp(x,0,1);
  const lerp=(a,b,t)=>a+(b-a)*t;
  const mix=(a,b,t)=>a.map((v,k)=>lerp(v,b[k],t));
  const dist=(a,b)=>Math.hypot(a[0]-b[0],a[1]-b[1]);
  const gray=c=>c[0]*.3+c[1]*.58+c[2]*.12;
  const delta=(a,b)=>Math.abs(gray(a)-gray(b))*.47+
    Math.abs((a[0]-a[1])-(b[0]-b[1]))+Math.abs((a[1]-a[2])-(b[1]-b[2]));
  const median=colors=>[0,1,2].map(k=>colors.map(c=>c[k]).sort((a,b)=>a-b)[colors.length>>1]);
  const canvas=(w,h)=>{const c=document.createElement('canvas');c.width=w;c.height=h;return c;};
  const coord=(guide,w,h)=>key=>[guide[key].x*w,guide[key].y*h];

  let lastImage, lastBuffer;
  function source(image) {
    if (lastImage===image) return lastBuffer;
    const iw=image.naturalWidth||image.width,ih=image.naturalHeight||image.height;
    const s=Math.min(1,1152/Math.max(iw,ih)),w=Math.max(1,Math.round(iw*s)),h=Math.max(1,Math.round(ih*s));
    const ctx=canvas(w,h).getContext('2d',{willReadFrequently:true});
    ctx.imageSmoothingQuality='high';ctx.drawImage(image,0,0,w,h);
    const rgba=ctx.getImageData(0,0,w,h).data;
    function at(x,y) {
      x=Math.round(x);y=Math.round(y);
      if(x<0||y<0||x>=w||y>=h)return null;
      const i=(y*w+x)*4;
      return rgba[i+3]<165?null:[rgba[i],rgba[i+1],rgba[i+2]];
    }
    function patch(x,y,r) {
      const pixels=[];
      for(let j=-1;j<=1;j++)for(let i=-1;i<=1;i++){
        const c=at(x+i*r,y+j*r);
        if(c)pixels.push(c);
      }
      return pixels.length>=5?median(pixels):null;
    }
    lastImage=image;
    return lastBuffer={w,h,at,patch};
  }

  // A cat photographed from further away often occupies only a small fraction
  // of the frame. Trace both sides of each ear in the coordinate frame of the
  // eyes, rewarding a coherent outer background rather than tabby stripes.
  function refinePortrait(image,points) {
    const {w,h,patch,at}=source(image),p=coord(points,w,h);
    const a=p('eyeL'), b=p('eyeR'), origin=mix(a,b,.5), dx=b[0]-a[0],dy=b[1]-a[1],gap=dist(a,b);
    if(gap<14 || gap*2.5>w*.83 || (h-p('chin')[1])/gap<.57 || Math.abs(dy)>dx*.55)return;
    function pose(u,v){return [origin[0]+u*dx-v*dy,origin[1]+u*dy+v*dx];}
    function set(k,u,v){const [x,y]=pose(u,v);points[k]={x:unit(x/w),y:unit(y/h)};}
    const fur=[];
    for(const u of [-.86,-.58,-.28,0,.28,.58,.86])for(const v of [-.42,-.27,.35]){
      const c=patch(...pose(u,v),gap*.04);
      if(c)fur.push(c);
    }
    const bg=[];
    for(const u of [-2.12,-1.7,-1,-.42,0,.42,1,1.7,2.12])for(const v of [-2.64,-2.39,-2.16]){
      const c=patch(...pose(u,v),gap*.05);
      if(c&&fur.every(f=>delta(c,f)>19))bg.push(c);
    }
    if(!fur.length)return;
    // Cache the local colour evidence on a bounded grid for reusable edge queries.
    const grid=new Float32Array(181*141);
    for(let j=0;j<141;j++)for(let i=0;i<181;i++){
      const c=at(...pose((i-90)/40,(j-101)/40));
      const near=list=>list.reduce((n,f)=>Math.min(n,delta(c,f)),100);
      grid[j*181+i]=!c?-1:clamp((Math.min(32,near(bg))-near(fur)-2)/22,-1,1);
    }
    const score=(u,v)=>grid[clamp(Math.round(101+40*v),0,140)*181+clamp(Math.round(u*40+90),0,180)];
    const aligned=global.KuroPhotoAlign?.isCorrected(image);
    const tips=[];
    for(const sign of [-1,1]){
      let best={q:0};
      for(let x=.68;x<1.95;x+=.045)for(let y=-2.38;y<-.76;y+=.04){
        if(score(sign*x,y-.08)>-.12)continue;
        if(aligned&&!at(...pose(sign*x,y-.05)))continue;
        for(const tilt of [-.27,-.08,.12,.33])for(const spread of [.55,.8,1.12]){
          let outer=0,inner=0,inside=0;
          for(const d of [.10,.19,.28,.40,.55,.70]){
            const lo=x-d*spread,hi=x+tilt*d;
            outer+=score(sign*(hi-.065),y+d)-score(sign*(hi+.065),y+d);
            inner+=score(sign*(lo+.07),y+d)-score(sign*(lo-.07),y+d);
            inside+=score(sign*(lo+hi)*.5,y+d);
          }
          const q=Math.min(outer,inner)*.62+(outer+inner)*.19+inside*.40-1.1*Math.abs(x-1.1)-.6*Math.abs(y+1.45);
          if(q>best.q)best={q,x,y,tilt,spread};
        }
      }
      tips.push(best);
    }
    const [left,right]=tips;
    if(Math.min(left.q,right.q)<3.65||Math.abs(left.y-right.y)>.62||
      Math.abs(left.x-right.x)>.60)return;
    const middle=(right.x-left.x)/2;
    const radius=clamp((left.x+right.x)*.5,1.08,1.72);
    let crown=-.62*radius;
    for(let v=-.34;v>Math.max(left.y,right.y);v-=.035){
      if([-.19,0,.19].filter(u=>score(u+middle,v)<0).length>=2){crown=v+.035;break;}
    }
    crown=clamp(crown,Math.max(left.y,right.y)+.20,-.48);
    set('crown',middle,crown);
    for(const [s,key,tip] of [[-1,'L',left],[1,'R',right]]){
      const junction=clamp((crown-tip.y)*1.14,.23,.68*radius);
      set('tip'+key,s*(tip.x-.018),tip.y+.116);
      set('inner'+key,s*Math.max(.26*radius,tip.x-junction*tip.spread),crown+.075);
      const outer=clamp(tip.x+tip.tilt*(-tip.y-.36),radius*.75,radius*1.10);
      let root=outer;
      for(let u=.78;u<=outer+.04;u+=.03) {
        if([-.38,-.32,-.26].filter(v=>score(s*u,v*radius)<-.28).length>=2){root=u;break;}
      }
      set('outer'+key,s*(root-.02),-.30*radius);
      let cheek=radius;
      for(let u=.88;u<radius*1.20;u+=.033){
        if([0,.18,.30].filter(v=>score(middle+s*u,v)<-.24).length>=2){cheek=u;break;}
      }
      cheek=clamp(cheek,1.08,1.79);
      set('cheek'+key,middle+s*(cheek-.032),.28*radius);
      set('jaw'+key,middle+s*cheek*.74,.76*radius);
    }
    set('chin',middle*.55,clamp(radius*1.02,1.23,1.61));
  }

  // Start just below the chin, following connected fur in head-width units.
  // A long photo alone is not sufficient evidence that paws are in frame.
  function estimate(image,guide) {
    const {w,h,patch}=source(image),p=coord(guide,w,h);
    const [cx,cy]=p('chin'),size=Math.max(10,dist(p('cheekL'),p('cheekR')));
    const room=(h-cy)/size;
    const point=(x,y)=>({x:unit(x/w),y:unit(y/h)});
    const ref=[];
    for (const key of ['cheekL','cheekR','jawL','jawR','crown']) {
      for(const t of [.22,.42]) {
        const a=mix(p(key),p('nose'),t),color=patch(a[0],a[1],size*.022);
        if(color)ref.push(color);
      }
    }
    const falls=(c,list)=>list.reduce((v,x)=>Math.min(v,delta(c,x)),Infinity);
    const near=[],r=size*.016;
    for(let i=-2;i<=2;i++){
      const c=patch(cx+i*.07*size,cy+.12*size,r);
      if(c)near.push(c);
    }
    const fur=ref.concat(near);
    const valid=room>.30 && ref.length>2 && near.length>2 &&
      near.filter(c=>falls(c,ref)<46||Math.max(...c)-Math.min(...c)<27).length>=3;
    let x=cx,depth=0,gap=0,lastX=x,closed=false;
    const trace=[];
    if(valid)for(let v=.08;v<Math.min(room,4.6);v+=.045){
      const y=cy+v*size, matches=[];
      for(let u=-15;u<=15;u++){
        const xx=x+u*.032*size,c=patch(xx,y,r);
        if(c && falls(c,fur)<37)matches.push(xx);
      }
      if(matches.length<8){
        if(++gap>=3){closed=true;break;}
        continue;
      }
      const center=matches.reduce((a,b)=>a+b,0)/matches.length;
      x=clamp(x+clamp(center-x,-size*.055,size*.055),cx-size*.72,cx+size*.72);
      gap=0;depth=v;lastX=x;trace.push({x,y,v});
    }
    // Prefer a real ground edge under the feet to a cut through the legs.
    let best=0,edge=null;
    for(const row of trace){
      if(row.v<1.12 || room-row.v<.065)continue;
      let score=0,count=0;
      for(let i=-8;i<=8;i++){
        const u=row.x+size*i*.034;
        const a=patch(u,row.y-.05*size,r),b=patch(u,row.y+.06*size,r);
        if(a && falls(a,fur)<40){
          count++;
          if(!b||falls(b,fur)>37)score++;
          else if(delta(a,b)>28)score+=.45;
        }
      }
      if(count>=7&&score>=6 && score+row.v*1.5>best){edge=row;best=score+row.v*1.5;}
    }
    if(edge&&edge.v>depth*.66){depth=edge.v;lastX=edge.x;closed=true;}
    const kind=depth>=1.10&&closed?'full':depth>=.32?'chest':'head';
    const length=clamp(depth||room,.06,4.4);
    const shoulder=trace[Math.min(2,trace.length-1)]?.x??cx;
    const base=cy+Math.min(.10,length*.17)*size;
    const shoulders={
      shoulderL:point(shoulder-.245*size,base),
      shoulderR:point(shoulder+.245*size,base)
    };
    // The two feet may touch the floor at different heights. Look for a local
    // end of the fur run under each side and keep the sample just inside it.
    function toe(x,y){
      let best=0,out=point(x,y);
      for(let i=-4;i<=4;i++)for(let j=-4;j<=4;j++){
        const u=x+size*i*.032,v=y+size*j*.030;
        let quality=0;
        for(let k=-2;k<=2;k++){
          const xx=u+size*k*.032;
          const coat=patch(xx,v-.035*size,r);
          if(!coat || falls(coat,fur)>40){quality-=1;continue;}
          const floor=patch(xx,v+.12*size,r);
          if(floor && falls(floor,fur)>38 && delta(coat,floor)>29)quality+=1;
        }
        const score=quality-Math.abs(i)*.41-Math.abs(j)*.21;
        if(score>best && quality>=3){
          best=score;
          out=point(u,v-.012*size);
        }
      }
      return out;
    }
    function guides(mode) {
      const whole=mode==='full';
      const bottom=cy+Math.min(room*.975,whole?(depth>1?length-.095:room*.9):Math.min(.78,length*.88))*size;
      const mid=whole?lerp(shoulder,lastX,.46):(trace.find(row=>row.y>=bottom)?.x??shoulder);
      const half=whole?.143:.224;
      const foot=(sign)=>whole&&closed?toe(mid+sign*half*size,bottom):point(mid+sign*half*size,bottom);
      return {...shoulders,pawL:foot(-1),pawR:foot(1)};
    }
    return {kind,guides,room,depth};
  }

  // Shoulder and paw dots refer to the centre lines of the two legs. The chest
  // excludes the gap between the paws. Body, forelegs and tail have different UVs.
  function generate(image,guide,kind) {
    if(kind==='head')return null;
    const {w,h,at,patch}=source(image),p=coord(guide,w,h);
    const sl=p('shoulderL'),sr=p('shoulderR'),pl=p('pawL'),pr=p('pawR');
    const width=dist(sl,sr),base=dist(pl,pr),size=dist(p('cheekL'),p('cheekR'));
    const full=kind==='full',top=mix(sl,sr,.5),end=mix(pl,pr,.5);
    const area=(a,b,c)=>(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
    if (width<5||base<4||dist(top,end)<Math.max(8,size*(full?.45:.10))||
        Math.min(area(sl,sr,pl),area(sl,sr,pr),area(pl,pr,sl)*-1,area(pl,pr,sr)*-1)<width*2)
      return null;
    const refs=[];
    for(const pair of [[sl,pl],[sr,pr],[top,end]]){
      for(const t of [.05,.20,.40,.64,.82,.96]) {
        const [x,y]=mix(...pair,t),color=patch(x,y,Math.max(1,width*.018));
        if(color)refs.push(color);
      }
    }
    if(refs.length<13)return null;
    const baseColor=median(refs);
    const side=mix(refs[1],refs[7],.5);
    const shade=(rgb,k)=>rgb.map(c=>c*k);
    const sample=([x,y],fallback)=>{
      const ix=Math.floor(x),iy=Math.floor(y);
      const a=at(ix,iy),b=at(ix+1,iy),c=at(ix,iy+1),d=at(ix+1,iy+1);
      if(!a||!b||!c||!d)return fallback;
      const col=mix(mix(a,b,x-ix),mix(c,d,x-ix),y-iy);
      // A brightly coloured cushion or a blank ground should not paint the paws.
      if(refs.every(ref=>delta(ref,col)>56))return mix(fallback,col,.13);
      return col;
    };
    const maps={};
    function texture(key,w,h,fn) {
      const c=canvas(w,h),ctx=c.getContext('2d'),pixels=ctx.createImageData(w,h);
      for(let y=0,i=0;y<h;y++)for(let x=0;x<w;x++,i+=4){
        const rgb=fn((x+.5)/w,(y+.5)/h);
        pixels.data[i]=rgb[0];pixels.data[i+1]=rgb[1];pixels.data[i+2]=rgb[2];pixels.data[i+3]=255;
      }
      ctx.putImageData(pixels,0,0);maps[key]=c;
    }
    const chestDepth=full?clamp(width/dist(top,end)*1.36,.33,.68):1;
    function chest(u,t) {
      const v=t*chestDepth;
      return sample(mix(mix(sl,pl,v),mix(sr,pr,v),u),baseColor);
    }
    texture('body',232,240,(x,y)=>{
      const u=(x-.5)*1.55,v=unit((y-.245)*1.245);
      const k=Math.min(1,Math.abs(u)*1.35);
      const fur=chest(.50+Math.tanh(1.72*u)*.52,.025+v*.945);
      return shade(fur,1.045-.19*k*k-.10*Math.exp(-((v-.105)**2)/.017)-.07*v**4);
    });
    // Follow a bent foreleg with a regularised path rather than stretching a
    // straight shoulder-to-paw cut across the background. Endpoints stay fixed.
    function track(a,b,sign){
      const steps=46,all=[],history=[],shift=[];
      const across=Math.max(1,width);
      const offset=(c,i)=>[c[0]+i*.026*(sr[0]-sl[0]),c[1]+i*.026*(sr[1]-sl[1])];
      const known=[.02,.15,.30,.42,.98].map(t=>patch(...mix(a,b,t),across*.025)).filter(Boolean);
      if(!known.length||!full)return v=>mix(a,b,v);
      const distance=(c,group)=>group.reduce((d,item)=>Math.min(d,delta(c,item)),160);
      for(let j=0;j<=steps;j++){
        const v=j/steps,center=mix(a,b,v),costs=[],prev=[];
        const outside=[10,14,18,22].map(i=>patch(...offset(center,i*sign),across*.03)).filter(Boolean);
        for(let n=0;n<=20;n++){
          const i=n-10;
          let score=.15*i*i;
          if(j===0||j===steps)score+=i*i*25;
          for(const t of [-2.6,0,2.6]){
            const c=patch(...offset(center,i+t),Math.max(1,across*.019));
            if(!c){score+=60;continue;}
            const df=distance(c,known);
            const dbg=distance(c,outside);
            score+=Math.min(12,df*.20)+Math.min(38,Math.max(0,df-dbg-7)*1.35);
          }
          let best=Infinity,back=10;
          if(j)for(let k=Math.max(0,n-2);k<=Math.min(20,n+2);k++){
            const total=all[j-1][k]+(k-n)**2*1.65;
            if(total<best){best=total;back=k;}
          }
          costs.push(score+(j?best:0));prev.push(back);
        }
        all.push(costs);history.push(prev);
      }
      let n=10;
      for(let j=steps;j>=0;j--){shift[j]=n-10;n=history[j][n];}
      const smooth=shift.map((val,j)=>j===0||j===steps?0:(shift[j-1]+2*val+shift[j+1])*.25);
      return v=>{
        const index=Math.min(steps-1,Math.floor(v*steps));
        return offset(mix(a,b,v),lerp(smooth[index],smooth[index+1],v*steps-index));
      };
    }
    const pathL=track(sl,pl,-1), pathR=track(sr,pr,1);
    function leg(sign,x,y){
      const v=unit((1.30*x+.015)*.87),u=(y-.5)*sign;
      const center=(sign<0?pathL:pathR)(v),perp=mix([sr[0]-sl[0],sr[1]-sl[1]],[pr[0]-pl[0],pr[1]-pl[1]],v);
      const scale=width/Math.max(1,Math.hypot(...perp));
      const span=.33-.14*v;
      const atLeg=[center[0]+u*perp[0]*scale*span,center[1]+u*perp[1]*scale*span];
      let col=full?sample(atLeg,side):chest(sign<0?.15+u*.24:.85+u*.24,.075+v*.84);
      if(full) {
        // Near a bent wrist the ground can enter one edge of the sampling
        // strip. Prefer the leg centre if that edge has a different colour.
        const mid=sample(center,side);
        const excess=delta(col,mid);
        if(excess>35&&Math.abs(u)>.13)col=mix(col,mid,unit((excess-35)/20));
      }
      // Use the adjacent chest fur at the shoulder and blend down the arm.
      // Both textures are still carried by the native moving limb.
      let f=unit((v-.035)/.30);
      f=f*f*(3-2*f);
      const root=chest(.5+sign*.16+u*.22,.36+v*.49);
      return shade(mix(root,col,f),1.055-.51*u*u-.065*v**8);
    }
    for(const [key,dir] of [['leftArm',-1],['rightArm',1]]) {
      texture(key,192,60,(x,y)=>leg(dir,x,y));
      texture(dir<0?'leftHindPaw':'rightHindPaw',64,64,(x,y)=>leg(dir,.71+.11*y,.14+.72*x));
      const ctx=maps[dir<0?'leftHindPaw':'rightHindPaw'].getContext('2d');
      ctx.fillStyle=gray(baseColor)>100?'#eb9698':'#ba8185';
      for(const [x,y,rx,ry] of [[32,40,9,7],[20,26,4,4],[32,22,4,4],[44,26,4,4]]){
        ctx.beginPath();ctx.ellipse(x,y,rx,ry,0,0,2*Math.PI);ctx.fill();
      }
    }
    texture('hindLeg',168,48,(x,y)=>leg(1,x,y));
    texture('tail',196,44,(x,y)=>{
      const v=unit(x*1.24-.1);
      const fur=chest(.74+y*.21,.05+.94*v);
      return shade(mix(fur,side,.27),1.01-.48*(y-.45)**2-.16*v**5);
    });
    const hex=c=>'#'+c.map(x=>clamp(Math.round(x),0,255).toString(16).padStart(2,'0')).join('').toUpperCase();
    const palette={body:hex(baseColor),bodyShade:hex(shade(baseColor,.83)),legs:hex(side),
      paws:hex(leg(-1,.8,.5)),hindPaw:hex(leg(1,.8,.5)),hindLeg:hex(side),
      tail:hex(side),tailTip:hex(shade(side,.81)),crease:gray(baseColor)<58?'#FFF6EB32':'#321D123C'};
    return {maps,palette};
  }
  global.KuroPhotoBody={estimate,generate,refinePortrait};
})(window);
