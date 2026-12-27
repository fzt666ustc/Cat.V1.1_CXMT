/* Local, offline workspace. Only static props enter the user’s skin draft. */
(()=>{
	'use strict';
	const $=id=>document.getElementById(id);
	const port=window.CatWindowsDesk;
	const page=$('plant-page');
	const button=$('open-cat-garden');
	const entries=[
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
	const fish=new Set(["koi","betta","clown","angel","tancho","guppy","neon","puffer"]);
	const cafe=new Set(["coffee","americano","iced","cappuccino","espresso","matcha","mocha"]);
	const groupFor=id=>fish.has(id)?'fish':cafe.has(id)?'cafe':'plant';
	const groups=Array.from($('desk-tabs').querySelectorAll('button'));
	const remembered=new Map();
	let group='plant';
	const colors=[
		['milk','奶白','Milk','#eee5d4'],
		['jade','青瓷','Celadon','#86b69e'],
		['clay','赤陶','Terracotta','#dc875c'],
		['plum','藕粉','Rose','#e9b2b1'],
		['ink','黛蓝','Indigo','#415372']
	];
	port.configure(entries,colors);
	const cycles={
		pachira:[60,'长成枝叶茂密的小树','a full crown of leaves'],
		sunflower:[30,'开出一朵金黄的向日葵','a sunny golden bloom'],
		tulip:[45,'一盆郁金香陆续盛开','tulips in full bloom'],
		clover:[14,'四片心形叶子都舒展开','four heart-shaped leaves'],
		cactus:[21,'小刺尖上开出粉花','pink flowers above the spines'],
		sakura:[90,'樱花开满枝头','a canopy of cherry blossoms'],
		kumquat:[120,'小白花结成金灿灿的橘子','white blossoms turning to golden fruit'],
		evening:[45,'每到傍晚就会开花','flowers that open at dusk']
	};
	const swimHours={koi:56,betta:56,clown:40,angel:56,tancho:84,guppy:28,neon:28,puffer:40};
	const copy={
		back:['返回编辑','Back to editor'],title:['工位布置','Workspace'],
		plant:['绿植','Plants'],fish:['小鱼','Fish'],cafe:['咖啡','Coffee'],
		rack:['已摆物件','On desk'],empty:['从下面挑一件，点「摆到桌面」后再应用。','Choose an item below, put it on your desk, then apply.'],
		unknown:['右键桌宠，选「桌面偏好 → 工位布置」查看当前布置。','Open the workshop from Cat to see your desk.'],
		todayOnly:['只摆今天','Today only'],cupHelp:['午夜自动收起。不勾选就每天保留。','Put away at midnight. Leave unchecked to keep it every day.'],
		scale:['大小','Size'],reset:['还原位置和大小','Reset position and size'],
		color:['花盆','Pot'],base:['底座','Stand'],cup:['杯垫','Coaster'],
		name:['改名','Rename'],place:['摆到桌面','Put on desk'],hide:['收起来','Put away'],
		store:['收起','Store'],choose:['换一件','Swap an item'],replace:['收起','Put away'],confirm:['确认替换','Swap'],cancel:['取消','Cancel'],
		pick:['选择','Pick'],picked:['已选','Chosen'],selecting:['待确认','Confirm swap'],
		swapPick:['点上方要换下的物件，或从下方选择。进度会保留。','Pick an item above or use the list below. Its progress is saved.'],
		swapHelp:['选好要收起的物件，先点「确认替换」，再应用到桌面。','Choose what to put away, confirm with Swap, then apply to your desktop.'],
		locked:['本机数据暂时只读，原记录已保留。','Read only. Your saved data is intact.'],
		nameLocal:['昵称未保存，仅在当前页显示。可再次编辑重试。','Nickname not saved. It only appears on this page. Edit again to retry.'],
		nameConflict:['另一个窗口已改名。已保留两边的内容，再次编辑并确认可替换。','Changed in another window. Both names kept. Edit and confirm again to replace.'],
		cached:['已暂存于本页，按 Ctrl+Enter 应用到桌面。','Draft kept in this tab. Press Ctrl+Enter to apply.'],
		uncached:['本页未保存，请点「应用到桌面」下载布置。','Draft not saved. Click Apply to desktop to download.'],
		skinFirst:['请先返回皮肤编辑，再导入皮肤文件。','Return to the skin editor before importing a file.'],
		write:['没能生成布置文件，请再试一次。','Could not save the arrangement. Please try again.'],
		packed:['桌上最多三件。选一件换下，进度会保留。','Choose one of the three items to replace. Your progress is saved.'],
		nearFull:['两个近位已满，可换下一盆绿植或一杯热饮。','Both nearby spots are taken. Swap a plant or a hot drink.'],
		third:['还可以摆鱼缸或冷饮。','There is still room for a fish tank or cold drink.'],
		rested:['近位最多两件。已收好的物件保留原进度。','Two nearby spots are available. Stored items keep their progress.'],
		drag:['直接在桌面上拖动就能调整位置。','Drag on your desktop to reposition.'],
		dragNear:['绿植和热饮共用两个近位，方便桌宠照料。','Plants and hot drinks share the two spots within paw’s reach.'],
		crowded:['当前皮肤遮住了它。可移开摆件或调小尺寸。','Move a skin accessory or reduce the size to make room.'],
		on:['已摆放','On desk'],off:['已收好','Stored'],pending:['待应用','Pending'],
		apply:['应用到桌面','Apply to desktop'],again:['重新下载','Download again'],sent:['已请求下载','Download requested'],
		reopen:['请从桌宠右键重新打开工坊。','Reopen the workshop from Cat.'],
		note:['布置独立于皮肤，换肤后保留。改名只保存在当前浏览器。','The layout stays across skins. Nicknames stay in this browser.'],
		save:['请保存到系统「下载」文件夹，Cat 会自动读取。若未生效，把 .catdesk 文件拖到桌宠身上。','Save to Downloads for Cat to apply. If nothing changes, drag the .catdesk file onto Cat.'],
		expired:['自动接收已到期。把下载的 .catdesk 文件拖到桌宠身上即可应用。','Auto-receive expired. Drag the saved .catdesk file onto Cat to apply.'],
		stale:['已打开新的工坊。要应用本页改动，请把下载的 .catdesk 文件拖到桌宠身上。','A newer workshop is open. Drag this .catdesk file onto Cat to apply these changes.'],
		drop:['将下载的 .catdesk 文件拖到桌宠身上即可应用。','Drag the saved .catdesk file onto Cat to apply.'],
		grown:['小鱼已经长大啦','Fully grown'],pause:['收起时暂停生长','Growth pauses while stored'],
		stages:[['种下','破土','初叶','小苗','生长中','渐盛','长成'],['Planted','Sprouting','First leaves','Young','Growing','Maturing','Mature']]
	};
	const english=()=>window.KuroI18n?.lang==='en';
	const text=(zh,en)=>english()?en:zh;
	const t=key=>copy[key][english()?1:0];
	const label=row=>row[english()?2:1];
	const {item,placed,swapOptions}=port;
	const title=p=>p.name||label(entries[p.k]);
	const cards=[],slots=[],swatches=[],blocked=new Map();
	let selected=0,swap=false,outgoing=-1,editing=false,active=false,parked=false,waiting=false;
	const nick=$('desk-nick'),range=$('desk-scale');
	const join=()=>english()?' ':'';
	function tip(node,str){node.title=str;node.setAttribute('aria-label',str);}
	function element(tag,parent,style){
		const el=document.createElement(tag);el.className=style;
		if(tag==='button')el.type='button';
		if(style==='desk-sprite')el.setAttribute('aria-hidden','true');
		parent.append(el);return el;
	}
	function build(){
		if(cards.length)return;
		entries.forEach(([id],k)=>{
			const card=element('button',$('desk-items'),'desk-tile');
			card.dataset.item=id;
			const icon=element('span',card,'desk-sprite'),name=element('span',card,'desk-caption');
			name.dir='auto';
			card.addEventListener('click',()=>pickItem(k));
			cards.push({card,icon,name});
		});
		for(let i=0;i<3;i++){
			const slot=element('div',$('desk-on'),'desk-slot');
			const pick=element('button',slot,'desk-pick');
			const icon=element('span',pick,'desk-sprite');
			const meta=element('span',pick,'desk-summary');
			const name=element('span',meta,'desk-caption'),value=element('span',meta,'desk-value');
			name.dir='auto';
			const store=element('button',slot,'desk-store');
			// While choosing a replacement, a rack click selects the outgoing
			// item. It must not discard the incoming selection or remove it alone.
			pick.addEventListener('click',()=>pickItem(Number(slot.dataset.k)));
			store.addEventListener('click',e=>{
				// The next item slides into this slot immediately on removal.
				if(slot.hidden||e.detail>1)return;
				if(swap){pickItem(Number(slot.dataset.k));return;}
				change(Number(slot.dataset.k),'store');
				if(slot.hidden)$('desk-place').focus({preventScroll:true});
			});
			slots.push({slot,pick,store,icon,name,value});
		}
		colors.forEach(([glaze,,,color])=>{
			const el=element('button',$('desk-glazes'),'desk-swatch');
			el.dataset.glaze=glaze;el.style.setProperty('--pigment',color);
			el.addEventListener('click',()=>{if(item(selected).glaze!==glaze)change(selected,'glaze',glaze);});
			swatches.push(el);
		});
	}
	function localize(){
		page.querySelectorAll('[data-copy]').forEach(n=>{n.textContent=t(n.dataset.copy);});
		tip($('desk-back'),t('back'));tip($('desk-pencil'),t('name'));tip($('desk-reset'),t('reset'));
		nick.setAttribute('aria-label',t('name'));
		$('desk-tabs').setAttribute('aria-label',t('title'));
		swatches.forEach((el,i)=>tip(el,label(colors[i])));
	}
	function select(k){
		if(!active||!item(k))return;
		commitName();
		remembered.set(group,selected);
		selected=k;group=groupFor(item(k).id);swap=false;
		render();
	}
	function pickItem(k){
		if(item(k).desk){
			// Going from an existing cup to a plant should preselect the cup,
			// even if another plant sorts first in the list.
			if(swap&&!swapOptions(selected)?.eligible.some(q=>q.k===k))return;
			outgoing=k;
			if(swap){$('desk-old').value=String(k);rack();return;}
		}
		select(k);
	}
	groups.forEach(el=>el.addEventListener('click',()=>{
		const next=el.dataset.group;
		if(next!==group)select(remembered.get(next)??placed().find(p=>groupFor(p.id)===next)?.k??
			entries.findIndex(row=>groupFor(row[0])===next));
	}));
	function display(p){return p.scale+'%'+(p.todayOnly?text(' · 今天',' · Today'):'');}
	function rack(){
		const list=placed();
		const old=$('desk-old');
		$('desk-capacity').textContent=list.length+' / 3';
		$('desk-empty').hidden=!!list.length;
		$('desk-on').hidden=!list.length;
		$('desk-empty').textContent=t(port.connected?'empty':'unknown');
		slots.forEach(({slot,pick,store,icon,name,value},i)=>{
			const p=list[i];slot.hidden=!p;
			if(!p)return;
			slot.dataset.k=p.k;
			slot.dataset.category=groupFor(p.id);
			const eligible=!swap||Array.from(old.options).some(o=>o.value===slot.dataset.k);
			const target=swap&&old.value===slot.dataset.k;
			slot.classList.toggle('swap-target',target);
			pick.disabled=!eligible;
			pick.setAttribute('aria-pressed',String(swap?target:p.k===selected));
			name.textContent=title(p);value.textContent=display(p);
			tip(pick,[title(p),p.name?label(entries[p.k]):'',p.scale+'%',p.todayOnly?t('todayOnly'):''].filter(Boolean).join(' · '));
			store.textContent=t(swap?target?'picked':'pick':'store');
			tip(store,eligible?store.textContent+' '+title(p):t('nearFull'));
			store.disabled=port.state.readOnly||!eligible;
			port.icon(icon,p);
		});
	}
	function delivery(){
		const locked=port.state.readOnly,busy=port.dirty&&port.full;
		const send=$('desk-send');
		// The current draft still has the outgoing item until confirmation.
		// Do not send that draft or retry the previous file mid-swap.
		send.disabled=swap||waiting||locked||busy||(!port.dirty&&!port.sent);
		send.querySelector('span').textContent=t(!swap&&!port.dirty&&port.sent?'again':'apply');
		$('desk-progress').textContent=swap?t('selecting'):port.dirty?t('pending'):port.sent?t('sent'):'';
		$('desk-instruction').textContent=t(locked?'locked':busy?'reopen':swap?'swapHelp':
			port.stale?'stale':port.dirty||port.sent?port.live?'save':port.expired?'expired':'drop':'note');
		button.classList.toggle('desk-pending',port.dirty);
	}
	function message(key){
		const el=$('desk-status');
		el.textContent=key?t(key):'';el.hidden=!key;
	}
	function describe(p){
		const cup=group==='cafe';
		$('desk-today-row').hidden=!cup;$('desk-cycle').hidden=cup;
		$('desk-today').checked=p.todayOnly;
		const growth=$('desk-growth'),estimate=$('desk-estimate');
		if(group==='plant'){
			const [days,zh,en]=cycles[p.id];
			growth.textContent=text('约 '+days+' 天，'+zh+'。','About '+days+' days to '+en+'.');
			estimate.textContent=text('按每天陪伴 4 小时估算，收起后仍会生长。','Based on 4 hours a day. Plants keep growing in storage.');
		}else if(group==='fish'){
			const hours=swimHours[p.id];
			growth.textContent=p.age===180?t('grown'):text('约 '+hours+' 小时长大','Grows in about '+hours+' hours');
			estimate.textContent=p.age===180?text('改变鱼缸大小不会影响成长进度。','Changing tank size keeps your progress.'):
				text('按每天陪伴 4 小时，约 '+hours/4+' 天。'+t('pause')+'。','About '+hours/4+' days at 4 hours per day. '+t('pause')+'.');
		}
	}
	function render(){
		if(!active)return;
		const p=item(selected),locked=port.state.readOnly,options=swapOptions(selected);
		if(!options)swap=false;
		page.dataset.group=group;
		for(const el of groups){
			const on=el.dataset.group===group;
			el.setAttribute('aria-pressed',String(on));el.tabIndex=on?0:-1;
		}
		$('desk-items').setAttribute('aria-label',t(group));
		cards.forEach(({card,icon,name},k)=>{
			const q=item(k);
			card.hidden=groupFor(q.id)!==group;
			card.disabled=swap&&q.desk&&!options.eligible.some(old=>old.k===k);
			card.setAttribute('aria-pressed',String(k===selected));
			card.classList.toggle('on-desk',q.desk);
			if(card.hidden)return;
			name.textContent=title(q);
			tip(card,[title(q),q.name?label(entries[k]):'',q.desk?t('on'):''].filter(Boolean).join(' · '));
			port.icon(icon,q);
		});
		port.icon($('desk-art'),p);
		$('desk-name').textContent=title(p);$('desk-name').title=title(p);
		const kind=[p.name?label(entries[selected]):t(group),p.desk?t('on'):p.kept?t('off'):''];
		if(p.kept&&group==='plant')kind.push(t('stages')[p.stage]);
		if(p.kept&&group==='fish')kind.push(text('成长 ','Growth ')+Math.floor(100*p.age/180)+'%');
		if(editing)showLength();else $('desk-kind').textContent=kind.filter(Boolean).join(' · ');
		describe(p);
		$('desk-glaze-label').textContent=t(group==='plant'?'color':group==='fish'?'base':'cup');
		swatches.forEach((el,i)=>{
			const checked=el.dataset.glaze===p.glaze;
			el.setAttribute('aria-pressed',String(checked));el.disabled=locked;
			if(checked)$('desk-color-name').textContent=label(colors[i]);
		});
		range.max=String(port.max(p.k));range.value=String(p.scale);
		$('desk-amount').textContent=p.scale+'%';
		const place=$('desk-place');
		place.hidden=swap;place.textContent=t(p.desk?'hide':options?'choose':'place');
		place.classList.toggle('on-desk',p.desk);
		for(const el of [place,range,$('desk-today'),$('desk-reset'),$('desk-swap'),$('desk-pencil')])el.disabled=locked;
		$('desk-replace').hidden=!swap;
		if(swap){
			const list=$('desk-old');
			list.replaceChildren(...options.eligible.map(q=>new Option(q.name?q.name+' · '+label(entries[q.k]):title(q),String(q.k))));
			if(options.eligible.some(q=>q.k===outgoing))list.value=String(outgoing);
		}
		rack();
		$('desk-hint').textContent=swap?t('swapPick'):options?t(options.hint)+(options.room?join()+t('third'):''):
			p.desk&&!p.shown?t('crowded'):p.desk&&p.size<p.scale?
				text('受工位空间限制，当前显示 '+p.size+'%。','Fitted to '+p.size+'% on the current skin.'):
				t(port.near(selected)?'dragNear':'drag');
		message(locked?'locked':p.nameWarning||(port.state.rested?'rested':''));
		delivery();
	}
	function change(k,field,value){
		if(port.edit(k,field,value)){
			if(field==='store'||field==='desk'){swap=false;outgoing=-1;}
			render();
		}
	}
	$('desk-today').addEventListener('change',e=>change(selected,'todayOnly',e.target.checked));
	$('desk-place').addEventListener('click',e=>{
		if(e.detail>1||port.state.readOnly||swap)return;
		if(item(selected).desk)change(selected,'store');
		else if(swapOptions(selected)){swap=true;render();$('desk-old').focus();}
		else change(selected,'desk');
	});
	function cancelSwap(){swap=false;render();$('desk-place').focus();}
	$('desk-old').addEventListener('change',e=>{outgoing=Number(e.target.value);rack();});
	$('desk-cancel').addEventListener('click',cancelSwap);
	$('desk-swap').addEventListener('click',()=>{
		if(!swap)return;
		const old=$('desk-old').value;
		if(!old)return;
		change(selected,'desk',Number(old));
		if(swap)return;
		const from=title(item(Number(old))),to=title(item(selected));
		$('desk-hint').textContent=text('「'+from+'」换成「'+to+'」，请点「应用到桌面」。',
			'Replace '+from+' with '+to+'. Click Apply to desktop to finish.');
		$('desk-send').focus({preventScroll:true});
	});
	function showLength(){
		const n=port.nicknameParts(nick.value).length,max=port.nicknameLimit;
		const hint=n>max?text('将保留前 '+max+' 字','First '+max+' only'):text('留空恢复原名','Clear to reset');
		$('desk-kind').textContent=n+'/'+max+' · '+hint;
	}
	nick.addEventListener('input',showLength);
	function commitName(save=true,refocus=false){
		if(!editing)return;
		editing=false;
		if(save)port.remember(selected,nick.value);
		nick.hidden=true;$('desk-name').hidden=$('desk-pencil').hidden=false;
		render();
		if(refocus)$('desk-pencil').focus({preventScroll:true});
	}
	$('desk-pencil').addEventListener('click',()=>{
		if(port.state.readOnly)return;
		editing=true;nick.hidden=false;
		$('desk-name').hidden=$('desk-pencil').hidden=true;
		nick.value=item(selected).name;nick.placeholder=label(entries[selected]);
		showLength();nick.focus();nick.select();
	});
	nick.addEventListener('blur',()=>commitName());
	function resize(){
		const n=range.valueAsNumber,p=item(selected);
		if(n===p.scale||!port.edit(selected,'scale',n))return;
		// The native slider keeps focus and pointer capture throughout a drag.
		$('desk-amount').textContent=n+'%';
		const slot=slots.find(s=>!s.slot.hidden&&+s.slot.dataset.k===selected);
		if(slot)slot.value.textContent=display(p);
		if(!button.classList.contains('desk-pending'))delivery();
	}
	range.addEventListener('input',resize);
	range.addEventListener('change',()=>{resize();render();});
	$('desk-reset').addEventListener('click',()=>change(selected,'reset'));

	function lockEditor(lock) {
		if (lock) {
			for (const node of document.body.children) {
				if (node===page||node.tagName==='SCRIPT') continue;
				blocked.set(node,[node.inert,node.getAttribute('aria-hidden')]);
				node.inert=true;
				node.setAttribute('aria-hidden','true');
			}
		} else {
			blocked.forEach(([was,aria],node)=>{
				node.inert=was;
				if (aria==null) node.removeAttribute('aria-hidden');else node.setAttribute('aria-hidden',aria);
			});
			blocked.clear();
		}
		document.body.classList.toggle('desk-open',lock);
	}
	function resume() {
		if (!active&&!parked) window.dispatchEvent(new Event('cat:resume-editor'));
	}

	function chooseStart(id){
		const k=entries.findIndex(row=>row[0]===id);
		remembered.clear();swap=false;outgoing=-1;
		select(k>=0?k:item(port.state.focus)?port.state.focus:placed()[0]?.k??0);
	}
	function openPlants(id){
		if(!active&&document.querySelector('dialog[open]'))return;
		port.expire();
		if(active){select(entries.findIndex(r=>r[0]===id));return;}
		active=true;build();localize();chooseStart(id);
		page.hidden=false;$('desk-back').focus({preventScroll:true});
		lockEditor(true);page.scrollTop=0;
	}
	function editSkin(){
		if(!active)return;
		commitName();port.persist();active=false;swap=false;
		page.hidden=true;lockEditor(false);resume();
		if(!parked)button.focus({preventScroll:true});
	}
	async function finishEditing(){if(active){commitName();port.persist();}return true;}
	function suspend(value){parked=value;if(parked)commitName();else resume();}
	function refresh(reloaded=false){
		if(!active||parked)return;
		if(reloaded){
			commitName(false);chooseStart();
		}else if(port.expire())render();
		else delivery();
	}
	function language(){if(active){localize();render();}}
	window.CatStudio={openPlants,editSkin,suspend,finishEditing,refresh,get paused(){return active||parked;},get editingName(){return editing?selected:-1;},refreshNames:render};
	$('desk-send').addEventListener('click',()=>{
		commitName();
		try {
			if(!swap&&!waiting&&port.apply()){
				// A double-click should never dispatch two downloads.
				waiting=true;
				setTimeout(()=>{waiting=false;delivery();},320);
			}
			render();
		}catch(_){message('write');}
	});
	window.addEventListener('load',()=>{if(item(port.state.focus)||new URLSearchParams(location.search).get('view')==='desk')openPlants(item(port.state.focus)?.id);});
	window.addEventListener('focus',()=>refresh());
	document.addEventListener('visibilitychange',()=>{if(!document.hidden)refresh();});
	button.addEventListener('click',()=>openPlants());
	$('desk-back').addEventListener('click',editSkin);
	// Browsers sometimes regard a focused button under the sticky header
	// as already visible. Correct keyboard navigation without moving a
	// slider under the pointer, even at a different zoom or language.
	let navigating=false;
	page.addEventListener('pointerdown',()=>{navigating=false;},true);
	page.addEventListener('focusin',e=>{
		if(!active||!navigating||e.target.closest('.desk-bar'))return;
		const header=page.querySelector('.desk-bar').getBoundingClientRect();
		const r=e.target.getBoundingClientRect(),top=header.bottom+8;
		const bottom=page.getBoundingClientRect().top+page.clientHeight-8;
		if(!r.height)return;
		if(r.top<top)page.scrollTop+=Math.floor(r.top-top);
		else if(r.bottom>bottom)page.scrollTop+=Math.ceil(Math.min(r.top-top,r.bottom-bottom));
	});
	for(const event of ['dragover','drop'])window.addEventListener(event,e=>{
		if(!active||!e.dataTransfer?.types.includes('Files'))return;
		e.preventDefault();e.stopImmediatePropagation();
		if(event==='drop')message('skinFirst');
	},true);
	window.addEventListener('keydown',e=>{
		if (!active) return;
		navigating=true;
		e.stopImmediatePropagation();
		if (e.isComposing||e.keyCode===229) return;
		const key=e.key.toLowerCase();
		if((e.ctrlKey||e.metaKey)&&!e.altKey&&['s','o','enter'].includes(key)){
			e.preventDefault();
			if(e.repeat||parked)return;
			if(key==='o'){message('skinFirst');return;}
			if(port.state.readOnly){message('locked');return;}
			if(swap){message('swapHelp');return;}
			commitName(true,true);
			if(key==='enter')$('desk-send').click();
			else {const ok=port.persist();message(item(selected).nameWarning||(ok?'cached':'uncached'));}
			return;
		}
		// With key repeat the next occupant can inherit the same focused
		// rack button. One physical key press gets one confirmation only.
		// Native select/range controls still get their repeating arrows.
		if(e.repeat&&((e.key==='Enter'&&e.target.tagName==='BUTTON')||e.key==='Escape')){
			e.preventDefault();return;
		}
		const pos=groups.indexOf(e.target);
		if (pos!==-1&&['ArrowLeft','ArrowRight','Home','End'].includes(e.key)) {
			e.preventDefault();
			const n=e.key==='Home'?0:e.key==='End'?groups.length-1:(pos+(e.key==='ArrowRight'?1:-1)+groups.length)%groups.length;
			groups[n].click();groups[n].focus();return;
		}
		if (e.key==='Escape') {
			e.preventDefault();
			if (editing) commitName(false,true);
			else if (swap) cancelSwap();
			else editSkin();
		} else if (editing&&e.key==='Enter') {e.preventDefault();commitName(true,true);}
	},true);
	window.addEventListener('kurocat:langchange',language);
	window.addEventListener('DOMContentLoaded',language);
})();
