#pragma once
#define NOMINMAX
#include <windows.h>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>
#include <initializer_list>
#include <unordered_map>
#include <algorithm>
#include "KeyMap.hpp"
#include "PetNames.hpp"
#include "InputEngine.hpp"
#include "WindowsShortcutLogic.hpp"
#include "SecretPose.hpp"

enum class CatCoatTheme : int {
	ClassicBlack = 0,
	Siamese = 1,
	Shorthair = 2,
	OrangeWhite = 3,
	Dazed = 4,
	Tabby = 5
};

enum class KeyboardTheme : int {
	ClassicMilk = 0,
	MidnightHacker = 1,
	RetroCream = 2
};

enum class EyeColorTheme : int {
	NeonChartreuse = 0,
	SiameseBlue = 1,
	WarmAmber = 2,
	IceCyan = 3,
	SoftAmber = 4,
	ReferenceHazel = 5,
	OliveGold = 6
};

enum class KeyboardPrivacy : int { Off, Low, High };
enum class KeyboardMarqueeMode : DWORD { Sweep, Loop, Ripple, All };

struct CatSettings {
	// The old keys always describe the cat, even when quitting in dog mode.
	struct Geometry {
		bool mirror = false, level = false;
		float size = .70f, angle = 0;
	} catPose, dogPose{true, false, .70f, 0};
	bool separateDogSize = false;
	bool dogAutoDirection = true;
	// If startup cannot read the outfit, show a cat for this session only.
	bool retryDogOnStartup = false;
	bool dog = false, audioTitles = false, wheelZoom = true;
	bool audioTitlesSaveFailed = false;
	mutable bool persistedAudioTitles = false;
	int breed = 0, dogKeyboard = 0, dogBadges = 0, catBadges = 0;
	int sleepDelay = 45, dogSleepDelay = 45;
	int badgeMode() const {return dog ? dogBadges : catBadges;}
	int sleepSeconds() const {return dog ? dogSleepDelay : sleepDelay;}
	std::string dogSkinId, dogKeyboardId;
	bool keepAwake = false; // transient, never persisted

	Geometry geometry() const { return {flipHorizontal, levelKeyboard, scale, rotationDeg}; }
	Geometry formGeometry(bool asDog) const {
		if (dog == asDog) return geometry();
		auto p = asDog ? dogPose : catPose;
		if (!separateDogSize) {
			p.size = scale;
			p.angle = rotationDeg;
		}
		return p;
	}
	bool dogPeekFlipped() const {
		return formGeometry(!dogAutoDirection).mirror;
	}
	void rememberDogPose(bool enabled) {
		if (!dog || separateDogSize == enabled) return;
		// Both modes start at the current size and angle. Never copy the
		// dog's mirror or keyboard setting into the cat's profile.
		catPose.size = scale;
		catPose.angle = rotationDeg;
		separateDogSize = enabled;
	}
	void setForm(bool asDog) {
		if (dog == asDog) return;
		const auto p = formGeometry(asDog);
		(dog ? dogPose : catPose) = geometry();
		dog = asDog;
		flipHorizontal = p.mirror;
		KeyboardLayout::levelKeyboard() = levelKeyboard = p.level;
		scale = p.size;
		rotationDeg = p.angle;
	}
	static constexpr std::wstring_view defaultPetName = L"二狗";
	static constexpr size_t maxPetNameLength = 16;
	std::wstring petName{defaultPetName};
	bool petNameSaved=false;
	KeyboardPrivacy keyboardPrivacy = KeyboardPrivacy::Off;
	bool privacyNeedsConfirmation = false, privacySaveFailed = false;
	mutable int persistedPrivacy = 0;
	int interactionMode = 0;
	bool secretMoments = true;
	bool dailyGreetingEnabled = true;
	bool hourlyAnnouncement = true;
	UINT hideHotkeyVirtualKey = VK_OEM_3;
	UINT hideHotkeyModifiers = MOD_CONTROL;
	bool showKeyBadges = true;
	bool showMouseClickBubbles = false;
	bool showKeyLegends = true;
	bool launchAtStartup = true;
	bool footEasterEgg = true;
	bool tailEasterEgg = true;
	bool keyboardMarquee = true;
	KeyboardMarqueeMode marqueeMode = KeyboardMarqueeMode::All;
	bool levelKeyboard = true;
	int obsCaptureMode = 0; // 0 = off, 1 = OBS transparent window capture, 2 = OBS green screen (#00FF00)
	bool obsHideDesktop = false;
	bool autoHideFullscreen = false;
	bool autoHeadphonesOnMusic = true;
	bool autoTuckInMeeting = false;
	bool hideInScreenshots = true;
	bool hideWhenSharing = true;
	bool manualPrivacy = false;
	enum Shield : unsigned {Manual,Sharing,Screenshots,Fullscreen,ShieldCount};
	struct ShieldOption {const wchar_t* name;bool CatSettings::*field;bool initial;};
	inline static constexpr ShieldOption shields[]={
		{L"ManualPrivacy",&CatSettings::manualPrivacy,false},
		{L"HideWhenSharing",&CatSettings::hideWhenSharing,true},
		{L"HideInScreenshots",&CatSettings::hideInScreenshots,true},
		{L"AutoHideFullscreen",&CatSettings::autoHideFullscreen,false},
	};
	mutable unsigned uncertainShields=0,failedShields=0;
	mutable bool persistedShields[ShieldCount]={false,true,true,false};
	UINT screenshotHotkeyVirtualKey = 'A';
	UINT screenshotHotkeyModifiers = MOD_CONTROL | MOD_SHIFT;
	bool screenshotHotkeyConfigured = false;
	bool screenshotConflictOnUpgrade = false;
	mutable windows_shortcut::Chord savedPeek=windows_shortcut::kDefaultPeekChord;
	mutable windows_shortcut::Chord savedShot=windows_shortcut::kDefaultScreenshotChord;
	mutable bool savedShotConfigured=false;
	bool alwaysHunt = false;
	bool suppressAutoUpdatePrompt = false;
	int tabletMode = 2; // This edition always uses the mouse layout.
	bool flipHorizontal = false;
	float rotationDeg = 0.0f; // -180..180 degrees
	bool whiteOutline = true;
	bool enableAnger = true;
	bool enableDragAnimation = true;
	bool isEnglish = false;
	bool isEditMode = false; // runtime-only interactive resize & rotate box
	bool petInteraction = true;
	bool fullClickThrough = false;
	bool alwaysOnTop = true;
	bool runAsAdmin = false; // relaunch elevated so keys typed into admin-level apps/games are visible (UIPI)
	float scale = 0.70f;
	CatCoatTheme coatTheme = CatCoatTheme::ClassicBlack;
	KeyboardTheme keyboardTheme = KeyboardTheme::ClassicMilk;
	EyeColorTheme eyeTheme = EyeColorTheme::NeonChartreuse;
	bool overrideSkinIris = false;
	std::string customSkin;
	std::string customKeyboard;
	std::string customSkinsDir;
	// Only persist an outfit component after a local change. An unrelated
	// slider must not clear a damaged profile or replace a synced selection.
	mutable std::string savedSkin,savedKeyboard,savedDir,savedDogSkin,savedDogKeys;
	int posX = -99999;
	int posY = -99999;

	static std::wstring normalizedPetName(std::wstring_view input,size_t* used=nullptr) {
		auto name=pet_names::cut(input,maxPetNameLength);
		if(used)*used=name.size();
		if(name.empty())name=defaultPetName;
		return name;
	}

