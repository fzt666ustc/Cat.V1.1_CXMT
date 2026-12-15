/* Windows file:// adapter. An appearance-only snapshot goes into the URL
 * fragment. A click produces a small reversible edit, never a user history.
 * There is no server, clipboard hook, URL handler or background download. */
(() => {
  'use strict';
  const byId = id => document.getElementById(id);
  const source = location.hash.slice(0,4096).match(/^#catdesk=([a-f0-9]{32})\.(\d{1,2})\.([01]{5})((?:\.[0-9,]+)*)((?:~[0-9,]+){0,8})$/);
  const live = source && source[1] !== '0'.repeat(32);
  const token = live ? source[1] : [...crypto.getRandomValues(new Uint8Array(16))].map(n=>n.toString(16).padStart(2,'0')).join('');
  const flags = live ? source[3] : '11000';
  const localDay = () => {const d=new Date();return Math.floor((d.getTime()-d.getTimezoneOffset()*60000)/86400000);};
  const todayLight = () => { const h=new Date().getHours(); return h<6||h>=18; };
  const state = {enabled:flags[0]==='1', care:flags[1]==='1', readOnly:flags[2]==='1',
    night:live ? flags[3]==='1' : todayLight(), plants:[], rested:[]};
  const obstacles=[];
  const touched = new Set(), resets = new Set();
  const find = id => state.plants.find(p=>p.id===id);
  const cup = k => k===9 || k>=17;
  const fish = k => k===8 || (k>=10 && k<=16);
  const near = k => !fish(k) && k!==18 && k!==21;
  const clamp = (x,a,b) => Math.min(b,Math.max(a,x));
  const names = new Map();
  let rows, hues, sequence=0, dirty=false, sent=false, show=2, care=2, midnight=0;
  let lastExport = null;
  const index = id => rows.findIndex(r=>r[0]===id);
  const glaze = value => Math.max(0,hues.findIndex(c=>c[0]===value));
  const key = 'cat.workspace.1.';
  const lang = () => window.KuroI18n?.lang==='en';
  const text = (zh,en) => lang() ? en : zh;
  const tidy = s => Array.from(String(s||'').trim().replace(/[\x00-\x1f\x7f\u202a-\u202e\u2066-\u2069]/g,'')).slice(0,18).join('');
  function remember(id,value) {
    const name=tidy(value);
    names.set(id,name);
    try {
      if (name) localStorage.setItem(key+'label.'+id,name);
      else localStorage.removeItem(key+'label.'+id);
    } catch (_) {} // A restricted browser still supports in-memory edits.
  }
  function configure(entries,colors) {
    rows=entries;hues=colors;
    for (const [id] of rows) {
      try {names.set(id,tidy(localStorage.getItem(key+'label.'+id)));} catch (_) {}
    }
    if (live) {
      for (const rect of source[5].split('~').slice(1)) {
        const v=rect.split(',').map(Number);
        if(v.length===4 && v.every(n=>Number.isSafeInteger(n)&&n<=3600) && v[2]>v[0] && v[3]>v[1])
          obstacles.push(v.map(n=>n/10));
      }
      try {
        const prev=JSON.parse(sessionStorage.getItem(key+'last'));
        if (prev?.token===token && Number.isInteger(prev.seq) && prev.seq>0 && prev.seq<10000) sequence=prev.seq;
      } catch (_) {}
      for (const record of source[4].split('.').slice(1,24)) {
        const v=record.split(',').map(Number);
        const [k,on,g,z,one,s,age,shown,x,y,size,moved]=v;
        if(v.length!==12 || v.some(n=>!Number.isSafeInteger(n)) || !rows[k] || !hues[g] ||
           find(rows[k][0]) || z<72 || z>115 || s>6 || age>180 || x>360 || y>320 || size<72 || size>115 ||
           on>2 || shown>1 || moved>1 || one>Number(cup(k))) continue;
        const id=rows[k][0];
        if (on===2) state.rested.push(id);
        state.plants.push({id,k,desk:on===1,glaze:hues[g][0],scale:z/100,todayOnly:!!one,day:localDay(),
          stage:s,age,fullSize:age===180,shown:!!shown,x,y,size:size/100,moved:!!moved,name:names.get(id)||''});
      }
    }
    // A saved V1.12 URL may still carry three near items. Keep the
    // third as a stored choice without creating a draft change.
    const close=state.plants.filter(p=>p.desk&&near(p.k));
    for (const p of close.slice(2)) {p.desk=p.shown=false;state.rested.push(p.id);}
    if (close.length>2) arrange();
    describe();
  }
  function describe() {
    const button=byId('desk-send');
    const packed=dirty&&state.enabled&&state.plants.some(p=>p.desk&&!p.shown);
    button.disabled=(!dirty&&!lastExport)||state.readOnly||(dirty&&sequence>=9999)||packed;
    button.textContent=dirty ? text('应用到桌面','Apply to desktop') :
      sent ? text('重新保存布置文件','Save file again') : text('应用到桌面','Apply to desktop');
    const how = live
      ? text('从 Cat 打开后 1 小时内，保存到系统「下载」可自动应用。另存或未生效时，把 .catdesk 文件拖到小猫身上。',
             'Save to Downloads within one hour of opening from Cat. If not applied, drop the .catdesk file onto Cat.')
      : text('将下载的 .catdesk 文件拖到小猫身上。想读取已有布置，请从 Cat 右键菜单打开工坊。',
             'Drop the saved .catdesk file onto Cat. Open the workshop from Cat to load your existing items.');
    byId('desk-instruction').textContent=state.readOnly?'':packed ?
      text('当前皮肤给摆件留的空间不够，请收起一件或调小尺寸，再应用。','The current skin needs more space. Put an item away or reduce its size.') :
      sequence>=9999 ? text('请从 Cat 重新打开工坊。','Reopen the workshop from Cat.') :
      dirty || sent ? how : text('布置只在本机生效，改名仅保存在此浏览器。','Local to this computer. Nicknames stay in this browser.');
    byId('open-cat-garden').classList.toggle('desk-pending',dirty);
  }
  function expiry() {
    clearTimeout(midnight);
    const d=new Date(), now=localDay();
    let changed=false;
    for(const p of state.plants) if(p.desk && p.todayOnly && p.day<now) {
      p.desk=p.shown=false;
      changed=true;
    }
    if (changed) arrange();
    state.night=todayLight();
    d.setHours(24,0,0,75);
    midnight=setTimeout(()=>{ expiry(); window.CatStudio?.refresh(); }, Math.max(250,d.getTime()-Date.now()));
  }
  // Approximate the native user's saved placement. Live obstacles & growth
  // are computed only by Cat at import, never written back by this preview.
  function place(k,wanted,others) {
    const close=near(k);
    const left=others.some(o=>o.x<184);
    if (close && others.filter(o=>near(o.k)).length>=2) return;
    let x=wanted.x || (left ? k<8 ? 285 : cup(k)&&k!==18&&k!==21 ? 296 : 303 : 82);
    const size=wanted.scale || wanted.size || 1;
    x=x<184?clamp(x,38*size,119-17*size):clamp(x,247+17*size,360-38*size);
    const y=clamp(wanted.y||199,85*size,(x<184?231:233)-30*size);
    let best=Infinity,slot;
    function check(z,xs,ys) {
      for (const u of xs) for(const v of ys) {
        let a=u<184?clamp(u,38*z,119-17*z):clamp(u,247+17*z,360-38*z);
        let b=clamp(v,85*z,(u<184?231:233)-30*z);
        if (close) {
          // Match the standard rig's contact constraints. The desktop does
          // the final fitting for the actual skin, including short arms.
          if (others.some(o=>near(o.k) && (o.x<184)===(u<184))) continue;
          const canopy=[0,57,47,0,0,40.8,44,46][k];
          const ceiling=canopy?163.99+canopy*z:Infinity;
          b=clamp(b,k<8?k===4?182:186:169,ceiling);
          const distance=k>=8?113:Math.min(k===4?109:106,100+6*z-.01,98+(k===2||k===3?4:6)*z-.01);
          a=u<184?Math.max(a,184-distance):Math.min(a,184+distance);
        }
        const d=Math.hypot(a-x,b-y)+Math.abs(size-z)*160;
        if (d>=best || obstacles.some(([l,t,r,bottom])=>a-34*z<r && a+34*z>l && b-80*z<bottom && b+30*z>t)
           || others.some(o=>Math.abs(a-o.x)<34*(z+o.size)-2 && b-80*z<o.y+30*o.size-2 && o.y-80*o.size<b+30*z-2)) continue;
        best=d;slot={k,x:a,y:b,size:z};
        if (!d) return slot;
      }
    }
    const sizes=new Set([size,Math.min(size,.87),Math.min(size,.8),.72]);
    for(const z of sizes) check(z,[x,82,285,54,310,36,330,108,258],[y,199,186,147,116,94,84,64]);
    if(slot)return slot;
    const walls=obstacles.concat(others.map(o=>[o.x-34*o.size,o.y-80*o.size,o.x+34*o.size,o.y+30*o.size]));
    for(const z of sizes){
      const xs=[x,0,119,247,360],ys=[y,0,233];
      for(const [l,t,r,b] of walls) {
        xs.push(l-34*z-.1,r+34*z+.1);
        ys.push(t-30*z-.1,b+80*z+.1);
      }
      check(z,xs,ys);
    }
    return slot;
  }
  function arrange() {
    const items=state.plants.filter(p=>p.desk).sort((a,b)=>a.k-b.k);
    const hands=items.filter(p=>near(p.k)), free=items.filter(p=>!near(p.k));
    function attempt(order) {
      const slots=new Map(), others=[];
      for(const p of order) {
        const slot=place(p.k,p,others);
        if(slot){slots.set(p.k,slot);others.push(slot);}
      }
      return slots;
    }
    let slots=attempt([...hands,...free]);
    if (slots.size<items.length && hands.length===2) {
      const other=attempt([hands[1],hands[0],...free]);
      if (other.size>slots.size) slots=other;
    }
    for (const p of items) {
      const slot=slots.get(p.k);
      p.shown=!!slot;
      if (slot) {
        p.moved=slot.size<p.scale-.004 || !!(p.x && (Math.abs(slot.x-p.x)>.5 || Math.abs(slot.y-p.y)>.5));
        Object.assign(p,slot);
      }
    }
  }
  function edit(m) {
    if (state.readOnly) return;
    const k=index(m.id);
    let p=find(m.id);
    if (m.edit==='name' && p) {remember(p.id,m.name);p.name=names.get(p.id);return;}
    if (m.edit==='enabled') {state.enabled=!!m.value;show=+state.enabled;}
    else if (m.edit==='care') {state.care=!!m.value;care=+state.care;}
    else {
      if (k<0) return;
      if (['swap','desk','add'].includes(m.edit)) {
        const old=m.edit==='swap'&&find(m.replace);
        if (p?.desk || (m.edit==='swap' && !old?.desk) || (!old && state.plants.filter(q=>q.desk).length>=3)) return;
        const hands=state.plants.filter(q=>q.desk&&near(q.k)).length;
        if (near(k)&&hands>=2&&(!old||!near(old.k))) return;
        if (old) { old.desk=old.shown=false;touched.add(old.k); }
        if (!p) {
          p={k,id:m.id,name:names.get(m.id)||tidy(m.name),scale:1,size:1,stage:0,age:0,
             glaze:hues[glaze(m.glaze)][0],todayOnly:cup(k)&&!!m.todayOnly};
          state.plants.push(p);
        }
        if (old&&near(old.k)&&near(k)) {p.x=old.x;p.y=old.y;}
        p.desk=true;p.day=localDay();
      } else if (!p) return;
      else if(m.edit==='sill') p.desk=p.shown=false;
      else if(m.edit==='todayOnly' && cup(k)) { p.todayOnly=!!m.value;p.day=localDay(); }
      else if(m.edit==='glaze') p.glaze=hues[glaze(m.glaze)][0];
      else if(m.edit==='scale') { p.scale=p.size=clamp(m.scale,.72,1.15);p.moved=false; }
      else if(m.edit==='reset') { p.scale=p.size=1;p.x=p.y=0;p.moved=false;resets.add(k); }
      else return;
      state.rested=[];
      touched.add(k);
    }
    arrange();
    dirty=true;describe();
  }
  function save(blob,file) {
    const a=document.createElement('a');
    a.href=URL.createObjectURL(blob); a.download=file;
    document.body.append(a);a.click();a.remove();
    setTimeout(()=>URL.revokeObjectURL(a.href),30000);
  }
  function apply() {
    expiry();
    if (state.readOnly || byId('desk-send').disabled) return;
    // A browser cannot report that the user cancelled Save. Retrying the
    // unchanged file keeps its identity so Cat will never apply it twice.
    if (!dirty) {
      if (lastExport) save(...lastExport);
      return;
    }
    if (sequence>=9999) return;
    const records=[...touched].map(k=>{
      const p=find(rows[k][0]);
      return [k,+p.desk,glaze(p.glaze),Math.round(p.scale*100),+!!p.todayOnly,+resets.has(k)].join(',');
    });
    const seq=sequence+1;
    const bytes=['CATDESK1',token,seq,localDay(),show,care,records.length,...records,'END'].join('|');
    lastExport = [new Blob([bytes],{type:'application/octet-stream'}),'CatDesk-'+token+'-'+seq+'.catdesk'];
    save(...lastExport);
    sent=true;dirty=false;sequence=seq;resets.clear();
    try {sessionStorage.setItem(key+'last',JSON.stringify({token,seq}));} catch (_) {}
    describe();
  }

  // The editor and Cat use the same offline art. Keep HTML thumbnails sharp
  // without copying a second set of whole-item images into the package.
  document.documentElement.style.setProperty('--desk-backdrop','url("'+window.CatDeskBackdrop+'")');
  const sheets=window.CatDeskSheets;
  const images=new Map();
  function image(i) {
    if (!images.has(i)) {
      const img=new Image();
      img.src=i===-1?window.CatDeskBackdrop:i===-2?window.CatDeskNight:sheets[i];
      images.set(i,img.decode().then(()=>img));
    }
    return images.get(i);
  }
  function tile(c,img,i,n,x=0,y=0) {
    const cols=i<8?10:i<12?8:i===12?6:15, d=i<13?3:2;
    const [w,h,ox,oy]=i<8?[80,84,40,52]:i<12?[102,104,51,96]:i===12?[56,48,14,19]:[44,36,24,18];
    c.drawImage(img,n%cols*w*d,Math.floor(n/cols)*h*d,w*d,h*d,x-ox,y-oy,w,h);
  }
  function oval(c,x,y,w,h,col) {
    c.beginPath();c.ellipse(x,y,w,h,0,0,Math.PI*2);c.fillStyle=col;c.fill();
  }
  async function artwork(p,night) {
    const k=p.k, base=(k<8?0:k-7)*5+glaze(p.glaze), j=Math.floor(base/10);
    const s=p.stage, stage=s===6 && ((k===0 && flags[4]==='1' && find(p.id)) || (k===7 && night))?7:s;
    const i=k<8?8+Math.floor(stage/2):fish(k)?13+(k===8?0:k-9):null;
    const [pot,top,tools]=await Promise.all([image(j),i!==null&&image(i),k<8&&image(12)]);
    return c=>{
      c.save();
      c.translate(p.x,p.y);
      c.scale(p.size*(p.x<184?-1:1),p.size);
      if (p.y<169) {
        const w=k<8?27:31;
        c.fillStyle='#96634d';c.fillRect(-w,24,2*w,5);
        c.fillStyle='#e0ad79';c.fillRect(-w,23,2*w,4);
        c.fillStyle='#ffe3bb';c.fillRect(-w+4,23.7,w+8,.9);
      } else oval(c,0,24,23,4,'#613d2b24');
      tile(c,pot,j,base%10);
      if(k<8) {
        tile(c,top,i,stage%2*8+k);
        if(s===0) {
          oval(c,-3,0,4.6,1.5,'#37211ca8');
          tile(c,tools,12,1,-3,-1.42);oval(c,-3,.92,3.2,.83,'#93613f');
        } else if(s>=2 && (k<=1 || k>=5)) {
          const part=9+(s>2?3:0)+(k===6?1:k===7?2:0);
          tile(c,tools,12,part,(s===2?-.4:k===1||k===0&&s===3?1.8:-.55)-17,s===2?-14:-9-(s-3)*2);
        }
      } else if(fish(k)) {
        const v=p.age/180, young=(1-v)*(1-.38*v);
        const z=1.05*(1-(k===15?.21:k===16?.28:.34)*young);
        const body=(x,y,m,frame)=>{
          c.save();c.translate(x,y);c.scale(z*m,z*m*(1+.066*young));
          tile(c,top,i,((young>=.5?5:0)+frame)*15+14);
          c.restore();
        };
        if(k===15) {body(-7.8,-12.8,.56,1);body(-6.2,-.9,.6,3);}
        body(0,-6.9,k===15?.66:1,2);
        for (let h=0;h<3;h++) {
          const r=.8+.28*h;
          c.strokeStyle='#ecfbffea';c.lineWidth=.64;c.beginPath();c.arc(k===15?-19:15.5+h,-2.4-h*5,r,0,2*Math.PI);c.stroke();
        }
      }
      c.restore();
    };
  }
  function canvas(w,h) {
    const node=document.createElement('canvas');
    node.width=w;node.height=h;
    return node;
  }
  async function icon(node,k) {
    const item={k,id:rows[k][0],glaze:rows[k][3],stage:6,age:180,x:200,y:200,size:1};
    const c=canvas(160,224).getContext('2d');
    const z=k<8?1.86:2.29;
    c.translate(80-z*200,(k<8?154:126)-z*200);
    c.scale(z,z);
    (await artwork(item,k===7))(c);
    node.style.backgroundImage='url("'+c.canvas.toDataURL()+'")';
  }
  async function catPortrait() {
    const api=window.KuroWorkshopAPI, r=window.KuroRenderer;
    const base=api.getResolvedSkin();
    const skin={...base,decorations:(base.decorations||[]).filter(d=>d.anchor!=='desk')};
    const cat=canvas(1080,960), c=cat.getContext('2d');
    const cfg={kbTheme:api.getKeyboardThemeId(),eyeTheme:api.getEyeTheme(),overrideSkinIris:api.getOverrideSkinIris()};
    for (let tries=0;tries<=16;tries++) {
      r.drawScene(c,skin,r.createDefaultState(),cfg);
      if(tries>0 && skin.decorations.every(d=>!d.png||r.getDecorationImage(d.png)))break;
      await new Promise(resolve=>setTimeout(resolve,14));
    }
    return cat;
  }
  async function scene(m,postcard) {
    const k=index(m.id);
    const original=find(m.id);
    const chosen={id:m.id,k,scale:1,size:1,stage:6,age:0,...original,glaze:m.glaze};
    let others=state.plants.filter(o=>o.desk&&o.shown&&state.enabled&&o.k!==k);
    const proposed=original?.shown&&original.desk?original:others.length<3&&place(k,chosen,others);
    if(!proposed || (postcard && !original?.desk)) {
      others=[];chosen.x=chosen.x>=184?286:82;chosen.y=199;chosen.size=1;
    } else Object.assign(chosen,proposed);
    const all=[...others,chosen];
    const [back,cat,draw]=await Promise.all([image(m.night?-2:-1),catPortrait(),Promise.all(all.map(o=>artwork(o,m.night)))]);
    const z=postcard?3:2;
    const el=canvas((postcard?616:576)*z,(postcard?424:292)*z);
    const c=el.getContext('2d');
    c.scale(z,z);
    c.imageSmoothingQuality='high';
    c.save();
    if (postcard) {
      c.fillStyle='#fffcf3';c.fillRect(0,0,616,424);c.translate(20,20);
      if (c.roundRect) {c.beginPath();c.roundRect(0,0,576,292,10);c.clip();}
    }
    c.drawImage(back,0,0,576,292);
    const crown=Math.min(...all.map(o=>o.y-(o.k<8?84:fish(o.k)?36:44)*o.size));
    const fit=Math.min(1.03,146/Math.max(141.5,177-crown));
    c.translate(288-180*fit,146-169*fit);c.scale(fit,fit);
    oval(c,185,234,80,8,'#5637242b');
    for (const drawItem of draw) drawItem(c);
    // Every desktop object sits behind the entire cat, including the tail.
    c.drawImage(cat,0,0,360,320);c.restore();
    if (!postcard) return el.toDataURL('image/jpeg',.92).split(',')[1];
    c.fillStyle='#294f40';
    c.font='600 20px "Microsoft YaHei", sans-serif';
    c.fillText(tidy(m.name)||rows[k][m.en?2:1],26,350,560);
    c.font='14px "Microsoft YaHei", sans-serif';
    const note=k<8?text('我照看它，它陪着我。','I tend to it, and it keeps me company.'):
      fish(k)?text('今天的小鱼，又长大了一点。','A little more room to swim.') :
      text('你的咖啡，我替你看着。','I’m keeping an eye on your coffee.');
    c.fillText(note,26,377,557);
    c.textAlign='right';c.font='12px "Microsoft YaHei", sans-serif';
    c.fillText(new Date().toLocaleDateString(m.en?'en-US':'zh-CN',{year:'numeric',month:'long',day:'numeric'}),587,403);
    oval(c,30,399,5,2.4,'#629b62');
    const blob=await new Promise(ok=>el.toBlob(ok,'image/png'));
    if(!blob)throw Error('portrait');
    save(blob,'Cat-Workspace.png');
  }
  async function postMessage(m) {
    if (m.op==='image' || m.op==='picture') return scene(m,m.op==='picture');
    expiry();
    if (m.op==='edit') edit(m);
    return state;
  }
  window.CatWindowsDesk={postMessage,configure,describe,apply,icon,remember,name:id=>names.get(id)||'',
    get focus() {return live ? rows?.[Number(source[2])-1]?.[0] : undefined;}};
})();
