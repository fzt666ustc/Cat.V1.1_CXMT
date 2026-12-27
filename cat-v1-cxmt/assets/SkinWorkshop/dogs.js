// Offline studio. A browser library is a set of independent projects.
// Portable desktop packs are always made from a validated snapshot.
(() => {
"use strict";
const $=id=>document.getElementById(id);
const {compose,metadata,validate,read,output,download,replacement,pieces}=DogIO;
const {templates,looks,anchors,transforms,sample,textures,render,get,set,clamp}=DogModels;
const zones=PotePupZoneTinter,defaults=zones.DEFAULT_DIY_ZONES;
const params=new URLSearchParams(location.search);
const requestedWidth=params.get("canvas")||"";
const desktopWidth=/^[0-9]{3}$/.test(requestedWidth)&&+requestedWidth>=162&&+requestedWidth<=900?+requestedWidth:null;
const outfit=["copy","custom"].includes(params.get("outfit"))?params.get("outfit"):null;
function updateDesktopWidth(){
    // The desktop process reports physical pixels. Browser zoom and display
    // scaling affect CSS pixels, including after dragging to a second monitor.
    $("viewport").style.setProperty("--actual",actualPx/(window.devicePixelRatio||1)+"px");
}
const deliveryLife=60*60*1000;
let receiveToken="",deskFragment="",receivedAt=0,transferIndex=0,expiryTimer,sending=false;
function readTicket() {
    const match=/^#catdog=([a-f0-9]{32})?(?:&catdesk=([a-f0-9]{32}\.[\d.,~]{7,3800}))?$/.exec(location.hash);
    receiveToken=match?.[1]||"";
    deskFragment=match?.[2]?"#catdesk="+match[2]:"";
    // Opening either studio changes which desk ticket Cat listens to.
    // A delayed dog page or a stale bookmark must not take it back.
    if(deskFragment&&!deskFragment.startsWith("#catdesk="+"0".repeat(32)))try{
        const at=Number(params.get("sentAt")),now=Date.now(),key="cat.workspace.1.issued";
        const last=Number(localStorage.getItem(key));
        if(Number.isSafeInteger(at)&&at>0&&at<=now&&now-at<deliveryLife&&
           (!Number.isSafeInteger(last)||last>now||last<at))localStorage.setItem(key,String(at));
    }catch{}
    transferIndex=0;receivedAt=Date.now();
    if(receiveToken&&params.has("sentAt")){
        const issued=Number(params.get("sentAt"));
        receivedAt=Number.isSafeInteger(issued)&&issued>0&&issued<=receivedAt?issued:0;
    }
    if(receiveToken)try{
        const key="catdog-"+receiveToken,raw=sessionStorage.getItem(key);
        const first=sessionStorage.getItem(key+"-at");
        if(first!==null)receivedAt=Math.min(receivedAt,Number(first));
        else sessionStorage.setItem(key+"-at",String(receivedAt));
        if(raw!==null)transferIndex=/^[1-9][0-9]{0,3}$/.test(raw)?Number(raw):9999;
    }catch{receivedAt=0;}
}
function available() {
    const elapsed=Date.now()-receivedAt;
    return !!receiveToken&&receivedAt>0&&elapsed>=0&&elapsed<deliveryLife&&transferIndex<9999;
}
function receiveHint(){
    clearTimeout(expiryTimer);
    const live=available();
    $("receive").textContent=live?t("Cat 约 1 小时内自动接收。请使用默认下载目录。|Cat receives files for about an hour. Use the default Downloads folder."):
        receiveToken?t("自动接收已过期或不可用。可手动导入，或从 Cat 重新打开工坊。|Auto-receive expired or unavailable. Import manually or reopen the studio from Cat."):
        t("从 Cat 打开可自动接收。也可下载原稿后手动拖入桌宠。|Open from Cat to connect, or download a project and drag it onto Cat.");
    if(live)expiryTimer=setTimeout(receiveHint,Math.max(1,receivedAt+deliveryLife-Date.now()));
}
// A duplicated tab has a copy of sessionStorage. Serialize the download
// number across tabs. Keep only a short reference, time and sequence.
async function deliver(ticket,project,pin,rev){
    const key="sangou_dog_transfer_numbers";
    function issue(){
        if(rev!==seq||compare)return;
        if(!available()||ticket!==receiveToken){download(project);return false;}
        const ref=ticket.slice(-12);
        let list=[];
        try{
            const rows=JSON.parse(localStorage.getItem(key)||"[]");
            list=rows.filter(r=>Array.isArray(r)&&r.length===3&&/^[a-f0-9]{12}$/.test(r[0])&&
                Number.isSafeInteger(r[1])&&r[1]<=Date.now()&&Date.now()-r[1]<deliveryLife&&
                Number.isInteger(r[2])&&r[2]>0&&r[2]<=9999);
            const prior=list.find(r=>r[0]===ref);
            if(prior){
                transferIndex=Math.max(transferIndex,prior[2]);
                receivedAt=Math.min(receivedAt,prior[1]);
            }
        }catch{}
        if(!available()){download(project);return false;}
        const index=transferIndex+1;
        const file=new File([project],(pin?"DogPin-":"DogWear-")+ticket+"-"+index+".sangou-dog-project.json",{type:"application/json"});
        download(file);
        transferIndex=index;
        try{sessionStorage.setItem("catdog-"+ticket,String(index));}catch{receivedAt=0;}
        try{localStorage.setItem(key,JSON.stringify([[ref,receivedAt,index],...list.filter(r=>r[0]!==ref).slice(0,3)]));}catch{}
        return true;
    }
    if(ticket&&navigator.locks)return navigator.locks.request(key,issue);
    return issue();
}
function transferHelp(pin,auto) {
    const intro=auto?t("已请求下载。若 Cat 未接收，|Download requested. If Cat misses it, "):t("已请求下载。|Download requested. ");
    return intro+t("把原稿拖入 Cat，选「导入并换上」或「换上已有作品」。|Drop the project onto Cat and choose Import and wear or Wear existing.")+
        (pin?t("如需固定，右键狗狗，选「桌面偏好 → 固定到形态与皮肤」。| To pin it, right-click the dog and choose Desktop preferences → Pin to Form & Skin."):"");
}
readTicket();
function workspaceLink(){
    const sent=params.get("sentAt");
    $("workspace").href="./index.html?view=desk&lang="+(en?"en":"zh")+
        (deskFragment&&/^[0-9]{1,16}$/.test(sent)?"&sentAt="+sent:"")+deskFragment;
}
window.addEventListener("hashchange",()=>{readTicket();workspaceLink();receiveHint();});
window.addEventListener("pageshow",receiveHint);
const pref=(key,value)=>{
    try {if(value===undefined)return localStorage.getItem(key);
        localStorage.setItem(key,value);
    } catch {}
};
let en=(params.get("lang")||pref("kurocat_workshop_lang")||"zh")==="en";
const t=s=>s.split("|")[en?1:0]??s;
const title=p=>en?p.nameEn||p.name:p.name||p.nameEn;
const node=(tag,text="",className="")=>{
    const x=document.createElement(tag);
    if(text)x.textContent=text;
    if(className)x.className=className;
    return x;
};
const button=(text,fn,cls="")=>{
    const b=node("button",t(text),cls);b.type="button";b.onclick=fn;return b;
};
function options(select,list,value,raw=false) {
    select.replaceChildren(...list.map(([id,name])=>{
        const op=node("option",raw?name:t(name));op.value=String(id);return op;
    }));
    select.value=String(value);
}
function active(root,key,value) {
    $(root).querySelectorAll("button").forEach(b=>b.setAttribute("aria-pressed",b.dataset[key]===value));
}
function info(message="") {
    const tip=$("feedback");
    tip.textContent=message;
    tip.hidden=!message;
    if(message){
        // Reveal the result inside the preview column only, without moving
        // the editor, jumping the document or stealing focus from a field.
        const work=tip.parentElement;
        if(work.scrollHeight>work.clientHeight)work.scrollTop=tip.getBoundingClientRect().bottom-
            work.getBoundingClientRect().bottom+work.scrollTop+4;
    }
}
const fail=e=>info(e?.message||String(e));
function ask(q,s) {
    const d=$("ask");$("question").textContent=t(q);$("explain").textContent=s;
    return new Promise(resolve=>{d.onclose=()=>resolve(d.returnValue==="ok");d.returnValue="cancel";d.showModal();});
}
// Clone objects, but retain immutable strings containing the PNGs. Repeated
// slider changes should not require storing 40 copies of unchanged pixels.
function clone(x) {
    if(Array.isArray(x))return x.map(clone);
    if(x&&typeof x==="object")return Object.fromEntries(Object.entries(x).map(([k,v])=>[k,clone(v)]));
    return x;
}
const id=()=>crypto.randomUUID();
let db,records=[],gallery=[],keyboards=[],p,opened,selected,source="template",tab="basic",pose="desk",ground="paper";
let undo=[],redo=[],dirty=false,compare=false,flip=params.get("mirror")==="1",latest=true,seq=0,partKey="",anchorKey="leftEye";
let autosave,savePromise,renderSeq=0,gallerySeq=0,composeSeq=0,pixels,renderPack,lastEdit="",picker="",customScale;
let locked=new Set(),gaze={x:0,y:0};
const scaleByProject=new Map(),drawable=new Map();
let createdOrder=false,failures=[],reading=false;

let guides=true,actual=false,actualPx=desktopWidth||360,tailAccepted=-1,trial=-1,trialRevision=0;
const base=()=>p._studioBase||p;
const work=()=>selected?.source==="work";
const currentPoint=()=>anchors(p).find(q=>q.key===anchorKey)||anchors(p)[0];
const selectedKb=()=>keyboards[+$("keyboard").value]||keyboards[0];
async function openLibrary() {
    db=await new Promise((resolve,reject)=>{
        const req=indexedDB.open("sangou-offline-dog-studio",1);
        req.onupgradeneeded=()=>req.result.createObjectStore("library",{keyPath:"key"});
        req.onsuccess=()=>resolve(req.result);req.onerror=()=>reject(req.error);
    });
    records=await new Promise((resolve,reject)=>{
        const req=db.transaction("library").objectStore("library").getAll();
        req.onsuccess=()=>resolve(req.result);req.onerror=()=>reject(req.error);
    });
}
function storedRow(key){
    if(!db)return Promise.resolve(undefined);
    return new Promise((resolve,reject)=>{
        const req=db.transaction("library").objectStore("library").get(key);
        req.onsuccess=()=>resolve(req.result);
        req.onerror=()=>reject(Error(t("暂时无法读取本机作品，请重试。|Could not read the saved project. Try again.")));
    });
}
const sameRevision=(a,b)=>(a?.modified??a?.time)===(b?.modified??b?.time);
let conflictKey="";
function conflict(key,current){
    if(key===selected?.key){conflictKey=key;refreshTitle();}
    return Error(current?t("作品已在另一窗口修改。可另存副本，或在编辑历史中恢复已保存稿。|Changed in another tab. Duplicate this draft or restore the saved version in Edit history."):
        t("作品已在另一窗口移除。当前稿还在，请另存副本或导出原稿。|Removed in another tab. Your draft is still here. Duplicate or export it."));
}
async function persist(row,remove=false) {
    if(!db)throw Error(t("浏览器未开放本地存储。请导出原稿保存。|Storage is disabled. Export a project to keep your work."));
    await new Promise((resolve,reject)=>{
        const transaction=db.transaction("library","readwrite");
        transaction.oncomplete=resolve;transaction.onabort=()=>reject(transaction.error||Error("Storage unavailable"));
        const store=transaction.objectStore("library");
        const old=records.find(x=>x.key===row.key),check=store.get(row.key);
        check.onsuccess=()=>{
            const current=check.result;
            // The recent-send shortcut follows the last completed export. Actual
            // projects always retain the cross-tab revision check.
            const recent=!remove&&row.key==="last-sent"&&row.source==="sent"&&(!current||current.source==="sent");
            if(!recent&&!sameRevision(old,current)){
                reject(conflict(row.key,current));
                transaction.abort();return;
            }
            if(remove)store.delete(row.key);else{row.modified=id();store.put(row);}
        };
    });
    records=records.filter(x=>x.key!==row.key);
    if(!remove)records.push(row);
}
// Fit shows the complete canvas. Only the explicit desktop-size option
// uses physical pixels and scrolling. Comparisons always fit both poses.
const previewZoom=()=>Number($("zoom").value)||1;
function desktopView(enabled){
    actual=enabled;
    $("zoom").value=enabled?"actual":"1";
    refreshTitle();repaint();
}
function refreshTitle() {
    $("name").textContent=title(p)||t("未命名|Untitled");
    $("status").textContent=compare?t("原图|Original"):dirty?t("未保存|Unsaved"):conflictKey===selected.key?t("非最新稿|Out of date"):work()?t("已保存至本机|Saved locally"):
        selected.source==="template"?t("编辑自动创建副本|Edits create a copy"):t("已导入|Imported");
    $("history").textContent=undo.length+"/40";
    $("history").title=t("编辑历史与恢复|History and recovery");
    $("collapse").textContent=document.body.classList.contains("collapsed")?t("显示工具|Show tools"):t("收起工具|Hide tools");
    $("wide").textContent=document.body.classList.contains("wide")?t("标准|Normal"):t("加宽|Widen");
    $("compare").textContent=compare?t("看修改|Edits"):t("对照原色|Original");
    $("wear").disabled=$("desktop-pin").disabled=sending||compare||trial!==seq;
    $("viewport").classList.toggle("split",pose==="both");
    const exact=actual&&pose==="desk",zoom=$("zoom");
    zoom.querySelector('[value="actual"]').disabled=pose!=="desk";
    if(exact)zoom.value="actual";
    else if(zoom.value==="actual")zoom.value="1";
    const desktop=$("field-desktop");
    if(desktop){desktop.checked=exact;desktop.disabled=pose!=="desk";}
    if($("field-canvas"))$("field-canvas").disabled=pose!=="desk";
    $("viewport").classList.toggle("actual",exact);
    updateDesktopWidth();
    $("second").hidden=pose!=="both";
    $("gaze").hidden=$("motion").value!=="gaze";
    $("undo").disabled=!undo.length;$("redo").disabled=!redo.length;
    $("restart").disabled=!undo.length&&lastEdit==="";
    $("compare").setAttribute("aria-pressed",compare);
    $("flip").setAttribute("aria-pressed",flip);
    $("manage").hidden=selected.source==="template"||source!==selected.source;
    $("pin").textContent=selected.pin?t("取消置顶|Unpin"):t("置顶|Pin");
    active("poses","pose",pose);active("grounds","ground",ground);active("tabs","tab",tab);
    $("stage").className=ground;
    $("preview").className=picker?"sample":(tab==="fit"&&pose==="desk"||pose==="edge")&&!compare?"drag":"";
    const s=Math.round(p.proportions.bodyScale*100);
    $("caption").textContent=picker?t("点击预览取色|Pick a color"):tab==="fit"&&pose==="desk"?t("拖动锚点校准|Drag to position anchor"):
        pose==="edge"?t("拖动头部或爪子|Drag head or paws"):t("桌面体型 |Desk size ")+s+"%";
}
function refreshLanguage() {
    document.documentElement.lang=en?"en":"zh-CN";
    document.title=t("Cat · 犬工坊|Cat · Dog Studio");
    document.querySelectorAll("[data-t]").forEach(el=>el.textContent=t(el.dataset.t));
    receiveHint();
    workspaceLink();
    $("lang").textContent=en?"中":"EN";$("cat").href="./index.html?lang="+(en?"en":"zh");
    $("search").placeholder=t("搜索名字、ID 或作者|Find name, ID, author");
    $("search").ariaLabel=$("search").placeholder;$("zoom").ariaLabel=t("缩放|Zoom");
    $("preview").ariaLabel=t("桌宠预览|Preview");
    if(outfit)$("outfit-instructions").textContent=outfit==="copy"?
        t("请把刚另存的犬原稿拖到这里，或选择该文件继续编辑。下方是模板预览，导入会新建作品，保留旧稿。|Drop the project you just saved here, or choose it to continue editing. The preview below is a template. Importing creates a new work and keeps your drafts."):
        t("正在穿戴自定义犬。右键桌宠，选「形态与皮肤 → 编辑当前犬…」另存穿戴版本，再拖入或选择原稿。下方仅预览模板。|Your desktop dog is customized. Right-click the pet and choose Form & Skin → Edit Current Dog… to save the worn version. Then drop or choose that project here. The preview below is a template.");
    refreshKeys();
}
function refreshKeys() {
    const before=selectedKb();
    keyboards=[...SangouDogKeyboards,...records.filter(x=>x.source==="keyboard").map(x=>x.pack)];
    const first=params.get("keys");
    if(!before)$("key-help").hidden=first!=="custom";
    const index=before?keyboards.indexOf(before):/^[0-6]$/.test(first)?Number(first):0;
    const captions=keyboards.map((x,i)=>[i,i===0?t("暖奶油|Warm Cream"):title(x)]);
    options($("keyboard"),captions,Math.max(0,index),true);
}
function cards() {
    const q=$("search").value.trim().toLowerCase(),token=++gallerySeq;
    active("sources","source",source);
    $("order").hidden=source==="template";$("order").textContent=createdOrder?t("创建|Created"):latest?t("最近|Recent"):t("名称|Name");
    const list=(source==="template"?gallery:records.filter(x=>x.source===source)
        .sort((a,b)=>(+!!b.pin)-(+!!a.pin)||(createdOrder?(a.created||a.time)-(b.created||b.time):latest?b.time-a.time:title(a.pack).localeCompare(title(b.pack)))))
        .filter(({pack})=>[pack.name,pack.nameEn,pack.author,pack.id].join(" ").toLowerCase().includes(q));
    $("found-line").hidden=!q;
    $("found").textContent=list.length+t(" 个匹配项| matches");
    const box=$("cards");
    box.replaceChildren();
    if(!list.length)box.append(node("p",q?t("没有匹配项。|No results."):source==="work"?
        t("编辑任意模板，作品会自动保存在这个浏览器。|Edit a template to save a local copy in this browser."):
        t("导入 .potepup、JSON 或含 manifest.json 的分件。原稿会进入作品。|Import .potepup, JSON or a manifest with its parts. Projects open in Work.")));
    for(const row of list) {
        const b=button("",()=>choose(row),"card");
        b.dataset.key=row.key;b.setAttribute("aria-pressed",row.key===selected?.key);
        b.title=[title(row.pack),row.pack.id,row.pack.author].filter(Boolean).join(" · ");
        const cv=node("canvas");
        cv.width=270;cv.height=236;
        const duplicate=list.filter(r=>title(r.pack)===title(row.pack));
        const suffix=duplicate.length>1?" · "+(duplicate.indexOf(row)+1)+" "+(row.pack.author||row.pack.id):"";
        b.append(cv,node("span",(row.pin?"★ ":"")+title(row.pack)+suffix));box.append(b);
        textures(row.pack).then(tex=>{if(token===gallerySeq)render(cv,row.pack,tex,{keyboard:selectedKb(),zoom:1.05,flip});}).catch(fail);
    }
    $("locate").hidden=!q&&selected?.source===source;
    if(q&&work()&&!list.includes(selected)){
        const msg=node("p",t("当前稿仍在编辑。点定位清除搜索。|Your draft stays open. Locate it to clear search."),"message");
        box.prepend(msg);
    }
    if(p)refreshTitle();
    return list;
}
function makeWork(copy=false) {
    $("outfit-help").hidden=true;
    if(work()&&!copy)return;
    const current=p;
    const next=clone(p);
    next._studioBase??=clone(p);
    next._studioColors??={};next._studioParts??={};
    next.id="studio_"+id().replaceAll("-","").slice(0,16);
    if(copy) {
        const name=(key,suffix,n)=>{
            let count=1,label;
            do {
                const post=suffix+(count>1?" "+count:"");
                label=(current[key]||current.name).slice(0,n-post.length)+post;
                count++;
            }while(records.some(x=>x.pack[key]===label));
            return label;
        };
        next.name=name("name"," 副本",64);next.nameEn=name("nameEn"," Copy",256);
    }
    p=next;
    selected={source:"work",key:id(),time:Date.now(),created:Date.now(),pin:false,pack:clone(p)};
    next._draftID=selected.key;
    source="work";$("search").value="";
    opened=clone(p);dirty=true;
    if($("field-id")&&document.activeElement!==$("field-id"))$("field-id").value=p.id;
}
async function bake() {
    const token=++composeSeq,rev=seq;
    const draft=clone(p);
    await compose(draft);
    if(token!==composeSeq||seq!==rev)return false;
    p.parts=draft.parts;p.diyZones=draft.diyZones;
    return true;
}
async function save(explicit=false) {
    clearTimeout(autosave);
    if(savePromise)await savePromise;
    if(explicit&&!work())makeWork();
    if(!dirty){
        if(explicit&&work()){
            const row=selected,revision=seq;
            try{
                const latest=await storedRow(row.key);
                if(row!==selected||revision!==seq)return false;
                if(!sameRevision(row,latest))throw conflict(row.key,latest);
            }catch(e){fail(e);return false;}
        }
        return true;
    }
    const action=async()=>{
        const rev=seq;
        try {
            metadata(p);
            if(!await bake())return false;
            validate(p,true);
            const row={...selected,pack:clone(p),time:Date.now(),customScale};
            
            await persist(row);
            if(rev!==seq||row.key!==selected.key)return false;
            selected=row;dirty=false;conflictKey="";
            pref("sangou_last_dog_work",row.key);
            if(explicit)info();
            cards();refreshTitle();
            return true;
        } catch(e) {fail(e);refreshTitle();return false;}
    };
    savePromise=action();
    try{return await savePromise;}finally{savePromise=null;}
}
async function flush() {
    if(!dirty||await save())return true;
    return ask("离开当前作品？|Leave this work?",t("最近的修改没有保存。离开会丢失这些修改。|Your latest edits are unsaved. Leaving will discard them."));
}
function select(row,newTab="basic") {
    clearTimeout(autosave);++seq;++composeSeq;
    selected=row;source=row.source;p=clone(row.pack);opened=clone(p);
    if(row.source==="work")pref("sangou_last_dog_work",row.key);
    dirty=false;undo=[];redo=[];lastEdit="";locked=new Set();compare=false;picker="";trial=-1;
    customScale=scaleByProject.get(row.key)??row.customScale??(![.8,.9,1].includes(p.proportions.bodyScale)?p.proportions.bodyScale:undefined);
    tab=newTab;pose="desk";anchorKey="leftEye";$("motion").value="still";$("zoom").value="1";
    info();cards();inspector();refresh();
}
async function choose(row) {
    $("outfit-help").hidden=true;
    if(row.key===selected?.key)return;
    if(await flush())select(row);
}
const reduced=matchMedia("(prefers-reduced-motion: reduce)");
let paintTimer=0,paintFrame=0;
function repaint() {
    clearTimeout(paintTimer);cancelAnimationFrame(paintFrame);
    paintTimer=paintFrame=0;
    if(document.hidden||!pixels||!renderPack)return;
    const motion=$("motion").value;
    const animated=!reduced.matches&&tab!=="fit"&&["idle","type","look","pet","drag"].includes(motion);
    const seconds=animated?performance.now()/1000:.35;
    const phase=seconds*2*Math.PI*renderPack.physics.tail.idleHz;
    const opts={keyboard:selectedKb(),guides:guides&&tab==="fit"&&!compare,zoom:previewZoom(),flip,edge:pose==="edge",phones:$("phones").checked,
        point:tab==="fit"&&!compare?currentPoint():null,closed:motion==="smile"||motion==="pet",pant:motion==="pant",
        press:motion==="type"||motion==="hold",hold:motion==="hold",mouse:["mouse","left","right","middle","drag"].includes(motion),button:motion,
        mouseX:motion==="left"?10:motion==="drag"?Math.sin(seconds*3.5)*9:0,
        mouseY:motion==="drag"?Math.cos(seconds*3.5)*6:0,
        tick:Math.floor(seconds*4),ear:animated?Math.sin(phase*.6)*.48:0,wag:animated?Math.sin(phase):0,
        turn:motion==="look"?Math.sin(seconds*1.9):motion==="gaze"?gaze.x:motion==="pet"?.48*Math.sin(seconds*3):0,
        pitch:motion==="look"?Math.cos(seconds*2.4)*.8:motion==="gaze"?gaze.y:motion==="pet"?.55:0};
    render($("preview"),renderPack,pixels,opts);
    if(pose==="both")render($("second"),renderPack,pixels,{...opts,edge:true,point:null,guides:false});
    // Still poses and direct gaze only draw in response to a change.
    if(animated)paintTimer=setTimeout(()=>{paintFrame=requestAnimationFrame(repaint);},36);
}
async function refresh(tint=false) {
    const token=++renderSeq;
    refreshTitle();
    try {
        if(tint&&!await bake())return;
        const show=compare?base():p;
        const tex=await textures(show);
        if(token!==renderSeq)return;
        renderPack=show;pixels=tex;
        repaint();
        if(!compare&&trial!==seq)await trialDraw();
        if(tab==="basic")sizeHint();
    }catch(e){fail(e);}
}
let lastTime=0;
function changed(tint,redraw) {
    ++seq;dirty=true;compare=false;info();trial=-1;
    if(redraw)inspector(true);
    refresh(tint);
    clearTimeout(autosave);autosave=setTimeout(()=>save(),650);
}
function edit(key,fn,{tint=false,redraw=false,discrete=false}={}) {
    if(!work())makeWork();
    const now=performance.now();
    if(discrete||lastEdit!==key||now-lastTime>800&&!key.startsWith("drag:")) {
        undo.push(clone(p));if(undo.length>40)undo.shift();
    }
    lastEdit=key;lastTime=now;redo=[];
    fn(p);changed(tint,redraw);
}
function history(back) {
    const from=back?undo:redo,to=back?redo:undo;
    if(!from.length)return;
    to.push(clone(p));p=from.pop();lastEdit="";picker="";
    changed(true,true);
}
function movePiece(pl,x,y) {
    const dx=clamp(x,Math.max(-200,pl.x-pl.cx-200),Math.min(600,pl.x-pl.cx+600))-pl.x;
    const dy=clamp(y,Math.max(-200,pl.y-pl.cy-200),Math.min(600,pl.y-pl.cy+600))-pl.y;
    pl.x+=dx;pl.cx+=dx;pl.y+=dy;pl.cy+=dy;
}
const pivotFor=key=>({earLeft:"leftEarPivot",earRight:"rightEarPivot",tail:"tailPivot"})[key];
function place(d,key,axis,value) {
    const a=d.placements[key];
    if(axis==="x"||axis==="y")return movePiece(a,axis==="x"?value:a.x,axis==="y"?value:a.y);
    if(axis==="rotDeg"){a.rotDeg=value;return;}
    const root=d.anchors[pivotFor(key)],lock=locked.has(key);
    const factor=lock?clamp(value/a[axis],Math.max(1/a.w,1/a.h),Math.min(500/a.w,500/a.h)):value/a[axis];
    for(const [k,coord] of [["w","x"],["h","y"]])if(k===axis||lock) {
        const origin=lock?root[coord]:a[coord];
        a[k]=Math.round(a[k]*factor*1e6)/1e6;
        for(const field of [coord,"c"+coord])a[field]=clamp(origin+(a[field]-origin)*factor,-200,600);
    }
}
function syncNose(d) {
    const a=d.anchors;
    if(a.noseGeom)Object.assign(a.muzzleAnchor,{x:a.noseGeom.cx,y:a.noseGeom.cy,cy:a.noseGeom.cy});
    else a.muzzleAnchor.cy=a.muzzleAnchor.y;
}
function change(path,v,redraw=false) {
    if(get(p,path)===v)return;
    if(typeof v==="string"&&/^#[0-9A-Fa-f]{6}$/.test(v)){
        const recent=[v,...($("recent-colors")?.querySelectorAll("option")||[])].map(x=>x.value||x);
        pref("dog_colors",JSON.stringify([...new Set(recent)].slice(0,7)));colorsList();
    }
    const tint=/^(_studioColors\.|anchors\.|diyZones\.enabled)/.test(path);
    edit(path,d=>{
        if(path.startsWith("placements.")) {
            const [,key,axis]=path.split(".");place(d,key,axis,v);return;
        }
        if(path.startsWith("headphoneSpec."))d.headphoneSpec??={uCenter:-5,vCup:-13,halfSpan:70,archV:56};
        if(path==="proportions.bodyScale") {
            if(![.8,.9,1].includes(v)){customScale=v;scaleByProject.set(selected.key,v);}
            d.sizeClass=v<.85?"S":v<.95?"M":"L";
        }
        if(path.startsWith("_studioColors.")) {
            const [,key,prop]=path.split(".");
            d._studioColors[key]??=clone(defaults.furZones[key]);
            if(prop!=="enabled")d._studioColors[key].enabled=true;
            set(d,"diyZones.enabled",true);
        }
        if(path.startsWith("diyZones.")&&path!=="diyZones.enabled")set(d,"diyZones.enabled",true);
        if(path.startsWith("mouth.lipCoverColors."))set(d,"diyZones.muzzle.syncLipCover",false);
        if(path==="eyeStyle") {
            set(d,"components.eyeStyle",v);
            if(v==="almond"&&!d.irisColor){d.irisColor=d.palette.irisColor=d.components.irisColor="#9E531D";}
        }
        if(path==="irisColor"){d.palette.irisColor=v;set(d,"components.irisColor",v);}
        set(d,path,v);
        if(path.startsWith("anchors.noseGeom.")||path.startsWith("anchors.muzzleAnchor."))syncNose(d);
    },{tint,redraw,discrete:redraw||typeof v==="boolean"});
    if(path.startsWith("_studioColors.")) {
        const box=$("field-"+path.split(".").slice(0,2).join(".")+".enabled");if(box)box.checked=get(p,path.split(".").slice(0,2).join(".")+".enabled");
    }
}
function blank() {
    select(gallery[0],"parts");makeWork();
    p.name=t("新犬稿|New dog");p.nameEn="New dog";p._studioBlank=true;
    p._studioParts=Object.fromEntries(pieces.map(key=>[key,null]));
    p.parts=clone(p._studioParts);
    for(const k of ["earLeft","earRight"]){p.placements[k]=null;p.anchors[pivotFor(k)]=null;}
    opened=clone(p);cards();changed(true,true);
}
function partChange(key,uri,reset=false) {
    edit("part."+key,d=>{
        const base=d._studioBase,first=d._studioBlank&&base.parts[key]===SangouDogPacks[0].parts[key];
        if(reset)delete d._studioParts[key];else d._studioParts[key]=uri;
        d.parts[key]=reset?base.parts[key]:uri;
        if(key!=="core") {
            const anchor=pivotFor(key),origin=base.placements[key]?base:SangouDogPacks[0];
            if(!d.parts[key]){d.placements[key]=null;d.anchors[anchor]=null;}
            else if(reset||!d.placements[key]) {
                d.placements[key]=clone(origin.placements[key]);d.anchors[anchor]=clone(origin.anchors[anchor]);
            }
        }
        if(!reset&&uri&&(first||!base.parts[key])) {
            base.parts[key]=uri;
            if(key!=="core"){base.placements[key]=clone(d.placements[key]);base.anchors[pivotFor(key)]=clone(d.anchors[pivotFor(key)]);}
        }
    },{tint:true,redraw:true,discrete:true});
}
let container,serial=0;
const append=(...items)=>container.append(...items);
function section(name,fn) {
    const parent=container;
    const group=node("details");group.dataset.key=name;group.append(node("summary",t(name)));
    parent.append(group);container=group;fn();container=parent;
}
function row(label,input,...extra) {
    const box=node("div","","field"),title=node("label",t(label));
    input.id||="control-"+(++serial);title.htmlFor=input.id;
    box.append(title,input,...extra);append(box);
}
const heading=name=>append(node("h3",t(name)));
const note=name=>append(node("p",t(name)));
function text(label,path) {
    const x=node("input");x.id="field-"+path;x.value=get(p,path)||"";
    x.oninput=()=>change(path,x.value);row(label,x);
}
function slider(label,path,min,max,step=.01,initial=0) {
    const range=node("input"),num=node("input");
    range.type="range";num.type="number";range.id="field-"+path;num.ariaLabel=t(label);
    const value=get(p,path)??initial;
    for(const x of [range,num]){x.min=min;x.max=max;x.step=step;x.value=value;}
    num.step="any";
    function apply(value) {
        change(path,value);
        if(path==="proportions.bodyScale")sizeButtons($("body-sizes"));
        if(path.startsWith("placements.")){
            // Resizing a locked piece also changes its other axis and origin.
            // Refresh those values without destroying the focused control.
            const root=path.slice(0,path.lastIndexOf(".")+1);
            for(const axis of ["x","y","w","h","rotDeg"]){
                const other=$("field-"+root+axis);
                if(!other)continue;
                const v=get(p,root+axis)??0;
                other.value=v;other.nextElementSibling.value=v;
            }
        }
    }
    range.oninput=()=>{num.value=range.value;apply(+range.value);};
    num.onchange=()=>{
        if(num.value&&num.validity.valid){range.value=num.value;apply(+num.value);}
        else num.value=get(p,path)??initial;
    };
    num.title=min+" – "+max+" · "+step;
    if(path.startsWith("_peek.")){
        const reset=button("↺",()=>change(path,initial,true),"subtle");reset.title=t("还原|Reset");
        row(label,range,num,reset);
    }else row(label,range,num);
}
function check(label,path,initial=false,redraw=false) {
    toggle(label,get(p,path)??initial,v=>change(path,v,redraw),path);
}
function toggle(label,checked,onchange,key) {
    const x=node("input");x.type="checkbox";x.id="field-"+key;x.checked=checked;x.onchange=()=>onchange(x.checked);
    const tag=node("label","","check");tag.append(x,node("span",t(label)));append(tag);
}
function color(label,path,fallback="#7F614F") {
    const c=node("input"),hex=node("input"),value=get(p,path)||fallback;
    c.type="color";c.id="field-"+path;c.value=/^#[0-9a-f]{6}$/i.test(value)?value:fallback;
    hex.setAttribute("list","recent-colors");hex.value=c.value.toUpperCase();hex.className="hex";hex.maxLength=7;hex.ariaLabel=t(label)+" HEX";
    c.oninput=()=>{hex.value=c.value.toUpperCase();change(path,hex.value);};
    hex.onchange=()=>{
        let val=hex.value.trim().replace(/^#/,"");
        if(/^[0-9a-f]{3}$/i.test(val))val=Array.from(val,x=>x+x).join("");
        if(/^[0-9a-f]{6}$/i.test(val)){c.value="#"+val;change(path,c.value.toUpperCase());}
        hex.value=c.value.toUpperCase();
    };
    const pick=button("◎",()=>{picker=picker===path?"":path;inspector(true);refreshTitle();},"pick");
    pick.title=t("从预览取色|Pick from preview");pick.setAttribute("aria-pressed",picker===path);
    row(label,c,hex,pick);
}
function selectControl(label,list,value,action,key) {
    const s=node("select");s.id="field-"+key;options(s,list,value);s.onchange=()=>action(s.value);
    row(label,s);
}
function choice(label,path,list,fallback) {
    selectControl(label,list,get(p,path)??fallback,v=>change(path,v,true),path);
}
function sizeButtons(group) {
    if(!group)return;
    group.replaceChildren();
    [.8,.9,1,customScale].forEach((scale,i)=>{
        if(!scale)return;
        const b=button(["S 80%","M 90%","L 100%",Math.round(scale*100)+"%"][i],()=>change("proportions.bodyScale",scale,true));
        b.setAttribute("aria-pressed",scale===p.proportions.bodyScale);group.append(b);
    });
}
function basic() {
    heading("作品信息|Details");
    text("名称|Name","name");text("英文名|English","nameEn");text("作者|Author","author");text("ID","id");
    note("ID 可用 2–32 个小写字母、数字、连字符或下划线。|Use 2–32 lowercase letters, digits, hyphens or underscores.");
    heading("体型与前腿|Body and legs");
    const group=node("div","","seg");group.id="body-sizes";
    sizeButtons(group);append(group);
    slider("整体比例|Body","proportions.bodyScale",.6,1.4,.01,1);
    const hint=node("p");hint.id="bounds";append(hint);
    toggle("按桌面大小预览|Desktop size",actual,desktopView,"desktop");
    const px=node("input");px.id="field-canvas";px.type="number";px.min=120;px.max=1440;px.value=actualPx;
    px.onchange=()=>{
        if(!Number.isFinite(px.valueAsNumber)){px.value=actualPx;return;}
        actualPx=clamp(Math.round(px.valueAsNumber),120,1440);px.value=actualPx;
        desktopView(true);
    };
    row("桌宠画布 px|Canvas px",px);
    if(desktopWidth)append(button(t("恢复开页宽度 |Restore opening width ")+desktopWidth+" px",()=>{
        actualPx=desktopWidth;pose="desk";desktopView(true);inspector(true);refresh();
    },"subtle"));
    note("桌宠画布宽度按物理像素计算，仅用于预览。|The desktop canvas width is in physical pixels. Preview only.");
    slider("头部大小|Head","proportions.headScale",.65,1.4,.01,1);
    slider("爪宽|Paw width","proportions.pawWidthScale",.5,1.8,.01,1);
    slider("前腿粗细|Leg width","proportions.legStrokeScale",.5,2,.01,1);
    const sampleButton=button("从肩部与嘴角吸取毛色|Sample shoulders and lips",async()=>{
        const rev=seq;
        try{
            const colors=await sample(p);
            if(rev!==seq)return;
            if(!Object.keys(colors).length)return info(t("采样位置没有毛色。|No fur found at sample points."));
            edit("sample",d=>Object.entries(colors).forEach(([k,v])=>set(d,k,v)),{redraw:true,discrete:true});
        }catch(e){fail(e);}
    },"subtle");
    sampleButton.disabled=!p.parts.core;append(sampleButton);
    color("前腿|Legs","palette.legPrimary");color("阴影|Shade","palette.legShade");color("轮廓|Outline","palette.ink");
    section("原版犬包专用|PotePup only",()=>{
        color("徽章|Badge","badgeColor");
        [0,1,2].forEach(i=>color(t("上唇 |Lip ")+(i+1),"mouth.lipCoverColors."+i));
        note("仅用于兼容犬包，Cat 不绘制徽章和唇罩。|Saved for compatibility. Cat does not draw the badge or lip cover.");
    });
}
function applyLook(key) {
    if(!key)return;
    edit("look",d=>{
        delete d._studioSock;delete d._studioEyes;
        const base=d._studioBase;
        if(key==="reset") {
            d.diyZones=clone(base.diyZones||{});d.palette=clone(base.palette);
            if(d.irisColor)d.palette.irisColor=d.irisColor;
            d._studioColors=clone(d.diyZones.furZonesBaked===false?d.diyZones.furZones||{}:{});
            d.mouth.lipCoverColors=clone(base.mouth.lipCoverColors);
        } else {
            const {palette,...diy}=clone(looks[key]);
            d.diyZones=diy;d._studioColors=clone(diy.furZones);
            for(const k of ["legPrimary","legShade","ink","nose"])d.palette[k]=palette[k]||base.palette[k];
        }
    },{tint:true,discrete:true,redraw:true});
}
function zoneSwitch() {
    check("启用分区与面部花纹|Enable coat and markings","diyZones.enabled",true,true);
    selectControl("套用配色|Preset",[["","选择配色…|Choose…"],["gs_saddle","德牧黑口套 · 铁包金|Black and tan"],["shiba_socks","白嘴套 · 白手套|White muzzle & socks"],
        ["ice_smoke","冰蓝鸳鸯眼 · 烟灰|Ice & smoke"],["reset","恢复原配色|Original colors"]],"",applyLook,"look");
    if(p.diyZones?.enabled===false){
        note("打开总开关可恢复所有分区。也可只开下方一区，其他花纹会关闭，可撤销。|Enable markings to restore all, or choose one section below. Other markings switch off. Undo is available.");
        const furNames=["头顶|Crown","脸底|Base coat","背鞍|Saddle","胸腹|Chest","后腿|Hind leg","外耳|Outer ear","内耳|Inner ear","尾根|Tail base","尾尖|Tail tip"];
        const options=zones.FUR_ZONE_KEYS.map((k,i)=>[k,furNames[i]]);
        selectControl("只开一区|Only one",[["","选择…|Choose…"],...options,["pawSocks","爪袜|Socks"],["eyes","鸳鸯眼|Eyes"],["muzzle","口吻|Muzzle"],["brows","眉毛|Brows"],["cheeks","脸颊|Cheeks"]],"",key=>{
            if(!key)return;
            edit("one-zone",d=>{
                d.diyZones.enabled=true;
                d._studioColors??={};
                for(const k of zones.FUR_ZONE_KEYS){
                    if(k===key)d._studioColors[k]??=clone(defaults.furZones[k]);
                    if(d._studioColors[k])d._studioColors[k].enabled=k===key;
                }
                set(d,"diyZones.pawSocks.enabled",key==="pawSocks");
                if(key==="eyes")d.diyZones.eyes=d.diyZones.eyes?.leftColor?d.diyZones.eyes:d._studioEyes||{leftColor:"#2EA8E6",rightColor:"#D9821E"};
                else if(d.diyZones.eyes){d._studioEyes=clone(d.diyZones.eyes);d.diyZones.eyes={leftColor:null,rightColor:null};}
                for(const [k,style] of [["muzzle","soft_mask"],["brows","pip_dots"],["cheeks","soft_blush"]]){
                    const path="diyZones."+k+".style",old=get(d,path);
                    set(d,path,key===k?(old&&old!=="none"?old:style):"none");
                }
            },{redraw:true,discrete:true,tint:true});
        },"onlyZone");
    }
}
function fur() {
    zoneSwitch();if(p.diyZones?.enabled===false)return;
    const names=["头顶|Crown","脸部底色|Base coat","背鞍|Saddle","胸腹|Chest","后腿|Hind leg","外耳|Outer ear","内耳|Inner ear","尾根|Tail base","尾尖|Tail tip"];
    zones.FUR_ZONE_KEYS.forEach((k,i)=>{
        const root="_studioColors."+k,def=defaults.furZones[k];
        heading(names[i]);check("启用|Enabled",root+".enabled");
        color("颜色|Color",root+".color",def.color);slider("着色强度|Intensity",root+".strength",.05,1,.01,.85);
        if(i===2)slider("背鞍深度|Depth",root+".depth",0,1,.01,.52);
        if(i===8)slider("尾尖比例|Ratio",root+".ratio",.04,.96,.01,.38);
    });
}
function face() {
    zoneSwitch();const enabled=p.diyZones?.enabled!==false;
    heading("眼睛|Eyes");
    choice("眼型|Shape","eyeStyle",[["bean","豆豆眼|Bean"],["almond","杏仁眼|Almond"],["almond_whale","露白眼|Whale"]]);
    const separate=p.diyZones?.eyes?.leftColor||p.diyZones?.eyes?.rightColor;
    if(enabled)toggle("鸳鸯眼|Two eye colors",!!separate,v=>edit("eyes",d=>{
        if(!v)d._studioEyes=clone(d.diyZones.eyes);
        set(d,"diyZones.eyes",v?d._studioEyes||{leftColor:"#2EA8E6",rightColor:"#D9821E"}:{leftColor:null,rightColor:null});
        if(v)delete d._studioEyes;
    },{redraw:true,discrete:true}),"eyes");
    if(separate&&enabled) {
        color("左眼|Left","diyZones.eyes.leftColor",p.irisColor||p.palette.eyeFill);
        color("右眼|Right","diyZones.eyes.rightColor",p.irisColor||p.palette.eyeFill);
    }else if(p.eyeStyle==="almond")color("虹膜|Iris","irisColor","#9E531D");
    else color("眼底|Eye base","palette.eyeFill");
    heading("鼻子与口吻|Nose and muzzle");
    color("鼻子|Nose","palette.nose");color("舌根|Tongue base","palette.tongueTop");
    color("舌尖|Tongue tip","palette.tongueBottom");color("口腔|Mouth","palette.oralCavity");
    if(!enabled)return;
    const m="diyZones.muzzle.";
    choice("口吻|Marking",m+"style",[["none","无|None"],["soft_mask","柔和|Soft"],["snout_patch","口鼻斑|Snout"],["bridge_mask","鼻梁斑|Bridge"]],"none");
    if((get(p,m+"style")||"none")!=="none") {
        color("口吻颜色|Muzzle",m+"color","#2A221F");
        if(get(p,m+"style")==="bridge_mask")color("鼻梁颜色|Bridge",m+"bridgeColor","#463933");
        slider("宽度|Width",m+"rx",2,160,.5,28);slider("高度|Height",m+"ry",2,160,.5,22);
        slider("左右|Horizontal",m+"offsetX",-55,55,.5);slider("上下|Vertical",m+"offsetY",-55,55,.5,4);
        slider("不透明度|Opacity",m+"opacity",0,1,.01,.92);slider("柔边|Feather",m+"feather",0,1,.01,.45);
        slider("转头视差|Parallax",m+"parallax",.75,1.65,.01,1.18);
        check("导出时同步唇罩|Sync lip colors on export",m+"syncLipCover",true);
    }
    heading("眉与颊|Brows and cheeks");
    for(const k of ["brows","cheeks"]) {
        const root="diyZones."+k+".",b=k==="brows";
        choice(b?"眉形|Brows":"脸颊|Cheeks",root+"style",[["none","无|None"],...(b?[["pip_dots","圆点|Dots"],["arch_brows","弯眉|Arch"]]:[["soft_blush","腮红|Blush"],["cheek_patch","颊斑|Patch"]])],"none");
        if((get(p,root+"style")||"none")!=="none"){
            color("颜色|Color",root+"color",defaults[k].color);
            slider("大小|Size",root+"size",.2,4,.05,1);slider("不透明度|Opacity",root+"opacity",0,1,.01,defaults[k].opacity);
            if(b){slider("左右|Horizontal",root+"offsetX",-30,30,.5);slider("上下|Vertical",root+"offsetY",-30,30,.5);}
        }
    }
    heading("爪袜|Paw socks");
    check("启用爪袜|Enable socks","diyZones.pawSocks.enabled",false,true);
    if(!p.diyZones?.pawSocks?.enabled)return;
    toggle("分别设置两只爪子|Separate paws",!!p._studioSock,v=>change("_studioSock",v?{
        color:p.diyZones.pawSocks.color||"#FFFDF9",length:p.diyZones.pawSocks.length??.34}:undefined,true),"separateSocks");
    color(p._studioSock?"远爪袜色|Far color":"袜色|Color","diyZones.pawSocks.color","#FFFDF9");
    slider(p._studioSock?"远爪袜长|Far length":"袜长|Length","diyZones.pawSocks.length",.05,1,.01,.34);
    if(p._studioSock){color("近爪袜色|Near color","_studioSock.color");slider("近爪袜长|Near length","_studioSock.length",.05,1,.01,.34);}
}
function parts() {
    heading("透明分件|Transparent parts");
    note("主体和尾巴必填。支持透明背景的 PNG 与 WebP，每件不超过 2 MB，边长不超过 2048 像素。|Body and tail required. Use PNG or WebP with transparency, up to 2 MB and 2048 px per side.");
    note("↺ 还原分件图片、位置和枢轴。减号可移除耳片。|↺ restores the part, placement and pivot. Use minus to remove an ear.");
    pieces.forEach((key,i)=>{
        const line=node("div","","part"),name=t(["主体|Body","尾巴|Tail","左耳|Left ear","右耳|Right ear"][i]);
        const im=node("img");im.alt="";if(p.parts[key])im.src=p.parts[key];
        line.append(im,node("span",name),button(p.parts[key]?"替换|Replace":"添加|Add",()=>{partKey=key;$("part").click();}));
        const restore=button("↺",()=>partChange(key,null,true));restore.ariaLabel=t("还原|Restore ")+name;
        if(base().parts[key]&&(!p._studioBlank||base().parts[key]!==SangouDogPacks[0].parts[key]))line.append(restore);
        if(i>=2&&p.parts[key]) {
            const minus=button("−",()=>partChange(key,null));minus.ariaLabel=t("移除|Remove ")+name;line.append(minus);
        }
        append(line);
        if(i&&p.placements[key]&&p.parts[key])section(name+t(" · 位置与旋转| · Position & angle"),()=>{
            const root="placements."+key+".";
            toggle("锁定宽高比与根部|Lock aspect ratio at root",locked.has(key),v=>v?locked.add(key):locked.delete(key),"lock-"+key);
            slider("X",root+"x",-200,600,.5);slider("Y",root+"y",-200,600,.5);
            slider("宽|Width",root+"w",1,500,.5);slider("高|Height",root+"h",1,500,.5);
            slider("角度|Angle",root+"rotDeg",-180,180,.5);
        });
    });
}
function fit() {
    heading("校准工位姿态|Desk anchors");
    note("选择锚点后，在预览中拖动。|Select a point and drag it in the preview.");
    const point=currentPoint();
    selectControl("锚点|Point",anchors(p).map(q=>[q.key,q.name]),point.key,key=>{anchorKey=key;inspector(true);refresh();},"anchor");
    toggle("锚点与辅助线|Anchor guides",guides,v=>{guides=v;repaint();},"guides");
    append(button("还原此点|Reset this anchor",()=>edit("anchorReset",d=>{
        for(const key of [point.x,point.y])set(d,key,get(base(),key)??get(opened,key)??get(p,key));
        if(/nose|muzzle/.test(point.key))syncNose(d);
    },{tint:true,discrete:true,redraw:true}),"subtle"));
    slider("X",point.x,point.minX,point.maxX,.5);slider("Y",point.y,point.minY,point.maxY,.5);
    if(point.x.endsWith(".cx")) {
        const root=point.x.slice(0,-2);
        slider("横向半径|Radius X",root+"rx",1,60,.1);slider("纵向半径|Radius Y",root+"ry",1,60,.1);
        if(point.key.endsWith("Eye")) {
            slider("眼角倾斜|Tilt",root+"tiltDeg",-60,60,.5);
            if(p.eyeStyle!=="bean") {
                slider("瞳孔半径|Pupil",root+"pupilR",.5,40,.1,get(p,root+"rx")*.96);
                slider("虹膜宽度|Iris width",root+"irisScaleX",.2,2.5,.01,1);
                slider("虹膜高度|Iris height",root+"irisScaleY",.2,2.5,.01,1);
            }
        }
    }
    section("颈部与前腿遮罩|Neck and leg mask",()=>{
        slider("颈部起点|Neck top","neckWarp.yTop",0,p.neckWarp.yBot-1,1);
        slider("颈部终点|Neck base","neckWarp.yBot",p.neckWarp.yTop+1,416,1);
        slider("遮罩起点|Mask start","nearMaskY.0",0,p.nearMaskY[1]-1,1);
        slider("遮罩终点|Mask end","nearMaskY.1",p.nearMaskY[0]+1,416,1);
    });
    section("会议耳机|Headphones",()=>{
        slider("左右|Horizontal","headphoneSpec.uCenter",-120,120,.5,-5);slider("上下|Vertical","headphoneSpec.vCup",-120,120,.5,-13);
        slider("耳罩距离|Span","headphoneSpec.halfSpan",20,160,.5,70);slider("头梁高度|Arch","headphoneSpec.archV",10,160,.5,56);
    });
    section("动作|Motion",()=>{
        slider("耳朵弹性|Ear spring","physics.earSpring.omega",2,32,.2);
        slider("耳摆角度|Ear swing","physics.earSpring.maxDeg",0,35,.5);
        slider("摇尾速度|Wag speed","physics.tail.idleHz",.1,5,.1);
        slider("摇尾幅度|Wag angle","physics.tail.idleAmpDeg",0,45,.5);
        slider("转头角度|Head turn","physics.head.maxYawDeg",0,45,.5);
        slider("低头角度|Look down","physics.head.maxPitchDownDeg",0,45,.5);
        slider("仰头角度|Look up","physics.head.maxPitchUpDeg",0,45,.5);
        slider("微笑幅度|Smile","physics.personality.closedSmileLift",-5,5,.1);
        slider("按键压爪|Squash","physics.personality.heavyPawSquash",.5,2,.05);
    });
}
function peek() {
    heading("调整趴姿|Edge pose");
    note("请将调整后的原稿拖到 Cat，保留趴姿设置。|Drop the edited project onto Cat to keep your edge pose.");
    slider("头部左右|Head X","_peek.headX",-12,12,.5);slider("头部上下|Head Y","_peek.headY",-12,12,.5);
    slider("头部比例|Head size","_peek.headScale",.8,1.15,.01,1);slider("颈部遮罩|Neck mask","_peek.neckY",-20,20,.5);
    slider("近爪左右|Near paw X","_peek.nearX",-12,12,.5);slider("近爪上下|Near paw Y","_peek.nearY",-12,12,.5);
    slider("远爪左右|Far paw X","_peek.farX",-12,12,.5);slider("远爪上下|Far paw Y","_peek.farY",-12,12,.5);
    append(button("还原趴姿|Reset edge pose",()=>change("_peek",undefined,true),"subtle"));
}
function inspector(keep=false) {
    const box=$("inspector"),top=keep?box.scrollTop:0;
    const open=keep?Array.from(box.querySelectorAll("details[open]"),e=>e.dataset.key):[];
    box.replaceChildren();container=box;
    ({basic,fur,face,parts,fit,peek})[tab]();
    for(const e of box.querySelectorAll("details"))e.open=open.includes(e.dataset.key);
    box.scrollTop=top;
    if(tab==="basic"&&pixels)sizeHint();
}
async function importFiles(files) {
    if(!files.length||reading||!await flush())return;
    const single=files.every(f=>/\.(?:potepup(?:-kb)?|zip|json)$/i.test(f.name));
    const bundles=single?files.map(f=>[f]):[files];
    if(bundles.length>64){info(t("最多一次导入 64 份文件。|Choose up to 64 files at once."));return;}
    if(reading)return;
    const rev=seq,errors=[];let target,kb,reused=0;
    reading=true;failures=[];
    for(const group of bundles){
        try{
            const {kind,pack}=await read(group);
            const source=kind==="keyboard"?"keyboard":kind==="project"?"work":"import";
            const prior=source!=="work"&&records.find(x=>x.source===source&&x.pack.id===pack.id&&JSON.stringify(x.pack)===JSON.stringify(pack));
            const row=prior||{pack,key:id(),source,time:Date.now(),created:Date.now()};
            if(prior)reused++;
            else{
                if(source==="work")pack._draftID=row.key;
                if(db)await persist(row);else records.push(row);
            }
            if(kind==="keyboard")kb=row.pack;else target=row;
        }catch(e){failures.push(group);errors.push(group[0].name+" · "+e.message);}
    }
    reading=false;
    $("retry-import").hidden=!failures.length;
    if(kb){$("key-help").hidden=true;refreshKeys();$("keyboard").value=keyboards.indexOf(kb);cards();repaint();}
    if(target&&rev===seq){
        $("search").value="";
        $("outfit-help").hidden=true;
        select(target);
    }
    else if(target)cards();
    if(errors.length)info(errors.join(" / "));
    else if(!db)info(t("浏览器禁用了本地存储，请导出原稿。|Local storage is disabled. Export a project to keep your work."));
    else if(bundles.length>1||reused)info(t("已载入 |Loaded ")+bundles.length+t(" · 已复用 | · Reused ")+reused);
    else if(kb)info(t("已载入键盘主题。|Keyboard theme loaded."));
}
async function wearCheck(d,request=true) {
    const a=d.anchors,tex=await textures(d),core=DogIO.canvas(416,416);
    core.drawImage(tex.core,0,0,416,416);
    const onFur=(x,y)=>core.getImageData(Math.round(x),Math.round(y),1,1).data[3]>48;
    const nose=a.noseGeom||{cx:a.muzzleAnchor.x,cy:a.muzzleAnchor.y};
    if(Math.hypot(a.leftEye.cx-a.rightEye.cx,a.leftEye.cy-a.rightEye.cy)<8||
        ![a.leftEye,a.rightEye,nose].every(q=>onFur(q.cx,q.cy))) {
        throw Error(t("眼鼻锚点需要分开并落在脸部图案上。请在校准页调整。|Place distinct eye and nose anchors on the painted face in Anchors."));
    }
    const matrices=transforms(d);
    for(const q of [a.leftEye,a.rightEye,nose]) {
        const point=matrices.head.transformPoint({x:q.cx,y:q.cy});
        if(point.x<4||point.x>536||point.y<4||point.y>468)throw Error(t("脸部超出画布，请调整头部比例或位置。|Face is outside the canvas. Adjust the head scale or position."));
    }
    for(const key of ["earLeft","earRight"])if(tex[key]) {
        const ear=DogIO.canvas(416,416),pl=d.placements[key];
        ear.translate(pl.cx,pl.cy);ear.rotate((pl.rotDeg||0)*Math.PI/180);
        ear.drawImage(tex[key],pl.x-pl.cx,pl.y-pl.cy,pl.w,pl.h);
        ear.resetTransform();ear.globalCompositeOperation="destination-in";ear.drawImage(core.canvas,0,0);
        if(!ear.getImageData(0,0,416,416).data.some((v,i)=>i%4===3&&v>32))
            throw Error(t("耳片与犬头脱开，请在分件页调整。|An ear is detached. Adjust its placement in Parts."));
    }
    const tail=DogIO.canvas(416,416),v=d.placements.tail;
    tail.translate(v.cx,v.cy);tail.rotate((v.rotDeg||0)*Math.PI/180);
    tail.drawImage(tex.tail,v.x-v.cx,v.y-v.cy,v.w,v.h);
    tail.resetTransform();tail.globalCompositeOperation="destination-in";tail.drawImage(core.canvas,0,0);
    const bytes=tail.getImageData(0,0,416,416).data;
    for(let i=3;i<bytes.length;i+=4)if(bytes[i]>32)return true;
    if(!request)return false;
    if(tailAccepted===seq)return true;
    const rev=seq;
    if(await ask("尾巴没有贴合主体|Tail may be detached",t("仍要使用这份犬稿吗？可在分件页调整尾巴。|Continue anyway? Adjust the tail in Parts."))&&rev===seq){tailAccepted=rev;return true;}
    return false;
}
async function exportFile(ext) {
    try {
        const d=await compose(clone(p));
        if(ext!=="sangou-dog-project.json") {
            validate(d);
            if(!await wearCheck(d))return;
        }
        if(ext==="sangou-dog-project.json"){
            try{metadata(d);}catch{
                if(!await ask("修正副本并另存原稿？|Repair the exported copy?",t("仅修正副本的名称、作者和 ID。|Only the exported name, author and ID will change.")))return;
                repairMetadata(d);
            }
        }
        const f=output(d,ext);
        const extra=$("paired").checked&&ext!=="sangou-dog-project.json"?output(d,"sangou-dog-project.json"):null;
        download(f);if(extra)download(extra);
        info(t("已生成 |Created ")+f.name+t("。拖入 Cat 即可穿戴。|. Drop it onto Cat to wear it."));
    } catch(e){fail(e);}
}
async function transfer(pin) {
    if(sending||compare||trial!==seq)return;
    sending=true;refreshTitle();
    try {
        const rev=seq,ticket=receiveToken,draft=await compose(clone(p));
        validate(draft);
        if(!await wearCheck(draft)||rev!==seq||compare)return;
        const project=output(draft,"sangou-dog-project.json");
        const auto=await deliver(ticket,project,pin,rev);
        if(auto===undefined)return;
        info(transferHelp(pin,auto));
        if(db)persist({source:"sent",key:"last-sent",pack:draft,parent:selected.key,time:Date.now()}).catch(fail);
    }catch(e){fail(e);}
    finally{sending=false;receiveHint();refreshTitle();}
}
async function wearAfterCheck(revision) {
    await refresh();
    if(seq!==revision||compare)return;
    if(trial!==revision)await trialDraw();
    if(seq===revision&&!compare)$("wear").click();
}
function controls() {
    moreControls();
    $("wear").onclick=()=>transfer(false);
    $("desktop-pin").onclick=()=>transfer(true);
    $("lang").onclick=()=>{en=!en;pref("kurocat_workshop_lang",en?"en":"zh");refreshLanguage();cards();inspector();refresh();};
    $("sources").onclick=e=>{
        if(e.target.dataset.source){source=e.target.dataset.source;$("search").oninput();}
    };
    $("order").onclick=()=>{
        if(createdOrder){createdOrder=false;latest=true;}
        else if(latest)latest=false;else createdOrder=true;
        cards();
    };
    $("clear-find").onclick=()=>{$("search").value="";$("search").oninput();$("search").focus();};
    $("search").oninput=()=>{
        const visible=cards();
        if(!work()&&visible.length&&!visible.some(x=>x.key===selected.key)){
            if(visible[0].source!=="template")$("outfit-help").hidden=true;
            select(visible[0]);
        }
    };
    $("tabs").onclick=e=>{
        if(!e.target.dataset.tab)return;
        tab=e.target.dataset.tab;picker="";pose=tab==="peek"?"edge":"desk";
        if(tab==="fit"){actual=false;$("motion").value="still";$("zoom").value="1";}
        inspector();refresh();
    };
    $("poses").onclick=e=>{
        if(!e.target.dataset.pose)return;
        pose=e.target.dataset.pose;
        if(pose==="desk"&&tab==="peek"){tab="basic";inspector();}
        refresh();
    };
    $("grounds").onclick=e=>{if(e.target.dataset.ground){ground=e.target.dataset.ground;refreshTitle();}};
    $("compare").onclick=()=>{compare=!compare;refresh();};
    $("flip").onclick=()=>{flip=!flip;cards();refresh();};
    $("keyboard").onchange=()=>{$("key-help").hidden=true;cards();repaint();};
    $("save-kb").onclick=()=>{try{download(output(selectedKb(),"potepup-kb"));}catch(e){fail(e);}};
    $("zoom").onchange=()=>{actual=$("zoom").value==="actual";refreshTitle();repaint();};
    for(const key of ["motion","phones"])$(key).onchange=()=>{refreshTitle();repaint();};
    $("undo").onclick=()=>history(true);$("redo").onclick=()=>history(false);
    $("restart").onclick=()=>edit("restart",d=>{p=clone(opened);},{discrete:true,redraw:true,tint:true});
    $("reset").onclick=()=>edit("reset",d=>{
        const original=clone(base());
        p={...original,id:d.id,_studioBase:clone(original),_draftID:d._draftID,_studioColors:{},_studioParts:{}};
    },{discrete:true,redraw:true,tint:true});
    $("new").onclick=async()=>{if(await flush())blank();};
    $("save").onclick=async()=>{if(await save(true)){inspector(true);info(t("作品已保存在这个浏览器。|Saved in this browser."));}};
    $("copy").onclick=async()=>{
        if(!work()&&!await flush())return;
        clearTimeout(autosave);if(savePromise)await savePromise;
        makeWork(true);undo=[];redo=[];lastEdit="";
        changed(false,true);await save(true);
    };
    $("pin").onclick=async()=>{
        if(!await save())return;
        const row={...selected,pin:!selected.pin};
        try{await persist(row);selected=row;cards();}catch(e){fail(e);}
    };
    $("delete").onclick=async()=>{
        if(selected.source==="template")return;
        if(!await ask("移除本机作品？|Remove local work?",title(p)+t(" 将从此浏览器移除。已导出的文件会保留。| will be removed from this browser. Exported files are kept.")))return;
        try{
            clearTimeout(autosave);if(savePromise)await savePromise;
            const old=selected;await persist(old,true);
            select(records.find(x=>x.source===old.source)||gallery[0]);
        }catch(e){fail(e);}
    };
    $("retry-import").onclick=()=>importFiles(failures.flat());
    $("choose-outfit").onclick=()=>$("files").click();
    $("dismiss-outfit").onclick=()=>{$("outfit-help").hidden=true;};
    window.addEventListener("resize",updateDesktopWidth);
    function watchDisplay(){
        updateDesktopWidth();
        window.matchMedia("(resolution: "+window.devicePixelRatio+"dppx)").addEventListener("change",watchDisplay,{once:true});
    }
    watchDisplay();
    $("import").onclick=()=>$("files").click();
    $("files").onchange=e=>{const files=Array.from(e.target.files);e.target.value="";importFiles(files);};
    $("part").onchange=async e=>{
        const file=e.target.files[0],rev=seq,key=partKey;e.target.value="";
        if(!file)return;
        try{const uri=await replacement(file);if(seq===rev)partChange(key,uri);}catch(err){fail(err);}
    };
    function menu(open) {$("formats").hidden=!open;$("export").setAttribute("aria-expanded",open);}
    $("export").onclick=()=>{
        const special=[p._peek&&t("趴姿|Edge pose"),p._studioSock&&t("独立爪袜|Separate paws"),
            Object.keys(p._studioColors||{}).length&&t("毛色分区|Coat zones"),
            p._studioBase&&t("初始版本|Original")].filter(Boolean);
        $("project-fields").textContent=special.length?t("此稿独有 · |Project only · ")+special.join(" · "):"";
        menu($("formats").hidden);
    };
    $("formats").onclick=e=>{if(e.target.dataset.format){menu(false);exportFile(e.target.dataset.format);}};
    document.addEventListener("click",e=>{if(!e.target.closest(".menu"))menu(false);});
    document.addEventListener("dragover",e=>{e.preventDefault();document.body.classList.add("dropping");});
    document.addEventListener("dragleave",e=>{if(!e.relatedTarget)document.body.classList.remove("dropping");});
    document.addEventListener("drop",e=>{
        e.preventDefault();document.body.classList.remove("dropping");
        importFiles(Array.from(e.dataTransfer.files));
    });
    document.addEventListener("keydown",e=>{
        if(e.defaultPrevented||e.isComposing||e.keyCode===229||e.altKey)return;
        if(e.key==="Escape"){
            menu(false);if(picker){picker="";inspector(true);refreshTitle();}return;
        }
        if(!(e.metaKey||e.ctrlKey))return;
        if(document.querySelector("dialog[open]")){
            if(["s","o","enter","z","y"].includes(e.key.toLowerCase()))e.preventDefault();
            return;
        }
        const k=e.key.toLowerCase();
        if(k==="s"||k==="enter"){
            e.preventDefault();
            if(e.repeat)return;
            const input=e.target,rev=seq;
            if(input.matches('#inspector input[type="number"],#inspector input.hex')){
                if(input.type==="number"&&(!input.value||!input.validity.valid))
                    return info(t("请输入范围内的值 |Enter a value in range ")+input.min+" – "+input.max);
                if(input.classList.contains("hex")&&!/^#?(?:[a-f0-9]{3}|[a-f0-9]{6})$/i.test(input.value.trim()))
                    return info(t("颜色请用 3 位或 6 位十六进制。|Enter a 3- or 6-digit hex color."));
                input.blur();
            }
            if(k==="s")$("save").click();
            else if(seq===rev)$("wear").click();
            else if(!compare)wearAfterCheck(seq);
            return;
        }
        if(k==="o"){e.preventDefault();if(!e.repeat)$("import").click();}
        if(["z","y"].includes(k)&&!e.target.matches("input[type=text], input:not([type]),input[type=search],input[type=number],textarea")&&!e.target.isContentEditable){
            e.preventDefault();history(k==="z"&&!e.shiftKey);
        }
    });
    window.addEventListener("beforeunload",e=>{if(dirty){e.preventDefault();e.returnValue="";}});
    document.addEventListener("visibilitychange",()=>{repaint();if(document.hidden&&dirty)save();});
    reduced.addEventListener("change",repaint);
    drag();
}
function drag() {
    const cv=$("preview");
    let start;
    const local=e=>{
        const rect=cv.getBoundingClientRect(),z=previewZoom();
        const x=(e.clientX-rect.left)*540/rect.width,y=(e.clientY-rect.top)*472/rect.height;
        return {x:(x-270)/z+(z>1.4?275:270),y:(y-236)/z+(z>1.4?115:236)};
    };
    cv.onpointerdown=e=>{
        if(e.button!==0)return;
        if(picker) {
            const r=cv.getBoundingClientRect();
            const rgba=cv.getContext("2d").getImageData((e.clientX-r.left)*cv.width/r.width,(e.clientY-r.top)*cv.height/r.height,1,1).data;
            if(rgba[3]<32){info(t("请选择有图案的位置。|Pick a painted pixel."));return;}
            const key=picker;picker="";
            change(key,"#"+Array.from(rgba.slice(0,3),n=>n.toString(16).padStart(2,"0")).join("").toUpperCase(),true);
            inspector(true);refreshTitle();return;
        }
        if(compare||tab!=="fit"&&pose!=="edge")return;
        const pos=local(e),q=currentPoint(),m=transforms(p,{flip});
        const transform=(q.stage?m.stage:q.head?m.head:m.body).inverse();
        const side=(flip?540-pos.x:pos.x)>320?(pos.y>286?"near":"far"):"head";
        start={pos,side,q,transform,initial:clone(p._peek||{}),key:"drag:"+id()};
        cv.setPointerCapture(e.pointerId);
    };
    cv.onpointermove=e=>{
        if(!start) {
            if($("motion").value==="gaze") {
                const {x,y}=local(e);
                gaze.x=clamp(((flip?540-x:x)-285)/165,-1,1);
                gaze.y=clamp((y-80)/190,-1,1);
                if(!paintFrame)paintFrame=requestAnimationFrame(repaint);
            }
            return;
        }
        const pos=local(e),{q,side,initial,transform}=start;
        if(pose==="edge") {
            const gain=e.shiftKey?6.4:1.6,dx=(pos.x-start.pos.x)*(flip?-1:1)/gain,dy=(pos.y-start.pos.y)/gain;
            edit(start.key,d=>{
                set(d,"_peek."+side+"X",clamp((initial[side+"X"]||0)+dx,-12,12));
                set(d,"_peek."+side+"Y",clamp((initial[side+"Y"]||0)+dy,-12,12));
            });
        } else {
            const here=transform.transformPoint(pos);
            edit(start.key,d=>{
                set(d,q.x,clamp(Math.round(here.x*2)/2,q.minX,q.maxX));set(d,q.y,clamp(Math.round(here.y*2)/2,q.minY,q.maxY));
                if(/nose|muzzle/.test(q.key))syncNose(d);
            },{tint:true});
        }
    };
    cv.onlostpointercapture=()=>{if(start){start=null;inspector(true);}};
}
function repairMetadata(d){
    const clean=(s,n)=>String(s||"").replace(/:\/\/|[<>\x00-\x1f\x7f\\]/g," ").trim().slice(0,n).replace(/[\uD800-\uDBFF]$/,"");
    d.name=clean(d.name,64)||t("犬稿|Dog");d.nameEn=clean(d.nameEn,256);d.author=clean(d.author,256);
    try{metadata(d);}catch{d.id="studio_"+id().slice(0,8);}
}
function colorsList(){
    let list=$("recent-colors");
    if(!list){list=node("datalist");list.id="recent-colors";document.body.append(list);}
    try{list.replaceChildren(...JSON.parse(pref("dog_colors")||"[]").slice(0,7).map(color=>{
        const op=node("option");op.value=color;return op;
    }));}catch{}
}
function sizeHint(){
    const hint=$("bounds");
    if(!hint||!pixels||!p.parts.core)return;
    const cv=DogIO.canvas(270,236);
    const check=scale=>{
        render(cv.canvas,{...p,proportions:{...p.proportions,bodyScale:scale}},pixels,{});
        const a=cv.getImageData(0,0,270,236).data;
        let x0=270,y0=236,x1=0,y1=0;
        for(let i=3;i<a.length;i+=4)if(a[i]>24){
            const x=(i>>2)%270,y=(i>>2)/270|0;
            x0=Math.min(x0,x);x1=Math.max(x1,x);y0=Math.min(y0,y);y1=Math.max(y1,y);
        }
        return [x0,269-x1,y0,235-y1].map(v=>v*2);
    };
    let scale=p.proportions.bodyScale;
    const edges=check(scale);
    hint.textContent=Math.round(scale*100)+"% · "+t("余量 左/右/上/下 |Margins L/R/T/B ")+edges.join("/")+" px";
    if(Math.min(...edges)<4){
        let fit=Math.min(1.4,scale);
        while(fit>.6&&Math.min(...check(fit))<4)fit=Math.max(.6,Math.round((fit-.05)*100)/100);
        if(fit<scale&&Math.min(...check(fit))>=4)hint.append(button(t("建议 |Try ")+Math.round(fit*100)+"%",()=>change("proportions.bodyScale",fit,true),"subtle"));
        else hint.append(t(" · 请检查边缘| · Check edges"));
    }
}
async function verify(d){
    validate(d);
    const tex=await textures(d);
    for(const edge of [false,true]){
        const c=DogIO.canvas(270,236);
        render(c.canvas,d,tex,{edge});
        if(!c.getImageData(0,0,270,236).data.some((x,i)=>i%4===3&&x>64))throw Error(t("预览为空|Preview empty"));
    }
    return wearCheck(d,false);
}
async function trialDraw(){
    const rev=seq,token=++trialRevision,key=selected.key,tag=$("draw-check");
    tag.textContent=t("正在试绘…|Checking…");tag.className="";
    try{
        if(!p.parts.core||!p.parts.tail)throw Error(t("请补齐主体和尾巴。|Add body and tail."));
        const draft=clone(p),attached=await verify(draft);
        if(rev!==seq||token!==trialRevision)return;
        trial=rev;
        if(work())drawable.set(key,draft);
        tag.textContent=attached?t("两种姿态已通过试绘|Both poses ready"):t("请确认尾根是否贴合|Check tail attachment");
    }catch(e){
        if(rev!==seq||token!==trialRevision)return;
        trial=-1;tag.className="bad";tag.textContent=e.message;
        if(/锚点|anchor/i.test(e.message))tag.append(button("校准|Anchors",()=>document.querySelector('[data-tab="fit"]').click()));
    }
    refreshTitle();
}
function moreControls(){
    colorsList();
    $("collapse").onclick=()=>{document.body.classList.toggle("collapsed");refreshTitle();};
    $("wide").onclick=()=>{document.body.classList.toggle("wide");refreshTitle();};
    $("locate").onclick=()=>{
        source=selected.source;$("search").value="";cards();
        $("cards").querySelector('[aria-pressed="true"]')?.scrollIntoView({block:"nearest"});
    };
    $("gaze").onclick=e=>{if(e.target.dataset.x!==undefined){gaze={x:+e.target.dataset.x,y:+e.target.dataset.y};repaint();}};
    $("retry").onclick=()=>{trial=-1;refresh(true);};
    $("selftest").onclick=async()=>{
        $("selftest").disabled=true;
        try{
            for(const row of gallery)await verify(row.pack);
            info(t("十款模板已通过双姿态试绘。|All ten templates passed both pose checks."));
        }catch(e){fail(e);}finally{$("selftest").disabled=false;}
    };
    const d=$("manage-project");const close=()=>d.close();
    const recentSend=()=>storedRow("last-sent").catch(()=>records.find(x=>x.key==="last-sent"));
    let historyRequest=0;
    $("history").onclick=()=>{
        $("counts").textContent=t("可撤销 / 可重做 · |Undo / redo · ")+undo.length+" / "+redo.length;
        const request=++historyRequest,row=selected;
        $("restore-save").disabled=true;
        if(row.source!=="template")storedRow(row.key).then(latest=>{
            if(request!==historyRequest||selected.key!==row.key)return;
            $("restore-save").disabled=!latest;
            if(!latest&&records.some(x=>x.key===row.key))fail(conflict(row.key,latest));
        }).catch(fail);
        $("recover").disabled=!drawable.has(selected.key);
        $("last-wear").disabled=true;
        recentSend().then(row=>{if(request===historyRequest)$("last-wear").disabled=!row;});
        d.showModal();
    };
    $("checkpoint").onclick=async()=>{
        close();if(!await save(true))return;
        opened=clone(p);undo=[];redo=[];lastEdit="";refreshTitle();
    };
    $("restore-save").onclick=async()=>{
        close();if(!await ask("恢复已保存稿？|Restore saved work?",t("这将丢弃未保存的修改。|Unsaved edits will be lost.")))return;
        const key=selected.key,revision=seq;
        clearTimeout(autosave);
        if(savePromise)await savePromise;
        try{
            const latest=await storedRow(key);
            if(selected.key!==key||seq!==revision)return;
            if(!latest)throw conflict(key,latest);
            records=records.filter(item=>item.key!==key);records.push(latest);
            conflictKey="";select(latest);
        }catch(e){fail(e);}
    };
    $("recover").onclick=async()=>{
        close();const draft=drawable.get(selected.key);
        if(!draft||!await flush())return;
        p=clone(draft);$("copy").click();
    };
    $("last-wear").onclick=async()=>{
        close();if(!await flush())return;
        const sent=await recentSend();if(!sent)return;
        const same=records.find(x=>x.source==="work"&&JSON.stringify(x.pack)===JSON.stringify(sent.pack));
        if(same){select(same);return;}
        select({...sent,source:"import"});makeWork();undo=[];redo=[];lastEdit="";
        changed(false,true);await save(true);
    };
    $("retry-save").onclick=()=>{close();$("save").click();};
}

async function init() {
    refreshLanguage();
    let storage=true;
    try{await openLibrary();}catch{storage=false;}
    gallery=(await templates()).map(pack=>({source:"template",key:pack.id,pack}));
    refreshKeys();controls();
    const requested=params.get("breed")||"";
    const target=gallery.find((x,i)=>x.key===requested||x.key==="sg_"+requested||String(i)===requested);
    const last=records.find(x=>x.key===pref("sangou_last_dog_work")&&x.source==="work");
    // The active custom outfit is only available via a user-chosen file.
    // Never present the most recent browser work as that desktop snapshot.
    select(target||(!outfit&&last)||gallery[0]);
    $("outfit-help").hidden=!outfit;
    if(!storage)info(t("本地存储不可用，请导出原稿保留修改。|Local storage unavailable. Export a project to keep edits."));
}
init().catch(fail);
})();