	static std::wstring loadPetName(bool* saved=nullptr) {
		if(saved)*saved=false;
		wchar_t name[maxPetNameLength+1]{};
		HKEY key=nullptr;
		if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Cat.V1_CXMT",0,KEY_QUERY_VALUE,&key)!=ERROR_SUCCESS)
			return std::wstring(defaultPetName);
		DWORD type=0,bytes=sizeof(name);
		const auto rc=RegQueryValueExW(key,L"PetName",nullptr,&type,(LPBYTE)name,&bytes);
		RegCloseKey(key);
		// A partial roaming profile must never register a prefix as a wake name.
		if(rc!=ERROR_SUCCESS||type!=REG_SZ||bytes<sizeof(wchar_t)||bytes%sizeof(wchar_t))
			return std::wstring(defaultPetName);
		const int length=int(bytes/sizeof(wchar_t))-1;
		if(name[length]||std::find(name,name+length,L'\0')!=name+length||
		   (length&&!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,name,length,nullptr,0,nullptr,nullptr)))
			return std::wstring(defaultPetName);
		if(saved)*saved=true;
		return normalizedPetName(name);
	}

	bool setPetName(std::wstring_view input) {
		auto name = normalizedPetName(input);
		if (RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\Cat.V1_CXMT", L"PetName", REG_SZ,
							name.c_str(), static_cast<DWORD>((name.size() + 1) * sizeof(wchar_t))) != ERROR_SUCCESS) return false;
		petName = std::move(name);petNameSaved=true;
		return true;
	}

	void loadFromRegistry() {
		petName = loadPetName(&petNameSaved);
		HKEY hKey = nullptr;
		const auto opened = RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Cat.V1_CXMT", 0, KEY_READ, &hKey);
		privacySaveFailed = false;
		audioTitlesSaveFailed = audioTitles = persistedAudioTitles = false;
		persistedPrivacy = 0;
		privacyNeedsConfirmation = opened != ERROR_SUCCESS && opened != ERROR_FILE_NOT_FOUND && opened != ERROR_PATH_NOT_FOUND;
		keyboardPrivacy = privacyNeedsConfirmation ? KeyboardPrivacy::High : KeyboardPrivacy::Off;
		// Keep missing keys at first-use defaults. Treat a malformed value
		// as protected without silently overwriting its bytes on another edit.
		uncertainShields=failedShields=0;
		for(unsigned i=0;i<ShieldCount;++i){
			const auto& option=shields[i];
			DWORD value=0,type=0,size=sizeof(value);
			const auto rc=opened==ERROR_SUCCESS?
				RegQueryValueExW(hKey,option.name,nullptr,&type,(LPBYTE)&value,&size):opened;
			bool keep=option.initial;
			if(rc==ERROR_SUCCESS&&type==REG_DWORD&&size==sizeof(value)&&value<=1)keep=value!=0;
			else if(rc!=ERROR_FILE_NOT_FOUND&&rc!=ERROR_PATH_NOT_FOUND){
				uncertainShields|=1u<<i;keep=true;
			}
			this->*(option.field)=persistedShields[i]=keep;
		}
		if (opened != ERROR_SUCCESS) return;
		auto number = [&](const wchar_t* name, DWORD missing, DWORD invalid, bool* found=nullptr) -> DWORD {
			DWORD val=0,sz=sizeof(val),type=0;
			const auto rc=RegQueryValueExW(hKey,name,nullptr,&type,(LPBYTE)&val,&sz);
			const bool valid=rc==ERROR_SUCCESS&&type==REG_DWORD&&sz==sizeof(val);
			if(found)*found=valid;
			return valid?val:rc==ERROR_FILE_NOT_FOUND?missing:invalid;
		};
		auto readDword = [&](const wchar_t* name,DWORD fallback){return number(name,fallback,fallback);};
		auto flag = [&](const wchar_t* name,bool fallback){
			const auto value=readDword(name,fallback);
			return value<=1?value==1:fallback;
		};
		// An absent key is first use. A malformed saved value must fail closed.
		DWORD privacy=0, privacyType=0, privacySize=sizeof(privacy);
		auto status=RegQueryValueExW(hKey,L"KeyboardPrivacy",nullptr,&privacyType,(LPBYTE)&privacy,&privacySize);
		if(status==ERROR_FILE_NOT_FOUND) privacy=0;
		else if(status!=ERROR_SUCCESS||privacyType!=REG_DWORD||privacySize!=sizeof(privacy)||privacy>2) {
			privacyNeedsConfirmation = true;
			privacy = 2;
		}
		keyboardPrivacy=static_cast<KeyboardPrivacy>(privacy);
		persistedPrivacy = privacyNeedsConfirmation ? -1 : int(privacy);
		const DWORD mode = readDword(L"InteractionMode", 0);
		interactionMode = mode <= 2 ? static_cast<int>(mode) : 0;
		secretMoments = flag(L"SecretMoments", true);
		dailyGreetingEnabled = flag(L"DailyGreeting", true);
		hourlyAnnouncement = flag(L"HourlyAnnouncement", true);
		hideHotkeyVirtualKey = readDword(L"HideHotkeyKey", 0);
		hideHotkeyModifiers = readDword(L"HideHotkeyModifiers", 0);
		showKeyBadges    = number(L"ShowKeyBadges",1,0)==1;
		showMouseClickBubbles = flag(L"ShowMouseClickBubbles", false);
		showKeyLegends = true;
		footEasterEgg    = flag(L"FootEasterEgg", true);
		tailEasterEgg    = flag(L"TailEasterEgg", true);
		keyboardMarquee  = flag(L"KeyboardMarquee", true);
		const DWORD savedMarquee = readDword(L"MarqueeMode", static_cast<DWORD>(KeyboardMarqueeMode::All));
		if (savedMarquee <= static_cast<DWORD>(KeyboardMarqueeMode::All)) {
			marqueeMode = static_cast<KeyboardMarqueeMode>(savedMarquee);
		}
		levelKeyboard    = flag(L"LevelKeyboard", true);
		KeyboardLayout::levelKeyboard() = levelKeyboard;
		obsCaptureMode = 0;
		obsHideDesktop = false;
		autoHeadphonesOnMusic = flag(L"AutoHeadphonesOnMusic", true);
		autoTuckInMeeting = flag(L"AutoTuckInMeeting", false);
		{
			screenshotHotkeyConfigured=flag(L"ScreenshotHotkeyConfigured",false);
			const UINT loadedSsKey = readDword(L"ScreenshotHotkeyKey", 0);
			UINT loadedSsMods = readDword(L"ScreenshotHotkeyModifiers", 0);
			if(loadedSsMods&~windows_shortcut::kAllowedMods)loadedSsMods=0;
			if(hideHotkeyModifiers&~windows_shortcut::kAllowedMods)hideHotkeyModifiers=0;
			const auto resolved = windows_shortcut::resolveStartupShortcuts(
				{ hideHotkeyVirtualKey, hideHotkeyModifiers },
				{ loadedSsKey, loadedSsMods },
				screenshotHotkeyConfigured);
			hideHotkeyVirtualKey = resolved.hideChord.vk;
			hideHotkeyModifiers = resolved.hideChord.mods;
			screenshotHotkeyVirtualKey = resolved.screenshotChord.vk;
			screenshotHotkeyModifiers = resolved.screenshotChord.mods;
			screenshotConflictOnUpgrade = resolved.screenshotConflictOnUpgrade;
			savedPeek=resolved.hideChord;
			savedShot=resolved.screenshotChord;
			savedShotConfigured=screenshotHotkeyConfigured;
		}
		alwaysHunt = flag(L"AlwaysHunt", false);
		suppressAutoUpdatePrompt = flag(L"SuppressAutoUpdatePrompt", false);
		tabletMode = 2;
		flipHorizontal   = flag(L"FlipHorizontal", false);
		{
			int rotTenths = (int)readDword(L"RotationTenths", 0);
			rotationDeg = std::clamp((float)rotTenths / 10.0f, -180.0f, 180.0f);
		}
		whiteOutline     = flag(L"WhiteOutline", true);
		enableAnger = true;
		enableDragAnimation = true;
		isEnglish        = flag(L"LanguageEnglish", false);
		petInteraction   = flag(L"PetInteraction", true);
		fullClickThrough = flag(L"FullClickThrough", false);
		alwaysOnTop      = flag(L"AlwaysOnTop", true);
		runAsAdmin = false;
		scale            = std::clamp((float)readDword(L"ScalePct", 70) / 100.0f, 0.45f, 2.50f);
		const DWORD savedCoat = readDword(L"CoatTheme", 0);
		const bool legacyCoat = savedCoat > static_cast<DWORD>(CatCoatTheme::OrangeWhite);
		coatTheme = legacyCoat
			? (savedCoat == static_cast<DWORD>(CatCoatTheme::Tabby) ? CatCoatTheme::Shorthair : CatCoatTheme::ClassicBlack)
			: static_cast<CatCoatTheme>(savedCoat);
		keyboardTheme    = (KeyboardTheme)std::clamp((int)readDword(L"KeyboardTheme", 0), 0, 2);
		eyeTheme         = (EyeColorTheme)std::clamp((int)readDword(L"EyeTheme", 0), 0, (int)EyeColorTheme::OliveGold);
		overrideSkinIris = flag(L"OverrideSkinIris", false);
		auto readText=[&](const wchar_t* name){
			wchar_t value[1024]{};
			DWORD bytes=sizeof(value),type=0;
			if(RegQueryValueExW(hKey,name,nullptr,&type,(LPBYTE)value,&bytes)!=ERROR_SUCCESS||
			   type!=REG_SZ||bytes%sizeof(wchar_t)||bytes<=sizeof(wchar_t))return std::string{};
			const int len=int(bytes/sizeof(wchar_t))-1;
			if(value[len]||std::find(value,value+len,L'\0')!=value+len)return std::string{};
			const int size=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value,len,nullptr,0,nullptr,nullptr);
			std::string result(size,'\0');
			if(size)WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value,len,result.data(),size,nullptr,nullptr);
			return result;
		};
		auto catId=[&](const wchar_t* name){
			auto id=readText(name);
			if(id.size()!=16||id.find_first_not_of("0123456789abcdef")!=std::string::npos)id.clear();
			return id;
		};
		savedSkin=customSkin=catId(L"CustomSkin");
		savedKeyboard=customKeyboard=catId(L"CustomKeyboard");
		savedDir=customSkinsDir=readText(L"CustomSkinsDir");
		if (legacyCoat && customSkin.empty() && !overrideSkinIris) {
			eyeTheme = coatTheme == CatCoatTheme::Shorthair ? EyeColorTheme::ReferenceHazel : EyeColorTheme::NeonChartreuse;
		}
  auto coordinate=[&](const wchar_t* name,int& value){
   DWORD raw=0,bytes=sizeof(raw),type=0;
   if(RegQueryValueExW(hKey,name,nullptr,&type,(LPBYTE)&raw,&bytes)!=ERROR_SUCCESS||
      bytes!=sizeof(raw)||type!=REG_DWORD)return false;
   value=static_cast<int>(raw);
   return value>-10000000&&value<10000000&&value!=-99999;
  };
  // A missing half must never be interpreted as an explicit zero.
  if(readDword(L"HasPos",0)!=1||!coordinate(L"PosX",posX)||!coordinate(L"PosY",posY))
   posX=posY=-99999;
		auto dogId=[&](const wchar_t* name){
			auto id=readText(name);
			if(id.size()<2||id.size()>32||id.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyz_-")!=std::string::npos)
				id.clear();
			return id;
		};
		savedDogSkin=dogSkinId=dogId(L"DogSkinId");
		savedDogKeys=dogKeyboardId=dogId(L"DogKeyboardId");
		breed = int(std::min<DWORD>(readDword(L"DogBreed", 0), 9));
		dogKeyboard = int(std::min<DWORD>(readDword(L"DogKeyboard", 0), 6));
		dogBadges = int(std::min<DWORD>(number(L"DogBadges", 0, 2), 2));
		catBadges = int(std::min<DWORD>(number(L"CatBadges", showKeyBadges?0:2, 2), 2));
		// The old single switch is now represented by the per-form choice.
		showKeyBadges=true;
		dogSleepDelay = int(readDword(L"DogSleepDelay",45));
		if(dogSleepDelay!=30&&dogSleepDelay!=120)dogSleepDelay=45;
		DWORD titles=0,titlesType=0,titlesSize=sizeof(titles);
		audioTitles=RegQueryValueExW(hKey,L"AudioNoteTitles",nullptr,&titlesType,(LPBYTE)&titles,&titlesSize)==ERROR_SUCCESS&&
			titlesType==REG_DWORD&&titlesSize==sizeof(titles)&&titles==1;
		persistedAudioTitles=audioTitles;
		wheelZoom = flag(L"CatWheelZoom", true);
		sleepDelay = int(readDword(L"SleepDelay", 45));
		if (sleepDelay != 30 && sleepDelay != 120) sleepDelay = 45;
		// An incomplete roaming profile is not an explicit choice of direction or size.
		bool hasMirror=false,hasScale=false,hasAngle=false;
		const auto mirror=number(L"DogMirror",1,1,&hasMirror);
		dogPose.mirror=mirror!=0;
		dogAutoDirection=dogPose.mirror&&flag(L"DogAutoDirection",!hasMirror||mirror>1);
		dogPose.level=false;
		const DWORD size=DWORD(scale*100+.5f);
		dogPose.size=std::clamp(number(L"DogScalePct",size,size,&hasScale)/100.f,.45f,2.5f);
		dogPose.angle=std::clamp(int(number(L"DogAngle",0,0,&hasAngle))/10.f,-180.f,180.f);
		// 11700–11702 saved independent poses without a separate switch.
		separateDogSize=flag(L"SeparateDogSize",hasScale||hasAngle);
		dog = false;
		retryDogOnStartup = false;
		setForm(readDword(L"PetForm", 0) == 1);
		RegCloseKey(hKey);
	}

	// A privacy selection must stand on its own. A denied write to an
	// unrelated field says nothing about the state of this control.
	static bool verifiedPreference(const wchar_t* field,DWORD value) {
		constexpr wchar_t path[]=L"Software\\Cat.V1_CXMT";
		if(RegSetKeyValueW(HKEY_CURRENT_USER,path,field,REG_DWORD,&value,sizeof(value))!=ERROR_SUCCESS)return false;
		DWORD stored=0,sz=sizeof(stored);
		if(RegGetValueW(HKEY_CURRENT_USER,path,field,RRF_RT_REG_DWORD,nullptr,&stored,&sz)!=ERROR_SUCCESS||
		   sz!=sizeof(stored)||stored!=value)return false;
		return true;
	}
	bool savePrivacy(KeyboardPrivacy mode) const {
		const DWORD value=static_cast<DWORD>(mode);
		if(value>2||!verifiedPreference(L"KeyboardPrivacy",value))return false;
		persistedPrivacy=int(value);
		return true;
	}
	bool saveAudioTitles(bool show) const {
		if(!verifiedPreference(L"AudioNoteTitles",show))return false;
		persistedAudioTitles=show;
		return true;
	}

	bool saveShield(Shield key)const{
		const auto& option=shields[key];
		const bool value=this->*(option.field);
		const unsigned bit=1u<<key;
		if(!verifiedPreference(option.name,value)){failedShields|=bit;return false;}
		persistedShields[key]=value;
		uncertainShields&=~bit;failedShields&=~bit;
		return true;
	}
	// Preserve the individual DWORD names read by earlier releases. A failed
	// modifier or enable flag must not leave half a new shortcut in the profile.
	struct ShortcutWord { const wchar_t* name; DWORD value; };
	static bool storeShortcut(std::initializer_list<ShortcutWord> group) {
		HKEY key{};
		if(group.size()==0||group.size()>3||
		   RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\Cat.V1_CXMT",0,nullptr,0,
		                   KEY_QUERY_VALUE|KEY_SET_VALUE,nullptr,&key,nullptr)!=ERROR_SUCCESS)return false;
		struct Before {
			DWORD type=0;
			std::vector<BYTE> bytes;
			bool exists=false;
		} old[3];
		size_t index=0,written=0;
		bool ok=true;
		for(const auto& field:group){
			auto& prior=old[index++];
			DWORD length=0;
			auto status=RegQueryValueExW(key,field.name,nullptr,&prior.type,nullptr,&length);
			if(status==ERROR_FILE_NOT_FOUND)continue;
			if(status!=ERROR_SUCCESS||length>65536){ok=false;break;}
			prior.exists=true;
			prior.bytes.resize(length);
			if(RegQueryValueExW(key,field.name,nullptr,&prior.type,prior.bytes.data(),&length)!=ERROR_SUCCESS||
			   prior.bytes.size()!=length){ok=false;break;}
		}
		auto matches=[&](const ShortcutWord& field){
			DWORD value=0,type=0,size=sizeof(value);
			return RegQueryValueExW(key,field.name,nullptr,&type,(BYTE*)&value,&size)==ERROR_SUCCESS&&
			       type==REG_DWORD&&size==sizeof(value)&&value==field.value;
		};
		if(ok)for(const auto& field:group){
			if(RegSetValueExW(key,field.name,0,REG_DWORD,(const BYTE*)&field.value,sizeof(DWORD))!=ERROR_SUCCESS){
				ok=false;break;
			}
			++written;
		}
		if(ok)for(const auto& field:group)if(!matches(field)){ok=false;break;}
		if(!ok)while(written){
			const auto& prior=old[--written];
			const auto& field=group.begin()[written];
			// Never undo a different value another session wrote in between.
			if(!matches(field))continue;
			if(prior.exists)RegSetValueExW(key,field.name,0,prior.type,prior.bytes.data(),DWORD(prior.bytes.size()));
			else RegDeleteValueW(key,field.name);
		}
		RegCloseKey(key);
		return ok;
	}
	bool saveSideRestKey()const {
		if(!storeShortcut({{L"HideHotkeyKey",hideHotkeyVirtualKey},
		                   {L"HideHotkeyModifiers",hideHotkeyModifiers}}))return false;
		savedPeek={hideHotkeyVirtualKey,hideHotkeyModifiers};
		return true;
	}
	bool saveCaptureKey()const {
		if(!storeShortcut({{L"ScreenshotHotkeyKey",screenshotHotkeyVirtualKey},
		                   {L"ScreenshotHotkeyModifiers",screenshotHotkeyModifiers},
		                   {L"ScreenshotHotkeyConfigured",screenshotHotkeyConfigured?1u:0u}}))return false;
		savedShot={screenshotHotkeyVirtualKey,screenshotHotkeyModifiers};
		savedShotConfigured=screenshotHotkeyConfigured;
		return true;
	}
	bool saveToRegistry() const {
		HKEY hKey = nullptr;
		if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Cat.V1_CXMT", 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) != ERROR_SUCCESS) return false;
		bool ok = true;
		auto writeDword = [&](const wchar_t* name, DWORD val) {
			if (RegSetValueExW(hKey, name, 0, REG_DWORD, (const BYTE*)&val, sizeof(val)) != ERROR_SUCCESS) ok = false;
		};
		// Unrelated edits must not silently acknowledge unreadable privacy settings.
		for(unsigned i=0;i<ShieldCount;++i){
			if((failedShields|uncertainShields)&(1u<<i))continue;
			if(persistedShields[i]!=this->*(shields[i].field)&&!saveShield(Shield(i)))ok=false;
		}
		if (!privacyNeedsConfirmation && int(keyboardPrivacy)!=persistedPrivacy && !savePrivacy(keyboardPrivacy)) ok=false;
		writeDword(L"InteractionMode", static_cast<DWORD>(interactionMode));
		writeDword(L"SecretMoments", secretMoments ? 1 : 0);
		writeDword(L"DailyGreeting", dailyGreetingEnabled ? 1 : 0);
		writeDword(L"HourlyAnnouncement", hourlyAnnouncement ? 1 : 0);
		if((savedPeek.vk!=hideHotkeyVirtualKey||savedPeek.mods!=hideHotkeyModifiers)&&!saveSideRestKey())ok=false;
		writeDword(L"ShowKeyBadges", showKeyBadges ? 1 : 0);
		writeDword(L"ShowMouseClickBubbles", showMouseClickBubbles ? 1 : 0);
		writeDword(L"ShowKeyLegends", showKeyLegends ? 1 : 0);
		writeDword(L"FootEasterEgg", footEasterEgg ? 1 : 0);
		writeDword(L"TailEasterEgg", tailEasterEgg ? 1 : 0);
		writeDword(L"KeyboardMarquee", keyboardMarquee ? 1 : 0);
		writeDword(L"MarqueeMode", static_cast<DWORD>(marqueeMode));
		const auto cat = formGeometry(false), pup = formGeometry(true);
		writeDword(L"PetForm", dog || retryDogOnStartup);
		writeDword(L"DogBreed", breed);
		writeDword(L"DogKeyboard", dogKeyboard);
		writeDword(L"DogBadges", dogBadges);
		writeDword(L"DogMirror", pup.mirror);
		writeDword(L"DogAutoDirection", dogAutoDirection);
		writeDword(L"CatBadges",catBadges);
		writeDword(L"DogSleepDelay",dogSleepDelay);
		writeDword(L"SeparateDogSize", separateDogSize);
		writeDword(L"DogScalePct", DWORD(pup.size * 100.f + .5f));
		writeDword(L"DogAngle", DWORD(int(std::lround(pup.angle * 10.f))));
		if(!audioTitlesSaveFailed && persistedAudioTitles!=audioTitles && !saveAudioTitles(audioTitles))ok=false;
		writeDword(L"SleepDelay", sleepDelay);
		writeDword(L"CatWheelZoom", wheelZoom);
		auto writeText=[&](const wchar_t* name,const std::string& value,std::string& saved){
			if(value==saved)return;
			const int len=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.c_str(),-1,nullptr,0);
			if(len<=0||len>1024||value.find('\0')!=std::string::npos){ok=false;return;}
			std::wstring text(len,L'\0');
			if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.c_str(),-1,text.data(),len)!=len||
			   RegSetValueExW(hKey,name,0,REG_SZ,(const BYTE*)text.data(),DWORD(len*sizeof(wchar_t)))!=ERROR_SUCCESS)ok=false;
			else saved=value;
		};
		writeText(L"DogSkinId",dogSkinId,savedDogSkin);
		writeText(L"DogKeyboardId",dogKeyboardId,savedDogKeys);
		writeText(L"CustomSkin",customSkin,savedSkin);
		writeText(L"CustomKeyboard",customKeyboard,savedKeyboard);
		writeText(L"CustomSkinsDir",customSkinsDir,savedDir);
		writeDword(L"LevelKeyboard", cat.level ? 1 : 0);
		writeDword(L"OBSCaptureMode", (DWORD)obsCaptureMode);
		writeDword(L"OBSHideDesktop", obsHideDesktop ? 1 : 0);
		writeDword(L"AutoHeadphonesOnMusic", autoHeadphonesOnMusic ? 1 : 0);
		writeDword(L"AutoTuckInMeeting", autoTuckInMeeting ? 1 : 0);
		if((savedShot.vk!=screenshotHotkeyVirtualKey||savedShot.mods!=screenshotHotkeyModifiers||
		    savedShotConfigured!=screenshotHotkeyConfigured)&&!saveCaptureKey())ok=false;
		writeDword(L"AlwaysHunt", alwaysHunt ? 1 : 0);
		writeDword(L"SuppressAutoUpdatePrompt", suppressAutoUpdatePrompt ? 1 : 0);
		writeDword(L"TabletMode", (DWORD)tabletMode);
		writeDword(L"FlipHorizontal", cat.mirror ? 1 : 0);
		writeDword(L"RotationTenths", (DWORD)(int)std::lround(std::clamp(cat.angle, -180.0f, 180.0f) * 10.0f));
		writeDword(L"WhiteOutline", whiteOutline ? 1 : 0);
		writeDword(L"EnableAnger", enableAnger ? 1 : 0);
		writeDword(L"EnableDragAnimation", enableDragAnimation ? 1 : 0);
		writeDword(L"LanguageEnglish", isEnglish ? 1 : 0);
		writeDword(L"PetInteraction", petInteraction ? 1 : 0);
		writeDword(L"FullClickThrough", fullClickThrough ? 1 : 0);
		writeDword(L"AlwaysOnTop", alwaysOnTop ? 1 : 0);
		writeDword(L"RunAsAdmin", runAsAdmin ? 1 : 0);
		writeDword(L"ScalePct", (DWORD)(cat.size * 100.0f + 0.5f));
		writeDword(L"CoatTheme", (DWORD)coatTheme);
		writeDword(L"KeyboardTheme", (DWORD)keyboardTheme);
		writeDword(L"EyeTheme", (DWORD)eyeTheme);
		writeDword(L"OverrideSkinIris", overrideSkinIris ? 1 : 0);
		if (posX != -99999 && posY != -99999) {
			writeDword(L"HasPos", 1);
			writeDword(L"PosX", (DWORD)posX);
			writeDword(L"PosY", (DWORD)posY);
		} else {
			writeDword(L"HasPos", 0);
		}
		RegCloseKey(hKey);
		return ok;
	}

	static std::string todayDateString() {
		SYSTEMTIME st = {};
		GetLocalTime(&st);
		char buf[16];
		std::snprintf(buf, sizeof(buf), "%04u-%02u-%02u", st.wYear, st.wMonth, st.wDay);
		return buf;
	}

	static void loadStatsFromRegistry(std::string& day, int& todayKeys, int& petCount) {
		day = todayDateString();
		todayKeys = 0;
		petCount = 0;
		HKEY hKey = nullptr;
		if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Cat.V1_CXMT", 0, KEY_READ, &hKey) != ERROR_SUCCESS) return;
		auto count=[&](const wchar_t* key){
			DWORD value=0,size=sizeof(value);
			return RegGetValueW(hKey,nullptr,key,RRF_RT_REG_DWORD,nullptr,&value,&size)==ERROR_SUCCESS&&
				size==sizeof(value)&&value<=DWORD(std::numeric_limits<int>::max())?int(value):0;
		};
		petCount=count(L"PetCount");
		wchar_t dayBuf[32]{};
		DWORD size=sizeof(dayBuf);
		if(RegGetValueW(hKey,nullptr,L"StatsDay",RRF_RT_REG_SZ,nullptr,dayBuf,&size)==ERROR_SUCCESS&&
				std::wstring(day.begin(),day.end())==dayBuf)todayKeys=count(L"TodayKeys");
		RegCloseKey(hKey);
	}

	static void saveStatsToRegistry(const std::string& day, int todayKeys, int petCount) {
		HKEY hKey = nullptr;
		if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Cat.V1_CXMT", 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) != ERROR_SUCCESS) return;
		DWORD kVal = (DWORD)std::max(0, todayKeys);
		DWORD pVal = (DWORD)std::max(0, petCount);
		RegSetValueExW(hKey, L"TodayKeys", 0, REG_DWORD, (const BYTE*)&kVal, sizeof(kVal));
		RegSetValueExW(hKey, L"PetCount", 0, REG_DWORD, (const BYTE*)&pVal, sizeof(pVal));
		std::wstring wday(day.begin(), day.end());
		RegSetValueExW(hKey, L"StatsDay", 0, REG_SZ, (const BYTE*)wday.c_str(), (DWORD)((wday.size() + 1) * sizeof(wchar_t)));
		RegCloseKey(hKey);
	}
};

