/* Local, offline workspace. Only static props enter the user’s skin draft. */
(() => {
  'use strict';
  const $ = id => document.getElementById(id);
  const port = window.CatWindowsDesk;
  const send = m => port.postMessage(m);
  const page = $('plant-page');
  const button = $('open-cat-garden');
  const entries = [
    ['pachira','发财树','Money tree','jade'],
    ['sunflower','向日葵','Sunflower','milk'],
    ['tulip','郁金香','Tulips','plum'],
    ['clover','四叶草','Four-leaf clover','clay'],
    ['cactus','小仙人掌','Cactus','clay'],
    ['sakura','迷你樱花树','Cherry tree','ink'],
    ['kumquat','小金橘树','Kumquat','jade'],
    ['evening','月见草','Evening primrose','ink'],
    ['koi','一尾金鱼','Goldfish','ink'],
    ['coffee','燕麦拿铁','Oat latte','milk'],
    ["betta","蓝月斗鱼","Moon betta","jade"],
    ["clown","珊瑚小丑鱼","Clownfish","ink"],
    ["angel","银翼神仙鱼","Angelfish","milk"],
    ["tancho","红白锦鲤","Kohaku koi","jade"],
    ["guppy","落日孔雀鱼","Sunset guppy","plum"],
    ["neon","霓虹灯鱼","Neon tetras","ink"],
    ["puffer","斑点河豚","Spotted puffer","clay"],
    ["americano","热美式","Americano","jade"],
    ["iced","冰美式","Iced Americano","ink"],
    ["cappuccino","卡布奇诺","Cappuccino","plum"],
    ["espresso","意式浓缩","Espresso","clay"],
    ["matcha","抹茶脏脏","Matcha dirty","jade"],
    ["mocha","海盐摩卡","Sea salt mocha","milk"]
  ];
  const fish = new Set(["koi","betta","clown","angel","tancho","guppy","neon","puffer"]);
  const cafe = new Set(["coffee","americano","iced","cappuccino","espresso","matcha","mocha"]);
  const cold = new Set(['iced','matcha']);
  const needsReach = id => !fish.has(id) && !cold.has(id);
  const groupFor = id => fish.has(id) ? 'fish' : cafe.has(id) ? 'cafe' : 'plant';
  const groups = Array.from($('desk-tabs').querySelectorAll('button'));
  const remembered = new Map();
  let group = 'plant', userPicked = false;
  const colors = [
    ['milk','奶白','Milk','#eee5d4'],
    ['jade','青瓷','Celadon','#86b69e'],
    ['clay','赤陶','Terracotta','#dc875c'],
    ['plum','藕粉','Rose','#e9b2b1'],
    ['ink','黛蓝','Indigo','#415372']
  ];
  port.configure(entries,colors);
  // A four-hour shared day. Use the app's growth model if connected,
  // and the equivalent static durations for a standalone offline preview.
  const cycles = {
    pachira:[60,'长成枝叶茂密的小树','a full crown of leaves'],
    sunflower:[30,'开出一朵金黄的向日葵','a sunny golden bloom'],
    tulip:[45,'一盆郁金香陆续盛开','tulips in full bloom'],
    clover:[14,'四片心形叶子都舒展开','four heart-shaped leaves'],
    cactus:[21,'小刺尖上开出粉花','pink flowers above the spines'],
    sakura:[90,'樱花开满枝头','a canopy of cherry blossoms'],
    kumquat:[120,'小白花结成金灿灿的橘子','white blossoms turning to golden fruit'],
    evening:[45,'每到傍晚就会开花','flowers that open at dusk']
  };
  const swimHours = {koi:56,betta:56,clown:40,angel:56,tancho:84,guppy:28,neon:28,puffer:40};
  const copy = {
    fishPause:['收起时暂停生长','Growth pauses while put away'],
    fishGrown:['小鱼已经长大啦，会保持现在的大小。','Fully grown. Your fish will stay this size.'],
    basis:['按每天陪伴 4 小时估算','Based on 4 hours together per day'],
    timeOff:['没有打开 Cat 的日子不计入生长周期。','Days away from Cat do not count.'],
    back:['返回编辑','Back to editor'],title:['工位布置','Workspace'],show:['显示工位物件','Local items'],
    plant:['绿植','Plants'],fish:['小鱼','Fish'],cafe:['咖啡','Coffee'],
    background:['杯垫','Coaster'],todayOnly:['只摆今天','Today only'],
    cupHelp:['过了午夜自动收起，不勾选就每天保留。','Puts this cup away at midnight. Leave unchecked to keep it every day.'],
    localScope:['保存在这台电脑，换肤保留','Stays on this PC across skins'],
    demoScope:['外观预览','Preview'],used:['已摆放','On desk'],
    care:['自然互动','Interactions'],scale:['大小','Size'],reset:['还原位置和大小','Reset position and size'],
    color:['花盆','Pot'],base:['底座','Stand'],cup:['杯子','Cup'],save:['保存合照','Save portrait'],
    name:['改名','Rename'],place:['摆到桌面','Put on desk'],hide:['收起来','Put away'],
    exchange:['替换工位物件','Swap an item'],replace:['收起','Put away'],confirm:['替换','Swap'],cancel:['取消','Cancel'],
    locked:['本机数据暂时只读，原记录已保留。','Read only. Your saved data is intact.'],
    invalid:['没有保存这次修改，请重试。','Could not save this change. Please try again.'],
    space:['这个位置放不下，请移开旁边的物件再试。','Move another item first to make room.'],
    reach:['这里猫爪够不着，试试挪开旁边的物件或换个皮肤。','Out of paw’s reach. Try moving another item or changing skins.'],
    hands:['近处已满，请选一盆绿植或一杯热饮换下。','Both nearby spots are taken. Choose a plant or hot drink to swap out.'],
    write:['暂时无法写入本机，请检查存储空间。','Cannot save locally. Check the available storage.'],
    failed:['暂时无法连接桌宠，请重新打开工坊。','Reopen the workshop to reconnect to Cat.'],
    packed:['桌上最多摆三件。选一件换下，收起后保留进度。','The desk holds three items. Choose one to put away. Your progress is saved.'],
    nearFull:['绿植和热饮共用近处两个位置。选一件换下，收起后保留进度。','Plants and hot drinks share two nearby spots. Choose one to put away. Your progress is saved.'],
    third:['第三件仍可摆鱼缸或冷饮。','A fish tank or cold drink can still go in the third spot.'],
    rested:['绿植和热饮合计最多两件。原来的第三件已收好，进度还在。','There’s room for two plants or hot drinks in total. Your third item was put away with its progress saved.'],
    swapBack:['想摆回来，选一件换下就好。','To bring it back, choose an item to swap out.'],
    drag:['可在桌面上直接拖动。','Drag it on the desktop to move it.'],
    dragNear:['可在桌面拖动，绿植和热饮要放在猫爪够得到的地方。','Drag on the desktop to move it. Keep plants and hot drinks within paw’s reach.'],
    moved:['已自动调整到合适的位置。','Position adjusted to fit the layout.'],
    crowded:['被当前皮肤的配饰挡住了，换个位置或皮肤即可。','Hidden behind a skin accessory. Try another position or skin.'],
    off:['已暂时隐藏，位置会保留。','Items are hidden. Their positions are saved.'],
    kept:['收起后仍会慢慢生长。','It will keep growing while put away.'],

    onDesk:['已摆放','On desk'],pictureError:['暂时无法生成合照。','Could not create the portrait.']
  };
  const english = () => window.KuroI18n?.lang === 'en';
  const t = key => copy[key][english() ? 1 : 0];
  const label = item => item[english() ? 2 : 1];
  const part = id => entries.find(row => row[0] === id);
  const choices = new Map();
  const cards = new Map();
  const swatches = new Map();
  const blocked = new Map();
  let state = { plants:[], enabled:true, care:true }, errorItem = '';
  let selected = entries[0][0], swap = false, editing = '', active = false, parked = false;
  let generation = 0, sequence = Promise.resolve(), loadedImage = '', requestedImage = 0, snapshotPending = false;
  const current = id => state.plants.find(p => p.id === id);
  const placed = () => state.plants.filter(p => p.desk);
  function swapOptions(id) {
    if (current(id)?.desk) return;
    const all = placed();
    // A third plant or hot drink needs a nearby spot even on a full desk.
    if (needsReach(id)) {
      const near = all.filter(item => needsReach(item.id));
      if (near.length >= 2) return {eligible:near, hint:'nearFull', room:all.length < 3};
    }
    if (all.length >= 3) return {eligible:all, hint:'packed'};
  }
  function draft(id) {
    if (!choices.has(id)) choices.set(id,{ name:port.name(id), glaze:part(id)[3] });
    return choices.get(id);
  }
  const details = id => current(id) || draft(id);
  const title = id => details(id).name || label(part(id));
  function tip(node,text) { node.title = text; node.setAttribute('aria-label',text); }
  function message(key) {
    const el = $('desk-status');
    el.textContent = key ? t(key) : '';
    el.hidden = !key;
  }
  function position(node,index) { port.icon(node,index); }
  function build() {
    if (cards.size) return;
    $('desk-place').setAttribute('aria-describedby','desk-hint');
    $('desk-old').setAttribute('aria-describedby','desk-hint');
    entries.forEach(([id],index) => {
      const card = document.createElement('button');
      card.type = 'button';
      card.dataset.item = id;
      const icon = document.createElement('span');
      icon.className = 'desk-sprite';
      icon.setAttribute('aria-hidden','true');
      position(icon,index);
      const name = document.createElement('span');
      card.append(icon,name);
      card.addEventListener('click', () => {
        if (selected === id && group===groupFor(id)) return;
        switchGroup(groupFor(id),id);
      });
      $('desk-items').appendChild(card);
      cards.set(id,{card,name});
    });
    colors.forEach(([glaze,,,color]) => {
      const node = document.createElement('button');
      node.type = 'button';
      node.dataset.glaze = glaze;
      node.style.setProperty('--pigment',color);
      node.addEventListener('click', () => {
        if (details(selected).glaze === glaze) return;
        if (current(selected)) change('glaze',{ id:selected,glaze });
        else { draft(selected).glaze = glaze; render(); }
      });
      $('desk-glazes').appendChild(node);
      swatches.set(glaze,node);
    });
  }
  function localize() {
    page.querySelectorAll('[data-copy]').forEach(n => {n.textContent = t(n.dataset.copy);});
    tip($('desk-photo'),t('save')); tip($('desk-pencil'),t('name')); tip($('desk-reset'),t('reset'));
    $('desk-nick').setAttribute('aria-label',t('name'));
    $('desk-tabs').setAttribute('aria-label',t('title'));
    for (const color of colors) tip(swatches.get(color[0]),label(color));
  }

  function switchGroup(next,id) {
    if (!active) return;
    userPicked=true;
    endScale();commitName();swap=false;
    remembered.set(group,selected);
    selected=id || remembered.get(next) ||
      placed().find(p=>groupFor(p.id)===next)?.id ||
      entries.find(row=>groupFor(row[0])===next)[0];
    group=next;
    render();
  }
  groups.forEach((button,i)=>{
    button.addEventListener('click',()=>{
      if (button.dataset.group!==group) switchGroup(button.dataset.group);
    });
  });
  function groupLayout() {
    for (const button of groups) {
      const selected=button.dataset.group===group;
      button.setAttribute('aria-pressed',String(selected));
      button.tabIndex=selected ? 0:-1;
    }
    $('desk-scope').textContent=t('localScope');
    $('desk-switches').hidden=(!state.plants.length && state.enabled);
    $('desk-capacity').textContent=t('used')+' '+placed().length+' / 3';
    $('desk-items').setAttribute('aria-label',t(group));
  }
  // One drawing at a time. Outdated results may not replace a newly chosen
  // item, a changed skin or an editor page that the user has already left.
  function preview(force = false) {
    if (!active || parked) return;
    const id = selected, glaze = details(id).glaze;
    const p = current(id);
    const night = p ? state.night : id === 'evening' || state.night;
    const key = [id,glaze,night,!!p,p?.scale,p?.desk,p?.shown,state.enabled].join('/');
    if (!force && key === loadedImage && !snapshotPending) return;
    const stamp = ++requestedImage;
    if (snapshotPending) return;
    snapshotPending = true;
    setTimeout(async () => {
      try {
        if (!active || parked || stamp !== requestedImage) return;
        const data = await send({op:'image',id,glaze,night});
        if (stamp !== requestedImage || !active || parked) return;
        $('desk-scene').src = 'data:image/jpeg;base64,' + data;
        loadedImage = key;
      } catch (_) { if (active) message('pictureError'); }
      finally {
        snapshotPending = false;
        if (active && !parked && stamp !== requestedImage) preview(true);
      }
    },12);
  }
  function render(renew = false) {
    if (!active) return;
    groupLayout();
    const p = current(selected);
    const item = details(selected);
    const locked = !!state.readOnly;
    const options = swapOptions(selected);
    const oldItem = $('desk-old'), previous = oldItem.value;
    // A refresh can put a today-only cup away while the chooser is open.
    // Never silently select a different item in its place.
    if (!options || locked || !state.enabled ||
        (previous && !options.eligible.some(old => old.id === previous))) swap = false;
    const plant = group==='plant';
    const taken = p?.desk && state.enabled;
    for (const [id,{card,name}] of cards) {
      card.hidden=groupFor(id)!==group;
      name.textContent = label(part(id));
      const placedHere = !!current(id)?.desk;
      card.setAttribute('aria-pressed',String(selected === id));
      card.classList.toggle('on-desk',placedHere);
      tip(card,title(id)+(placedHere ? ' · '+t('onDesk') : ''));
    }
    $('desk-name').textContent = title(selected);
    $('desk-name').title = title(selected);
    $('desk-cycle').hidden = group==='cafe';
    $('desk-estimate').hidden = false;
    if (plant) {
      $('desk-estimate').textContent=t('basis');
      const [fallback,zh,en]=cycles[selected];
      const days=state.cycles?.[selected] || fallback;
      $('desk-growth').textContent=english() ? 'About '+days+' days to see '+en+'.' : '相伴约 '+days+' 天，'+zh+'。';
      $('desk-cycle').title=t('timeOff');
    } else if (group==='fish') {
      const hours=state.swimHours?.[selected] || swimHours[selected];
      $('desk-growth').textContent=p?.fullSize ? t('fishGrown') : english()
        ? 'Young fish grow up in about '+hours+' hours on your desk.'
        : '小鱼苗在桌上陪你约 '+hours+' 小时，就长大啦。';
      $('desk-estimate').textContent=t('fishPause');
      $('desk-estimate').hidden=!!p?.fullSize;
      $('desk-cycle').title='';
    }
    $('desk-enabled').checked = state.enabled;
    $('desk-enabled').disabled = locked;
    $('desk-care').checked = state.care;
    $('desk-care').disabled = locked || !state.enabled;
    $('desk-pencil').hidden = locked || !!editing;
    $('desk-photo').hidden = false;
    $('desk-place').hidden = swap;
    $('desk-place').disabled = locked || !state.enabled;
    $('desk-place').textContent = t(p?.desk ? 'hide' : options ? 'exchange' : 'place');
    $('desk-place').classList.toggle('secondary',!!p?.desk);
    $('desk-replace').hidden = !swap;
    oldItem.replaceChildren();
    if (swap) {
      for (const old of options.eligible) oldItem.appendChild(new Option(title(old.id),old.id));
      if (previous) oldItem.value = previous;
    }
    $('desk-color-row').hidden = false;
    $('desk-today-row').hidden = group!=='cafe';
    $('desk-today').checked = !!item.todayOnly;
    $('desk-today').disabled = locked;
    $('desk-glaze-label').textContent = t(plant ? 'color' : group==='fish' ? 'base' : 
      cold.has(selected) ? 'background':'cup');
    for (const [glaze,node] of swatches) {
      node.setAttribute('aria-pressed',String(glaze === item.glaze));
      node.disabled = locked;
    }
    $('desk-size-row').hidden = !taken;
    const scale = $('desk-scale');
    scale.disabled = locked;
    $('desk-reset').disabled = locked;
    if (!dragging) {
      scale.value = String(Math.round((p?.scale || 1)*100));
      $('desk-amount').textContent = scale.value + '%';
    }
    const hints = [];
    if (!state.enabled) hints.push('off');
    else if (p?.desk) {
      const near = p.needsReach ?? needsReach(selected);
      if (!p.shown) hints.push(near ? 'reach' : 'crowded');
      else {
        if (p.moved) hints.push('moved');
        if (near) hints.push('dragNear');
        else if (!p.moved) hints.push('drag');
      }
    } else if (state.rested?.includes(selected)) {
      hints.push('rested');
      if (options) hints.push('swapBack');
      if (options?.room) hints.push('third');
    } else if (options) {
      hints.push(options.hint);
      if (options.room) hints.push('third');
    } else if (plant && p) hints.push('kept');
    const fitted = taken && p.shown && p.size < p.scale - .004;
    $('desk-hint').textContent = hints.map(t).join(english() ? ' ' : '') + (fitted ?
      (english() ? ' Fitted to '+Math.round(p.size*100)+'% for space.' : '为避让其他物件，当前显示为 '+Math.round(p.size*100)+'%。') : '');
    const error = !errorItem || errorItem === selected ? state.error : '';
    message(locked ? 'locked' : state.saveFailed ? 'write' : error);
    preview(renew);
  }
  // Serialise committed edits, including an outstanding name on page exit.
  function submit(payload, redraw = false) {
    const session = generation;
    sequence = sequence.then(async () => {
      const data = await send(payload);
      if (session !== generation || !active) return;
      state = data;
      errorItem = payload.id || '';
      if (payload.op==='open' && !userPicked) {
        selected = part(payload.id) ? payload.id : placed()[0]?.id || state.plants[0]?.id || entries[0][0];
        group=groupFor(selected);
      }
      render(redraw);
    }).catch(() => { if (active && session === generation) message('failed'); });
    return sequence;
  }
  const change = (edit,fields) => submit({op:'edit',edit,...fields},edit === 'reset');
  $('desk-enabled').addEventListener('change',e => { swap=false;change('enabled',{value:e.target.checked}); });
  $('desk-care').addEventListener('change',e => change('care',{value:e.target.checked}));
  $('desk-today').addEventListener('change',e=>{
    if (group!=='cafe' || state.readOnly) return;
    const id=selected, value=e.target.checked;
    if (current(id)) change('todayOnly',{id,value});
    else draft(id).todayOnly=value;
  });
  $('desk-place').addEventListener('click', () => {
    if (!state.enabled || state.readOnly || swap) return;
    const id=selected, item=current(id);
    if (item?.desk) change('sill',{id});
    else if (swapOptions(id)) {swap=true;render();$('desk-old').focus();}
    else if (item) change('desk',{id});
    else change('add',{id, ...draft(id)});
  });
  function cancelSwap() {
    swap=false;
    render();
    $('desk-place').focus();
  }
  $('desk-cancel').addEventListener('click',cancelSwap);
  $('desk-swap').addEventListener('click',() => {
    const id=selected, replace=$('desk-old').value;
    if (!swap || !swapOptions(id)?.eligible.some(old => old.id === replace)) return;
    swap=false;
    render();
    change('swap',{id,replace,...draft(id)});
  });
  const nick = $('desk-nick');
  function commitName(save=true) {
    if (!editing) return;
    const id=editing;
    editing='';
    const name=Array.from(nick.value.trim().replace(/[\x00-\x1f\x7f]/g,'')).slice(0,18).join('');
    nick.hidden=true;
    $('desk-name').hidden=false;
    $('desk-pencil').hidden=false;
    if (save && details(id).name !== name) {
      if (current(id)) {change('name',{id,name}); return;}
      draft(id).name=name;port.remember(id,name);
    }
    render();
  }
  $('desk-pencil').addEventListener('click',() => {
    editing=selected;
    $('desk-name').hidden=true;
    $('desk-pencil').hidden=true;
    nick.hidden=false;
    nick.value=details(selected).name;
    nick.placeholder=label(part(selected));
    nick.focus();nick.select();
  });
  nick.addEventListener('blur',() => commitName());
  let dragging=false, pendingScale=0;
  function sendScale() {
    clearTimeout(pendingScale);
    pendingScale=0;
    if (dragging) change('scale',{id:dragging,scale:Number($('desk-scale').value)/100});
  }
  function endScale() {
    if (pendingScale) sendScale();
    dragging=false;
  }
  $('desk-scale').addEventListener('input',e => {
    dragging=selected;
    $('desk-amount').textContent=e.target.value+'%';
    if (!pendingScale) pendingScale=setTimeout(sendScale,54);
  });
  $('desk-scale').addEventListener('change',endScale);
  $('desk-reset').addEventListener('click',()=>change('reset',{id:selected}));
  $('desk-photo').addEventListener('click',async () => {
    const id=selected, item=details(id);
    try {
      await send({op:'picture',id,glaze:item.glaze,name:item.name,en:english(),
        night:state.night || (!current(id) && id==='evening')});
    } catch (_) {message('pictureError');}
  });

  function lockEditor(lock) {
    if (lock) {
      for (const node of document.body.children) {
        if (node === page || node.tagName === 'SCRIPT') continue;
        blocked.set(node,[node.inert,node.getAttribute('aria-hidden')]);
        node.inert=true;
        node.setAttribute('aria-hidden','true');
      }
    } else {
      blocked.forEach(([was,aria],node) => {
        node.inert=was;
        if (aria==null) node.removeAttribute('aria-hidden'); else node.setAttribute('aria-hidden',aria);
      });
      blocked.clear();
    }
    document.body.classList.toggle('desk-open',lock);
  }
  function resume() {
    if (!active && !parked) window.dispatchEvent(new Event('cat:resume-editor'));
  }
  function openPlants(id) {
    // A click on a desktop pot must not strand a photo correction dialog
    // in the browser's top layer or discard the user's unfinished crop.
    if (!active && document.querySelector('dialog[open]')) return;
    if (active) { endScale(); commitName(); }
    generation++;
    userPicked=false;
    if (part(id)) selected=id;
    group=groupFor(selected);
    swap=false;
    const first=!active;
    active=true;
    build();localize();
    if (first) {
      page.hidden=false;
      $('desk-back').focus({preventScroll:true});
      lockEditor(true);
      page.scrollTop=0;
    }
    groupLayout();
    return submit({op:'open',id:id || ''},true);
  }
  function editSkin() {
    if (!active) return;
    endScale();commitName();
    active=false;generation++;requestedImage++;
    loadedImage='';swap=false;
    page.hidden=true;
    $('desk-scene').removeAttribute('src');
    lockEditor(false);

    resume();
    if (!parked) button.focus({preventScroll:true});
  }
  async function finishEditing() {
    if (active) {endScale();commitName();await sequence;}
    return true;
  }
  function suspend(value) {
    parked=value;
    if (parked) {endScale();commitName();}
    else resume();
  }
  function refresh() { if (active && !parked ) return submit({op:'read'},true); }
  function language() {
    port.describe();
    if (active) {localize();render();}
  }
  window.CatStudio={openPlants,editSkin,suspend,finishEditing,refresh,get paused(){return active || parked;}};
  $('desk-send').addEventListener('click', async () => {
    endScale();commitName();
    await sequence;
    try {port.apply();} catch (_) {message('write');}
  });
  window.addEventListener('load', () => { if (port.focus) openPlants(port.focus); });
  window.addEventListener('focus', refresh);
  document.addEventListener('visibilitychange',()=>{ if (!document.hidden) refresh(); });
  button.addEventListener('click',()=>openPlants());
  $('desk-back').addEventListener('click',editSkin);
  window.addEventListener('keydown',e=>{
    if (!active) return;
    e.stopImmediatePropagation();
    if (e.isComposing || e.keyCode === 229) return;
    const pos=groups.indexOf(e.target);
    if (pos!==-1 && ['ArrowLeft','ArrowRight','Home','End'].includes(e.key)) {
      e.preventDefault();
      const n=e.key==='Home'?0:e.key==='End'?groups.length-1:(pos+(e.key==='ArrowRight'?1:-1)+groups.length)%groups.length;
      groups[n].click();groups[n].focus();return;
    }
    if (e.key === 'Escape') {
      e.preventDefault();
      if (editing) commitName(false);
      else if (swap) cancelSwap();
      else editSkin();
    } else if (editing && e.key === 'Enter') {e.preventDefault();commitName();}
  },true);
  window.addEventListener('kurocat:langchange',language);
  window.addEventListener('DOMContentLoaded',language);
})();
