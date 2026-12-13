/* Local portrait registration. Coordinates for geometry are in square pixels,
   never normalised separately in X and Y for angle or distance calculations. */
window.KuroMultiView=(()=>{
  'use strict';
  const clamp=(x,l,h)=>Math.max(l,Math.min(h,x));
  const length=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y);
  function dot(ctx,p,color,r=10){
    ctx.beginPath();ctx.arc(p.x,p.y,r,0,Math.PI*2);
    ctx.fillStyle=color;ctx.fill();ctx.strokeStyle='white';ctx.lineWidth=3;ctx.stroke();
  }
  function raster(image,w,h){
    const cv=document.createElement('canvas');cv.width=w;cv.height=h;
    const c=cv.getContext('2d',{willReadFrequently:true});
    c.drawImage(image,0,0,w,h);
    const rgba=c.getImageData(0,0,w,h).data;
    function sample(x,y){
      if(x<0||x>w-1||y<0||y>h-1)return [0,0,0,0];
      const a=4*(Math.round(y)*w+Math.round(x));
      return [rgba[a],rgba[a+1],rgba[a+2],rgba[a+3]];
    }
    return {w,h,sample};
  }
  const median=a=>a.slice().sort((x,y)=>x-y)[a.length>>1];
  const delta=(a,b)=>Math.max(Math.abs(a[3]-b[3]),(Math.abs(a[0]-b[0])+Math.abs(a[1]-b[1])+Math.abs(a[2]-b[2]))/3);
  // Search across the expected silhouette, favouring the outside edge over
  // internal tabby markings. Out-of-image pixels are never used as fur.
  function contour(at,expected,radius){
    let best=expected,high=0;
    for(let i=-15;i<=15;i++){
      const t=expected+radius*i/15;
      const a=at(t-radius*.13),b=at(t+radius*.13);
      if(a[3]<180)continue;
      const score=(delta(a,b)+.55*delta(at(t-radius*.25),at(t+radius*.25)))*(1-.77*(i/15)**2);
      if(score>high){best=t;high=score;}
    }
    return high>=22 ? best:expected;
  }
  // Register a synthetic view of the actual primary, not an average cat.
  // Search a small luminance pyramid, then refine scale, roll and translation.
  // Correlation is invariant to a uniform exposure/contrast difference.
  function matchPose(img,w,h,base,fit,dir){
    const target=window.KuroPhotoHead.reference(base,fit,-dir);
    const iw=target.image.width,ih=target.image.height;
    const tw=96,th=Math.max(4,Math.round(ih*tw/iw));
    const small=raster(target.image,tw,th);
    const factor=Math.min(1,144/Math.max(w,h));
    const sw=Math.round(w*factor),sh=Math.round(h*factor);
    if(Math.min(sw,sh)<32)return null;
    const scan=raster(img,sw,sh);
    const gray=new Float32Array(sw*sh);
    const luma=c=>c[0]*.30+c[1]*.59+c[2]*.11;
    for(let i=0;i<gray.length;i++)gray[i]=luma(scan.sample(i%sw,Math.floor(i/sw)));
    function features(step){
      const pts=[];let avg=0,energy=0;
      for(let y=1;y<th-1;y+=step)for(let x=1;x<tw-1;x+=step){
        const p=small.sample(x,y);
        if(p[3]<240)continue;
        const a=luma(p);
        avg+=a;pts.push([(x+.5-tw/2)/tw,(y+.5-th/2)/tw,a]);
      }
      avg/=pts.length;
      for(const p of pts){p[2]-=avg;energy+=p[2]**2;}
      if(energy<pts.length*44||pts.length<32)return [];
      const std=Math.sqrt(energy);
      for(const p of pts)p[2]/=std;
      return pts;
    }
    let points=features(6);
    if(!points.length)return null;
    const scores=[];
    function test(x,y,size,angle){
      const c=size*Math.cos(angle),s=size*Math.sin(angle);
      let sum=0,sq=0,ab=0;
      for(let i=0;i<points.length;i++){
        const p=points[i],u=Math.floor(x+c*p[0]-s*p[1]),v=Math.floor(y+c*p[1]+s*p[0]);
        if(u<0||u>=sw||v<0||v>=sh)return;
        const a=gray[v*sw+u];
        sum+=a;sq+=a*a;ab+=p[2]*a;
      }
      const energy=sq-sum*sum/points.length;
      if(energy<36*points.length)return;
      const score=ab/Math.sqrt(energy);
      if(scores.length>=10&&score<=scores[9].score)return;
      scores.push({x,y,size,angle,score});scores.sort((a,b)=>b.score-a.score);scores.length=Math.min(scores.length,10);
    }
    const max=Math.min(sw*1.31,sh*iw/ih*1.13);
    for(let size=max;size>=Math.max(27,max*.26);size*=.85){
      const gap=Math.max(2,size*.044);
      for(let x=sw/2%gap;x<sw;x+=gap)for(let y=sh/2%gap;y<sh;y+=gap)
        for(let a=-2;a<=2;a++)test(x,y,size,a*.18);
    }
    for(const step of [.026,.012,.005]){
      points=features(step>.02?4:3);
      if(!points.length)return null;
      const old=scores.splice(0);
      for(const m of old){
        const gap=m.size*step;
        for(let i=-1;i<=1;i++)for(let j=-1;j<=1;j++)for(let k=-1;k<=1;k++)for(let n=-1;n<=1;n++)
          test(m.x+i*gap,m.y+j*gap,m.size+k*gap*2,m.angle+n*step*2.7);
      }
    }
    const best=scores[0];
    if(!best||best.score<.49)return null;
    const c=Math.cos(best.angle),s=Math.sin(best.angle),scale=best.size/(iw*factor);
    function toSource(p){
      const x=p.x-iw/2,y=p.y-ih/2;
      return {x:best.x/factor+scale*(x*c-y*s),y:best.y/factor+scale*(x*s+y*c)};
    }
    const eye=toSource(target.eye),nose=toSource(target.nose);
    const at=(t,v)=>scan.sample((eye.x+t*c*dir-s*v)*factor,(eye.y+t*s*dir+c*v)*factor);
    const expected=Math.abs(target.rim-target.eye.x)*scale;
    const reach=median([-2,-1,0,1,2].map(j=>contour(t=>at(t,j*.05*expected),expected,.26*expected)));
    const rim={x:eye.x+reach*c*dir,y:eye.y+reach*s*dir};
    return {points:[eye,nose,rim],weak:best.score<.59,score:best.score};
  }
  function prepare(img,b,base,fit,slot,registered){
    const back=slot===2,dir=slot===0?1:-1;
    const w=Math.max(2,Math.round(b.w)),h=Math.max(2,Math.round(b.h));
    const src=raster(img,w,h);
    const toImage=p=>({x:clamp(p.x*w,0,w-1),y:clamp(p.y*h,0,h-1)});
    const fw=base.naturalWidth||base.width,fh=base.naturalHeight||base.height;
    const ref=raster(base,fw,fh),eyes=fit.eyes||[.3,.46,.7,.46];
    const lx=eyes[0]*fw,rx=eyes[2]*fw,ey=(eyes[1]+eyes[3])*.5*fh;
    const gap=clamp((rx-lx)/fw,.24,.62);
    const frontOffset=(fit.noseX*fw-(rx+lx)/2)/(fw*gap);
    // Measure the real alpha contour of the primary, including asymmetric jowls.
    function rowBoundary(y,direction){
      for(let i=0;i<fw*.49;i++){
        const x=direction>0?fw-1-i:i;
        if(ref.sample(x,y)[3]>210)return x;
      }
      return direction>0?fw-1:0;
    }
    let points,weak=false,turn=0;
    const match=registered||!back&&matchPose(img,w,h,base,fit,dir);
    if(match){
      points=match.points;weak=match.weak;turn=.4;
    }else if(back){
      const width=Math.min(w,h*fw/fh),cy=h*.49,cx=w/2;
      const edge=d=>median([-2,-1,0,1,2].map(j=>contour(t=>src.sample(cx+d*t,cy+j*.04*width),width*.405,width*.17)));
      const left=cx-edge(-1),right=cx+edge(1);
      points=[{x:left,y:cy},{x:right,y:cy},{x:cx,y:Math.min(h-1,cy+width*.36)}];
    }else{
      const detection=window.KuroPhotoFit.detect(img);
      weak=!detection?.frame;
      const g=window.KuroPhotoFit.guides(detection||{x:.1,y:.07,w:.8,h:.9});
      const l=toImage(g.eyeL),r=toImage(g.eyeR),n=toImage(g.nose),e=dir>0?r:l;
      const dist=Math.max(length(l,r),6),ux=(r.x-l.x)/dist,uy=(r.y-l.y)/dist;
      const offset=((n.x-(l.x+r.x)*.5)*ux+(n.y-(l.y+r.y)*.5)*uy)/dist;
      // Eye line removes camera roll. Residual nose displacement estimates
      // yaw relative to the PRIMARY nose, not to an assumed symmetric animal.
      const yaw=Math.atan((frontOffset-offset)*dir*2.85);
      weak ||= yaw<.13||dist<.09*Math.min(w,h);
      turn=weak?.61:clamp(yaw,.30,1.17);
      const scale=Math.min(dist/gap/Math.cos(turn),Math.max(w,h)*1.14);
      const orbit=Math.asin(gap);
      const predicted=scale*.5*(1-Math.sin(orbit-turn));
      const room=Math.min(Math.abs((dir>0?w-e.x:e.x)/(ux||1)),Math.abs((dir*uy>0?h-e.y:e.y)/(uy||.001)));
      const expected=Math.max(6,Math.min(predicted,room*.86));
      function line(x,y){return src.sample(e.x+dir*x*ux-uy*y,e.y+dir*x*uy+ux*y);}
      const rim=median([-2,-1,0,1,2].map(j=>contour(t=>line(t,j*scale*.028),expected,.32*expected)));
      points=[e,n,{x:e.x+dir*ux*rim,y:e.y+dir*uy*rim}];
    }
    points.forEach(p=>{p.x=clamp(p.x,0,w-1);p.y=clamp(p.y,0,h-1);});
    function solve(){
      const [a,n,p]=points,end=back?n:p;
      const width=length(a,end);
      if(width<12||(!back&&(p.x-a.x)*dir<=0)||(back&&n.x<=a.x))return null;
      const dx=(end.x-a.x)/width,dy=(end.y-a.y)/width,d=back?1:dir;
      const at=(x,y)=>src.sample(a.x+dx*x-d*dy*y,a.y+dy*x+d*dx*y);
      const chin=d*((p.y-a.y)*dx-(p.x-a.x)*dy);
      const down=d*((n.y-a.y)*dx-(n.x-a.x)*dy);
      if(back?chin<8:down<3)return null;
      const baseEye=dir>0?rx:lx;
      // Jointly fit the portrait scale and side camera from the near eye,
      // nose and lateral rim. Restrict a weakly observed depth with a prior.
      let theta=turn,scale=width;
      if(!back){
        const noseRun=((a.x-n.x)*dx+(a.y-n.y)*dy);
        const noseDepth=clamp(.13+(fit.snout??.35)*.09,.10,.24);
        const eyeToNose=clamp(dir*(baseEye/fw-fit.noseX),.1,.35);
        const drop=clamp((fit.noseY*fh-ey)/fw,.08,.34);
        let lowest=Infinity;
        for(let deg=15;deg<=76;deg++){
          const t=deg*Math.PI/180;
          const reach=.5*(1-Math.sin(Math.asin(gap)-t));
          const run=eyeToNose*Math.cos(t)+noseDepth*Math.sin(t);
          const size=(width*reach+down*drop+noseRun*run)/(reach*reach+drop*drop+run*run);
          const err=((width-size*reach)**2+(down-size*drop)**2+(noseRun-size*run)**2)/width**2+.075*(turn-t)**2;
          if(err<lowest){lowest=err;theta=t;scale=size;}
        }
      }
      if(!back && (width<.17*scale||down>.60*scale))return null;
      const yScale=back?clamp(chin/.40,width*.72,width*1.32):scale*fh/fw;
      const eyeY=back?fh*.49:ey;
      const rows=[];
      for(let v=0;v<96;v++){
        const offset=(v/95*.72-.245),y=ey+offset*fh;
        const sy=(y-eyeY)/fh*yScale;
        const edge=rowBoundary(y,dir), eyeEdge=rowBoundary(ey,dir);
        const ratio=clamp(1+dir*(edge-eyeEdge)*2/fw,.55,1.13);
        const expected=back?width*ratio:width+.5*scale*(ratio-1);
        const found=contour(t=>at(t,sy),Math.max(width*.6,expected),width*.19);
        const opposite=back?contour(t=>at(t,sy),width-expected,width*.19):0;
        rows.push({sy,edge,found,expected,opposite});
      }
      const sample=new Uint8ClampedArray(64*96*4),depth=[],bias=[0,0,0];
      let count=0,solid=0;
      const near=(i,key)=>{
        const values=Array.from({length:9},(_,j)=>rows[clamp(i+j-4,0,95)][key]).sort((a,b)=>a-b);
        return values.slice(2,7).reduce((sum,v)=>sum+v,0)/5;
      };
      for(let y=0;y<96;y++){
        const {sy,edge,expected}=rows[y];
        const rim=near(y,'found'),left=back?near(y,'opposite'):0;
        const range=Math.max(1,rim-left);
        // Elliptical section under orthographic projection:
        // r_camera^2 = r_front^2 cos^2(theta) + r_depth^2 sin^2(theta).
        const radius=Math.max(.25*scale,.5*scale+expected-width);
        const observed=clamp(1+(rim-expected)/radius,.72,1.3);
        const sin2=Math.sin(theta)**2;
        const z=back?range/width:Math.sqrt(Math.max(.25,1+(observed*observed-1)/Math.max(.16,sin2)));
        depth.push(1+clamp(z-1,-.28,.28)*(back?.50:clamp(sin2*1.8,.35,.95)));
        for(let x=0;x<64;x++){
          const u=x/63;
          // Unwrap visible near-side arc into the primary head's UV frame.
          // Stop before the measured silhouette. No mirrored second eye.
          const phi=u<.68?Math.asin(1-.35*(1-u/.68)):Math.PI/2+.41*(u-.68)/.32;
          const orbit=Math.sin(Math.asin(gap)-theta);
          const projected=(Math.sin(Math.min(Math.PI/2,phi-theta))-orbit)/(1-orbit);
          // Preserve sampling distance at the grazing angle. Clamping an
          // entire interval to one edge pixel would draw horizontal streaks.
          const start=Math.min(.48*rim,Math.max(.14*scale,.25*rim));
          const fraction=clamp((projected-start/rim)/(1-start/rim),0,1);
          const sx=back?left+range*(.055+.89*u):start+(.933*rim-start)*(.58*u+.42*fraction);
          const col=at(sx,sy),i=(64*y+x)*4;
          if(sx<left||sx>rim||col[3]<180)continue;
          sample.set(col,i);solid++;
          if(x<7&&y>=20&&y<72){
            const baseColor=ref.sample(edge-dir*.138*fw,ey+(y/95*.72-.245)*fh);
            if(baseColor[3]>225){for(let c=0;c<3;c++)bias[c]+=baseColor[c]-col[c];count++;}
          }
        }
      }
      if(solid<1800)return null;
      // The rim is oblique when the side camera is shallow. Fade the
      // unobserved section into the original instead of cloning the edge.
      if(!back)for(let i=0;i<sample.length;i+=4){
        const u=((i/4)%64)/63;
        const coverage=clamp(.55+theta*.58,.74,1);
        sample[i+3]*=clamp((coverage+.13-u)/.19,0,1);
      }
      // Feather a bounded exposure correction toward the primary at the seam.
      if(count&&!back)for(let i=0;i<sample.length;i+=4){
        const w=1-.78*((i/4)%64)/63;
        for(let k=0;k<3;k++)sample[i+k]+=clamp(bias[k]/count,-29,29)*w;
      }
      const profile=Array.from({length:16},(_,i)=>{
        const center=Math.round(i*95/15);
        const avg=Array.from({length:11},(_,k)=>depth[clamp(center+k-5,0,95)]).reduce((a,b)=>a+b)/11;
        return Math.round(1000*avg)/1000;
      });
      return {sample,profile,theta,weak};
    }
    return {points,w,h,solve,weak};
  }
  // Keep the order independent of file names. Bail out if the views
  // are indistinguishable, reversed with low confidence or from one side.
  function classify(img,base,fit){
    const s=Math.min(720/img.naturalWidth,456/img.naturalHeight);
    const w=Math.round(s*img.naturalWidth),h=Math.round(s*img.naturalHeight);
    if(Math.min(w,h)<32)return null;
    const poses=[1,-1].map(d=>matchPose(img,w,h,base,fit,d));
    const [l,r]=poses.map(p=>p?.score??0);
    const slot=l>r?0:1;
    if(!poses[slot]||poses[slot].weak||Math.abs(l-r)<.04)return null;
    const result=prepare(img,{w,h},base,fit,slot,poses[slot]).solve();
    if(!result)return null;
    return {slot,profile:result.profile,data:btoa(String.fromCharCode(...result.sample))};
  }
  return {prepare,dot,classify};
})();