struct Spring1D {
	float value = 0.0f;
	float velocity = 0.0f;
	float target = 0.0f;

	explicit Spring1D(float v = 0.0f) : value(v), velocity(0.0f), target(v) {}

	void step(float dt, float stiffness = 260.0f, float damping = 22.0f) {
		float force = (target - value) * stiffness;
		float damp = velocity * damping;
		velocity += (force - damp) * dt;
		value += velocity * dt;
	}
};

struct Spring2D {
	Spring1D x;
	Spring1D y;

	explicit Spring2D(Pt p = {0.0f, 0.0f}) : x(p.x), y(p.y) {}
	Pt point() const { return { x.value, y.value }; }
	void setTarget(Pt p) { x.target = p.x; y.target = p.y; }
	void step(float dt, float stiffness = 340.0f, float damping = 25.0f) {
		x.step(dt, stiffness, damping);
		y.step(dt, stiffness, damping);
	}
};

struct FloatingKeycap {
	std::wstring label;
	Pt position;
	Pt velocity;
	float age = 0.0f;
	float lifetime = 1.25f;
	float rotation = 0.0f;
	bool isMouseBadge = false;
	PhysicalKey key=PhysicalKey::None;
	Pt spread{};
	float firstStep=0;
	// Sample the mouse once. A badge must not chase the pointer.
	Pt mouseAtPress{};
	float flight()const{return std::max(0.f,age-firstStep);}
	float launch()const{float t=std::clamp(flight()/.09f,0.f,1.f);return isMouseBadge?1:t*(2-t);}
	float popScale()const{
		if(age<.09f)return .72f+.38f*std::sin(age/.09f*3.14159265f*.65f);
		return age<.18f?1.1f-.1f*((age-.09f)/.09f):1;
	}
	float opacity()const{return std::clamp((1-age/lifetime)/.38f,0.f,1.f);}
	Pt center(Pt origin)const{
		float t=launch();return {origin.x+t*spread.x,origin.y+t*spread.y};
	}
};

// Integrate the decay between host edges. Reading lights every frame would
// count a held key again and would lose rapid taps between draws.
struct DogTyping {
	double last=-1;
	float energy=0,integrated=0;
	void advance(double now,bool strike=false){
		if(!std::isfinite(now))return;
		if(last>=0&&now>=last&&energy>0){
			float next=float(energy*std::exp(-1.35*(now-last)));
			integrated+=(energy-next)/1.35f;energy=next<.00001f?0:next;
		}
		if(strike)energy=std::min(1.f,energy+.23f);
		last=std::max(last,now);
	}
	float takeAverage(float dt){
		float result=dt>0?std::min(1.f,integrated/dt):energy;
		integrated=0;return result;
	}
};

struct PurrSparkle {
	Pt position;
	Pt velocity;
	float age = 0.0f;
	float lifetime = 0.9f;
	bool isSleepZ = false;
};

class CatPhysics {
public:
	SecretPose secret{};
	static constexpr float CanvasWidth  = 360.0f;
	static constexpr float CanvasHeight = 320.0f;
	static constexpr Pt SeatAnchor      = { 184.0f, 226.0f };
	static constexpr Pt LeftPawRest     = { 164.0f, 235.0f };
	static constexpr Pt RightPawRest    = { 204.0f, 235.0f };
	static constexpr Pt HindFootRest    = { 214.0f, 234.0f };
	static constexpr Pt MouseBaseCenter = { 78.0f, 258.0f };

	Spring2D leftPaw{LeftPawRest};
	Spring2D rightPaw{RightPawRest};
	Spring2D hindFoot{HindFootRest};
	Spring1D hindFootActive{0.0f};
	Spring2D tailTip{{275.0f, 196.0f}};
	Spring1D tailTyping{0.0f};
	Spring2D tailFlick{{0.0f, 0.0f}};
	Spring1D tailCurl{0.0f};
	Spring1D tailAgility{0.0f};
	float tailFlickHold = 0.0f;
	float tailFlickCooldown = 0.0f;
	float marqueePhase = 0.0f;
	Spring1D marqueeBoost{0.0f};
	float marqueeRotationElapsed = 0.0f;
	int marqueeRotationIndex = 0;
	KeyboardMarqueeMode effectiveMarqueeMode = KeyboardMarqueeMode::Sweep;

	Spring1D bodyShiftX{0.0f};
	Spring1D bodyTilt{0.0f};
	Spring1D bodySquash{1.0f};
	Spring1D headTilt{0.0f};
	Spring1D headYaw{0.0f};
	Spring1D headPitch{0.0f};
	Spring1D headOffsetY{0.0f};
	Spring1D earFold{0.0f};
	Spring1D earTwitch{0.0f};

	Spring2D eyeGaze{{0.0f, 0.0f}};
	Spring1D pupilScale{1.0f};
	Spring1D huntIntensity{0.0f};
	Spring1D scruffDrag{0.0f};
	Spring1D scruffSwing{0.0f};
	Spring1D scruffSwingY{0.0f};
	Spring1D scruffTailSwing{0.0f};
	Spring1D lieIntensity{0.0f};
	Spring1D angerIntensity{0.0f};
	Spring1D dizzyIntensity{0.0f};
	float dizzyPhase = 0.0f;
	Spring1D scruffDizzyIntensity{0.0f};
	bool isScruffDragging_ = false;
	float scruffDragDx_ = 0.0f;
	float scruffDragDy_ = 0.0f;
	float scruffDragAccumX_ = 0.0f;
	float scruffDragAccumY_ = 0.0f;
	float scruffShakeDuration = 0.0f;
	Pt scruffShakeDir_{0.0f, 0.0f};
	float scruffShakeLastReversal_ = -100.0f;
	float scruffDizzyTimer_ = 0.0f;
	float fastMouseDuration_ = 0.0f;
	float dizzyTimer_ = 0.0f;
	float fastTypeAccum_ = 0.0f;
	float angerBurstTimer_ = 0.0f;
	float angerCooldown_ = 0.0f;
	Spring2D mouseOffset{{0.0f, 0.0f}};
	Spring1D mousePressLeft{0.0f};
	Spring1D mousePressRight{0.0f};
	Spring1D mousePressMiddle{0.0f};

	Spring1D scrollEyeOffsetY{0.0f};
	Spring1D scrollHeadPitchOffset{0.0f};
	double lastScrollTime_ = -10.0;
	float scrollDirection_ = 0.0f;      // +1 = scrolling down (look down), -1 = scrolling up (look up)
	float scrollDeltaAccum_ = 0.0f;
	float scrollReadHold_ = 0.0f;
	float scrollIntensity_ = 0.0f;
	float scrollPawCooldown_ = 0.0f;
	float scrollPawFlick_ = 0.0f;

	bool leftPawOnMouse = false;
	bool leftPawTyping = false;
	bool rightPawTyping = false;

	int douniSlapSide = 0;
	float douniSlapTimer = 0.0f;
	double douniLastLeftKeyTime = -10.0;
	double douniLastRightKeyTime = -10.0;
	Spring1D douniLeftRaise{0.0f};
	Spring1D douniRightRaise{0.0f};
	Spring2D douniLeftKeyTarget{{318.0f, 422.0f}};
	Spring2D douniRightKeyTarget{{512.0f, 462.0f}};
	Spring1D douniMouseBlend{0.0f};
	Spring1D douniLoafBlend{0.0f};
	float scruffHoldTime = 0.0f;
	float scruffDropTimer = 0.0f;
	Spring1D kbImpactY{0.0f};
	Spring1D kbImpactTilt{0.0f};
	float kbSparkTimer = 0.0f;
	PhysicalKey kbSparkKey = PhysicalKey::None;

	std::unordered_map<PhysicalKey, float> keyGlow;
	std::vector<PhysicalKey> dogPressed;
	std::vector<FloatingKeycap> floatingKeycaps;
	std::vector<PurrSparkle> sparkles;

	float time = 0.0f;
	DogTyping dogTyping;
	float dogPulse=0, dogTailStart=-10;
	bool dogPoseActive=false;
	void setSleep(float value,bool dog){
		if(dog && sleepiness>=.5f && value<.5f){
			isBlinking_=false;blinkProgress_=blinkTimer_=0;
			nextBlinkTime_=time+randRange(2.6f,5.6f);
		}
		if(value<sleepiness&&sleepiness>.8f){
			sparkles.erase(std::remove_if(sparkles.begin(),sparkles.end(),
				[](const PurrSparkle& e){return e.isSleepZ;}),sparkles.end());
			sleepZCooldown_=0;
		}
		sleepiness=value;
	}
	double idleBaseline=-1;
	void dogTap(const CatSettings& settings){
		if(!settings.dog||!settings.petInteraction)return;
		setSleep(0,true);idleBaseline=-1;
		headOffsetY.velocity=std::min(headOffsetY.velocity,-145.f);
	}
	static PhysicalKey catCell(PhysicalKey k){
		return KeyboardLayout::findKeycap(k)?k:PhysicalKey::Unmarked;
	}
	float tailPhase = 0.0f;

