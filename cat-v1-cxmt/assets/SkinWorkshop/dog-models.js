// Offline Windows preview and gallery. PotePup 0.2.0 gallery and DIY recipes,
// © 2026 chanke17 and PotePup Contributors, MIT (../DogArt/LICENSE).
(() => {
"use strict";
const {clone,canvas,decode,pieces}=DogIO;
const looks={
  "gs_saddle": {
    "palette": {
      "legPrimary": "#E3AE74",
      "legShade": "#C99259",
      "ink": "#38261B",
      "nose": "#18120F"
    },
    "enabled": true,
    "muzzle": {
      "style": "soft_mask",
      "color": "#231C19",
      "bridgeColor": "#4A3C35",
      "opacity": 0.96,
      "rx": 34,
      "ry": 25,
      "offsetX": 1,
      "offsetY": 1,
      "feather": 0.38,
      "parallax": 1.22,
      "syncLipCover": true
    },
    "brows": {
      "style": "pip_dots",
      "color": "#E8B474",
      "size": 1.05,
      "offsetX": 0,
      "offsetY": 0,
      "opacity": 0.94
    },
    "cheeks": {
      "style": "none",
      "color": "#F29B9B",
      "size": 1,
      "opacity": 0.5
    },
    "eyes": {
      "leftColor": "#2B1A10",
      "rightColor": "#2B1A10"
    },
    "pawSocks": {
      "enabled": true,
      "color": "#2B2320",
      "length": 0.24
    },
    "furZones": {
      "crown": {
        "enabled": true,
        "color": "#362C27",
        "strength": 0.86
      },
      "faceBase": {
        "enabled": true,
        "color": "#E3AD72",
        "strength": 0.86
      },
      "backSaddle": {
        "enabled": true,
        "color": "#2B2320",
        "strength": 0.92,
        "depth": 0.56
      },
      "chestBelly": {
        "enabled": true,
        "color": "#E8B982",
        "strength": 0.84
      },
      "hindLeg": {
        "enabled": true,
        "color": "#E0AA6E",
        "strength": 0.86
      },
      "earsOuter": {
        "enabled": true,
        "color": "#2E2522",
        "strength": 0.9
      },
      "earsInner": {
        "enabled": true,
        "color": "#E6A988",
        "strength": 0.84
      },
      "tailBase": {
        "enabled": true,
        "color": "#2E2522",
        "strength": 0.9
      },
      "tailTip": {
        "enabled": true,
        "color": "#1E1816",
        "strength": 0.88,
        "ratio": 0.36
      }
    }
  },
  "shiba_socks": {
    "palette": {
      "legPrimary": "#E59856",
      "legShade": "#CC7E3F"
    },
    "enabled": true,
    "muzzle": {
      "style": "snout_patch",
      "color": "#FFFDF9",
      "bridgeColor": "#FFF5E8",
      "opacity": 0.95,
      "rx": 28,
      "ry": 22,
      "offsetX": 1,
      "offsetY": 5,
      "feather": 0.36,
      "parallax": 1.18,
      "syncLipCover": true
    },
    "brows": {
      "style": "pip_dots",
      "color": "#FFF9F0",
      "size": 1,
      "offsetX": 0,
      "offsetY": 0,
      "opacity": 0.94
    },
    "cheeks": {
      "style": "soft_blush",
      "color": "#F6A6A6",
      "size": 0.95,
      "opacity": 0.45
    },
    "eyes": {
      "leftColor": null,
      "rightColor": null
    },
    "pawSocks": {
      "enabled": true,
      "color": "#FFFDF9",
      "length": 0.38
    },
    "furZones": {
      "crown": {
        "enabled": true,
        "color": "#DF8B49",
        "strength": 0.82
      },
      "faceBase": {
        "enabled": true,
        "color": "#E59654",
        "strength": 0.8
      },
      "backSaddle": {
        "enabled": false,
        "color": "#332925",
        "strength": 0.9,
        "depth": 0.52
      },
      "chestBelly": {
        "enabled": true,
        "color": "#FFFDF8",
        "strength": 0.92
      },
      "hindLeg": {
        "enabled": true,
        "color": "#E49553",
        "strength": 0.78
      },
      "earsOuter": {
        "enabled": true,
        "color": "#D98240",
        "strength": 0.85
      },
      "earsInner": {
        "enabled": true,
        "color": "#FFF6EC",
        "strength": 0.85
      },
      "tailBase": {
        "enabled": true,
        "color": "#DF8B49",
        "strength": 0.84
      },
      "tailTip": {
        "enabled": true,
        "color": "#FFFDF9",
        "strength": 0.92,
        "ratio": 0.42
      }
    }
  },
  "ice_smoke": {
    "palette": {
      "legPrimary": "#9BA3B0",
      "legShade": "#7B8494"
    },
    "enabled": true,
    "muzzle": {
      "style": "bridge_mask",
      "color": "#F8FAFC",
      "bridgeColor": "#E2E8F0",
      "opacity": 0.84,
      "rx": 26,
      "ry": 20,
      "offsetX": 0,
      "offsetY": 4,
      "feather": 0.5,
      "parallax": 1.16,
      "syncLipCover": true
    },
    "brows": {
      "style": "arch_brows",
      "color": "#475569",
      "size": 0.95,
      "offsetX": 0,
      "offsetY": 0,
      "opacity": 0.88
    },
    "cheeks": {
      "style": "soft_blush",
      "color": "#F4A4B8",
      "size": 1,
      "opacity": 0.46
    },
    "eyes": {
      "leftColor": "#2EA8E6",
      "rightColor": "#D9821E"
    },
    "pawSocks": {
      "enabled": true,
      "color": "#F8FAFC",
      "length": 0.36
    },
    "furZones": {
      "crown": {
        "enabled": true,
        "color": "#525B68",
        "strength": 0.8
      },
      "faceBase": {
        "enabled": false,
        "color": "#E5B37A",
        "strength": 0.85
      },
      "backSaddle": {
        "enabled": true,
        "color": "#48515E",
        "strength": 0.85,
        "depth": 0.48
      },
      "chestBelly": {
        "enabled": true,
        "color": "#F8FAFC",
        "strength": 0.86
      },
      "hindLeg": {
        "enabled": false,
        "color": "#E4B278",
        "strength": 0.85
      },
      "earsOuter": {
        "enabled": true,
        "color": "#3E4652",
        "strength": 0.88
      },
      "earsInner": {
        "enabled": true,
        "color": "#F3C7CE",
        "strength": 0.8
      },
      "tailBase": {
        "enabled": true,
        "color": "#525B68",
        "strength": 0.84
      },
      "tailTip": {
        "enabled": true,
        "color": "#F8FAFC",
        "strength": 0.92,
        "ratio": 0.44
      }
    }
  }
};
const gallery=[
    [0,"caramel_pup","焦糖奶茶修勾","Caramel Milk-Tea Pup","#D68C4E",["#F0C594","#E0A86F","#C6864E","#FCE6CA","#EFC595","#D9A06B","#E4A478"]],
    [1,"mocha_cloud","奶油摩卡云朵","Mocha Cloud Pup","#D8B99B",["#FBF0E2","#EEDAC4","#DCC0A3","#FDF4E9","#F9ECDC","#E6CEB4",null,"#FDF4E9"]],
    [2,"cinnamon_fox","肉桂雪霜犬","Cinnamon Frost Pup","#C27550",["#B87252","#CE8B69","#935339","#FEF9F4","#FEF9F4","#EBE0D6",null,"#FEF9F4"]],
    [5,"amber_k9_shepherd","铁包金·琥珀德牧","Amber K9 German Shepherd","#8C4A1B",["#D98F4B","#C47A38","#261F1C","#F0C188","#D98F4B","#A86127","#E4B280"]]
];
const clamp=(v,lo=0,hi=1)=>Math.max(lo,Math.min(v,hi));
const rad=Math.PI/180;
const get=(obj,path)=>path.split(".").reduce((o,k)=>o?.[k],obj);
function set(obj,path,value) {
    const keys=path.split("."),last=keys.pop();
    const dest=keys.reduce((o,k)=>o[k]??={},obj);
    if(value===undefined)delete dest[last];else dest[last]=value;
}
const images=new Map();
async function image(src) {
    if(!src)return null;
    if(!images.has(src)) {
        if(images.size>=80)images.delete(images.keys().next().value);
        const task=decode(src);
        images.set(src,task);
        task.catch(()=>{if(images.get(src)===task)images.delete(src);});
    }
    return images.get(src);
}
async function textures(p) {
    const out={};
    await Promise.all(pieces.map(async k=>{out[k]=await image(p.parts[k]);}));
    return out;
}
function hex(rgb,shift=0) {
    return "#"+rgb.map(v=>clamp(Math.round(v+shift),0,255).toString(16).padStart(2,"0")).join("").toUpperCase();
}
async function sample(p) {
    const im=await image(p.parts.core);
    if(!im)return {};
    const w=im.width,h=im.height,c=canvas(w,h);
    c.drawImage(im,0,0);
    const avg=(x,y,r)=>{
        const u=clamp(Math.round(x*w/416)-r,0,w-1),v=clamp(Math.round(y*h/416)-r,0,h-1);
        const data=c.getImageData(u,v,2*r+1,2*r+1).data,rgb=[0,0,0];
        let count=0;
        for(let j=0;j<data.length;j+=4)if(data[j+3]>180) {
            for(let k=0;k<3;k++)rgb[k]+=data[j+k];
            count++;
        }
        return count?rgb.map(s=>s/count):null;
    };
    const s=p.anchors.nearShoulder,leg=avg(s.x,s.y+8,5),m=p.mouth;
    const lips=["l","m","r"].map(k=>avg(m[k+"x"],m[k+"y"]-(k==="m"?6:5),3)),result={};
    if(leg)Object.assign(result,{"palette.legPrimary":hex(leg),"palette.legShade":hex(leg,-18)});
    if(lips.every(Boolean))result["mouth.lipCoverColors"]=lips.map(rgb=>hex(rgb));
    return result;
}
function variant(i,r,g,b) {
    const light=(.299*r+.587*g+.114*b)/255;
    if(i<2) {
        const w=clamp((light-.24)/.25);
        return [r*(1-(i?.01:.04)*w),g*(1-(i?.06:.13)*w),b*(1-(i?.14:.25)*w)];
    }
    if(i===2) {
        const w=Math.max(r,g,b)-Math.min(r,g,b)>64?0:Math.sin(clamp((light-.23)/.63)*Math.PI);
        return [r*(1+.28*w),g*(1-.04*w),b*(1-.24*w)];
    }
    return [r*1.01,g*.99,b*.96];
}
async function derive(i) {
    const [parent,id,name,nameEn,badgeColor,colors]=gallery[i];
    const p=Object.assign(clone(SangouDogPacks[parent]),{id,name,nameEn,badgeColor});
    ["furPrimary","furSecondary","furShade","furHighlight","legPrimary","legShade","earInner","maskLight"]
        .forEach((k,j)=>{if(colors[j])p.palette[k]=colors[j];});
    if(i===3)p.irisColor=p.palette.irisColor=p.components.irisColor="#6E3714";
    for(const key of pieces) {
        const im=await image(p.parts[key]);if(!im)continue;
        const c=canvas(im.width,im.height);c.drawImage(im,0,0);
        const bitmap=c.getImageData(0,0,im.width,im.height),data=bitmap.data;
        for(let j=0;j<data.length;j+=4)if(data[j+3]>=8)data.set(variant(i,data[j],data[j+1],data[j+2]),j);
        c.putImageData(bitmap,0,0);
        p.parts[key]=c.canvas.toDataURL();
    }
    const lips=(await sample(p))["mouth.lipCoverColors"];
    if(lips)p.mouth.lipCoverColors=lips;
    return p;
}
async function templates() {
    return [...SangouDogPacks,...await Promise.all(gallery.map((_,i)=>derive(i)))];
}
function anchors(p) {
    const specs=[];
    function point(key,name,minX=0,maxX=416,minY=0,maxY=416) {
        const root="anchors."+key+".",a=p.anchors[key];
        if(!a)return;
        const head=/Eye|Ear|nose|muzzle/.test(key);
        specs.push({name,key,x:root+(a.cx!=null?"cx":"x"),y:root+(a.cx!=null?"cy":"y"),minX,maxX,minY,maxY,head,stage:key.endsWith("Stage")});
    }
    point("leftEye","左眼|Left eye");point("rightEye","右眼|Right eye");point(p.anchors.noseGeom?"noseGeom":"muzzleAnchor","鼻尖|Nose");
    for(const [key,name] of [["l","左嘴角|Left lip"],["m","嘴心|Mouth"],["r","右嘴角|Right lip"],["tonguePivot","舌根|Tongue"],["tip","嘴角末端|Tip"]]) {
        specs.push({key,name,x:"mouth."+key+(key.length===1?"x":"X"),y:"mouth."+key+(key.length===1?"y":"Y"),minX:0,minY:0,maxX:416,maxY:416,head:true});
    }
    point("leftEarPivot","左耳根|Left ear");point("rightEarPivot","右耳根|Right ear");
    point("tailPivot","尾根|Tail",-50,466,-50,466);point("neckPivot","颈部|Neck",40,380,20,320);
    point("nearShoulder","近肩|Near shoulder",40,400,80,416);point("farShoulder","远肩|Far shoulder",40,416,80,416);
    point("nearRestStage","近爪|Near paw",0,540,0,472);point("farRestStage","远爪|Far paw",0,540,0,472);
    point("bodyBase","座位|Seat",0,416,100,466);
    return specs;
}
function around(matrix,x,y,s=1,angle=0) {
    return matrix.translate(x,y).rotate(angle).scale(s).translate(-x,-y);
}
function transforms(p,o={}) {
    const a=p.anchors,base=a.bodyBase,neck=a.neckPivot,pr=p.proportions,off=pr.bodyOffset||{x:0,y:0};
    const stage=o.flip?new DOMMatrix().translate(540,0).scale(-1,1):new DOMMatrix();
    const body=around(stage.translate(18+off.x,6+off.y),base.x,base.y,pr.bodyScale);
    const head=around(body,neck.x,neck.y,pr.headScale,(o.turn||0)*p.physics.head.maxYawDeg*.25);
    return {body,head,stage};
}
function oval(c,x,y,rx,ry,color,angle=0) {
    c.beginPath();c.ellipse(x,y,Math.max(.1,rx),Math.max(.1,ry),angle*rad,0,2*Math.PI);
    c.fillStyle=color;c.fill();
}
function stroke(c,color,w) {
    c.strokeStyle=color;c.lineWidth=w;c.lineCap="round";c.lineJoin="round";c.stroke();
}
function block(c,x,y,w,h,r,color) {
    c.beginPath();c.roundRect(x,y,w,h,r);c.fillStyle=color;c.fill();
}
// Positions and keycap travel follow the Windows deck. A preview strike
// uses one physical contact for both the lit cap and the moving forepaw.
const caps=(()=>{
    const rows=[
        ["CTL","WIN","ALT","SPACE","ALT","WIN","Fn","CTL"],
        [..."⇧ZXCVBNM,./⇧"],
        ["CAP",..."ASDFGHJKL;'↵"],
        ["TAB",..."QWERTYUIOP[]","\\"],
        ["ESC",..."1234567890-=","BK"]
    ];
    return rows.flatMap((row,i)=>{
        let u=7.4;
        const unit=(197.2-1.85*(row.length-1))/15;
        return row.map((label,j)=>{
            const units=label==="SPACE"?6.25:label==="⇧"?(j?2.75:2.25):label==="↵"?2.25:
                label==="CAP"?1.75:label==="TAB"||label==="\\"?1.5:label==="BK"?2:i?1:1.25;
            const cell={label,u,v:6.9+i*16.09,w:unit*units};
            u+=cell.w+1.85;return cell;
        });
    });
})();
function plane(u,v,z) {
    return {x:238+.855364*u+.57*v,y:399.4-.518027*u+(.445-5.4/92)*v-z};
}
function strike(o) {
    if(o.button==="drag")return caps[8];
    if(o.hold)return caps[3];
    return o.press?caps[o.tick%2?28:23]:null;
}
// Keep the pointer and its contact point in the same stage as DogArtDeck.hpp.
function pointer(p,o) {
    const off=p.proportions.mouseOffset||{};
    const left=o.button==="left"||o.button==="drag",right=o.button==="right",middle=o.button==="middle";
    const x=459+(off.x||0)+clamp((o.mouseX||0)*1.4,-13,13);
    const y=286+(off.y||0)+clamp((o.mouseY||0)*1.4,-10,10);
    return {x,y,left,right,middle,paw:{x:x-5+(right?4:left?-4:0),y:y-10+(left||right||middle?3:0)}};
}
function keyboard(c,kb,o,p) {
    const cap=kb.keycaps;
    const hit=strike(o);
    function face(a,b,d,e,color,width){
        c.beginPath();c.moveTo(a.x,a.y);c.lineTo(b.x,b.y);c.lineTo(d.x,d.y);c.lineTo(e.x,e.y);
        c.closePath();c.fillStyle=color;c.fill();stroke(c,kb.case.border,width);
    }
    function slab(u,v,w,h,z,base,top,left,front,width,inset=false){
        const a=plane(u,v,base),b=plane(u,v+h,base),d=plane(u+w,v+h,base);
        const x=inset?1.24:0,t=inset?1.2:0,l=inset?1.55:0;
        const A=plane(u+x,v+t,z),B=plane(u+x,v+h-l,z),D=plane(u+w-x,v+h-l,z),E=plane(u+w-x,v+t,z);
        face(a,b,B,A,left,width);
        face(b,d,D,B,front,width);
        face(A,B,D,E,top,width);
    }
    const shade=colors=>Array.isArray(colors)?colors[1]||colors[0]:colors;
    c.save();c.lineJoin="round";
    slab(0,0,212,92,0,-15,shade(kb.case.top),shade(kb.case.wallLeft),shade(kb.case.wallFront),3.2);
    slab(5.8,5.3,200.4,81.4,.1,0,shade(kb.plate.fill),kb.case.border,kb.case.border,1);
    for(const cell of caps){
        const {label,u,v,w}=cell,lit=hit===cell,z=lit?2.2:6.55;
        const kind=label==="SPACE"?"space":label==="↵"||label==="ESC"?"accent":w>13?"mod":"alpha";
        const colors=cap[kind]||cap.alpha;
        slab(u,v,w,13.84,z,0,lit?colors.topLit:colors.top,lit?colors.wallLit:colors.leftWall,
            lit?colors.wallLit:colors.frontWall,.72,true);
        const center=plane(u+w/2,v+6.74,z+.15);
        c.save();c.translate(center.x,center.y);c.rotate(-.5446);c.scale(o.flip?-1:1,.76);
        c.fillStyle=lit?colors.legendLit:colors.legend;c.textAlign="center";c.textBaseline="middle";
        c.font="bold "+(label.length>=3?5:7.25)+"px Arial, sans-serif";c.fillText(label,0,0,w-2);
        c.restore();
    }
    c.restore();
    const m=kb.mouse,pt=pointer(p,o),aura=m.aura||kb.rgb?.glowColor||"#FFBB55";
    const blend=(colors,index)=>{
        if(!Array.isArray(colors))return colors;
        const grad=c.createLinearGradient(-20,-12,18,7);
        grad.addColorStop(0,colors[0]);grad.addColorStop(1,colors[index]||colors[0]);return grad;
    };
    c.save();c.translate(pt.x,pt.y+(pt.left||pt.right?1.2:0));c.rotate(.66);
    oval(c,0,0,30,15.4,blend(m.skirt,2));stroke(c,m.border,2.9);
    oval(c,-6,-8,29,16,blend(m.top,3));stroke(c,m.border,2.55);c.clip();
    if(pt.left||pt.right){c.fillStyle=aura;c.fillRect(-1,pt.left?-27:-8,27,pt.left?19:20);}
    c.beginPath();c.moveTo(0,-26);c.bezierCurveTo(-3.33,-14.67,-3.33,-2.67,0,10);
    c.moveTo(-2,-8);c.lineTo(24,-8);stroke(c,m.border,1.6);
    const wheelY=pt.middle?-8:-9;
    oval(c,10,wheelY,8.35,4.45,m.border);
    oval(c,10,wheelY,6.85,2.95,pt.middle?aura:Array.isArray(m.wheel)?m.wheel[1]:m.wheel);
    c.restore();
}
function limb(c,p,near,m,o) {
    const a=p.anchors,s=a[near?"nearShoulder":"farShoulder"],pad=a[near?"nearRestStage":"farRestStage"];
    const hit=strike(o),press=hit&&near===(hit.u<95||hit.label==="SPACE");
    const contact=press?plane(hit.u+hit.w*.5,hit.v+6.92,2.95):!near&&o.mouse?pointer(p,o).paw:pad;
    const arm=m.body.transformPoint(s),toe=m.stage.transformPoint(contact);
    const pr=p.proportions,scale=Math.sqrt(Math.abs(m.body.a*m.body.d)),w=(near?1:.85)*pr.pawWidthScale*scale;
    const x=arm.x,y=arm.y,X=toe.x,Y=toe.y-6+(press?3:-1),f=o.flip?-1:1;
    const r=(near?22:17)*w*(pr.legStrokeScale||1),h=13*w;
    const l=p.palette.legPrimary,d=p.palette.legShade;
    c.save();
    if(near) {
        c.beginPath();
        c.moveTo(x-85,y-4);
        c.quadraticCurveTo(x-25,y+17,x-13,y+9);
        c.quadraticCurveTo(x-7,y+23,x+5,y+13);
        c.quadraticCurveTo(x+10,y+20,x+16,y+10);
        c.lineTo(x+85,y-5);c.lineTo(900,y-5);c.lineTo(900,750);c.lineTo(-100,750);c.lineTo(-100,y-5);
        c.clip();
    }
    c.beginPath();c.moveTo(x-r*f,y);
    c.bezierCurveTo(x-r*f,y+25,X-(r+23*w)*f,Y-14*w,X-19*w*f,Y);
    c.bezierCurveTo(X-17*w*f,Y+h,X+20*w*f,Y+h,X+21*w*f,Y);
    c.bezierCurveTo(X+21*w*f,Y-h*1.6,X+8*w*f,Y-h,X+2*w*f,Y-h*1.65);
    c.bezierCurveTo(X-4*w*f,Y-h*2,x+r*f,y+25,x+r*f,y-4);
    const g=c.createLinearGradient(x-r*f,y,x+r*f,y);g.addColorStop(0,d);g.addColorStop(.6,l);g.addColorStop(1,l);
    c.fillStyle=near?g:d;c.fill();
    const shared=p.diyZones?.pawSocks,sock=near&&p._studioSock||shared;
    if(p.diyZones?.enabled!==false&&shared?.enabled) {
        const f=clamp(1-(sock.length??.34)),grad=c.createLinearGradient(x,y,X,Y);
        grad.addColorStop(f,"transparent");grad.addColorStop(clamp(f+.1),sock.color||"#FFFDF9");
        c.fillStyle=grad;c.fill();
    }
    stroke(c,p.palette.ink,2*w);
    for(const n of [0,9]) {
        c.beginPath();c.moveTo(X+n*f*w,Y+8*w);c.quadraticCurveTo(X+(n+3)*f*w,Y+5*w,X+(n+1)*f*w,Y+2*w);stroke(c,d,1.5*w);
    }
    c.restore();
}
function place(c,im,pl,root,angle) {
    if(!im||!pl||!root)return;
    c.save();c.translate(root.x,root.y);c.rotate(angle*rad);c.translate(-root.x,-root.y);
    c.translate(pl.cx,pl.cy);c.rotate((pl.rotDeg||0)*rad);
    c.drawImage(im,pl.x-pl.cx,pl.y-pl.cy,pl.w,pl.h);
    c.restore();
}
// Same opening, pupil travel and color precedence as DogArtMotion.hpp.
function drawEye(c,p,o,side,d){
    const e=p.anchors[side+"Eye"],ink=p.palette.eyeFill;
    const almond=p.eyeStyle==="almond",whale=p.eyeStyle==="almond_whale",bean=!almond&&!whale;
    const custom=d.eyes?.[side+"Color"];
    const iris=custom||(almond?p.irisColor||p.palette.irisColor||"#A6581E":ink);
    const gx=clamp((o.turn||0)+(p.physics.personality.guiltySideEyeBiasX||0)*.72,-1,1),gy=o.pitch||0;
    const size=bean?1.28:whale?1.098:1.084,x=clamp(e.rx,1,40)*size,y=clamp(e.ry,1,40)*size;
    c.save();c.translate(e.cx+(bean?gx*2:0),e.cy+(bean?gy*1.75:0));c.rotate((e.tiltDeg||0)*rad);
    if(o.closed){
        c.beginPath();c.moveTo(-x*.92,1.6);c.quadraticCurveTo(0,-y*.96,x*.94,.9);stroke(c,p.palette.ink,3.25);
        c.restore();return;
    }
    const opening=new Path2D();
    if(bean)opening.ellipse(0,0,x,y,0,0,2*Math.PI);
    else{
        opening.moveTo(-x,y*.14);
        opening.bezierCurveTo(-.56*x,-1.19*y,.5*x,-1.12*y,x,0);
        opening.bezierCurveTo(.52*x,.96*y,-.42*x,1.02*y,-x,y*.14);
    }
    c.fillStyle=whale?"#fff":ink;c.fill(opening);
    c.save();c.clip(opening);
    if(!bean)c.translate(gx*x*(whale?.46:o.edge?.34:.18),gy*y*(whale?.30:o.edge?.34:.21));
    const w=bean?x:clamp((e.pupilR??x*.96/size)*size*(e.irisScaleX||1),1,40);
    const h=bean?y:clamp(Math.max(y*(whale?.66:1.04),w*.92)*(e.irisScaleY||1),1,40);
    if(almond||custom){
        const shade=c.createLinearGradient(0,-h,0,h);
        shade.addColorStop(0,ink);shade.addColorStop(1,iris);
        oval(c,0,0,w,h,shade);oval(c,0,-h*.04,w*.56,h*.6,"#180F0D");
    }else{
        oval(c,0,0,w,h,iris);
        if(whale)oval(c,0,0,w*.63,h*.68,"#1C0F09");
    }
    const glint=Math.max(1.55,Math.min(w,h)*.29);
    oval(c,-w*.31-gx*.4,-h*.30,glint,glint,"#fff");oval(c,w*.32,h*.30,glint*.42,glint*.42,"#ffffff8f");
    c.restore();
    if(!bean||custom){c.strokeStyle=ink;c.lineWidth=whale?2.15:1.36;c.stroke(opening);}
    c.restore();
}
function face(c,p,o) {
    const a=p.anchors,pal=p.palette,m=p.mouth,d=p.diyZones?.enabled===false?{}:p.diyZones||{};
    const n=a.noseGeom||{cx:a.muzzleAnchor.x,cy:a.muzzleAnchor.y,rx:10,ry:8};
    const patches=PotePupZoneTinter.normalizeDiyZones(d);
    const dx=(o.turn||0)*3;
    const dy=(o.pitch||0)*(o.pitch<0?p.physics.head.maxPitchUpDeg:p.physics.head.maxPitchDownDeg)*.2;
    c.save();c.translate(dx,dy);
    function spot(x,y,rx,ry,color,opacity,feather) {
        c.save();c.globalAlpha=opacity;c.translate(x,y);c.scale(rx,ry);
        const shade=c.createRadialGradient(0,0,0,0,0,1);
        shade.addColorStop(1-clamp(feather),color);shade.addColorStop(1,"transparent");
        oval(c,0,0,1,1,shade);c.restore();
    }
    const {muzzle:z,brows:b,cheeks:t}=patches;
    if(z.style!=="none") {
        const x=n.cx+z.offsetX+dx*(z.parallax-1),y=n.cy+z.offsetY;
        if(z.style==="bridge_mask")spot(x-4,y-12,z.rx*.55,z.ry,z.bridgeColor||z.color,z.opacity,z.feather);
        spot(x,y,z.rx,z.ry,z.color,z.opacity,z.style==="snout_patch"?.13:z.feather);
    }
    for(const side of ["left","right"]) {
        const e=a[side+"Eye"],s=side==="left"?-1:1;
        if(t.style!=="none")spot(e.cx+4*s,e.cy+16,t.size*10,t.size*6,t.color,t.opacity,t.style==="soft_blush"?.85:.2);
        if(b.style!=="none") {
            c.save();c.translate(e.cx+b.offsetX,e.cy-e.ry-8+b.offsetY);c.globalAlpha=b.opacity;
            if(b.style==="pip_dots")oval(c,0,0,5*b.size,3.5*b.size,b.color);
            else {c.beginPath();c.moveTo(-6*b.size,0);c.quadraticCurveTo(0,-5*b.size,6*b.size,0);stroke(c,b.color,2.5*b.size);}
            c.restore();
        }
        drawEye(c,p,o,side,d);
    }
    const smile=p.physics.personality.closedSmileLift||0;
    if(o.pant) {
        c.beginPath();c.moveTo(m.lx,m.ly);c.quadraticCurveTo(m.mx,m.my+26,m.rx,m.ry);c.quadraticCurveTo(m.mx,m.my+3,m.lx,m.ly);
        c.fillStyle=pal.oralCavity;c.fill();
        const color=c.createLinearGradient(0,m.tonguePivotY,0,m.tonguePivotY+21);
        color.addColorStop(0,pal.tongueTop);color.addColorStop(1,pal.tongueBottom);
        oval(c,m.tonguePivotX,m.tonguePivotY+11,8,13,color,10);stroke(c,pal.oralCavity,1);
    }
    c.beginPath();c.moveTo(m.lx,m.ly-smile);
    c.quadraticCurveTo((m.lx+m.mx)/2,m.my+5,m.mx,m.my);
    c.quadraticCurveTo(m.rx,m.ry+5,m.tipX,m.tipY-smile);stroke(c,pal.ink,2.2);
    c.save();c.translate(n.cx,n.cy);c.rotate(-.2);c.scale(n.rx,n.ry);
    c.beginPath();c.moveTo(-1,-.25);c.bezierCurveTo(-1,-1.3,.9,-1.2,1,-.4);c.bezierCurveTo(1,.35,.2,1,0,1);c.bezierCurveTo(-.2,1,-1,.3,-1,-.25);
    c.fillStyle=pal.nose;c.fill();oval(c,-.2,-.5,.45,.13,"#ffffff44");c.restore();
    c.restore();
}
// Draw only a visual level indicator. The workshop never opens an audio input.
function headset(c,p,o,back){
    const {leftEye:l,rightEye:r}=p.anchors;
    const {uCenter=0,vCup=-14,halfSpan:span=68,archV=50}=p.headphoneSpec||{};
    const phase=o.musicPhase??1.2;
    const mount=new DOMMatrix().translate((l.cx+r.cx)/2,(l.cy+r.cy)/2)
        .rotate(Math.atan2(r.cy-l.cy,r.cx-l.cx)/rad).translate(uCenter,vCup);
    c.save();c.transform(mount.a,mount.b,mount.c,mount.d,mount.e,mount.f);
    if(back){
        const h=-archV*1.36;
        c.beginPath();c.moveTo(-span,8);c.bezierCurveTo(-span,h,span,h,span,8);
        stroke(c,"#261e2c",11);stroke(c,"#635772",6);
    }else for(const side of [-1,1]){
        c.save();c.translate(side*span,4);c.rotate(-9*side*rad);
        oval(c,0,0,14,24,"#241d2a");oval(c,side*2,0,10,20,"#5a546e");oval(c,side*4,0,6,13,"#211b2a");
        const pulse=Math.abs(Math.sin(phase));
        c.globalAlpha=.72+.28*pulse;oval(c,side*4,0,4,8+2*pulse,"#ffbd64");c.restore();
        for(let i=0;i<2;i++){
            const f=(phase/(2*Math.PI)+i*.5+(side>0?.22:0))%1;
            const x=side*(span+19+f*(o.edge?16:24)-(o.edge?7:0)),y=-2-f*9-(o.edge?14:0),h=7+f*12;
            c.save();
            const mid=x+side*h*.82;
            if(o.edge){
                const world=edgeLayout(p).matrix.multiply(mount),inv=world.inverse();
                const ys=[world.transformPoint({x,y:y-h}).y,world.transformPoint({x:mid,y}).y,world.transformPoint({x,y:y+h}).y];
                const dy=Math.max(0,5-Math.min(...ys))-Math.max(0,Math.max(...ys)-130);
                c.translate(inv.c*dy,inv.d*dy);
            }
            c.beginPath();c.moveTo(x,y-h);c.quadraticCurveTo(mid,y,x,y+h);
            c.globalAlpha=Math.sin(f*Math.PI)*.86;stroke(c,"#251c31",6);
            c.globalAlpha=Math.sin(f*Math.PI);stroke(c,"#ffcb70",3.4);c.restore();
        }
    }
    c.restore();
}
function head(c,p,tex,o,peek=false) {
    const a=p.anchors,pl=p.placements,floppy=p.components?.earType==="floppy";
    const ear=(key,root)=>place(c,tex[key],pl[key],a[root],(o.ear||0)*p.physics.earSpring.maxDeg);
    if(o.phones&&tex.core)headset(c,p,o,true);
    if(floppy)ear("earRight","rightEarPivot");
    if(tex.core) {
        const limit=peek?clamp(a.neckPivot.y+18+(p._peek?.neckY||0),1,416):416;
        c.drawImage(tex.core,0,0,tex.core.width,tex.core.height*limit/416,0,0,416,limit);
    }
    if(!floppy)ear("earRight","rightEarPivot");
    ear("earLeft","leftEarPivot");
    if(tex.core)face(c,p,o);
    if(o.phones&&tex.core)headset(c,p,o,false);
}
// The desktop edge window uses a 130 × 139 frame. Keep its coordinate
// system for painting and pointer hit testing, including the snout limit.
function edgeLayout(p) {
    const pose=p._peek||{},a=p.anchors,l=a.leftEye,r=a.rightEye;
    const x=(l.cx+r.cx)/2,y=(l.cy+r.cy)/2;
    const size=.57*(pose.headScale||1);
    const profile=new DOMMatrix().rotate(-77-Math.atan2(r.cy-l.cy,r.cx-l.cx)/rad).scale(size).translate(-x,-y);
    const nose=profile.transformPoint(a.muzzleAnchor),jaw=profile.transformPoint({x:p.mouth.tipX,y:p.mouth.tipY});
    const head={x:Math.min(92+(pose.headX||0),116-Math.max(nose.x,jaw.x)),y:73+(pose.headY||0)};
    const matrix=new DOMMatrix().translate(head.x,head.y).multiply(profile);
    const paw=(side,y)=>({x:123+(pose[side+"X"]||0),y:y+(pose[side+"Y"]||0)});
    return {x:65,y:27,scale:3,matrix,head,near:paw("near",115),far:paw("far",29)};
}
function edge(c,p,tex,o) {
    const f=edgeLayout(p),m=f.matrix;
    c.save();c.translate(f.x,f.y);c.scale(f.scale,f.scale);
    block(c,129,-4,22,147,3,"#c7d0ca");
    block(c,131,-4,22,147,3,"#e9eeec");
    c.beginPath();c.rect(0,0,130,139);c.clip();
    c.save();c.transform(m.a,m.b,m.c,m.d,m.e,m.f);
    head(c,p,tex,o,!!p._peek?.neckY);c.restore();
    for(const {x,y} of [f.near,f.far]){
        oval(c,x,y,16,12,p.palette.ink);oval(c,x,y,14,10,p.palette.legPrimary);
        for(const dy of [-3,3]){
            c.beginPath();c.moveTo(x-13,y+dy);c.quadraticCurveTo(x-10,y+dy-1,x-8,y+dy);stroke(c,p.palette.ink,1.65);
        }
    }
    c.restore();
}
function focalPoint(p,o){
    if(!(o.zoom>1.4))return {x:270,y:236};
    if(o.edge){
        const f=edgeLayout(p),x=f.x+f.head.x*f.scale;
        return {x:o.flip?540-x:x,y:f.y+f.head.y*f.scale};
    }
    const {leftEye:a,rightEye:b}=p.anchors;
    const point=transforms(p,{flip:o.flip}).head.transformPoint({x:(a.cx+b.cx)/2,y:(a.cy+b.cy)/2+12});
    return {x:point.x,y:point.y};
}
function render(cv,p,tex,o={}) {
    // The legends are Latin and symbols even when the surrounding UI is Chinese.
    if(cv.lang!=="en")cv.lang="en";
    const c=cv.getContext("2d");
    c.save();c.resetTransform();c.clearRect(0,0,cv.width,cv.height);c.scale(cv.width/540,cv.height/472);
    const m=transforms(p,o);
    if(o.zoom) {
        const z=o.zoom,{x,y}=focalPoint(p,o);
        c.translate(270,236);c.scale(z,z);c.translate(-x,-y);
    }
    if(o.flip){c.translate(540,0);c.scale(-1,1);}
    if(o.edge){edge(c,p,tex,o);c.restore();return;}
    if(o.keyboard)keyboard(c,o.keyboard,o,p);
    if(o.flip){c.translate(540,0);c.scale(-1,1);}
    const apply=matrix=>c.transform(matrix.a,matrix.b,matrix.c,matrix.d,matrix.e,matrix.f);
    if(tex.core)limb(c,p,false,m,o);
    c.save();apply(m.body);
    place(c,tex.tail,p.placements.tail,p.anchors.tailPivot,(o.wag||0)*p.physics.tail.idleAmpDeg);
    c.restore();
    if(!o.turn&&p.proportions.headScale===1) {
        c.save();apply(m.body);head(c,p,tex,o);c.restore();
    } else {
        const split=p.neckWarp.yTop+10;
        c.save();apply(m.body);
        if(tex.core)c.drawImage(tex.core,0,tex.core.height*split/416,tex.core.width,tex.core.height*(416-split)/416,0,split,416,416-split);
        c.restore();
        c.save();apply(m.head);
        c.beginPath();c.rect(-240,-200,896,split+224);c.clip();head(c,p,tex,o);c.restore();
    }
    if(tex.core)limb(c,p,true,m,o);
    if(o.guides) {
        if(o.bands){
            c.save();apply(m.body);
            for(const [x,top,end,color] of [[0,p.neckWarp.yTop,p.neckWarp.yBot,"#139875"],[208,...p.nearMaskY,"#df6818"]]){
                c.fillStyle=color+"2e";c.fillRect(x,top,208,end-top);
                c.strokeStyle=color;c.lineWidth=1.5;
                c.beginPath();c.moveTo(x,top);c.lineTo(x+208,top);c.moveTo(x,end);c.lineTo(x+208,end);c.stroke();
            }
            c.restore();
        }
        c.save();c.strokeStyle="#137e71aa";c.setLineDash([4,4]);c.lineWidth=1;
        for(const a of anchors(p)){
            const v=(a.stage?m.stage:a.head?m.head:m.body).transformPoint({x:get(p,a.x),y:get(p,a.y)});
            if(a.key===o.point?.key){
                c.beginPath();c.moveTo(0,v.y);c.lineTo(540,v.y);c.moveTo(v.x,0);c.lineTo(v.x,472);c.stroke();
            }
            oval(c,v.x,v.y,3.4,3.4,"#ffffff");oval(c,v.x,v.y,2.3,2.3,"#167f70");
        }
        c.restore();
    }
    if(o.point) {
        const q=o.point,v=(q.stage?m.stage:q.head?m.head:m.body).transformPoint({x:get(p,q.x),y:get(p,q.y)});
        oval(c,v.x,v.y,10,10,"#157c72aa");stroke(c,"white",2);
        oval(c,v.x,v.y,2.2,2.2,"#ffffff");
    }
    c.restore();
}
window.DogModels={templates,looks,sample,get,set,clamp,render,transforms,edgeLayout,focalPoint,anchors,textures,image};
})();
