#pragma once
// Included in main.cpp's private application namespace.
void chooseSkinFile(AppState&);
void openOfflineSkinWorkshop(AppState&, bool dog = false, bool savedCopy = false, bool workspace = false);

void syncNoteQuiet(AppState&,bool);
namespace companion {
enum : UINT {
	Cat = 8000, Dog, Workshop, Import, Fetch, AutoThrow, ManualThrow, Temporary, Cancel, Audio, Wheel,
	ShortSleep, NormalSleep, LongSleep, AllBadges, FewBadges, NoBadges, Facing, Boards, SleepLabel, SleepOptions, BadgeLabel, BadgeOptions, KeepClickable, RestorePass, EditCurrentDog, UseBundledDog, RetryCat, KeepFallback, ReloadWorkspace, RestoreWorkspace, OpenWorkspace, RetryMask, QuietHere, ResumeHere, ResumeSaved,
	Breed = 8100, Keyboard = 8150, Wear = 9000, Remove = 10000, TogglePin = 11000, End = 11900
};
constexpr const wchar_t* breedId[] = {
	L"sg_golden",L"sg_samoyed",L"sg_husky",L"sg_malamute",L"sg_jack_russell",L"sg_shepherd",
	L"caramel_pup",L"mocha_cloud",L"cinnamon_fox",L"amber_k9_shepherd"
};
const wchar_t* preset(bool keyboard, int i, bool en) {
	static const wchar_t* const breeds[][2] = {
		{L"金毛",L"Golden Retriever"},{L"萨摩耶",L"Samoyed"},{L"哈士奇",L"Husky"},
		{L"阿拉斯加",L"Malamute"},{L"刀哥",L"Jack Russell"},{L"德牧",L"German Shepherd"},
		{L"焦糖奶茶修勾",L"Caramel Pup"},{L"奶油摩卡云朵",L"Mocha Cloud"},
		{L"肉桂雪霜犬",L"Cinnamon Fox"},{L"铁包金·琥珀德牧",L"Amber Shepherd"}
	};
	static const wchar_t* const keyboards[][2] = {
		{L"暖奶油",L"Warm Cream"},{L"胡桃黑",L"Espresso"},{L"樱粉奶",L"Sakura"},
		{L"薄荷青",L"Mint"},{L"赛博薄荷",L"Cyber Mint"},{L"落日琥珀",L"Sunset Amber"},{L"暗夜黑金",L"Obsidian Gold"}
	};
	return keyboard ? keyboards[std::clamp(i,0,6)][en] : breeds[std::clamp(i,0,9)][en];
}
const wchar_t* catKeys(int i,bool en){
	static const wchar_t* const names[][2]={
		{L"经典奶白暖黄",L"Classic Milk White"},
		{L"暗夜极客黑",L"Midnight Hacker Black"},
		{L"复古奶油灰",L"Retro Cream Gray"}
	};
	return names[std::clamp(i,0,2)][en];
}
// Shorten the comparison key only. Two different names can look the same
// once the menu clips their ends. Keep the original spelling in every view.
struct CatTitles {
	struct Item {const std::string* id; std::wstring visible;};
	std::vector<Item> items;
	bool keys,en;
	static std::wstring start(const std::wstring& name){
		std::wstring out;
		int width=0;
		for(wchar_t c:name){
			if(c==0x3000||c==0xa0)c=L' ';
			if(c==L' '&&!out.empty()&&out.back()==L' ')continue;
			if(c>=L'a'&&c<=L'z')c-=32;
			out+=c;
			width+=c<128?1:2;
			if(width>=16)break;
		}
		return out;
	}
	CatTitles(const AppState& a,bool kb):keys(kb),en(a.settings.isEnglish) {
		if(keys)for(int i=0;i<3;++i)items.push_back({nullptr,start(catKeys(i,en))});
		else for(auto& coat:builtInCoatOptions)items.push_back({nullptr,start(en?coat.englishName:coat.chineseName)});
		auto collect=[&](const auto& skins){
			for(const auto& s:skins) items.push_back({&s.id,start(clean(s.name))});
		};
		if(keys)collect(a.kbLibrary.skins);else collect(a.skins.skins);
	}
	std::wstring clean(const std::string& raw)const{
		auto name=pet_names::cut(utf8ToWide(raw),96);
		if(name.empty())return keys?(en?L"Cat keyboard":L"猫键鼠"):(en?L"Cat skin":L"猫咪皮肤");
		return name;
	}
	template<class Skin> std::wstring title(const Skin& s)const{
		auto name=clean(s.name);
		const auto visible=start(name);
		size_t prefix=0,suffix=0;
		for(auto& item:items)if(item.visible==visible&&(!item.id||*item.id!=s.id)){
			prefix=std::max<size_t>(prefix,4);suffix=std::max<size_t>(suffix,4);
			if(!item.id)continue;
			while(prefix<s.id.size()&&item.id->compare(0,prefix,s.id,0,prefix)==0)++prefix;
			while(suffix<s.id.size()&&suffix<=item.id->size()&&
			      item.id->compare(item.id->size()-suffix,suffix,s.id,s.id.size()-suffix,suffix)==0)++suffix;
		}
		if(!prefix)return name;
		if(suffix+1<prefix)return L"#…"+utf8ToWide(s.id.substr(s.id.size()-suffix))+L" "+name;
		return L"#"+utf8ToWide(s.id.substr(0,prefix))+L" "+name;
	}
};
// Put the distinguishing code before text that a narrow menu can ellipsize.
// Resolve duplicate short codes using the stored ID, never the list position.
std::wstring label(const dogstore::Entry& e,bool en,const AppState* app=nullptr) {
	auto clean=[](const std::string& text,size_t limit){
		auto name=pet_names::cut(utf8ToWide(text),260);
		return name.size()>limit ? pet_names::cut(name,limit-1)+L"…" : name;
	};
	auto name=clean(en?e.nameEn:e.name,44);
	if(name.empty())name=clean(en?e.name:e.nameEn,44);
	if(name.empty())name=e.keyboard?(en?L"Keyboard":L"犬键鼠"):(en?L"Dog":L"犬皮肤");
	if(e.id=="wearing")return (en?L"Workshop · ":L"工坊 · ")+name;
	const auto author=clean(e.author,20);
	if(!author.empty())name+=L" · "+author;
	if(e.id.empty())return name;
	size_t digits=std::min<size_t>(6,e.id.size());
	if(app)for(const auto& item:app->dogs.entries){
		if(item.keyboard!=e.keyboard||item.id==e.id)continue;
		while(digits<e.id.size()&&item.id.size()>=digits&&
				item.id.compare(item.id.size()-digits,digits,e.id,e.id.size()-digits,digits)==0)++digits;
	}
	return L"#"+utf8ToWide(e.id.substr(e.id.size()-digits))+L" "+name;
}
std::wstring removalLabel(const dogstore::Entry& e,const AppState& a){
	const bool en=a.settings.isEnglish;
	const auto kind=e.keyboard?(en?L"Keyboard · ":L"犬键鼠 · "):(en?L"Dog · ":L"犬皮肤 · ");
	return kind+label(e,en,&a);
}
void ensureLibrary(AppState& a) {
	if (!a.dogsLoaded) { a.dogs.reload(); a.studio.restore(a.dogs); a.dogsLoaded = true; }
}
// Retrying must see recently restored files, including the workshop snapshot.
void refreshDogLibrary(AppState& a) {
	a.dogsLoaded=false;
	ensureLibrary(a);
}
bool recoveryAvailable(const AppState& a){
	return !a.settings.dog&&(a.settings.retryDogOnStartup||a.dogOutfitError);
}
std::wstring activeLabel(AppState& a) {
	auto& s=a.settings;
	auto e=a.studio.lookup(a.dogs,s.dogSkinId);
	return e ? label(*e,s.isEnglish,&a) : preset(false,s.breed,s.isEnglish);
}
std::wstring assets() {
	const auto p=windows_startup::currentExecutablePath();
	return p.substr(0,p.find_last_of(L"\\/"));
}
void notify(AppState& a,const std::wstring& message) {
	if (!a.shielded()&&!message.empty()) showTrayBalloon(a,L"Cat",message.c_str());
}
bool deliveryBlocked(const AppState& a){
	return !a.isVisible||a.shielded()||a.sessionSuspended||a.screensAsleep||a.hiddenByFullscreen||
		a.settings.manualPrivacy||a.screenshotAvoidance.isAvoiding()||
		(a.settings.hideWhenSharing&&(a.awaitShareCheck||a.shareMonitor.pending()||a.shareMonitor.hidden()));
}
// Automatic workshop deliveries must not replace an active edit or
// change the geometry beneath a pointer. Explicit imports have their own
// guard because they run inside a TextDialog themselves.
bool deferDelivery(const AppState& a){
	return a.textDialogDepth||a.importing||a.shortcutGuard.isActionsSuspended()||
		a.inContextMenu||a.rButtonDown||a.pendingMenuAfterAlt||a.notePanel.visible()||
		a.isDragging||a.pendingPetDrag||a.peekDragging||a.isRotating||a.activeResizeCorner>=0||
		a.desk.drag>=0||a.countdown.dragging()||a.wall.pressing()||a.fetch.animating()||
		a.settings.isEditMode||a.slider.held||editingPetName(a)||deliveryBlocked(a);
}
bool prepare(AppState& a, const Outfit& o,dogstore::Entry* wear=nullptr) {
	ensureLibrary(a);
	const auto *skin=wear?wear:a.studio.lookup(a.dogs,o.skin), *kb=a.dogs.find(o.keys);
	if ((!o.skin.empty()&&(!skin||skin->keyboard)) || (!o.keys.empty()&&(!kb||!kb->keyboard))) return false;
	if(wear){
		// A deferred keyboard or art pack might no longer be available.
		// Verify both before replacing the last good on-disk snapshot.
		dogart::Renderer trial;
		if(o.skin!="wearing"||wear->json.empty()||!trial.load(assets(),o.breed,o.keyboard,wear->json,kb?kb->json:"")
		   ||!a.studio.save(*wear))return false;
		a.art.adopt(std::move(trial));
		return true;
	}
	return a.art.load(assets(),o.breed,o.keyboard,skin?skin->json:"",kb?kb->json:"");
}
Outfit current(const CatSettings& s) {
	return {s.dog,s.breed,s.dogKeyboard,s.dogSkinId,s.dogKeyboardId};
}
// Build on the last requested outfit of the same species until the
// reminder yields. A different species starts from its own saved settings.
Outfit planned(const AppState& a,bool dog){
	if(a.waiting&&a.queuedOutfit.dog==dog)return a.queuedOutfit;
	auto next=current(a.settings);next.dog=dog;return next;
}
bool busy(const AppState& a) {
	return a.wall.animating() || a.wall.pressing() || !a.peekIds.empty();
}
void stopGame(AppState& a) {
	if (a.fetch.active()) { a.fetch.stop(); a.forceRedraw=true; }
}
void reconcileClickThrough(AppState& a){
	if(!a.settings.fullClickThrough||!a.passing())return;
	bool change=a.interactUntil>0;
	a.interactUntil=0;
	if(a.settings.isEditMode){
		a.settings.isEditMode=false;
		cancelPetGesture(a);
		change=true;
	}
	if(a.fetch.resumePassThrough())change=true;
	if(change){a.forceRedraw=true;a.nextFrameTime=0;}
}
void toggleEdit(AppState& a){
	stopGame(a);
	a.settings.isEditMode=!a.settings.isEditMode;
	if(a.settings.isEditMode&&a.settings.fullClickThrough)a.interactUntil=nowSeconds()+30;
	a.forceRedraw=true;a.nextFrameTime=0;
}
void play(AppState&,bool automatic,bool manual);
bool change(AppState& a, const Outfit& o, bool mayWait=true,dogstore::Entry* wear=nullptr) {
	auto& s=a.settings;
	if (a.shielded()||a.sessionSuspended||a.screensAsleep) return false;
	if(!wear&&a.waiting&&o.dog&&o.skin=="wearing"&&a.queuedOutfit.dog&&!a.queuedWork.json.empty())
		wear=&a.queuedWork;
	const bool sameGame=s.dog&&o.dog&&a.fetch.active();
	const bool throwing=sameGame&&a.fetch.animating();
	if (mayWait && (busy(a)||throwing||(a.waiting&&a.queuedOutfit.dog==o.dog&&deferDelivery(a)))) {
		if(wear!=&a.queuedWork)a.queuedWork=wear?std::move(*wear):dogstore::Entry{};
		a.queuedOutfit=o;a.waiting=true;
		if(throwing)notify(a,s.isEnglish?L"Will change after this throw. Cancel in the menu.":L"本次飞盘结束后换上，可在菜单取消等待。");
		else notify(a,s.isEnglish?L"Will change after the reminder. Cancel in the menu.":L"提醒结束后换上，可在菜单取消等待。");
		return true;
	}
	if(!o.dog&&((o.catCoat==-2&&!a.skins.find(o.catSkinId))||(o.catKeyboard==-2&&!a.kbLibrary.find(o.catKeyId)))){
		notify(a,s.isEnglish?L"That skin is no longer available.":L"待换皮肤已不在库中，保留当前装扮。");return false;
	}
	if (o.dog&&!prepare(a,o,wear)) {
		if(wear){
			notify(a,s.isEnglish?L"Could not apply the workshop outfit. Previous copy kept.":L"未能换上工坊作品，已保留原装扮。");
			return false;
		}
		a.dogOutfitError=!s.dog;
		notify(a,s.isEnglish?L"Check the complete package and saved dog outfit. Choose Dog to retry.":L"犬装扮待恢复，请核对完整包和犬库。补齐后选「狗」重试。");
		return false;
	}
	a.waiting=false;a.queuedWork={};
	if (o.dog || !o.setIris) s.retryDogOnStartup=false;
	if(o.dog)a.dogOutfitError=false;
	// Restart only a parked session. A completed one-off has gone inactive.
	const bool manual=a.fetch.singleManualPending();
	const bool repark=sameGame&&!throwing&&(!a.passing()||manual)&&!a.fetch.suspended();
	const bool sameDog=repark&&!wear&&o.skin==s.dogSkinId&&o.breed==s.breed;
	if(!sameDog)stopGame(a);
	cancelPetGesture(a);
	pauseSecrets(a); pauseInteractions(a);
	if(s.dog!=o.dog) {
		retireSpeech(a,true,false,true);
		if(a.isTucked)setPeek(a,false);
		s.isEditMode=false;
		s.setForm(o.dog);
		a.notePanel.setForm(o.dog);
		if(a.trayIcon)ensureTrayIcon(a);
		if(a.settingsWnd)InvalidateRect(a.settingsWnd,nullptr,FALSE);
		a.physics.clearSpeciesTransitionState(s.dog);
		a.input.quarantineHeld();
		a.lastPetZone=CatHitZone::None;
		a.input.lastMouseMoveTime=nowSeconds();
	}
	if(!o.dog){
		if(o.catCoat>=0)selectBuiltInCoat(s,o.catCoat,o.iris);
		else if(o.catCoat==-2){s.overrideSkinIris=false;s.customSkin=o.catSkinId;}
		if(o.setIris){s.overrideSkinIris=true;s.eyeTheme=o.iris;}
		if(o.catKeyboard>=0){s.keyboardTheme=KeyboardTheme(o.catKeyboard);s.customKeyboard.clear();}
		else if(o.catKeyboard==-2)s.customKeyboard=o.catKeyId;
	}
	s.breed=o.breed; s.dogKeyboard=o.keyboard; s.dogSkinId=o.skin; s.dogKeyboardId=o.keys;
	a.art.badges=s.dogBadges;
	a.desk.dogBody={};a.desk.sampleDog=s.dog;
	a.desk.needsLayout=true;
	a.wall.workspaceChanged();
	applyWindowScaleAndPosition(a,true);
	if(sameDog)a.fetch.refreshKeyboard();
	else if(repark)play(a,false,manual);
	a.forceRedraw=true; a.nextFrameTime=0;
	return true;
}
bool catChoice(AppState& a,int index,const std::string& id,bool keyboard){
	if(index< -2||index==-1||index>=(keyboard?3:builtInCoatCount))return false;
	auto& s=a.settings;
	auto o=planned(a,false);
	if(keyboard){
		o.catKeyboard=index;o.catKeyId=id;
		if(!s.dog&&!a.settings.retryDogOnStartup&&(index==-2 ? !id.empty()&&s.customKeyboard==id :
		   s.customKeyboard.empty()&&int(s.keyboardTheme)==index))return true;
	}else{
		o.catCoat=index;o.catSkinId=id;o.setIris=false;
		if(index>=0)o.iris=builtInCoatOptions[index].iris;
		// Reselecting an existing coat may intentionally reset custom eyes.
		if(!s.dog&&!a.settings.retryDogOnStartup&&!s.overrideSkinIris&&(index==-2 ? !id.empty()&&s.customSkin==id :
		   s.customSkin.empty()&&int(s.coatTheme)==index&&s.eyeTheme==o.iris))return true;
	}
	return change(a,o);
}
bool chooseIris(AppState& a,EyeColorTheme iris){
	auto& s=a.settings;
	if(s.dog)return false;
	auto o=planned(a,false);
	if(s.overrideSkinIris&&s.eyeTheme==iris&&o.catCoat==-1)return true;
	o.iris=iris;o.setIris=true;
	return change(a,o);
}
void selectCat(AppState& a) {
	a.waiting=false;a.queuedWork={};
	if(a.settings.dog||a.settings.retryDogOnStartup){
		auto o=current(a.settings); o.dog=false; change(a,o,false);
	}
}
void resumeOutfit(AppState& a) {
	if(!a.waiting||busy(a)||deferDelivery(a))return;
	a.waiting=false;
	auto pending=std::move(a.queuedWork);
	a.queuedWork={};
	change(a,a.queuedOutfit,false,pending.json.empty()?nullptr:&pending);
	refreshSettingsWindow(a);
}
void receive(AppState& a,const std::wstring& path,bool pin){
	if(deliveryBlocked(a))return;
	ensureLibrary(a);
	dogstore::Entry e;std::wstring error;
	auto& s=a.settings;
	if(!a.dogs.inspect(path,e,error)||e.keyboard){notify(a,error);return;}
	if(pin){
		const auto kb=a.dogs.find(s.dogKeyboardId);
		dogart::Renderer trial;
		if((!s.dogKeyboardId.empty()&&(!kb||!kb->keyboard))||
		   !trial.load(assets(),s.breed,s.dogKeyboard,e.json,kb?kb->json:"")){
			notify(a,s.isEnglish?L"Could not render this outfit.":L"未能绘制这份犬稿，保留当前装扮。");return;
		}
		const bool newVersion=std::none_of(a.dogs.entries.begin(),a.dogs.entries.end(),
			[&](const auto& existing){return existing.json==e.json;});
		if(!a.dogs.add(e,error)||!a.dogs.setPin(e.id,true,error,newVersion)){
			notify(a,error);refreshSettingsWindow(a);return;
		}
	}
	auto o=planned(a,true);o.skin=pin?e.id:"wearing";
	if(change(a,o,true,pin?nullptr:&e)&&!a.waiting)notify(a,pin?(s.isEnglish?L"Pinned and wearing.":L"已固定到犬库并换上。"):
		(s.isEnglish?L"Now wearing the workshop copy.":L"已换上工坊作品，未加入犬库。"));
	refreshSettingsWindow(a);
}
void play(AppState& a,bool automatic,bool manual) {
	const auto& s=a.settings;
	if(a.isTucked||busy(a)||a.notePanel.visible()||s.isEditMode||!a.isVisible||
		a.hiddenByFullscreen||a.shielded()||!s.dog||s.keyboardPrivacy!=KeyboardPrivacy::Off) {
		notify(a,s.isEnglish?L"Expand your dog, close editing and wait for reminders or privacy to end.":L"请展开狗狗，关闭编辑，等提醒和保护结束再投。");return;
	}
	pauseSecrets(a);pauseInteractions(a);
	a.fetch.seated=[&a](Gdiplus::Graphics& g){a.art.drawSeat(g,a.physics,a.settings);};
	a.fetch.blocked=[&a](POINT p){
		if(a.wall.covers(p)||a.countdown.hit(p))return true;
		RECT r{};
		if(!GetWindowRect(a.hwnd,&r)||!PtInRect(&r,p))return false;
		Pt raw{360.f*(p.x-r.left)/std::max(1L,r.right-r.left),320.f*(p.y-r.top)/std::max(1L,r.bottom-r.top)};
		Pt cp=CatRenderer::canvasPointToCatSpace(raw,a.settings.flipHorizontal,a.settings.rotationDeg);
		return a.desk.hit({cp.x,cp.y})>=0 || a.art.hitTest(cp)!=CatHitZone::None;
	};
	const auto e=a.studio.lookup(a.dogs,s.dogSkinId);
	std::string err;skinjson::Value pack;
	const bool custom=e&&skinjson::Parser(e->json).parseDocument(pack,err);
	a.fetch.start(a.hwnd,nowSeconds(),s.breed,s.flipHorizontal,s.isEnglish,automatic,manual,custom?&pack:nullptr,s.whiteOutline);
	notify(a,a.fetch.takeNotice());
	a.forceRedraw=true;
}

UINT at(AppState& a,int index,bool kb) {
	const int n=kb?7:10;
	if(index<0)return 0;
	if(index<n)return (kb?Keyboard:Breed)+index;
	index-=n;
	if(!kb&&a.settings.dogSkinId=="wearing"&&!a.studio.wearing.name.empty()){
		if(!index)return Dog;
		--index;
	}
	for(size_t i=0;i<a.dogs.entries.size()&&i<900;++i)
		if(a.dogs.entries[i].keyboard==kb&&index--==0)return Wear+UINT(i);
	return 0;
}
int fill(AppState& a,HWND combo,bool kb) {
	ensureLibrary(a);
	const auto& s=a.settings;
	int ix=kb?s.dogKeyboard:s.breed;
	for(int i=0;i<(kb?7:10);i++)SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)preset(kb,i,s.isEnglish));
	if(!kb&&s.dogSkinId=="wearing"&&!a.studio.wearing.name.empty())
		ix=int(SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)activeLabel(a).c_str()));
	for(size_t i=0;i<a.dogs.entries.size()&&i<900;++i){
		const auto& e=a.dogs.entries[i];if(e.keyboard!=kb)continue;
		int row=int(SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)label(e,s.isEnglish,&a).c_str()));
		if(e.id==(kb?s.dogKeyboardId:s.dogSkinId))ix=row;
	}
	return ix;
}
// Carry only view settings and bundled preset references in the URL. A
// custom project can contain private art and belongs in a user-chosen file.
std::wstring dogWorkshopQuery(const CatSettings& s, bool savedCopy) {
	const auto pose=s.formGeometry(true);
	auto query=std::wstring(L"&breed=")+breedId[std::clamp(s.breed,0,9)]
		+L"&canvas="+std::to_wstring(std::lround(CatPhysics::CanvasWidth*pose.size))
		+(pose.mirror?L"&mirror=1":L"&mirror=0");
	query+=L"&keys=";
	query+=s.dogKeyboardId.empty()?std::to_wstring(std::clamp(s.dogKeyboard,0,6)):L"custom";
	if(savedCopy)query+=L"&outfit=copy";
	else if(!s.dogSkinId.empty())query+=L"&outfit=custom";
	return query;
}
bool saveDogCopy(const std::wstring& path,const std::string& json) {
	if(json.empty()||!dogstore::detail::ends(path,L".json"))return false;
	const std::string project="{\"sangouDogProject\":1,\"pack\":"+json+"}";
	if(project.size()>36*1024*1024)return false;
	auto h=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
	if(h==INVALID_HANDLE_VALUE)return false;
	DWORD written=0;
	const bool ok=WriteFile(h,project.data(),DWORD(project.size()),&written,nullptr)&&written==project.size()&&FlushFileBuffers(h);
	CloseHandle(h);
	if(!ok)DeleteFileW(path.c_str());
	return ok;
}
void editCurrentDog(AppState& a) {
	const auto& s=a.settings;
	if(!s.dog||a.shielded())return;
	if(s.dogSkinId.empty()){openOfflineSkinWorkshop(a,true);return;}
	ensureLibrary(a);
	const auto* entry=a.studio.lookup(a.dogs,s.dogSkinId);
	if(!entry||entry->keyboard){notify(a,s.isEnglish?L"Current outfit unavailable.":L"当前犬装扮无法读取。");return;}
	// An incoming delivery may change the collection during the modal dialog.
	const std::string snapshot=entry->json;
	HMODULE dlg=LoadLibraryExW(L"comdlg32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
	using SaveDialog=BOOL(WINAPI*)(LPOPENFILENAMEW);
	auto save=dlg?(SaveDialog)(void*)GetProcAddress(dlg,"GetSaveFileNameW"):nullptr;
	if(!save){if(dlg)FreeLibrary(dlg);notify(a,s.isEnglish?L"Save dialog unavailable.":L"无法打开另存窗口。");return;}
	wchar_t path[MAX_PATH*4]=L"CurrentDog.sangou-dog-project.json";
	OPENFILENAMEW ofn={};
	ofn.lStructSize=sizeof(ofn);ofn.hwndOwner=a.hwnd;
	ofn.lpstrFilter=s.isEnglish?L"Dog project\0*.json\0":L"犬原稿\0*.json\0";
	ofn.lpstrFile=path;ofn.nMaxFile=DWORD(sizeof(path)/sizeof(*path));ofn.lpstrDefExt=L"json";
	ofn.lpstrTitle=s.isEnglish?L"Save a new copy, then drop it into the workshop":L"另存当前犬为新文件，再拖入工坊续改";
	ofn.Flags=OFN_PATHMUSTEXIST|OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_NOTESTFILECREATE;
	TextDialog input(a);
	const bool accepted=save(&ofn)!=FALSE;
	FreeLibrary(dlg);
	if(!accepted||input.interrupted())return;
	if(!saveDogCopy(path,snapshot)){
		notify(a,s.isEnglish?L"Could not save. Choose a new .json filename in a writable folder.":L"未保存，请在可写文件夹中使用新的 .json 文件名。");return;
	}
	openOfflineSkinWorkshop(a,true,true);
}
std::wstring pendingLabel(const AppState& a) {
	const auto& s=a.settings;
	const auto& o=a.queuedOutfit;
	const bool en=s.isEnglish;
	std::wstring title;
	auto add=[&](const std::wstring& part){
		if(!title.empty())title+=L" + ";
		title+=part;
	};
	if(!o.dog) {
		if(o.catCoat>=0&&o.catCoat<builtInCoatCount)
			add(en?builtInCoatOptions[o.catCoat].englishName:builtInCoatOptions[o.catCoat].chineseName);
		if(o.catCoat==-2)if(auto* skin=a.skins.find(o.catSkinId))add(CatTitles(a,false).title(*skin));
		if(o.catKeyboard==-2)if(auto* gear=a.kbLibrary.find(o.catKeyId))add(CatTitles(a,true).title(*gear));
		if(o.catKeyboard>=0)add(catKeys(o.catKeyboard,en));
		if(o.setIris)add(std::wstring(en?L"Eyes · ":L"瞳色 · ")+eyeName(o.iris,en));
		if(title.empty())add(en?L"Cat":L"猫");
		return title;
	}
	const bool changedKeys=o.keys!=s.dogKeyboardId||o.keyboard!=s.dogKeyboard;
	if(!a.queuedWork.json.empty())add(label(a.queuedWork,en,&a));
	else if(!changedKeys||o.skin!=s.dogSkinId||o.breed!=s.breed||!s.dog){
		if(auto* skin=a.studio.lookup(a.dogs,o.skin))add(label(*skin,en,&a));
		else add(preset(false,o.breed,en));
	}
	if(changedKeys){
		if(auto* keys=a.dogs.find(o.keys))add(label(*keys,en,&a));
		else add(preset(true,o.keyboard,en));
	}
	return title;
}

unsigned missingCatParts(const AppState& a){
	const auto& s=a.settings;
	if(s.dog||a.libraries.pending())return 0;
	return (!s.customSkin.empty()&&!a.skins.find(s.customSkin)?1u:0u) |
		(!s.customKeyboard.empty()&&!a.kbLibrary.find(s.customKeyboard)?2u:0u);
}
const wchar_t* temporaryCatLabel(bool en,unsigned missing){
	if(missing==1)return en?L"Cat skin · temporary":L"猫咪皮肤暂缺 · 临时用内置";
	if(missing==2)return en?L"Cat keyboard · temporary":L"猫键鼠暂缺 · 临时用内置";
	return en?L"Cat skin and keyboard · temporary":L"猫咪皮肤和键鼠暂缺 · 临时用内置";
}

HMENU append(AppState& a,HMENU menu) {
	ensureLibrary(a);
	auto& s=a.settings;
	const bool en=s.isEnglish;
	auto add=[&](HMENU m,UINT cmd,const wchar_t* zh,const wchar_t* eng,bool checked=false) {
		AppendMenuW(m,MF_STRING|(checked?MF_CHECKED:0),cmd,en?eng:zh);
	};
	auto sub=[&](HMENU parent,HMENU child,const wchar_t* zh,const wchar_t* eng){
		AppendMenuW(parent,MF_POPUP,(UINT_PTR)child,en?eng:zh);
	};
	auto line=[](HMENU m){AppendMenuW(m,MF_SEPARATOR,0,nullptr);};
	if(a.waiting){
		const auto when=a.fetch.animating()?(en?L"After this throw · ":L"本次飞盘结束后换上 "):
			(en?L"After this reminder · ":L"提醒结束后换上 ");
		auto title=when+pendingLabel(a);
		AppendMenuW(menu,MF_STRING|MF_GRAYED,0,title.c_str());
		add(menu,Cancel,L"取消等待换装",L"Cancel pending change");
	}

	HMENU form=CreatePopupMenu(),prefs=CreatePopupMenu();
	add(form,Cat,L"猫",L"Cat",!s.dog);
	add(form,Dog,L"狗",L"Dog",s.dog);
	if(recoveryAvailable(a)){
		AppendMenuW(form,MF_STRING|MF_GRAYED,0,en?L"Outfit unavailable · choose Dog to retry":L"犬装扮待恢复 · 补齐后选「狗」重试");
		add(form,UseBundledDog,L"用内置装扮补缺并切到狗",L"Use built-in replacements and switch to Dog");
	}
	if(const auto missing=missingCatParts(a)){
		AppendMenuW(form,MF_STRING|MF_GRAYED,0,temporaryCatLabel(en,missing));
		add(form,RetryCat,L"重新读取猫皮肤和键鼠",L"Reload cat skin and keyboard");
		add(form,KeepFallback,L"缺少的部分沿用内置",L"Keep built-in replacements for missing items");
	}
	line(form);
	if(s.dog) {
		// Keep the six original breeds directly accessible. Other colorways
		// belong to the workshop until the user pins or imports a copy.
		for(int i=0;i<6;++i)add(form,Breed+i,preset(false,i,false),preset(false,i,true),s.dogSkinId.empty()&&s.breed==i);
		HMENU keys=CreatePopupMenu(),del=CreatePopupMenu();
		for(int i=0;i<7;++i)add(keys,Keyboard+i,preset(true,i,false),preset(true,i,true),s.dogKeyboardId.empty()&&s.dogKeyboard==i);
		HMENU pin=CreatePopupMenu(),unpin=CreatePopupMenu();
		bool imported=false,starred=false;
		for(size_t i=0;i<a.dogs.entries.size()&&i<900;++i){
			const auto& e=a.dogs.entries[i];
			auto title=label(e,en,&a);
			auto removeTitle=removalLabel(e,a);
			add(del,Remove+UINT(i),removeTitle.c_str(),removeTitle.c_str());
			if(e.keyboard){
				add(keys,Wear+UINT(i),title.c_str(),title.c_str(),e.id==s.dogKeyboardId);
				continue;
			}
			add(e.pinned()?unpin:pin,TogglePin+UINT(i),title.c_str(),title.c_str());
			if(e.placement!=dogstore::Entry::Imported)continue;
			if(!imported){line(form);imported=true;}
			add(form,Wear+UINT(i),title.c_str(),title.c_str(),e.id==s.dogSkinId);
		}
		for(size_t i=0;i<a.dogs.entries.size()&&i<900;++i){
			const auto& e=a.dogs.entries[i];
			if(!e.pinned())continue;
			if(!starred){line(form);starred=true;}
			auto title=(en?L"Pinned · ":L"★ ")+label(e,en,&a);
			add(form,Wear+UINT(i),title.c_str(),title.c_str(),e.id==s.dogSkinId);
		}
		if(starred)sub(form,unpin,L"取消固定",L"Unpin");else DestroyMenu(unpin);
		if(GetMenuItemCount(pin)>0)sub(prefs,pin,L"固定到形态与皮肤",L"Pin to Form & Skin");else DestroyMenu(pin);
		line(form);
		add(form,EditCurrentDog,L"编辑当前犬…",L"Edit Current Dog…");
		sub(prefs,keys,L"犬键鼠",L"Dog keyboard & mouse");
		add(prefs,Facing,L"恢复犬默认方向",L"Reset dog direction");
		if(GetMenuItemCount(del)>0)sub(prefs,del,L"移除已导入的犬装扮",L"Remove dog outfit");else DestroyMenu(del);
	} else {
		const bool custom=a.skins.find(s.customSkin)!=nullptr;
		for(int i=0;i<builtInCoatCount;++i){
			const auto& c=builtInCoatOptions[i];
			add(form,CMD_COAT_BLACK+i,c.chineseName,c.englishName,!custom&&int(s.coatTheme)==i);
		}
		const size_t count=std::min<size_t>(a.skins.skins.size(),CMD_SKIN_RANGE);
		if(count)line(form);
		const CatTitles titles(a,false);
		for(size_t i=0;i<count;++i) {
			const auto& skin=a.skins.skins[i];auto title=titles.title(skin);
			add(form,CMD_SKIN_SELECT_BASE+UINT(i),title.c_str(),title.c_str(),s.customSkin==skin.id);
		}
		line(form);
		add(prefs,Wheel,L"猫咪滚轮缩放",L"Zoom cat with wheel",s.wheelZoom);
	}
	const auto* worn=a.dogs.find(s.dogSkinId);
	add(form,s.dog?UINT(Workshop):UINT(CMD_OPEN_WORKSHOP),L"皮肤离线工厂",L"Offline Skin Workshop",
		s.dog&&((s.dogSkinId.empty()&&s.breed>=6)||s.dogSkinId=="wearing"||
			(worn&&worn->placement==dogstore::Entry::Workshop)));
	if(a.libraries.pending())
		AppendMenuW(form,MF_STRING|MF_GRAYED,CMD_IMPORT_SKIN,en?L"Loading skins…":L"正在加载皮肤…");
	else add(form,CMD_IMPORT_SKIN,L"导入皮肤",L"Import Skin");
	sub(menu,form,L"形态与皮肤",L"Form & Skin");
	HMENU b=CreatePopupMenu();
	add(b,AllBadges,L"完整",L"Full",s.badgeMode()==0);
	add(b,FewBadges,L"精简 · 最近 3 个",L"Recent 3",s.badgeMode()==1);
	add(b,NoBadges,L"关闭",L"Off",s.badgeMode()==2);
	sub(prefs,b,s.dog?L"小狗按键浮字":L"小猫按键浮字",s.dog?L"Dog key labels":L"Cat key labels");
	if(s.dog) {
		if(a.fetch.active())add(menu,Fetch,L"结束飞盘",L"End fetch");
		else if(a.isTucked||busy(a)||a.notePanel.visible()||s.isEditMode||s.keyboardPrivacy!=KeyboardPrivacy::Off)
			AppendMenuW(menu,MF_STRING|MF_GRAYED,Fetch,a.isTucked?(en?L"Expand to play fetch":L"展开后可扔飞盘"):
				(en?L"Fetch unavailable during editing, reminders or privacy":L"结束编辑、提醒或防窥后可扔飞盘"));
		else if(a.passing()) {
			HMENU f=CreatePopupMenu();
			add(f,AutoThrow,L"自动投一次",L"Auto throw once");
			add(f,ManualThrow,L"手投一次",L"Throw once by hand");
			sub(menu,f,L"扔飞盘",L"Play fetch");
		}else add(menu,Fetch,L"扔飞盘",L"Play fetch");
	}
	if(a.passing()){
		add(menu,Temporary,L"原地互动 30 秒",L"Interact for 30 seconds");
		add(menu,KeepClickable,L"永久关闭穿透",L"Turn off click-through");
	}else if(s.fullClickThrough){
		auto remaining=std::to_wstring(int(std::ceil(std::max(0.,a.interactUntil-nowSeconds()))));
		auto title=en?L"Clickable for "+remaining+L" s or until drop":L"临时可点 · "+remaining+L" 秒或拖完恢复";
		AppendMenuW(menu,MF_STRING|MF_GRAYED,0,title.c_str());
		add(menu,KeepClickable,L"永久关闭穿透",L"Turn off click-through");
		add(menu,RestorePass,L"恢复鼠标穿透",L"Restore click-through");
	}
	HMENU sleep=CreatePopupMenu();
	add(sleep,ShortSleep,L"30 秒",L"30 s",s.sleepSeconds()==30);
	add(sleep,NormalSleep,L"45 秒",L"45 s",s.sleepSeconds()==45);
	add(sleep,LongSleep,L"120 秒",L"120 s",s.sleepSeconds()==120);
	sub(prefs,sleep,L"入睡等待",L"Sleep delay");
	const auto quietTime=std::time(nullptr);
	a.menuQuietEnd=a.notes.quietEnd(quietTime);
	if(!a.menuQuietEnd)add(prefs,QuietHere,L"本次静默 1 小时",L"Quiet here for 1 hour");
	else{
		const auto end=paw::local(a.menuQuietEnd);
		wchar_t clock[16]{};
		swprintf(clock,16,L"%02d:%02d",end.tm_hour,end.tm_min);
		const bool local=a.notes.localQuiet(quietTime);
		const bool locked=!local&&a.notes.readOnly;
		std::wstring text=locked?(en?L"Quiet · read-only until ":L"只读 · 静默至 "):
			local?(en?L"End quiet here · until ":L"结束静默（本次）· 至 "):
			(en?L"End meeting quiet · until ":L"结束会议静默 · 至 ");
		text+=clock;
		AppendMenuW(prefs,MF_STRING|MF_CHECKED|(locked?MF_GRAYED:0),locked?0:local?ResumeHere:ResumeSaved,text.c_str());
	}
	add(prefs,Boards,L"倒计时…",L"Countdown…");
	add(prefs,OpenWorkspace,L"工位布置…",L"Workspace…");
	if(a.desk.locked){
		const auto reason=a.desk.usingBackup?(en?L"Previous workspace · read-only":L"上一份工位 · 只读"):
			a.desk.changedElsewhere?(en?L"Workspace changed · read-only":L"工位记录有变化 · 只读"):
			(en?L"Workspace unavailable · read-only":L"工位暂时无法读取 · 只读");
		AppendMenuW(prefs,MF_STRING|MF_GRAYED,0,reason);
		add(prefs,ReloadWorkspace,L"重新读取工位…",L"Reload workspace…");
		if(a.desk.canRestore)add(prefs,RestoreWorkspace,L"恢复上一份工位…",L"Restore previous desk…");
	}
	add(prefs,Audio,L"有外部声音时显示便签标题",L"Show note titles during audio",s.audioTitles);
	if(s.audioTitlesSaveFailed)
		add(prefs,RetryMask,L"重试保存隐藏标题",L"Retry hiding titles on restart");
	sub(menu,prefs,L"桌面偏好",L"Desktop preferences");
	return form;
}
void setAudioTitles(AppState& a,bool show){
	auto& s=a.settings;
	// Always revoke before the registry call. Allow disclosure only after
	// an explicit selection is confirmed by storage.
	s.audioTitles=false;
	if(currentMeetingFlags(a)&(MeetingActive|MeetingSound)){
		a.wall.hide();
		a.notePanel.protectAudio();
		if(!a.peekIds.empty()){a.peekIds.clear();a.peekGreeting.dismiss();}
	}
	s.audioTitlesSaveFailed=!s.saveAudioTitles(show);
	s.audioTitles=show&&!s.audioTitlesSaveFailed;
	a.forceRedraw=true;a.nextFrameTime=a.nextNoteCheck=0;
}
bool command(AppState& a,UINT cmd) {
	if(cmd<Cat||cmd>=End||a.shielded())return false;
	auto& s=a.settings;
	auto o=current(s);
	o.dog=true;
	if(cmd==RetryCat||cmd==KeepFallback){
		const auto missing=missingCatParts(a);
		if(!missing||a.sessionSuspended||a.screensAsleep||a.importing)return true;
		if(cmd==RetryCat){
			// Reuse a successful read if another file is locked while the
			// profile syncs. Never impose this snapshot's selection on return.
			a.reloadingCat=a.libraries.start({SkinLibrary::customDir(),SkinSpec::appVersion(),
				kuro_i18n::currentLanguage(),a.skins,a.kbLibrary});
			if(!a.reloadingCat)notify(a,s.isEnglish?L"Could not start reload. Try again.":L"未能开始读取，请重试。");
		}else{
			// Keep the visible fallback exactly as shown, including custom eyes.
			if(missing&1)s.customSkin.clear();
			if(missing&2)s.customKeyboard.clear();
			s.saveToRegistry();
		}
		return true;
	}
	if((cmd==Dog||cmd==UseBundledDog)&&recoveryAvailable(a)){
		refreshDogLibrary(a);
		if(cmd==UseBundledDog){
			const auto* skin=a.studio.lookup(a.dogs,o.skin);
			const auto* gear=a.dogs.find(o.keys);
			if(!skin||skin->keyboard)o.skin.clear();
			if(!gear||!gear->keyboard)o.keys.clear();
		}
		change(a,o);
		return true;
	}
	if(cmd==Cat||cmd==Dog|| (cmd>=Breed&&cmd<Breed+10)||(cmd>=Keyboard&&cmd<Keyboard+7)||(cmd>=Wear&&cmd<Wear+900)) {
		if(cmd==Dog||cmd==Cat){
			if(a.waiting&&a.queuedOutfit.dog==(cmd==Dog))return true;
			o.dog=cmd==Dog;
		}else o=planned(a,true);
		if(cmd>=Wear) {
			if(cmd-Wear>=a.dogs.entries.size())return true;
			const auto& e=a.dogs.entries[cmd-Wear];
			(e.keyboard?o.keys:o.skin)=e.id;
		}else if(cmd>=Keyboard){o.keyboard=int(cmd-Keyboard);o.keys.clear();}
		else if(cmd>=Breed){o.breed=int(cmd-Breed);o.skin.clear();}
		// An already checked command must not cancel a throw or a pending
		// change. A failed startup load can still be retried explicitly.
		if(!a.settings.retryDogOnStartup&&s.dog==o.dog&&(!o.dog||a.art.ready())&&
		   o.breed==s.breed&&o.keyboard==s.dogKeyboard&&o.skin==s.dogSkinId&&o.keys==s.dogKeyboardId)return true;
		change(a,o);return true;
	}
	if(cmd>=TogglePin){
		const size_t index=cmd-TogglePin;
		if(!s.dog||index>=a.dogs.entries.size())return true;
		const auto& entry=a.dogs.entries[index];
		std::wstring error;
		if(!a.dogs.setPin(entry.id,!entry.pinned(),error))notify(a,error);
		return true;
	}
	if(cmd>=Remove) {
		if(cmd-Remove>=900||cmd-Remove>=a.dogs.entries.size())return true;
		auto& e=a.dogs.entries[cmd-Remove];
		const auto id=e.id;
		auto q=(s.isEnglish?L"Remove this imported copy?\n":L"移除此导入副本？\n")+removalLabel(e,a);
		if(MessageBoxW(a.hwnd,q.c_str(),L"Cat",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION|MB_TOPMOST)!=IDYES||a.shielded())return true;
		std::wstring err;
		if(!a.dogs.remove(id,err)){notify(a,err);return true;}
		if(a.waiting&&a.queuedOutfit.dog&&(a.queuedOutfit.skin==id||a.queuedOutfit.keys==id)){a.waiting=false;a.queuedWork={};}
		if(s.dogSkinId==id||s.dogKeyboardId==id){
			if(s.dogSkinId==id)s.dogSkinId.clear();
			if(s.dogKeyboardId==id)s.dogKeyboardId.clear();
			if(s.dog&&!change(a,current(s),false))selectCat(a);
		}
	}else switch(cmd) {
	case Boards:{
		TextDialog input(a);
		stopGame(a);
		// Keep the preview's motion state and hit maps separate from the pet.
		dogart::Renderer sample;
		ensureLibrary(a);
		auto o=current(s);
		const auto* dog=a.studio.lookup(a.dogs,o.skin);
		const auto* kb=a.dogs.find(o.keys);
		bool loaded=sample.load(assets(),o.breed,o.keyboard,dog?dog->json:"",kb?kb->json:"");
		a.countdown.previewPet=[&](Gdiplus::Graphics& g,bool showDog){
			CatPhysics pose;
			CatSettings visual=s;
			const bool level=KeyboardLayout::levelKeyboard();
			visual.setForm(showDog);
			visual.keyboardMarquee=visual.showKeyBadges=visual.showMouseClickBubbles=false;
			visual.isEditMode=false;
			if(showDog){if(loaded)sample.draw(g,pose,visual);}
			else{
				auto skin=savedCatSkin(a);
				auto& items=skin.decorations;
				items.erase(std::remove_if(items.begin(),items.end(),catdesk::calendar::board),items.end());
				CatRenderer::draw(g,pose,visual,skin,activeKeyboardSkin(a));
			}
			KeyboardLayout::levelKeyboard()=level;
		};
		a.countdown.settings(a.hwnd,s,savedCatSkin(a));a.countdown.previewPet={};sample.cleanup();
		a.desk.needsLayout=true;a.forceRedraw=true;
		return true;
	}
	case OpenWorkspace:
		if(!deliveryBlocked(a)&&!a.textDialogDepth&&a.desk.drag<0)
			openOfflineSkinWorkshop(a,false,false,true);
		return true;
	case ReloadWorkspace:case RestoreWorkspace:{
		auto& d=a.desk;
		const bool restore=cmd==RestoreWorkspace;
		if(!d.locked||(restore&&!d.canRestore)||d.drag>=0||deliveryBlocked(a)||a.textDialogDepth)return true;
		const bool en=s.isEnglish;
		if(restore||d.pending){
			TextDialog guard(a);
			const wchar_t* prompt=restore?(en?
				L"Restore the previous workspace? This only works while the current copy is missing.":
				L"要恢复上一份工位吗？只有当前记录仍缺失时才会恢复。"):(en?
				L"Reload the latest workspace? Unsaved changes on this desktop will be discarded.":
				L"要重新读取最新工位吗？本机未保存的布置和成长进度将丢弃。");
			if(MessageBoxW(a.hwnd,prompt,en?L"Cat workspace":L"Cat 工位布置",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES||
			   guard.interrupted()||deliveryBlocked(a))return true;
		}
		if(!d.reloadWorkspace(restore)){
			notify(a,en?L"Still read-only. Check profile sync and reload the workspace.":L"工位仍为只读。请核对同步状态后重新读取工位。");
			return true;
		}
		a.storageWarned=WorkspaceIssue::None;
		a.wall.workspaceChanged();a.forceRedraw=true;a.nextFrameTime=0;
		if(a.physics.secret.id==catdesk::CarePose)a.physics.secret={};
		notify(a,en?L"Workspace ready. Reopen the workshop to edit this layout.":L"工位已恢复。请重新打开工坊编辑最新布置。");
		return true;
	}
	case EditCurrentDog:editCurrentDog(a);return true;
	case Workshop:openOfflineSkinWorkshop(a,true);return true;
	case Import:if(!a.libraries.pending())chooseSkinFile(a);return true;
	case Cancel:a.waiting=false;a.queuedWork={};return true;
	case Fetch:case AutoThrow:case ManualThrow:
		if(a.fetch.active())stopGame(a);else play(a,cmd==AutoThrow,cmd==ManualThrow);
		return true;
	case KeepClickable:s.fullClickThrough=false;a.interactUntil=0;break;
	case RestorePass:a.interactUntil=0;reconcileClickThrough(a);a.forceRedraw=true;return true;
	case Temporary:
		if(a.passing()&&!deliveryBlocked(a)){a.interactUntil=nowSeconds()+30;a.forceRedraw=true;a.nextFrameTime=0;}
		return true;
	case QuietHere:case ResumeHere:case ResumeSaved:{
		const auto now=std::time(nullptr);
		if(a.screensAsleep||a.sessionSuspended||a.notes.quietEnd(now)!=a.menuQuietEnd||
		   (cmd==QuietHere)!=(a.menuQuietEnd==0))return true;
		if(cmd==ResumeSaved&&(a.notes.readOnly||a.notes.localQuiet(now)))return true;
		if(cmd==ResumeSaved?a.notes.silence(false,now):a.notes.silenceHere(cmd==QuietHere,now)){
			syncNoteQuiet(a,a.notes.quiet(now));
			a.nextFrameTime=a.nextNoteCheck=0;
		}else if(cmd==ResumeSaved)notify(a,s.isEnglish?L"Could not end quiet time. Check Paw Notes.":L"未能结束静默，请检查猫爪便签。");
		return true;
	}
	case RetryMask:if(s.audioTitlesSaveFailed)setAudioTitles(a,false);return true;
	case Audio:setAudioTitles(a,!s.audioTitles);return true;
	case Wheel:s.wheelZoom=!s.wheelZoom;break;
	case ShortSleep:case NormalSleep:case LongSleep:(s.dog?s.dogSleepDelay:s.sleepDelay)=cmd==ShortSleep?30:cmd==LongSleep?120:45;break;
	case AllBadges:case FewBadges:case NoBadges:
		(s.dog?s.dogBadges:s.catBadges)=int(cmd-AllBadges);
		a.art.badges=s.dogBadges;
		a.physics.limitKeyBadges(s.badgeMode()==1?3:s.badgeMode()==2?0:16);
		break;
	case Facing:if(s.dog){s.flipHorizontal=true;s.dogAutoDirection=true;}break;
	default:return false;
	}
	s.saveToRegistry(); a.forceRedraw=true;
	return true;
}
} // namespace companion