	double headTravel = 0;
	double interactionScrollTime() const { return lastScrollTime_; }
	float petHeadIntensity = 0.0f;
	float petBodyIntensity = 0.0f;
	int totalPetSessions = 0;
	float sleepiness = 0.0f;
	bool isMusicPlaying = false;
	bool isMeetingOvertime = false;
	float musicIntensity = 0.0f;
	float musicPhase = 0.0f;
	float yawnAmount = 0.0f;
	float yawnTimer_ = 0.0f;
	bool isYawning_ = false;
	bool hasYawnedThisIdle_ = false;

	float neckPendulumAngle = 0.0f;
	float neckPendulumVel = 0.0f;
	bool hasPrevNeckX_ = false;
	float prevNeckX_ = 0.0f;
	float neckVx_ = 0.0f;
	bool hasPrevNeckSquash_ = false;
	float prevNeckSquash_ = 1.0f;

	void stepNeckPendulum(float dt, float hunt) {
		if (dt <= 0.0005f) return;
		const float safeDt = std::min(0.05f, dt);
		const float neckX = bodyShiftX.value
			+ headYaw.value * 11.5f
			+ scruffSwing.value * 28.0f
			+ bodyTilt.value * 32.0f
			+ headTilt.value * 10.0f;
		const float prevNeckX = hasPrevNeckX_ ? prevNeckX_ : neckX;
		hasPrevNeckX_ = true;
		const float rawNeckVx = (neckX - prevNeckX) / safeDt;
		const float prevNeckVx = neckVx_;
		const float neckVx = prevNeckVx + (rawNeckVx - prevNeckVx) * std::min(1.0f, safeDt * 26.0f);
		const float neckAx = std::clamp((neckVx - prevNeckVx) / safeDt, -2200.0f, 2200.0f);
		prevNeckX_ = neckX;
		neckVx_ = neckVx;

		const float prevSquash = hasPrevNeckSquash_ ? prevNeckSquash_ : bodySquash.value;
		hasPrevNeckSquash_ = true;
		const float squashDiff = bodySquash.value - prevSquash;
		prevNeckSquash_ = bodySquash.value;
		const float typingKick = std::clamp(squashDiff / safeDt, -6.0f, 6.0f) * std::sin(time * 13.7f) * 1.4f;
		const float huntKick = hunt > 0.08f ? std::sin(time * 19.0f) * hunt * 3.2f : 0.0f;

		const float inertialAccel = neckAx / 34.0f + typingKick + huntKick;
		const float restAngle = isScruffDragging_
			? std::clamp(scruffSwing.value * 0.48f, -0.38f, 0.38f)
			: 0.0f;
		float curVel = neckPendulumVel + inertialAccel * safeDt;
		const float force = (restAngle - neckPendulumAngle) * 138.0f;
		const float damp = curVel * 5.8f;
		curVel += (force - damp) * safeDt;
		const float nextA = neckPendulumAngle + curVel * safeDt;
		neckPendulumAngle = std::clamp(nextA, -0.44f, 0.44f);
		neckPendulumVel = std::clamp(curVel, -8.5f, 8.5f);
	}

	float effectiveEyeClosure(bool dog=false) const {
		float petClose = isMeetingOvertime ? 0.0f : dog ? std::max(petHeadIntensity*.72f,petBodyIntensity*.29f)
			: std::max(petHeadIntensity, petBodyIntensity * 0.62f);
		float sleepClose = std::max(sleepiness * 0.92f, yawnAmount * 0.96f);
		const float natural = std::min(1.0f, std::max(blinkProgress_, std::max(petClose, sleepClose)));
		return secret.id < 0 ? natural : std::max(natural, secret.closure * secret.gain);
	}

	float blinkProgress() const { return blinkProgress_; }
	float breathingOffset() const {
		const float breath = std::sin(time * 2.1f) * 1.6f;
		return secret.id < 0 ? breath : breath + secret.breath * secret.gain;
	}
	bool isHappyClosedEyes() const { return !isMeetingOvertime && petHeadIntensity > 0.45f; }
	bool isBlissfulSquint() const { return !isMeetingOvertime && petBodyIntensity > 0.35f && !isHappyClosedEyes(); }

	// The mouse has its own switch, even with compact or hidden key labels.
	void limitKeyBadges(int limit) {
		int seen=0;
		for(size_t i=floatingKeycaps.size();i>0;--i)
			if(!floatingKeycaps[i-1].isMouseBadge&&++seen>limit)
				floatingKeycaps.erase(floatingKeycaps.begin()+i-1);
	}
	void clearMouseBubbles() {
		floatingKeycaps.erase(
			std::remove_if(floatingKeycaps.begin(), floatingKeycaps.end(),
						 [](const FloatingKeycap& b) { return b.isMouseBadge; }),
			floatingKeycaps.end());
	}

	void clearKeyPresentation() {
		dogPressed.clear();dogTyping={};dogPulse=0;
		keyGlow.clear();
		floatingKeycaps.clear();
		maskedKeys_.clear();
		sourceKeys_.clear();
		recentLeftKey_ = recentRightKey_ = PhysicalKey::None;
		hasLastTypedPoint_ = false;
		kbSparkKey = PhysicalKey::None;
		kbSparkTimer = 0.0f;
		douniSlapTimer = 0.0f;
		leftPaw=Spring2D{LeftPawRest};rightPaw=Spring2D{RightPawRest};
		hindFoot=Spring2D{HindFootRest};hindFootActive=Spring1D{};
		tailTip=Spring2D{{275,196}};tailTyping=Spring1D{};
		leftPawTyping=rightPawTyping=leftPawOnMouse=false;
		eyeGaze=Spring2D{};bodyShiftX=bodyTilt=headYaw=headPitch=headTilt=Spring1D{};
		douniLeftRaise=douniRightRaise=kbImpactTilt=kbImpactY=Spring1D{};
		douniLeftKeyTarget=Spring2D{{318,422}};douniRightKeyTarget=Spring2D{{512,462}};
		mousePressLeft=mousePressRight=mousePressMiddle=Spring1D{};
	}

	void clearSpeciesTransitionState(bool dog){
		clearScrollReading();clearKeyPresentation();
		dogPoseActive=dog;dogTailStart=-10;
		isCurrentlyPetting_=false;petStrokeAccum_=headStrokeAccum_=petSparkleCooldown_=0;
		petHeadIntensity=petBodyIntensity=0;
		sparkles.clear();earFold=huntIntensity=dizzyIntensity=scruffDizzyIntensity=Spring1D{};
		fastMouseDuration_=dizzyTimer_=scruffDizzyTimer_=scruffShakeDuration=0;
		isScruffDragging_=false;scruffDrag=scruffSwing=scruffSwingY=scruffTailSwing=Spring1D{};
		scruffDropTimer=scruffHoldTime=scruffDragAccumX_=scruffDragAccumY_=scruffDragDx_=scruffDragDy_=0;
		idleBaseline=-1;setSleep(0,dog);
	}

	void clearScrollReading() {
		scrollDirection_ = 0.0f;
		scrollDeltaAccum_ = 0.0f;
		scrollReadHold_ = 0.0f;
		scrollIntensity_ = 0.0f;
		scrollPawCooldown_ = 0.0f;
		scrollPawFlick_ = 0.0f;
		scrollEyeOffsetY = Spring1D{0.0f};
		scrollHeadPitchOffset = Spring1D{0.0f};
	}

	bool isScrollReadingActive() const {
		return scrollReadHold_ > 0.0f ||
			 std::fabs(scrollEyeOffsetY.value) > 0.015f ||
			 std::fabs(scrollEyeOffsetY.velocity) > 0.03f ||
			 std::fabs(scrollHeadPitchOffset.value) > 0.01f ||
			 std::fabs(scrollPawFlick_) > 0.05f;
	}

	void triggerMouseWheel(short wheelDelta, double now, bool douniSkin = false) {
		if (wheelDelta == 0 || isScruffDragging_) return;
		const float readingDir = wheelDelta < 0 ? 1.0f : -1.0f;
		const float notchMag = std::min(3.0f, std::fabs(static_cast<float>(wheelDelta)) / 120.0f);
		const bool reversed = (scrollDirection_ != 0.0f && scrollDirection_ != readingDir);
		if (scrollDeltaAccum_ * readingDir < 0.0f) {
			scrollDeltaAccum_ = readingDir * notchMag;
		} else {
			scrollDeltaAccum_ += readingDir * notchMag;
		}
		if (std::fabs(scrollDeltaAccum_) < 0.16f) return;

		setSleep(0,dogPoseActive);
		lastScrollTime_ = now;
		const bool continuingSameDir = (!reversed && scrollReadHold_ > 0.25f);
		scrollDirection_ = readingDir;
		scrollReadHold_ = 1.0f;
		scrollIntensity_ = std::clamp(
			(reversed ? 0.40f : scrollIntensity_) + std::min(0.45f, std::fabs(scrollDeltaAccum_) * 0.36f),
			0.35f, 1.0f);

		const bool allowPawFlick = (scrollPawCooldown_ <= 0.0f) || (reversed && scrollPawCooldown_ <= 0.20f);
		if(reversed && dogPoseActive)scrollPawFlick_=readingDir*4;
		if (allowPawFlick) {
			const float kickScale = continuingSameDir ? 0.72f : 1.0f;
			leftPaw.y.velocity += readingDir * 78.0f * kickScale;
			leftPaw.x.velocity += readingDir * 12.0f * kickScale;
			mouseOffset.y.velocity += readingDir * 19.0f * kickScale;
			mousePressMiddle.value = std::max(mousePressMiddle.value, 0.22f);
			mousePressMiddle.target = 0.0f;
			scrollPawFlick_ = readingDir * (continuingSameDir ? 2.8f : 4.0f);
			scrollPawCooldown_ = continuingSameDir ? 0.42f : 0.24f;
			if (douniSkin && douniSlapTimer <= 0.04f) {
				douniLoafBlend.target = 0.0f;
				douniMouseBlend.target = 1.0f;
			}
		}
		scrollDeltaAccum_ *= 0.22f;
	}

	void prepareForPeek() {
		const int pets = totalPetSessions;
		const bool active = isMusicPlaying;
		const bool overtime = isMeetingOvertime;
		const float headphones = musicIntensity;
		*this = CatPhysics{};
		totalPetSessions = pets;
		isMusicPlaying = active;
		isMeetingOvertime = overtime;
		musicIntensity = headphones;
		lieIntensity = Spring1D{1.0f};
		douniLoafBlend = Spring1D{1.0f};
	}

	void triggerKeyDown(PhysicalKey key, const CatSettings& settings, bool douniTyping = false,
						const std::unordered_set<PhysicalKey>* activeKeys = nullptr) {
		double now = nowSeconds();
		setSleep(0,settings.dog);
		updatePrivacy(settings.keyboardPrivacy);
		if (!settings.showMouseClickBubbles || privacy_ != KeyboardPrivacy::Off) {
			clearMouseBubbles();
		}
		if (privacy_ == KeyboardPrivacy::High) {
			auto held = activeKeys ? *activeKeys : std::unordered_set<PhysicalKey>{};
			held.insert(key);
			updateMaskedKeys(held,settings.dog);
			const auto it = maskedKeys_.find(key);
			if (it == maskedKeys_.end()) return;
			key = it->second;
		}
		PhysicalKey vk = settings.dog ? visualKeyOf(key) : catCell(key);
		if(settings.dog)dogTyping.advance(now,true);
		if(settings.dog||vk!=PhysicalKey::Unmarked||!douniTyping)
			keyGlow[settings.dog?key:vk]=1.f;

		Pt pt = KeyboardLayout::canvasPointForKey(vk);
		hasLastTypedPoint_ = true;
		lastTypedPoint_ = pt;

		const bool reserveMouse = !settings.dog && !douniTyping &&
			(mousePressLeft.target>0||mousePressRight.target>0||mousePressMiddle.target>0);
		if (prefersViewerLeftPaw(vk)&&!reserveMouse) {
			recentLeftKey_ = vk;
			recentLeftTime_ = now;
			leftPaw.y.velocity -= 180.0f;
		} else {
			recentRightKey_ = vk;
			recentRightTime_ = now;
			rightPaw.y.velocity -= 180.0f;
		}

		if (douniTyping) {
			Pt keyPt = KeyboardLayout::v2KeyCellCenter(vk);
			bool useLeft = prefersViewerLeftPaw(vk);
			douniSlapSide = useLeft ? 0 : 1;
			douniSlapTimer = 0.28f;
			douniMouseBlend.target = 0.0f;
			if (douniMouseBlend.value > 0.05f) {
				douniMouseBlend.velocity = std::min(douniMouseBlend.velocity, -14.0f);
			}
			douniLoafBlend.target = 0.0f;
			float angerBoost = 1.0f + std::clamp(angerIntensity.value, 0.0f, 1.0f) * 0.35f;
			if (useLeft) {
				bool chordOther = (now - douniLastRightKeyTime) < 0.035;
				douniLastLeftKeyTime = now;
				douniLeftKeyTarget.setTarget(keyPt);
				if (douniLeftRaise.value < -0.15f) {
					douniLeftRaise.value = 0.50f;
					douniLeftRaise.velocity = -15.5f * angerBoost;
				} else {
					douniLeftRaise.velocity = -22.0f * angerBoost;
				}
				douniLeftRaise.target = -1.0f;
				if (!chordOther) {
					douniRightRaise.target = 1.02f;
					douniRightRaise.velocity = std::max(douniRightRaise.velocity + 6.0f, 17.0f * angerBoost);
				}
				leftPaw.y.velocity += 220.0f;
			} else {
				bool chordOther = (now - douniLastLeftKeyTime) < 0.035;
				douniLastRightKeyTime = now;
				douniRightKeyTarget.setTarget(keyPt);
				if (douniRightRaise.value < -0.15f) {
					douniRightRaise.value = 0.50f;
					douniRightRaise.velocity = -15.5f * angerBoost;
				} else {
					douniRightRaise.velocity = -22.0f * angerBoost;
				}
				douniRightRaise.target = -1.0f;
				if (!chordOther) {
					douniLeftRaise.target = 1.02f;
					douniLeftRaise.velocity = std::max(douniLeftRaise.velocity + 6.0f, 17.0f * angerBoost);
				}
				rightPaw.y.velocity += 220.0f;
			}
			kbImpactY.velocity += 24.0f * angerBoost;
			kbImpactTilt.velocity += (useLeft ? -10.5f : 10.5f) * angerBoost;
			kbSparkTimer = 0.14f;
			kbSparkKey = vk;
			bodySquash.velocity -= 2.2f;
			headOffsetY.velocity += 44.0f;
			earTwitch.velocity += (useLeft ? -6.5f : 6.5f);
			headTilt.velocity += (useLeft ? -2.8f : 2.8f);
			pupilScale.target = 1.24f;
		} else {
			bodySquash.velocity -= 1.3f;
			earTwitch.velocity += (prefersViewerLeftPaw(key) ? -3.8f : 3.8f);
			headTilt.velocity += (prefersViewerLeftPaw(key) ? -1.4f : 1.4f);
			pupilScale.target = 1.16f;
		}

		if (settings.showKeyBadges && settings.badgeMode()!=2 && privacy_ == KeyboardPrivacy::Off) {
			spawnFloatingKeycap(keyBadgeLabel(key), pt, now, false, key);
			if(settings.badgeMode()==1)limitKeyBadges(3);
		}
	}

