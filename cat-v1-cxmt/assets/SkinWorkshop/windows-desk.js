/* Windows, file:// only. The opening fragment contains appearance choices.
 * Downloads contain declarative edits only. No skin, path or nickname. */
(()=>{
	'use strict';
	const key='cat.workspace.1.';
	const fish=k=>k===8||(k>=10&&k<=16);
	const cup=k=>k===9||k>=17;
	const near=k=>!fish(k)&&k!==18&&k!==21;
	const max=k=>fish(k)?150:115;
	const day=stamp=>{const d=stamp===undefined?new Date():new Date(stamp);return Math.floor((d.getTime()-d.getTimezoneOffset()*60000)/86400000);};
	// Count what the user sees. Keep a family, flag or letter with accents
	// together even when an older offline browser lacks Intl.Segmenter.
	const nicknameLimit=18;
	const segmenter=typeof Intl.Segmenter==='function'?new Intl.Segmenter(undefined,{granularity:'grapheme'}):null;
	function nicknameParts(value){
		const label=String(value||'').replace(/[\x00-\x1f\x7f\u202a-\u202e\u2066-\u2069]/g,'').trim();
		if(segmenter)return Array.from(segmenter.segment(label),part=>part.segment);
		const chars=[];
		let join=false,flag=false;
		for(const c of label){
			const n=c.codePointAt(0),regional=n>=0x1f1e6&&n<=0x1f1ff;
			if(chars.length&&(join||regional&&flag||n===0x200d||n===0x20e3||
				n>=0x300&&n<=0x36f||n>=0xfe00&&n<=0xfe0f||n>=0x1f3fb&&n<=0x1f3ff))chars[chars.length-1]+=c;
			else chars.push(c);
			join=n===0x200d;flag=regional&&!flag;
		}
		return chars;
	}
	const tidy=value=>nicknameParts(value).slice(0,nicknameLimit).join('');
	const nums=s=>s.split(',').map(Number);
	const code=()=>[...crypto.getRandomValues(new Uint8Array(16))].map(n=>n.toString(16).padStart(2,'0')).join('');
	const source=()=>location.hash.match(/^#catdesk=([a-f0-9]{32})\.(\d{1,2})\.([01]{5})((?:\.[\d,]+){0,23})(?:~[\d,]+){0,8}$/);
	let rows,hues,nextBoundary;
	const receiveWindow=60*60*1000;
	let state,token,sequence,dirty,lastExport,live,opened,owner,snapshot;
	// The native app chooses the most recently launched workshop, not
	// the last browser tab to finish loading. Keep only a launch time
	// and an unrelated random marker in shared storage.
	let issued=0,portable="";
	function latestLaunch(){
		try{
			const t=Number(localStorage.getItem(key+'issued'));
			return Number.isSafeInteger(t)&&t>0&&t<=Date.now()&&Date.now()-t<receiveWindow?t:0;
		}catch(_){return 0;}
	}
	function superseded(){
		if(!live)return false;
		if(issued&&latestLaunch()>issued)return true;
		if(!owner)return false;
		try {
			const latest=localStorage.getItem(key+'active');
			return !!latest&&latest!==owner;
		}catch(_){return false;}
	}
	window.addEventListener('storage',e=>{
		if(e.key===key+'active'||e.key===key+'issued')window.CatStudio?.refresh();
	});
	const changes=new Set(),resets=new Set();
	const glaze=value=>hues.findIndex(c=>c[0]===value);
	const item=k=>state.items[k];
	const placed=()=>state.items.filter(p=>p.desk);
	const labelKey=p=>key+'label.'+p.id;
	function remember(k,value) {
		const p=item(k);
		if(!p||state.readOnly)return;
		p.name=tidy(value);
		try {
			const current=tidy(localStorage.getItem(labelKey(p)));
			if(current!==p.savedName&&current!==p.name){
				p.savedName=current;p.nameWarning='nameConflict';return;
			}
			if(current!==p.name){
				if(p.name)localStorage.setItem(labelKey(p),p.name);
				else localStorage.removeItem(labelKey(p));
			}
			p.savedName=p.name;p.nameWarning='';
		} catch (_) {p.nameWarning='nameLocal';}
	}
	window.addEventListener('storage',e=>{
		if(!state||e.key&&!e.key.startsWith(key+'label.'))return;
		let updated=false;
		for(const p of state.items){
			if(p.nameWarning||window.CatStudio?.editingName===p.k||e.key&&e.key!==labelKey(p))continue;
			try {p.name=p.savedName=tidy(localStorage.getItem(labelKey(p)));updated=true;}catch(_){}
		}
		if(updated)window.CatStudio?.refreshNames();
	});
	// Only a repeated visit to this exact Cat session can recover the draft.
	// Starting from another Cat window must never revive the earlier layout.
	function records() {
		return [...changes].map(k=>{
			const p=item(k);
			const visible=p.desk&&(!p.todayOnly||p.day>=day());
			return [k,+visible,glaze(p.glaze),p.scale,+p.todayOnly,+resets.has(k)].join(',');
		});
	}
	function persist() {
		if(!live||state.readOnly)return false;
		try {
			sessionStorage.setItem(key+'last',JSON.stringify({token,opened,owner,portable,seq:sequence,date:day(),dirty,edits:records(),last:lastExport}));
			return true;
		} catch (_) {return false;}
	}
	function restore() {
		let prev;
		try {prev=JSON.parse(sessionStorage.getItem(key+'last'));} catch (_) {}
		if(prev?.token!==token)return;
		if(typeof prev.owner==='string'&&/^[a-f0-9]{32}$/.test(prev.owner))owner=prev.owner;
		if(typeof prev.portable==='string'&&/^[a-f0-9]{32}$/.test(prev.portable)&&prev.portable!==token)portable=prev.portable;
		const {seq,date,edits,last}=prev;
		if(!Number.isInteger(seq)||seq<0||seq>9999)return;
		sequence=seq;
		if(Number.isFinite(prev.opened)&&prev.opened>0&&prev.opened<=Date.now()){
			opened=Math.min(opened,prev.opened);
			// An unedited one-day drink also belongs to the original snapshot.
			// Refreshing yesterday's URL must not give it another day.
			for(const p of placed())if(p.todayOnly)p.day=day(opened);
		}
		if(!Number.isInteger(date)||!Array.isArray(edits)||edits.length>rows.length||state.readOnly)return;
		const seen=new Set();
		for(const r of edits){
			if(typeof r!=='string'||!/^\d{1,2},[01],[0-4],\d{2,3},[01],[01]$/.test(r))return;
			const [k,,g,z,one]=nums(r);
			if(!item(k)||!hues[g]||seen.has(k)||z<72||z>max(k)||(one&&!cup(k)))return;
			seen.add(k);
		}
		const active=new Set(placed().map(p=>p.k));
		for(const r of edits){
			const [k,on]=nums(r);
			if(on)active.add(k);else active.delete(k);
		}
		if(active.size>3||[...active].filter(near).length>2)return;
		for(const r of edits){
			const [k,on,g,scale,one,reset]=nums(r);
			Object.assign(item(k),{desk:!!on,kept:true,scale,glaze:hues[g][0],todayOnly:!!one,day:date,shown:true,size:scale});
			changes.add(k);
			if(reset)resets.add(k);
		}
		if(edits.length)state.rested=false;
		dirty=!!prev.dirty&&!!edits.length;
		// Only regenerate our own wire format. Never interpret cached text.
		if(!dirty&&seq&&edits.length&&date===day()&&typeof last==='string'){
			const saved=last.split('|').slice(7,-1);
			if(saved.length===edits.length&&saved.every((r,i)=>r===edits[i].slice(0,-1)+'0'||r===edits[i].slice(0,-1)+'1'))
				lastExport=payload(saved,date,seq,portable&&last.split('|')[1]===portable?portable:token);
		}
	}
	function reload() {
		const input=location.hash.length<4096&&source();
		owner=portable='';snapshot=!!input;
		live=snapshot&&input[1]!=='0'.repeat(32);
		token=live?input[1]:code();
		const flags=input?input[3]:'11000';
		state={readOnly:flags[2]==='1',rested:false,focus:input?Number(input[2])-1:-1,items:[]};
		sequence=0;dirty=false;lastExport='';changes.clear();resets.clear();opened=Date.now();
		const stamp=new URLSearchParams(location.search).get('sentAt');
		if(live&&stamp!==null)opened=/^[1-9][0-9]{0,15}$/.test(stamp)&&Number(stamp)<=opened?Number(stamp):0;
		issued=live&&stamp!==null?opened:0;
		const now=day();
		rows.forEach(([id,,,color],k)=>{
			let name='';
			try {name=tidy(localStorage.getItem(key+'label.'+id));} catch (_) {}
			state.items.push({id,k,name,savedName:name,glaze:color,scale:100,day:now,desk:false,kept:false,
				todayOnly:false,age:0,stage:0,shown:true,size:100});
		});
		if(input)for(const r of input[4].split('.').slice(1)) {
			const v=nums(r);
			const [k,on,g,z,one,stage,age,shown,x,y,size,moved]=v;
			if(v.length!==12||v.some(n=>!Number.isSafeInteger(n))||!item(k)||!hues[g]||
				item(k).kept||z<72||z>max(k)||stage>6||age>180||x>360||y>320||size<72||size>max(k)||
				on>2||shown>1||moved>1||one>Number(cup(k)))continue;
			if(on===2)state.rested=true;
			Object.assign(item(k),{desk:flags[0]==='1'&&on===1,kept:true,glaze:hues[g][0],scale:z,
				todayOnly:!!one,day:one&&opened?day(opened):now,stage,age,shown:!!shown,size});
		}
		let hands=0,used=0;
		for(const p of placed()) {
			if((near(p.k)&&++hands>2)||used>=3){p.desk=false;state.rested=true;}
			else used++;
		}
		if(live){
			restore();
			const latest=latestLaunch();
			// A duplicated tab inherits sessionStorage. Rotate the marker when
			// restoring the active tab, but never reclaim it from a newer one.
			if(!superseded()&&opened>0&&Date.now()-opened<receiveWindow&&(!issued||issued>=latest))try{
				owner=code();
				if(issued>latest)localStorage.setItem(key+'issued',String(issued));
				localStorage.setItem(key+'active',owner);
			}catch(_){owner='';}
			persist();
		}
		expire();
	}
	function expire() {
		const now=day(),d=new Date();
		let changed=false;
		for(const p of placed())if(p.todayOnly&&now>p.day){p.desk=false;changed=true;}
		if(changed){
			// Cat also expires drinks. Midnight is not a manual edit.
			lastExport='';
			persist();
		}
		// Refresh the label even if the same tab stays in front for the full
		// hour. Share the midnight timer rather than polling a background tab.
		clearTimeout(nextBoundary);
		d.setHours(24,0,0,50);
		const t=Date.now(),until=opened+receiveWindow;
		const next=live&&until>t?Math.min(until,d.getTime()):d.getTime();
		nextBoundary=setTimeout(()=>{window.CatStudio?.refresh();},Math.max(100,next-t));
		return changed;
	}
	function configure(entries,colors){rows=entries;hues=colors;reload();}
	// Limit replacement to reachable slots, irrespective of selection order.
	function swapOptions(k) {
		if(item(k).desk)return;
		const all=placed(),hands=all.filter(p=>near(p.k));
		if(near(k)&&hands.length>=2)return {eligible:hands,hint:'nearFull',room:all.length<3};
		if(all.length>=3)return {eligible:all,hint:'packed'};
	}
	function edit(k,field,value) {
		if(state.readOnly)return false;
		const p=item(k);
		if(field==='desk'){
			const swap=swapOptions(k);
			if(swap){
				if(!swap.eligible.some(old=>old.k===value))return false;
				item(value).desk=false;
				changes.add(value);
			}
			p.kept=p.desk=true;p.day=day();
		}else if(field==='store')p.desk=false;
		else if(field==='todayOnly'&&cup(k)){p.todayOnly=!!value;p.day=day();}
		else if(field==='glaze'&&glaze(value)>=0)p.glaze=value;
		else if(field==='scale'&&Number.isInteger(value)&&value>=72&&value<=max(k))p.scale=value;
		else if(field==='reset'){
			p.scale=100;
			if(p.kept)resets.add(k);
		}else return false;
		if(p.kept){
			changes.add(k);dirty=true;state.rested=false;
			p.shown=true;p.size=p.scale;
		}
		return true;
	}
	const payload=(list,date,seq,id=token)=>['CATDESK1',id,seq,date,1,1,list.length,...list,'END'].join('|');
	function nextSequence(){
		if(issued&&!superseded())try{
			const [at,n]=JSON.parse(localStorage.getItem(key+'serial')||'[]');
			if(at===issued&&Number.isInteger(n)&&n>0&&n<=9999)return Math.max(sequence,n)+1;
		}catch(_){}
		return sequence+1;
	}
	function apply(){
		expire();
		if(state.readOnly||(!dirty&&!lastExport)||(dirty&&sequence>=9999))return false;
		const seq=dirty?nextSequence():sequence;
		if(seq>9999)return false;
		// Never route a stale draft to the active tab's automatic inbox.
		// Re-downloads preserve both the exact payload and its identity.
		const manual=superseded();
		if(dirty&&manual&&!portable)portable=code();
		// Later edits supersede a cancelled Save. Retrying the exact same
		// download keeps its identity and does not apply an old reset twice.
		const bytes=dirty?payload(records(),day(),seq,manual?portable:token):lastExport;
		const a=document.createElement('a');
		a.href=URL.createObjectURL(new Blob([bytes],{type:'application/octet-stream'}));
		a.download='CatDesk-'+bytes.split('|')[1]+'-'+seq+'.catdesk';
		document.body.append(a);
		try {a.click();}finally{a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),30000);}
		if(dirty&&issued&&!manual)try{localStorage.setItem(key+'serial',JSON.stringify([issued,seq]));}catch(_){}
		sequence=seq;dirty=false;lastExport=bytes;resets.clear();persist();
		return true;
	}
	window.addEventListener('beforeunload',e=>{
		if(!dirty)return;
		persist();e.preventDefault();e.returnValue=true;
	});
	window.addEventListener('pagehide',persist);
	window.addEventListener('hashchange',()=>{
		if(!source()||!rows)return;
		persist();reload();window.CatStudio?.refresh(true);
	});
	const sheets=window.CatDeskSheets;
	const images=new Map();
	function image(i) {
		if (!images.has(i)) {
			const img=new Image();
			img.src=sheets[i];
			images.set(i,img.decode().then(()=>img));
		}
		return images.get(i);
	}
	function tile(c,img,i,n,x=0,y=0) {
		const cols=i<8?10:i<12?8:i===12?6:15,d=i<13?3:2;
		const [w,h,ox,oy]=i<8?[80,84,40,52]:i<12?[102,104,51,96]:i===12?[56,48,14,19]:[44,36,24,18];
		c.drawImage(img,n%cols*w*d,Math.floor(n/cols)*h*d,w*d,h*d,x-ox,y-oy,w,h);
	}

	// One thumbnail per material and species. There is no second scene
	// renderer: the native desktop owns all placement and growth.
	const thumbnails=new Map();
	async function thumbnail(k,color){
		const base=(k<8?0:k-7)*5+glaze(color),j=Math.floor(base/10);
		const stage=k===7?7:6;
		const i=k<8?8+Math.floor(stage/2):fish(k)?13+(k===8?0:k-9):null;
		const [pot,top,parts]=await Promise.all([image(j),i!==null&&image(i),k<8&&image(12)]);
		const canvas=document.createElement('canvas');
		canvas.width=216;canvas.height=240;
		const c=canvas.getContext('2d'),z=k<8?2.12:3.02;
		c.translate(108,k<8?169:130);
		c.scale(z,z);
		tile(c,pot,j,base%10);
		if(k<8){
			tile(c,top,i,stage%2*8+k);
			if(k<=1||k>=5)tile(c,parts,12,12+(k===6?1:k===7?2:0),
				(k===1?1.8:-.55)-17,-9-(stage-3)*2);
		}else if(fish(k)){
			const body=(x,y,z,frame)=>{
				c.save();c.translate(x,y);c.scale(z,z);
				tile(c,top,i,frame*15+14);c.restore();
			};
			if(k===15){body(-7.8,-12.8,.56,1);body(-6.2,-.9,.6,3);}
			body(0,-6.9,k===15?.66:1,2);
			for(let h=0;h<3;h++){
				c.strokeStyle='#ecfbffea';c.lineWidth=.64;c.beginPath();
				c.arc(k===15?-19:15.5+h,-2.4-h*5,.8+.28*h,0,2*Math.PI);c.stroke();
			}
		}
		return canvas.toDataURL();
	}
	function icon(node,p){
		const k=p.k,color=p.glaze,stamp=k+'-'+color;
		if(node.dataset.art===stamp)return;
		node.dataset.art=stamp;
		if(!thumbnails.has(stamp))thumbnails.set(stamp,thumbnail(k,color));
		thumbnails.get(stamp).then(url=>{
			if(node.dataset.art===stamp)node.style.backgroundImage='url("'+url+'")';
		}).catch(()=>{
			thumbnails.delete(stamp);
			if(node.dataset.art===stamp){delete node.dataset.art;node.style.backgroundImage='none';}
		});
	}
	window.CatWindowsDesk={nicknameParts,nicknameLimit,configure,item,placed,near,swapOptions,edit,remember,max,icon,apply,expire,persist,
		get state(){return state;},get dirty(){return dirty;},get sent(){return !!lastExport;},
		get connected(){return snapshot;},get full(){return nextSequence()>9999;},
		get stale(){return superseded();},
		get expired(){return live&&(Date.now()<opened||Date.now()-opened>=receiveWindow);},
		get live(){return live&&!superseded()&&!this.expired;}};
})();