	void triggerMouseClick(int button, bool isDown, const CatSettings& settings, bool douniSkin = false) {
		setSleep(0,settings.dog);
		if (isDown) {
			updatePrivacy(settings.keyboardPrivacy);
			if (douniSkin) {
				douniSlapTimer = 0.0f;
				douniLeftRaise.target = 0.0f;
				douniRightRaise.target = 0.0f;
				douniLoafBlend.target = 0.0f;
				douniMouseBlend.target = 1.0f;
			}
			if (button == 0) {
				mousePressLeft.value = std::max(mousePressLeft.value, 0.35f);
				mousePressLeft.target = 1.0f;
				leftPaw.y.velocity += 130.0f;
			} else if (button == 1) {
				mousePressRight.value = std::max(mousePressRight.value, 0.35f);
				mousePressRight.target = 1.0f;
				leftPaw.y.velocity += 110.0f;
			} else {
				mousePressMiddle.value = std::max(mousePressMiddle.value, 0.35f);
				mousePressMiddle.target = 1.0f;
				leftPaw.y.velocity += 120.0f;
			}
			pupilScale.target = 1.12f;
			earTwitch.velocity -= 2.2f;
			if (button<=2 && settings.showMouseClickBubbles && privacy_ == KeyboardPrivacy::Off) {
				const wchar_t* label = settings.isEnglish
					? (button == 0 ? L"LMB" : (button == 1 ? L"RMB" : L"MMB"))
					: (button == 0 ? L"左键" : (button == 1 ? L"右键" : L"中键"));
				const Pt offset = mouseOffset.point();
				const Pt point{MouseBaseCenter.x + offset.x, MouseBaseCenter.y + offset.y - 6.0f};
				spawnFloatingKeycap(label, point, nowSeconds(), true);
			}
		} else {
			if (button == 0) mousePressLeft.target = 0.0f;
			else if (button == 1) mousePressRight.target = 0.0f;
			else mousePressMiddle.target = 0.0f;
		}
	}

	void setDragging(bool dragging, float dragDx = 0.0f, float dragDy = 0.0f) {
		bool wasDragging = isScruffDragging_;
		isScruffDragging_ = dragging;
		if (dragging) {
			if (!wasDragging) {
				scruffHoldTime = 0.0f;
				scruffDropTimer = 0.0f;
				scruffDragAccumX_ = 0.0f;
				scruffDragAccumY_ = 0.0f;
				scruffShakeDuration = 0.0f;
				scruffShakeDir_ = { 0.0f, 0.0f };
				scruffShakeLastReversal_ = -100.0f;
			}
			scruffDragAccumX_ += dragDx;
			scruffDragAccumY_ += dragDy;
			setSleep(0,dogPoseActive);
			dizzyTimer_ = 0.0f;
			fastMouseDuration_ = 0.0f;
			clearScrollReading();
		} else {
			scruffDragDx_ = 0.0f;
			scruffDragDy_ = 0.0f;
			scruffDragAccumX_ = 0.0f;
			scruffDragAccumY_ = 0.0f;
			if (wasDragging) {
				scruffDropTimer = 0.16f;
				bodySquash.velocity -= 2.4f;
				headOffsetY.velocity += 78.0f;
			}
		}
	}

	void updateTailHover(const Pt* cp) {
		if (!cp || tailTyping.value >= 0.25f) return;
		float seatX = SeatAnchor.x + bodyShiftX.value;
		float seatY = SeatAnchor.y;
		float hunt = std::clamp(huntIntensity.value, 0.0f, 1.0f);
		float agility = std::clamp(tailAgility.value, 0.0f, 1.0f);
		float wag1 = std::sin(tailPhase) * (8.0f + hunt * 5.5f + agility * 4.0f);
		float wag2 = std::cos(tailPhase * 1.3f) * (6.0f + hunt * 4.5f + agility * 3.5f);
		float huntDrop = hunt * 14.0f;
		Pt flick = tailFlick.point();
		float curl = tailCurl.value;

		Pt root{seatX + 34.0f, seatY - 6.0f};
		Pt c1{seatX + 64.0f + flick.x * 0.25f, seatY + 2.0f + wag1 * 0.35f + huntDrop * 0.4f + flick.y * 0.22f + curl * 0.35f};
		Pt c2{seatX + 66.0f + wag2 * 0.4f + flick.x * 0.65f - curl * 0.45f, seatY - 26.0f + wag1 * 0.7f + huntDrop + flick.y * 0.60f - curl * 0.55f};
		Pt tip{seatX + 91.0f + wag2 * 0.5f + flick.x, seatY - 30.0f + wag1 * 0.85f + huntDrop + flick.y};

		float bestDist = 1e9f;
		Pt bestPt = tip;
		for (float t : {0.35f, 0.58f, 0.80f, 1.0f}) {
			float u = 1.0f - t;
			Pt pt{
				u*u*u*root.x + 3*u*u*t*c1.x + 3*u*t*t*c2.x + t*t*t*tip.x,
				u*u*u*root.y + 3*u*u*t*c1.y + 3*u*t*t*c2.y + t*t*t*tip.y
			};
			float d = std::hypot(pt.x - cp->x, pt.y - cp->y);
			if (d < bestDist) {
				bestDist = d;
				bestPt = pt;
			}
		}

		if (bestDist < 24.0f) {
			float ax = bestPt.x - cp->x;
			float ay = bestPt.y - cp->y;
			float len = std::hypot(ax, ay);
			if (len < 1.0f) { ax = 0.35f; ay = -0.94f; }
			else { ax /= len; ay /= len; }
			float tx = std::clamp(ax * 32.0f + (ax >= 0.0f ? 6.0f : -4.0f), -24.0f, 36.0f);
			float ty = std::clamp(ay * 40.0f + (ay < 0.0f ? -8.0f : 6.0f), -44.0f, 38.0f);
			tailFlick.setTarget({tx, ty});
			tailCurl.target = (ay >= 0.0f) ? -18.0f : 20.0f;
			if (tailFlickCooldown <= 0.0f) {
				tailFlick.x.velocity += ax * 240.0f;
				tailFlick.y.velocity += ay * 280.0f;
				tailCurl.velocity += (ay >= 0.0f) ? -150.0f : 170.0f;
				earTwitch.velocity += 1.4f;
				tailFlickCooldown = 0.16f;
			}
			tailFlickHold = 0.30f;
			tailAgility.target = 1.0f;
			sleepiness = std::max(0.0f, sleepiness - 0.15f);
		}
	}

	// A mixed body/head gesture needs real head travel of its own. Return
	// true once per session, even if the same stroke continues for minutes.
	bool registerPetStroke(Pt canvasPoint, float delta, bool isHead, const CatSettings& settings,
												 bool eligibleCat, float dogHeadX=206) {
		if (!settings.petInteraction) return false;
		bool firstHeadStroke = false;
		if (eligibleCat && isHead && headStrokeAccum_ <= 45.0f) {
			headStrokeAccum_ += delta;
			firstHeadStroke = headStrokeAccum_ > 45.0f;
		}
		double now = nowSeconds();
		lastPetTime_ = now;
		setSleep(0,settings.dog);

		float energy = settings.dog ? std::max(delta,0.f)/20 : std::min(delta / 26.0f, 0.35f);
		if (isHead) {
			if (settings.interactionMode) headTravel += delta;
			petHeadIntensity = std::min(1.0f, petHeadIntensity + energy + (settings.dog?0.f:.08f));
			petBodyIntensity = settings.dog ? std::max(0.f,petBodyIntensity-energy) : std::max(petBodyIntensity, petHeadIntensity * 0.6f);
		} else {
			petBodyIntensity = std::min(1.0f, petBodyIntensity + energy + (settings.dog?0.f:.07f));
			if(settings.dog)petHeadIntensity=std::max(0.f,petHeadIntensity-energy);
		}

		petStrokeAccum_ += delta;
		if (!isCurrentlyPetting_ && petStrokeAccum_ > 45.0f) {
			isCurrentlyPetting_ = true;
			if(totalPetSessions<std::numeric_limits<int>::max())++totalPetSessions;
		}

		float dx = (canvasPoint.x - (settings.dog?dogHeadX:SeatAnchor.x)) / 60.0f;
		headTilt.target = std::clamp(dx * 0.16f, -0.18f, 0.18f);
		if(!settings.dog)headOffsetY.velocity += 18.0f;
		return firstHeadStroke;
	}

	void step(float rawDt, const RECT& windowRect, InputEngine& engine, const CatSettings& settings,
			 bool douniTyping = false, bool douniSkin = false, bool isClassicBuiltIn = false,
			 bool beagleSkin = false, bool peeking = false, const Pt* peekPointer = nullptr, bool presentingNote = false) {
		float total=std::clamp(rawDt,0.f,.15f);
		dogPoseActive=settings.dog;
		if(engine.presentationSuppressed()&&!presentationMuted_){
			clearKeyPresentation();clearScrollReading();
		}
		presentationMuted_=engine.presentationSuppressed();
		engine.pollMouse(total);
		if(settings.dog&&!peeking){
			dogTyping.advance(nowSeconds());dogPulse=dogTyping.takeAverage(total);
		}
		for(auto& b:floatingKeycaps)if(!b.isMouseBadge&&b.age==0)b.firstStep=total;
		int steps=total>1.f/28?std::min(4,int(std::ceil(total*30))):1;
		for(int i=0;i<steps;++i)stepSingle(total/steps,windowRect,engine,settings,douniTyping,douniSkin,
			isClassicBuiltIn,beagleSkin,peeking,peekPointer,presentingNote);
	}
	void stepSingle(float dt,const RECT& windowRect,InputEngine& engine,const CatSettings& settings,
			bool douniTyping,bool douniSkin,bool isClassicBuiltIn,bool beagleSkin,
			bool peeking,const Pt* peekPointer,bool presentingNote){
		time += dt;

		double now = nowSeconds();
		updatePrivacy(settings.keyboardPrivacy);
		if (!settings.showMouseClickBubbles || privacy_ != KeyboardPrivacy::Off) {
			clearMouseBubbles();
		}
		std::unordered_set<PhysicalKey> displayKeys;
		std::vector<PhysicalKey> displayOrder;
		const bool isolated=engine.isolated();
		std::unordered_set<PhysicalKey> allowed;
		if(isolated)for(auto k:engine.activeKeys)if(engine.canPresent(k))allowed.insert(k);
		const auto& visible=isolated?allowed:engine.activeKeys;
		const bool masked = !peeking && privacy_ == KeyboardPrivacy::High;
		if (masked) {
			updateMaskedKeys(visible,settings.dog);
			for (auto key : engine.pressedOrder) {
				const auto it = maskedKeys_.find(key);
				if (it != maskedKeys_.end()) {
					displayKeys.insert(it->second);
					displayOrder.push_back(it->second);
				}
			}
		}
		if(!masked&&!peeking&&isolated)for(auto k:engine.pressedOrder){
			if(visible.count(k))displayOrder.push_back(k);
		}
		const auto& activeKeys = masked || peeking ? displayKeys : visible;
		const auto& physicalOrder = masked || peeking || isolated ? displayOrder : engine.pressedOrder;
		std::vector<PhysicalKey> catOrder;
		if(!settings.dog)for(auto k:physicalOrder)catOrder.push_back(catCell(k));
		const auto& orderedKeys=settings.dog?physicalOrder:catOrder;
		if (settings.dog) dogPressed.assign(orderedKeys.begin(), orderedKeys.end());
		else dogPressed.clear();

		if (now - lastPetTime_ > 0.28) {
			petHeadIntensity = std::max(0.0f, petHeadIntensity - dt * 1.4f);
			petBodyIntensity = std::max(0.0f, petBodyIntensity - dt * 1.2f);
			if (petHeadIntensity < 0.05f && petBodyIntensity < 0.05f) {
				isCurrentlyPetting_ = false;
				petStrokeAccum_ = headStrokeAccum_ = 0.0f;
			}
		} else if (petHeadIntensity > 0.55f || petBodyIntensity > 0.55f) {
			petSparkleCooldown_ -= dt;
			if (petSparkleCooldown_ <= 0.0f) {
				petSparkleCooldown_ = 0.42f;
				sparkles.push_back({
					{ SeatAnchor.x + randRange(-44.0f, 44.0f), (peeking ? 148.0f : 88.0f) + randRange(-14.0f, 18.0f) },
					{ randRange(-10.0f, 10.0f), -24.0f },
					0.0f, 0.9f, false
				});
			}
		}

		const bool held = engine.presentingButton(0) || engine.presentingButton(1) || engine.presentingButton(2) || settings.keepAwake;
		double lastAny = std::max({engine.lastKeyActivityTime, engine.lastMouseMoveTime, lastPetTime_,
			engine.lastMouseClickTime, engine.lastMouseWheelTime});
		if (held) lastAny = now;
		if(idleBaseline<0||now<idleBaseline||(settings.dog&&(held||isScruffDragging_||!engine.activeKeys.empty())))
			idleBaseline=now;
		lastAny=std::max(lastAny,idleBaseline);
		const bool alwaysHunt = !settings.dog && !peeking && !isMusicPlaying && !presentingNote && settings.alwaysHunt;
		double idleSec = !peeking && !isMusicPlaying && !alwaysHunt && lastAny > 0.0 ? (now - lastAny) : 0.0;
		if (!presentingNote && activeKeys.empty() && idleSec > settings.sleepSeconds() - 3.0 && !isYawning_ && !hasYawnedThisIdle_) {
			isYawning_ = true;
			hasYawnedThisIdle_ = true;
			yawnTimer_ = 0.0f;
		}
		if (presentingNote || !activeKeys.empty() || idleSec < 5.0) {
			// Wake through the same springs as real input, without resetting the idle clock.
			isYawning_ = false;
			hasYawnedThisIdle_ = presentingNote && idleSec > settings.sleepSeconds() - 3.0;
			yawnAmount = std::max(0.0f, yawnAmount - dt * 6.0f);
		} else if (isYawning_) {
			yawnTimer_ += dt;
			if (yawnTimer_ < 0.65f) {
				float u = yawnTimer_ / 0.65f;
				yawnAmount = u * u * (3.0f - 2.0f * u);
			} else if (yawnTimer_ < 1.55f) {
				yawnAmount = 1.0f;
			} else if (yawnTimer_ < 2.35f) {
				float u = (2.35f - yawnTimer_) / 0.80f;
				yawnAmount = u * u * (3.0f - 2.0f * u);
			} else {
				yawnAmount = 0.0f;
				isYawning_ = false;
			}
		} else {
			yawnAmount = std::max(0.0f, yawnAmount - dt * 4.0f);
		}
		if (!presentingNote && activeKeys.empty() && idleSec > settings.sleepSeconds()) {
			float targetSleep = std::min(1.0f, (float)((idleSec - settings.sleepSeconds()) / 35.0));
			sleepiness += (targetSleep - sleepiness) * dt * 1.5f;
			if (sleepiness > 0.8f) {
				sleepZCooldown_ -= dt;
				if (sleepZCooldown_ <= 0.0f) {
					sleepZCooldown_ = 2.6f;
					sparkles.push_back({ { SeatAnchor.x + 42.0f, 100.0f }, { 12.0f, -18.0f }, 0.0f, .9f, true });
				}
			}
		} else {
			setSleep(std::max(0.0f, sleepiness - dt * 5.0f),settings.dog);
		}

		float mouseSpeed = peeking ? 0.0f : std::hypot(engine.mouseVelocity.x, engine.mouseVelocity.y);
		if (settings.dog) {
			huntIntensity.target=dizzyIntensity.target=fastMouseDuration_=dizzyTimer_=0;
			scruffShakeDuration=scruffDizzyTimer_=scruffDizzyIntensity.target=0;
		} else if (alwaysHunt) {
			huntIntensity.target = 1.0f;
			fastMouseDuration_ = 0.0f;
			dizzyTimer_ = 0.0f;
		} else if (!isScruffDragging_ && dizzyTimer_ <= 0.0f && mouseSpeed > 1500.0f && petHeadIntensity < 0.25f && petBodyIntensity < 0.25f) {
			float boost = std::min(1.0f, (mouseSpeed - 1500.0f) / 1800.0f);
			huntIntensity.target = std::min(1.0f, huntIntensity.target + (0.40f + boost * 1.25f) * dt);
			sleepiness = 0.0f;
		} else {
			huntIntensity.target = std::max(0.0f, huntIntensity.target - dt * 1.15f);
		}
		huntIntensity.step(dt, 85.0f, 16.0f);
		float hunt = std::clamp(huntIntensity.value, 0.0f, 1.0f);

		if (!settings.dog && !alwaysHunt && !isScruffDragging_ && dizzyTimer_ <= 0.0f && hunt > 0.42f) {
			fastMouseDuration_ += dt;
			if (fastMouseDuration_ >= 10.0f) {
				dizzyTimer_ = 6.0f;
				fastMouseDuration_ = 0.0f;
				huntIntensity.target = 0.0f;
				sleepiness = 0.0f;
			}
		} else if (dizzyTimer_ <= 0.0f) {
			fastMouseDuration_ = std::max(0.0f, fastMouseDuration_ - dt * 1.5f);
		}
		if (dizzyTimer_ > 0.0f) {
			dizzyTimer_ = std::max(0.0f, dizzyTimer_ - dt);
			dizzyIntensity.target = 1.0f;
			dizzyPhase += dt * 7.5f;
		} else if (fastMouseDuration_ > 6.8f) {
			float pre = std::min(1.0f, (fastMouseDuration_ - 6.8f) / 3.2f);
			dizzyIntensity.target = pre * 0.48f;
			dizzyPhase += dt * 7.5f;
		} else {
			dizzyIntensity.target = 0.0f;
		}
		dizzyIntensity.step(dt, 75.0f, 14.0f);
		float dizzy = std::clamp(dizzyIntensity.value, 0.0f, 1.0f);

		if (!settings.dog && !settings.enableDragAnimation && isScruffDragging_) {
			isScruffDragging_ = false;
		}
		if(!settings.dog && isScruffDragging_ && dt>0){
			float length=std::hypot(scruffDragDx_,scruffDragDy_);
			float speed=length/std::max(dt,1.f/120.f);
			if(speed>420 && length>3.5f){
				Pt dir{scruffDragDx_/length,scruffDragDy_/length};
				if(dir.x*scruffShakeDir_.x+dir.y*scruffShakeDir_.y<-.25f)scruffShakeLastReversal_=time;
				scruffShakeDir_=dir;
			}
			if(speed>650 && time-scruffShakeLastReversal_<.65f)scruffShakeDuration+=dt;
			else scruffShakeDuration=std::max(0.f,scruffShakeDuration-.45f*dt);
			if(scruffShakeDuration+1e-6f>=1.2f){scruffDizzyTimer_=2.5f;scruffShakeDuration=.96f;}
		}
		if (isScruffDragging_) {
			scruffHoldTime += dt;
			scruffDropTimer = 0.0f;
			float frameScale = (1.0f / 60.0f) / std::max(dt, 1.0f / 120.0f);
			float instDx = scruffDragAccumX_ * frameScale;
			float instDy = scruffDragAccumY_ * frameScale;
			scruffDragAccumX_ = 0.0f;
			scruffDragAccumY_ = 0.0f;
			scruffDragDx_ = scruffDragDx_ * 0.52f + instDx * 0.85f;
			scruffDragDy_ = scruffDragDy_ * 0.52f + instDy * 0.85f;

		} else {
			scruffDropTimer = std::max(0.0f, scruffDropTimer - dt);
			if (scruffDrag.value < 0.02f) scruffHoldTime = 0.0f;
			scruffDragDx_ *= 0.80f;
			scruffDragDy_ *= 0.80f;
			scruffShakeDuration = 0.0f;
		}
		if (scruffDizzyTimer_ > 0.0f) {
			scruffDizzyTimer_ = std::max(0.0f, scruffDizzyTimer_ - dt);
			scruffDizzyIntensity.target = 1.0f;
			if (dizzyTimer_ <= 0.0f && fastMouseDuration_ <= 6.8f) dizzyPhase += dt * 7.5f;
		} else {
			scruffDizzyIntensity.target = 0.0f;
		}
		scruffDizzyIntensity.step(dt, 75.0f, 14.0f);
		scruffDrag.target = isScruffDragging_ ? 1.0f : 0.0f;
		scruffSwing.target = isScruffDragging_ ? 0.92f * std::tanh(scruffDragDx_ / 18.0f) : 0.0f;
		scruffSwingY.target = isScruffDragging_ ? 0.78f * std::tanh(-scruffDragDy_ / 18.0f) : 0.0f;
		scruffTailSwing.target = isScruffDragging_ ? 1.22f * std::tanh(scruffDragDx_ / 16.0f) : 0.0f;
		scruffDrag.step(dt, 190.0f, 17.0f);
		scruffSwing.step(dt, 92.0f, 7.4f);
		scruffSwingY.step(dt, 108.0f, 8.4f);
		scruffTailSwing.step(dt, 58.0f, 5.2f);
		float scruff = std::clamp(scruffDrag.value, 0.0f, 1.0f);

		lieIntensity.target = (!isScruffDragging_ && dizzyTimer_ <= 0.0f && sleepiness > 0.65f)
			? std::min(1.0f, (sleepiness - 0.65f) / 0.30f) : 0.0f;
		if (peeking) lieIntensity = Spring1D{1.0f};
		else lieIntensity.step(dt, 55.0f, 14.0f);
		float lie = std::clamp(lieIntensity.value, 0.0f, 1.0f);
		float classicSleepBlend = isClassicBuiltIn ? lie * lie * (3.0f - 2.0f * lie) : 0.0f;

		float kpmVal = peeking ? 0.0f : (float)engine.currentKPM();
		if (!settings.enableAnger || isScruffDragging_ || dizzyTimer_ > 0.0f) {
			fastTypeAccum_ = 0.0f;
			angerBurstTimer_ = 0.0f;
			angerCooldown_ = std::max(0.0f, angerCooldown_ - dt);
			angerIntensity.target = 0.0f;
		} else if (angerBurstTimer_ > 0.0f) {
			float sootheMul = (petHeadIntensity > 0.25f || petBodyIntensity > 0.25f || kpmVal < 80.0f) ? 2.6f : 1.0f;
			angerBurstTimer_ = std::max(0.0f, angerBurstTimer_ - dt * sootheMul);
			angerIntensity.target = std::min(1.0f, angerBurstTimer_ / 0.7f);
		} else {
			if (angerCooldown_ > 0.0f) {
				angerCooldown_ = std::max(0.0f, angerCooldown_ - dt);
				fastTypeAccum_ = std::max(0.0f, fastTypeAccum_ - dt * 1.2f);
			} else if (kpmVal >= 260.0f) {
				float speedFactor = std::min(1.8f, 0.75f + (kpmVal - 260.0f) / 220.0f);
				fastTypeAccum_ += dt * speedFactor;
				if (fastTypeAccum_ >= 3.2f) {
					angerBurstTimer_ = 4.2f;
					angerCooldown_ = 28.0f + (float)(((int)(time * 13.0f)) % 9) - 4.0f;
					fastTypeAccum_ = 0.0f;
				}
			} else {
				fastTypeAccum_ = std::max(0.0f, fastTypeAccum_ - dt * 0.9f);
			}
			angerIntensity.target = 0.0f;
		}
		if (isMeetingOvertime) angerIntensity.target = 1.0f;
		angerIntensity.step(dt, 70.0f, 14.0f);
		float anger = std::clamp(angerIntensity.value, 0.0f, 1.0f);

		constexpr double tapHoldWindow = 0.14;
		if (peeking || isScruffDragging_ || dizzy > 0.20f) {
			clearScrollReading();
		} else {
			scrollPawCooldown_ = std::max(0.0f, scrollPawCooldown_ - dt);
			scrollPawFlick_ *= std::max(0.0f, 1.0f - dt * 11.0f);
			if (std::fabs(scrollPawFlick_) < 0.02f) scrollPawFlick_ = 0.0f;
			if (scrollReadHold_ > 0.0f) {
				const float decayMul = (!activeKeys.empty() || mouseSpeed > 320.0f) ? 3.2f : 1.0f;
				scrollReadHold_ = std::max(0.0f, scrollReadHold_ - dt * decayMul);
				const float holdEnv = std::clamp(scrollReadHold_ / 0.28f, 0.0f, 1.0f);
				scrollEyeOffsetY.target = scrollDirection_ * (0.36f + 0.18f * scrollIntensity_) * holdEnv;
				scrollHeadPitchOffset.target = scrollDirection_ * (0.07f + 0.05f * scrollIntensity_) * holdEnv;
				scrollIntensity_ = std::max(0.25f, scrollIntensity_ - dt * 0.45f);
			} else {
				scrollEyeOffsetY.target = 0.0f;
				scrollHeadPitchOffset.target = 0.0f;
				scrollIntensity_ = std::max(0.0f, scrollIntensity_ - dt * 2.0f);
				scrollDeltaAccum_ *= std::max(0.0f, 1.0f - dt * 6.0f);
			}
			scrollEyeOffsetY.step(dt, 250.0f, 22.0f);
			scrollHeadPitchOffset.step(dt, 48.0f, 14.5f);
		}
		bool scrollRecent = !peeking && (now - lastScrollTime_ < 1.8);
		bool mouseRecent = (engine.lastMouseMoveTime>0 && now - engine.lastMouseMoveTime < 2.2) || scrollRecent || engine.presentingButton(0) || engine.presentingButton(1) || engine.presentingButton(2);
		bool mouseActivelyUsed = (engine.lastMouseMoveTime>0 && now - engine.lastMouseMoveTime < 0.75) || scrollRecent || engine.presentingButton(0) || engine.presentingButton(1) || engine.presentingButton(2);

		bool reserveMouse=!settings.dog&&!douniSkin&&!beagleSkin&&
			(engine.presentingButton(0)||engine.presentingButton(1)||engine.presentingButton(2));
		std::vector<PhysicalKey> leftCands, rightCands;
		for (PhysicalKey k : orderedKeys) {
			if (prefersViewerLeftPaw(k)&&!reserveMouse) leftCands.push_back(k);
			else rightCands.push_back(k);
		}

		PhysicalKey leftKey = leftCands.empty() ? PhysicalKey::None : leftCands.back();
		PhysicalKey rightKey = rightCands.empty() ? PhysicalKey::None : rightCands.back();
		PhysicalKey footKey = PhysicalKey::None;

		if (leftKey == PhysicalKey::None && rightCands.size() >= 2 && !mouseActivelyUsed) {
			auto sorted = rightCands;
			std::sort(sorted.begin(), sorted.end(), [](PhysicalKey a, PhysicalKey b) {
				return KeyboardLayout::canvasPointForKey(a).x < KeyboardLayout::canvasPointForKey(b).x;
			});
			leftKey = sorted.front();
			rightKey = sorted.back();
		} else if (rightKey == PhysicalKey::None && leftCands.size() >= 2) {
			auto sorted = leftCands;
			std::sort(sorted.begin(), sorted.end(), [](PhysicalKey a, PhysicalKey b) {
				return KeyboardLayout::canvasPointForKey(a).x < KeyboardLayout::canvasPointForKey(b).x;
			});
			leftKey = sorted.front();
			rightKey = sorted.back();
		}

		if (!settings.dog && settings.footEasterEgg) {
			if (orderedKeys.size() >= 3) {
				for (PhysicalKey k : orderedKeys) {
					if (k != leftKey && k != rightKey) { footKey = k; break; }
				}
			} else if (mouseActivelyUsed && leftKey == PhysicalKey::None && rightCands.size() >= 2) {
				for (PhysicalKey k : rightCands) {
					if (k != rightKey) { footKey = k; break; }
				}
			}
		}

		if (recentLeftKey_ != PhysicalKey::None && now - recentLeftTime_ >= tapHoldWindow) {
			recentLeftKey_ = PhysicalKey::None;
		}
		if (recentRightKey_ != PhysicalKey::None && now - recentRightTime_ >= tapHoldWindow) {
			recentRightKey_ = PhysicalKey::None;
		}
		if (!reserveMouse && leftKey == PhysicalKey::None && recentLeftKey_ != PhysicalKey::None) {
			leftKey = recentLeftKey_;
		}
		if (rightKey == PhysicalKey::None && recentRightKey_ != PhysicalKey::None) {
			if(leftKey!=recentRightKey_)rightKey = recentRightKey_;
			else recentRightKey_=PhysicalKey::None;
		}

		bool hasRot = std::fabs(settings.rotationDeg) > 0.05f;
		float rotRad = hasRot ? (settings.rotationDeg * 3.14159265f / 180.0f) : 0.0f;
		float flipSign = settings.flipHorizontal ? -1.0f : 1.0f;
		float rotVelDx = hasRot ? (engine.mouseVelocity.x * std::cos(-rotRad) - engine.mouseVelocity.y * std::sin(-rotRad)) : engine.mouseVelocity.x;
		float rotVelDy = hasRot ? (engine.mouseVelocity.x * std::sin(-rotRad) + engine.mouseVelocity.y * std::cos(-rotRad)) : engine.mouseVelocity.y;
		mouseOffset.setTarget({
			std::clamp(rotVelDx * 0.0045f * flipSign, -5.5f, 5.5f),
			std::clamp(rotVelDy * 0.0045f, -4.5f, 4.5f)
		});
		mouseOffset.step(dt, 120.0f, 16.0f);
		mousePressLeft.step(dt, 400.0f, 24.0f);
		mousePressRight.step(dt, 400.0f, 24.0f);
		mousePressMiddle.target=engine.presentingButton(2)?1.f:0.f;
		mousePressMiddle.step(dt, 400.0f, 24.0f);

		Pt liveMouse = { MouseBaseCenter.x + mouseOffset.point().x, MouseBaseCenter.y + mouseOffset.point().y };

		if (douniTyping) {
			douniSlapTimer = std::max(0.0f, douniSlapTimer - dt);
			bool leftHeldNow = false;
			bool rightHeldNow = false;
			for (PhysicalKey k : activeKeys) {
				if (prefersViewerLeftPaw(k)) leftHeldNow = true;
				else rightHeldNow = true;
			}
			if (douniSlapTimer <= 0.08f) {
				if (!leftHeldNow) {
					douniLeftRaise.target = 0.0f;
				} else if (douniLeftRaise.target > 0.2f) {
					douniLeftRaise.target = -0.85f;
				}
				if (!rightHeldNow) {
					douniRightRaise.target = 0.0f;
				} else if (douniRightRaise.target > 0.2f) {
					douniRightRaise.target = -0.85f;
				}
			}
			douniLeftRaise.step(dt, 680.0f, 25.0f);
			douniRightRaise.step(dt, 680.0f, 25.0f);
			douniLeftKeyTarget.step(dt, 820.0f, 28.0f);
			douniRightKeyTarget.step(dt, 820.0f, 28.0f);
			kbImpactY.target = 0.0f;
			kbImpactTilt.target = 0.0f;
			kbImpactY.step(dt, 560.0f, 16.0f);
			kbImpactTilt.step(dt, 500.0f, 14.0f);
			kbSparkTimer = std::max(0.0f, kbSparkTimer - dt);
		} else {
			douniSlapTimer = 0.0f;
			douniLeftRaise.target = 0.0f;
			douniRightRaise.target = 0.0f;
			kbImpactY.value = 0.0f;
			kbImpactTilt.value = 0.0f;
			kbSparkTimer = 0.0f;
		}
		if (douniSkin || beagleSkin) {
			bool comfortable = beagleSkin
				? (!isScruffDragging_ && scruff < 0.08f && (lie > 0.45f || sleepiness > 0.48f))
				: (!isScruffDragging_ && scruff < 0.08f && dizzy < 0.15f && hunt < 0.22f
					&& (petHeadIntensity > 0.30f || isCurrentlyPetting_ || petBodyIntensity > 0.35f || sleepiness > 0.48f));
			bool wantsLoaf = comfortable && !isMeetingOvertime;
			douniLoafBlend.target = (!beagleSkin && wantsLoaf) ? 1.0f : 0.0f;
			douniLoafBlend.step(dt, 52.0f, 13.5f);
			bool typingNow = (douniSlapTimer > 0.04f || !activeKeys.empty());
			bool wantsMouse = !isScruffDragging_ && !wantsLoaf && !typingNow && mouseActivelyUsed;
			douniMouseBlend.target = wantsMouse ? 1.0f : 0.0f;
			douniMouseBlend.step(dt, wantsMouse ? 280.0f : 460.0f, wantsMouse ? 22.0f : 28.0f);
		} else {
			douniLoafBlend.value = 0.0f; douniLoafBlend.target = 0.0f;
			douniMouseBlend.value = 0.0f; douniMouseBlend.target = 0.0f;
		}
		if (peeking) douniLoafBlend = Spring1D{1.0f};
		bool douniActive = douniTyping && (douniSlapTimer > 0.01f || !activeKeys.empty()) && scruff <= 0.25f && dizzy <= 0.35f && lie <= 0.45f;

		if (scruff > 0.24f) {
			float scruffS = scruff * scruff * (3.0f - 2.0f * scruff);
			float liftSeatY = SeatAnchor.y - scruffS * 44.0f;
			float lSway = scruffSwing.value * 24.0f + std::sin(time * 7.6f) * 3.0f;
			float lBob  = std::cos(time * 7.6f) * 2.2f;
			float rSway = scruffSwing.value * 24.0f + std::sin(time * 7.6f + 2.1f) * 3.0f;
			float rBob  = std::cos(time * 7.6f + 2.1f) * 2.2f;
			leftPaw.setTarget({ SeatAnchor.x + bodyShiftX.value - 20.0f + lSway, liftSeatY + 24.0f + lBob });
			rightPaw.setTarget({ SeatAnchor.x + bodyShiftX.value + 16.0f + rSway, liftSeatY + 24.0f + rBob });
			hindFoot.setTarget(HindFootRest);
			hindFootActive.target = 0.0f;
			leftPawTyping = true;
			rightPawTyping = true;
			leftPawOnMouse = false;
		} else if (dizzy > 0.35f) {
			leftPaw.setTarget(LeftPawRest);
			rightPaw.setTarget(RightPawRest);
			hindFoot.setTarget(HindFootRest);
			hindFootActive.target = 0.0f;
			leftPawTyping = false;
			rightPawTyping = false;
			leftPawOnMouse = false;
		} else if (lie > 0.45f) {
			leftPaw.setTarget(LeftPawRest);
			rightPaw.setTarget(RightPawRest);
			hindFoot.setTarget(HindFootRest);
			hindFootActive.target = 0.0f;
			leftPawTyping = false;
			rightPawTyping = false;
			leftPawOnMouse = false;
		} else {
			if (douniActive) {
				float raise = std::clamp(douniLeftRaise.value, 0.0f, 1.18f);
				float sx = SeatAnchor.x + bodyShiftX.value;
				Pt downPt = (leftKey != PhysicalKey::None) ? KeyboardLayout::canvasPointForKey(leftKey) : Pt{ sx - 44.0f, 246.0f };
				Pt highPt = { sx - 84.0f, 156.0f }; // High windup beside left cheek (Video 2!)
				leftPaw.setTarget({ downPt.x + (highPt.x - downPt.x) * raise, downPt.y + (highPt.y - downPt.y) * raise });
				leftPawTyping = true;
				leftPawOnMouse = false;
			} else if (leftKey != PhysicalKey::None) {
				leftPaw.setTarget(KeyboardLayout::canvasPointForKey(leftKey));
				leftPawTyping = true;
				leftPawOnMouse = false;
			} else if (mouseRecent && sleepiness < 0.3f) {
				leftPaw.setTarget({ liveMouse.x + 2.0f, liveMouse.y - 3.0f + scrollPawFlick_ });
				leftPawTyping = false;
				leftPawOnMouse = true;
			} else {
				leftPaw.setTarget(LeftPawRest);
				leftPawTyping = false;
				leftPawOnMouse = false;
			}

			if (douniActive) {
				float raise = std::clamp(douniRightRaise.value, 0.0f, 1.18f);
				float sx = SeatAnchor.x + bodyShiftX.value;
				Pt downPt = (rightKey != PhysicalKey::None) ? KeyboardLayout::canvasPointForKey(rightKey) : Pt{ sx + 22.0f, 246.0f };
				Pt highPt = { sx - 8.0f, 158.0f }; // High windup curled right across the cheek/face (Video 2!)
				rightPaw.setTarget({ downPt.x + (highPt.x - downPt.x) * raise, downPt.y + (highPt.y - downPt.y) * raise });
				rightPawTyping = true;
			} else if (rightKey != PhysicalKey::None) {
				rightPaw.setTarget(KeyboardLayout::canvasPointForKey(rightKey));
				rightPawTyping = true;
			} else {
				rightPaw.setTarget(RightPawRest);
				rightPawTyping = false;
			}

			if (footKey != PhysicalKey::None) {
				hindFoot.setTarget(KeyboardLayout::canvasPointForKey(footKey));
				hindFootActive.target = 1.0f;
			} else {
				hindFoot.setTarget(HindFootRest);
				hindFootActive.target = 0.0f;
			}
		}

		bool tailOnlyTrigger = !settings.footEasterEgg && (orderedKeys.size() >= 3 || (mouseActivelyUsed && leftKey == PhysicalKey::None && orderedKeys.size() >= 2 && rightKey != PhysicalKey::None));
		bool tailActiveNow = !settings.dog && settings.tailEasterEgg && (activeKeys.size() >= 4 || tailOnlyTrigger);
		tailTyping.target = tailActiveNow ? 1.0f : 0.0f;
		tailTyping.step(dt, 180.0f, 24.0f);
		if (settings.keyboardMarquee) {
			marqueeBoost.target = std::clamp(((float)activeKeys.size() - 2.0f) / 5.0f, 0.0f, 1.0f);
			marqueeBoost.step(dt, 90.0f, 20.0f);
			marqueePhase = std::fmod(marqueePhase + dt * (0.42f + 0.40f * marqueeBoost.value), 1.0f);
			effectiveMarqueeMode = settings.marqueeMode;
			if (settings.marqueeMode == KeyboardMarqueeMode::All) {
				constexpr float rotationPeriod = 10.0f;
				marqueeRotationElapsed += dt;
				if (marqueeRotationElapsed >= rotationPeriod) {
					marqueeRotationElapsed -= rotationPeriod;
					marqueeRotationIndex = (marqueeRotationIndex + 1) % 3;
				}
				effectiveMarqueeMode = static_cast<KeyboardMarqueeMode>(marqueeRotationIndex);
			}
		}
		PhysicalKey tailKey = PhysicalKey::None;
		if (tailTyping.target > 0.0f) {
			for (PhysicalKey k : orderedKeys) {
				if (k != leftKey && k != rightKey && k != footKey) { tailKey = k; break; }
			}
		}
		Pt tip = tailKey != PhysicalKey::None ? KeyboardLayout::canvasPointForKey(tailKey) : Pt{275.0f, 196.0f};
		tip.y -= tailTyping.target * (1.0f + std::sin(time * 18.0f)) * 3.0f;
		tailTip.setTarget(tip);
		tailTip.step(dt, 280.0f, 26.0f);

		tailFlickHold = std::max(0.0f, tailFlickHold - dt);
		tailFlickCooldown = std::max(0.0f, tailFlickCooldown - dt);
		if (tailFlickHold <= 0.0f) {
			tailFlick.setTarget({0.0f, 0.0f});
			tailCurl.target = 0.0f;
			tailAgility.target = 0.0f;
		}
		tailFlick.step(dt, 150.0f, 12.0f);
		tailCurl.step(dt, 135.0f, 10.5f);
		tailAgility.step(dt, 40.0f, 10.0f);

		leftPaw.step(dt, 360.0f, 24.0f);
		rightPaw.step(dt, 360.0f, 24.0f);
		hindFoot.step(dt, 320.0f, 22.0f);
		hindFootActive.step(dt, 260.0f, 22.0f);

		float targetShiftX = 0.0f, targetBodyTilt = 0.0f;
		if (leftPawOnMouse && !rightPawTyping) {
			targetShiftX = -10.0f;
			targetBodyTilt = -0.075f;
		} else if (leftPawOnMouse && rightPawTyping) {
			targetShiftX = -3.0f;
			targetBodyTilt = (rightPaw.point().x - 196.0f) * 0.0008f;
		} else if (leftPawTyping || rightPawTyping) {
			float avgX = ((leftPawTyping ? leftPaw.point().x : 184.0f) + (rightPawTyping ? rightPaw.point().x : 184.0f)) * 0.5f;
			targetShiftX = (avgX - 184.0f) * 0.14f;
			targetBodyTilt = (avgX - 184.0f) * 0.0011f;
		}
		bodyShiftX.target = std::clamp(targetShiftX, -16.0f, 16.0f);
		bodyTilt.target = std::clamp(targetBodyTilt, -0.12f, 0.12f) + scruffSwing.value * scruff;
		bodySquash.target = 1.0f - hunt * 0.11f + scruff * 0.16f;
		headOffsetY.target = ((leftPawTyping || rightPawTyping) ? 3.5f : (sleepiness * 5.0f * (1.0f - classicSleepBlend) + hunt * 10.5f))
			- scruff * 10.0f;
		earFold.target = std::max(petHeadIntensity * 0.7f, petBodyIntensity * 0.45f) + sleepiness * 0.25f * (1.0f - 0.45f * classicSleepBlend) - hunt * 0.18f
			+ scruff * 0.35f + anger * 0.45f + dizzy * 0.35f;
		earTwitch.target = 0.0f;

		bodyShiftX.step(dt, 140.0f, 18.0f);
		bodyTilt.step(dt, 140.0f, 18.0f);
		bodySquash.step(dt, 280.0f, 18.0f);
		headOffsetY.step(dt, 180.0f, 19.0f);
		earFold.step(dt, 120.0f, 16.0f);
		earTwitch.step(dt, 320.0f, 16.0f);

		bool typingRecently = !peeking && (!activeKeys.empty() || (engine.lastKeyActivityTime>0 && now - engine.lastKeyActivityTime < 0.65));
		bool mouseMovedRecently = (engine.lastMouseMoveTime>0 && now - engine.lastMouseMoveTime < 1.2);
		Pt eyeOrigin = { SeatAnchor.x + bodyShiftX.value, 124.0f + headOffsetY.value };

		float winW = std::max(1.0f, (float)(windowRect.right - windowRect.left));
		float winScale = std::max(0.2f, winW / CanvasWidth);
		float headCanvasX = settings.flipHorizontal ? (CanvasWidth - eyeOrigin.x) : eyeOrigin.x;
		float headCanvasY = eyeOrigin.y;
		if (hasRot) {
			float fitScale = 1.0f - std::fabs(std::sin(rotRad)) * 0.14f;
			float dx = headCanvasX - CanvasWidth * 0.5f;
			float dy = headCanvasY - CanvasHeight * 0.5f;
			headCanvasX = CanvasWidth * 0.5f + (dx * std::cos(rotRad) - dy * std::sin(rotRad)) * fitScale;
			headCanvasY = CanvasHeight * 0.5f + (dx * std::sin(rotRad) + dy * std::cos(rotRad)) * fitScale;
		}
		float headScreenX = (float)windowRect.left + headCanvasX * winScale;
		float headScreenY = (float)windowRect.top  + headCanvasY * winScale;

		float rawWorldDx = (float)engine.lastCursorPos.x - headScreenX;
		float rawWorldDy = (float)engine.lastCursorPos.y - headScreenY;
		float localWorldDx = hasRot ? (rawWorldDx * std::cos(-rotRad) - rawWorldDy * std::sin(-rotRad)) : rawWorldDx;
		float localWorldDy = hasRot ? (rawWorldDx * std::sin(-rotRad) + rawWorldDy * std::cos(-rotRad)) : rawWorldDy;
		float curDx = (localWorldDx / 290.0f) * flipSign;
		float curDy = localWorldDy / 260.0f;
		if (peeking) {
			const float peekHeadX = (douniSkin || beagleSkin) ? 180.0f : eyeOrigin.x;
			const float peekHeadY = (douniSkin || beagleSkin) ? 186.0f : eyeOrigin.y;
			const float peekToScreenPx = 0.72f * std::max(0.5f, winW / 130.0f);
			curDx = peekPointer ? ((peekPointer->x - peekHeadX) * peekToScreenPx) / 290.0f : 0.0f;
			curDy = peekPointer ? ((peekPointer->y - peekHeadY) * peekToScreenPx) / 260.0f : 0.0f;
		}
		float curMag = std::hypot(curDx, curDy);
		float clampedCur = std::min(1.0f, curMag);
		float cursorNX = curMag > 0.001f ? (curDx / curMag) * clampedCur : 0.0f;
		float cursorNY = curMag > 0.001f ? (curDy / curMag) * clampedCur : 0.0f;

		float lookX = cursorNX, lookY = cursorNY;
		if (typingRecently && !mouseMovedRecently && hasLastTypedPoint_) {
			lookX = std::clamp((lastTypedPoint_.x - eyeOrigin.x) / 95.0f, -0.85f, 0.85f);
			lookY = std::clamp((lastTypedPoint_.y - eyeOrigin.y) / 125.0f, -0.3f, 0.92f);
		} else if (typingRecently && mouseMovedRecently && hasLastTypedPoint_) {
			float kdx = std::clamp((lastTypedPoint_.x - eyeOrigin.x) / 95.0f, -0.85f, 0.85f);
			lookX = cursorNX * 0.72f + kdx * 0.28f;
			lookY = cursorNY * 0.72f + 0.25f;
		}

		float wantMusic = (isMusicPlaying && settings.autoHeadphonesOnMusic) ? 1.0f : 0.0f;
		float musicRate = wantMusic > musicIntensity ? 3.2f : 2.0f;
		musicIntensity += (wantMusic - musicIntensity) * std::min(1.0f, dt * musicRate);
		if (musicIntensity < 0.002f && wantMusic == 0.0f) musicIntensity = 0.0f;
		if (musicIntensity > 0.005f) {
			musicPhase += dt * 5.86f;
			if (musicPhase > 6283.18f) musicPhase -= 6283.18f;
		}

		float scanWeight = 0.0f;
		if (!peeking && isScrollReadingActive()) {
			lookX = cursorNX;
			lookY = cursorNY;
			const POINT head = {std::lround(headScreenX), std::lround(headScreenY)};
			if (MonitorFromPoint(head, MONITOR_DEFAULTTONEAREST) ==
					MonitorFromPoint(engine.lastCursorPos, MONITOR_DEFAULTTONEAREST)) {
				scanWeight = std::max(0.0f, 1.0f - 2.0f * std::fabs(cursorNY));
			}
		}
		const float headLookY = std::clamp(lookY + scrollHeadPitchOffset.value * scanWeight, -1.0f, 1.0f);
		const float eyeLookY = std::clamp(lookY + scrollEyeOffsetY.value * 0.45f * scanWeight, -0.95f, 0.95f);

		if (sleepiness > 0.45f) {
			headYaw.target = 0.0f;
			headPitch.target = 0.45f * sleepiness * (1.0f - 0.35f * classicSleepBlend);
		} else {
			headYaw.target = std::clamp(lookX, -1.0f, 1.0f);
			headPitch.target = headLookY;
		}
		float headStiff = 88.0f + hunt * 75.0f;
		float headDamp  = 14.5f + hunt * 4.5f;
		headYaw.step(dt, headStiff, headDamp);
		headPitch.step(dt, headStiff, headDamp);

		if (now - lastPetTime_ > 0.28) {
			headTilt.target = bodyTilt.target * 0.45f + headYaw.value * (0.11f + hunt * 0.05f) - headYaw.value * headPitch.value * 0.04f + lie * 0.12f * (1.0f - 0.5f * classicSleepBlend);
		}
		headTilt.step(dt, 130.0f, 16.0f);

		stepNeckPendulum(dt, hunt);

		eyeGaze.setTarget({ lookX * 0.88f, eyeLookY * 0.85f });
		eyeGaze.step(dt, 210.0f + hunt * 80.0f, 21.0f);

		if (hindFootActive.value > 0.3f) {
			pupilScale.target = 1.24f;
		} else if (now - engine.lastKeyActivityTime > 0.45 && now - engine.lastMouseClickTime > 0.45) {
			pupilScale.target = 1.0f;
		}
		pupilScale.step(dt, 150.0f, 18.0f);

		if (isBlinking_) {
			blinkTimer_ += dt;
			constexpr float blinkDur = 0.14f;
			if (blinkTimer_ >= blinkDur) {
				isBlinking_ = false;
				blinkProgress_ = 0.0f;
				nextBlinkTime_ = time + randRange(2.6f, 5.6f);
			} else {
				blinkProgress_ = std::sin((blinkTimer_ / blinkDur) * 3.14159265f);
			}
		} else if (time >= nextBlinkTime_ && sleepiness < 0.5f && petHeadIntensity < 0.3f && hunt < 0.35f) {
			isBlinking_ = true;
			blinkTimer_ = 0.0f;
		}

		float kpmBoost = peeking ? 0.0f : std::min(2.4f, (float)engine.currentKPM() / 160.0f);
		float petBoost = std::max(petHeadIntensity, petBodyIntensity) * 1.4f;
		float agilityBoost = std::clamp(tailAgility.value, 0.0f, 1.0f) * 3.2f;
		float tailSpeed = 1.85f + kpmBoost + petBoost + hunt * 2.8f + anger * 3.5f + agilityBoost - sleepiness * 1.1f;
		tailPhase += dt * tailSpeed;

		std::unordered_set<PhysicalKey> visualActive;
		for (PhysicalKey k : activeKeys)visualActive.insert(settings.dog?k:catCell(k));
		if(!settings.dog&&(douniSkin||beagleSkin)){
			visualActive.erase(PhysicalKey::Unmarked);keyGlow.erase(PhysicalKey::Unmarked);
		}
		for (auto it = keyGlow.begin(); it != keyGlow.end(); ) {
			if (visualActive.count(it->first)) {
				it->second = 1.0f;
				++it;
			} else {
				it->second -= dt * 4.5f;
				if (it->second <= 0.01f) it = keyGlow.erase(it);
				else ++it;
			}
		}
		for (PhysicalKey vk : visualActive) keyGlow[vk] = 1.0f;

		for (int i = (int)floatingKeycaps.size() - 1; i >= 0; --i) {
			auto& b = floatingKeycaps[i];
			b.age += dt;
			auto& points=b.isMouseBadge?b.position:b.spread;
			points.x += b.velocity.x * dt;
			points.y += b.velocity.y * dt;
			b.velocity.x *= (1.0f - dt * 2.4f);
			b.velocity.y *= (1.0f - dt * 1.6f);
			if (b.age >= b.lifetime) floatingKeycaps.erase(floatingKeycaps.begin() + i);
		}

		for (int i = (int)sparkles.size() - 1; i >= 0; --i) {
			auto& sp = sparkles[i];
			sp.age += dt;
			sp.position.x += sp.velocity.x * dt;
			sp.position.y += sp.velocity.y * dt;
			if (sp.age >= sp.lifetime) sparkles.erase(sparkles.begin() + i);
		}
	}

private:
	KeyboardPrivacy privacy_ = KeyboardPrivacy::Off;
	bool privateDogDeck_=false,presentationMuted_=false;
	std::unordered_set<PhysicalKey> sourceKeys_;
	std::unordered_map<PhysicalKey, PhysicalKey> maskedKeys_;

	void updatePrivacy(KeyboardPrivacy privacy) {
		if (privacy == privacy_) return;
		const bool changesMapping = privacy == KeyboardPrivacy::High || privacy_ == KeyboardPrivacy::High;
		privacy_ = privacy;
		if (changesMapping) clearKeyPresentation();
		else if (privacy != KeyboardPrivacy::Off) floatingKeycaps.clear();
	}

	void updateMaskedKeys(const std::unordered_set<PhysicalKey>& held,bool dog) {
		if (held == sourceKeys_ && dog==privateDogDeck_) return;
		if(dog!=privateDogDeck_)clearKeyPresentation();
		privateDogDeck_=dog;sourceKeys_ = held;
		std::unordered_set<PhysicalKey> blocked;
		for (auto key : held) {
			blocked.insert(key);
			keyGlow.erase(key);
			const auto shown = visualKeyOf(key);
			blocked.insert(shown);
			keyGlow.erase(shown);
		}
		// The comic deck merges several physical keys into one painted cell.
		auto comic=[](PhysicalKey k){
			auto q=KeyboardLayout::v2KeyCellInfo(k);
			return q.row*8+q.col;
		};
		std::unordered_set<int> cells;
		for(auto k:held)cells.insert(comic(k));
		for(auto& cap:KeyboardLayout::keycaps()){
			if(!cells.count(comic(cap.key)))continue;
			blocked.insert(cap.key);
			keyGlow.erase(cap.key);
		}
		if (blocked.count(recentLeftKey_)) recentLeftKey_ = PhysicalKey::None;
		if (blocked.count(recentRightKey_)) recentRightKey_ = PhysicalKey::None;
		if(blocked.count(kbSparkKey)){kbSparkKey=PhysicalKey::None;kbSparkTimer=0;}
		if(hasLastTypedPoint_)for(auto k:blocked){
			auto v=KeyboardLayout::canvasPointForKey(k);
			if(v.x==lastTypedPoint_.x&&v.y==lastTypedPoint_.y){hasLastTypedPoint_=false;break;}
		}

		std::unordered_set<PhysicalKey> reserved = blocked;
		for (auto it = maskedKeys_.begin(); it != maskedKeys_.end();) {
			if (!held.count(it->first) || blocked.count(it->second)) {
				it = maskedKeys_.erase(it);
			} else {
				reserved.insert(it->second);
				++it;
			}
		}

		std::vector<PhysicalKey> choices;
		for (const auto& key : KeyboardLayout::keycaps()) {
			if(dog && (key.key==PhysicalKey::ArrowUp||key.key==PhysicalKey::ArrowDown||
				key.key==PhysicalKey::ArrowLeft||key.key==PhysicalKey::ArrowRight))continue;
			if(!reserved.count(key.key)&&!blocked.count(visualKeyOf(key.key)))choices.push_back(key.key);
		}
		if(dog)for(auto k:{PhysicalKey::Fn,PhysicalKey::RightControl})
			if(!reserved.count(k)&&!blocked.count(visualKeyOf(k))&&!cells.count(comic(k)))choices.push_back(k);
		for (size_t i = choices.size(); i > 1; --i) {
			std::swap(choices[i - 1], choices[static_cast<size_t>(nextRand64() % i)]);
		}
		for (auto key : held) {
			if (choices.empty()) break;
			if (maskedKeys_.count(key)) continue;
			maskedKeys_[key] = choices.back();
			choices.pop_back();
		}
	}

	float nextBlinkTime_ = 3.2f;
	float blinkProgress_ = 0.0f;
	bool isBlinking_ = false;
	float blinkTimer_ = 0.0f;

	float petStrokeAccum_ = 0.0f, headStrokeAccum_ = 0.0f;
	double lastPetTime_ = 0.0;
	bool isCurrentlyPetting_ = false;
	float petSparkleCooldown_ = 0.0f;
	float sleepZCooldown_ = 0.0f;

	PhysicalKey recentLeftKey_ = PhysicalKey::None;
	double recentLeftTime_ = 0.0;
	PhysicalKey recentRightKey_ = PhysicalKey::None;
	double recentRightTime_ = 0.0;
	bool hasLastTypedPoint_ = false;
	Pt lastTypedPoint_ = { 184.0f, 260.0f };

	int badgeCascade_ = 0;
	double lastBadgeTime_ = 0.0;

	static uint64_t nextRand64() {
		static uint64_t s = []() -> uint64_t {
			LARGE_INTEGER q{};
			QueryPerformanceCounter(&q);
			uint64_t seed = static_cast<uint64_t>(q.QuadPart) ^ (static_cast<uint64_t>(GetTickCount64()) << 19) ^
							(static_cast<uint64_t>(GetCurrentProcessId()) * 0x9E3779B97F4A7C15ULL);
			return seed ? seed : 0xE7037ED1A0B428DBULL;
		}();
		s ^= s >> 12;
		s ^= s << 25;
		s ^= s >> 27;
		return s * 0x2545F4914F6CDD1DULL;
	}

	static float randRange(float a, float b) {
		const float u = static_cast<float>(nextRand64() >> 40) * (1.0f / 16777216.0f);
		return a + (b - a) * u;
	}

	void spawnFloatingKeycap(const std::wstring& label, Pt pt, double now, bool isMouseBadge = false, PhysicalKey key=PhysicalKey::None) {
		if (label.empty()) return;
		if (now - lastBadgeTime_ < 0.38) badgeCascade_ = (badgeCascade_ + 1) % 6;
		else badgeCascade_ = 0;
		lastBadgeTime_ = now;

		static const float spread[6] = { -10.0f, 14.0f, -22.0f, 26.0f, 2.0f, 36.0f };
		float dx = spread[badgeCascade_] + randRange(-3.0f, 3.0f);
		float startX = pt.x + dx * .45f;
		float startY = pt.y - 26.0f - float(badgeCascade_ % 2) * 8.0f;

		floatingKeycaps.push_back({
			label,
			isMouseBadge?Pt{ pt.x, pt.y - 26.f }:pt,
			{ dx * 0.65f, -36.0f - randRange(0.0f, 14.0f) },
			0.0f, 1.25f, randRange(-0.07f, 0.07f), isMouseBadge,key,
			isMouseBadge?Pt{}:Pt{startX-pt.x,startY-pt.y},0,mouseOffset.point()
		});
		if (floatingKeycaps.size() > 16) {
			floatingKeycaps.erase(floatingKeycaps.begin(), floatingKeycaps.begin() + (floatingKeycaps.size() - 16));
		}
	}
};
