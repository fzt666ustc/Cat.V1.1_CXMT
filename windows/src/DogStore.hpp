#pragma once
#include "SkinLibrary.hpp"
#include "DogStoreArchive.hpp"
#include <cmath>
#include <cstdio>
#include <cwctype>
#include <sstream>
#include <iomanip>
#include <locale>

// Windows dog skin collection. Never use a supplied manifest name or ID as
// a path. The renderer and the persisted copy receive the same JSON bytes.
namespace dogstore {
struct Entry {
    std::string id, name, nameEn, author, json;
    bool keyboard = false;
    // Missing metadata is a normal imported item, including earlier versions.
    enum Placement : DWORD { Imported, Pinned, Workshop, ImportedPin } placement=Imported;
    static constexpr wchar_t pinPath[]=L"Software\\Cat.V1_CXMT\\DogPins";
    bool pinned()const{return placement==Pinned||placement==ImportedPin;}
    void loadPin(){
        DWORD n=sizeof(DWORD),v=0;
        if(!keyboard&&RegGetValueW(HKEY_CURRENT_USER,pinPath,utf8ToWide(id).c_str(),
           RRF_RT_REG_DWORD,nullptr,&v,&n)==ERROR_SUCCESS&&v<=ImportedPin)placement=Placement(v);
    }
    bool place(Placement next){
        if(keyboard||id.empty())return false;
        const DWORD v=next;
        if(RegSetKeyValueW(HKEY_CURRENT_USER,pinPath,utf8ToWide(id).c_str(),REG_DWORD,&v,sizeof(v))!=ERROR_SUCCESS)return false;
        placement=next;return true;
    }
};
namespace detail {
using V = skinjson::Value;
using archive::MiB;
inline const wchar_t* message(const wchar_t* zh, const wchar_t* en) {
    return kuro_i18n::currentLanguage() == kuro_i18n::LANG_ZH ? zh : en;
}
inline bool ends(const std::wstring& path, const wchar_t* ext) {
    const auto len = wcslen(ext);
    return path.size() >= len && !_wcsicmp(path.c_str()+path.size()-len,ext);
}
inline bool readFile(const std::wstring& path, std::string& raw, size_t limit) {
    HANDLE h = CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER length{}; DWORD got=0;
    bool ok = GetFileType(h) == FILE_TYPE_DISK && GetFileSizeEx(h,&length) && length.QuadPart > 0 && size_t(length.QuadPart) <= limit;
    if (ok) {
        raw.resize(size_t(length.QuadPart));
        ok = ReadFile(h,&raw[0],DWORD(raw.size()),&got,nullptr) && got == raw.size();
    }
    CloseHandle(h);
    return ok;
}
inline bool parse(const std::string& raw, V& value) {
    // Limit object growth before invoking the shared, depth-limited parser.
    size_t count=0; bool quoted=false;
    for (size_t i=0;i<raw.size();++i) {
        const char c=raw[i];
        if (quoted && c=='\\') { ++i; continue; }
        if (c=='"') quoted=!quoted;
        if (!quoted && (c=='{'||c=='['||c==','||c==':') && ++count>16000) return false;
    }
    std::string error;
    return !quoted && MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,raw.data(),int(raw.size()),nullptr,0)>0 &&
           skinjson::Parser(raw).parseDocument(value,error) && value.type==V::JObject;
}
inline bool safeKeys(const V& v) {
    if (v.type==V::JNumber && !std::isfinite(v.n)) return false;
    std::set<std::string> seen;
    for (const auto& k : v.keys) {
        if (k.empty() || k.size()>64 || k.find('\0')!=std::string::npos || k=="__proto__" ||
            k=="prototype" || k=="constructor" || !seen.insert(k).second) return false;
    }
    for (const auto& item:v.items) if (!safeKeys(item)) return false;
    return true;
}
inline void encode(const V& v,std::ostringstream& out) {
    if (v.type==V::JNull) out<<"null";
    else if (v.type==V::JBool) out<<(v.b?"true":"false");
    else if (v.type==V::JNumber) out<<v.n;
    else if (v.type==V::JString) out<<SkinLibrary::jsonEscapeString(v.s);
    else {
        bool obj = v.type==V::JObject;
        out<<(obj?'{':'[');
        for (size_t i=0;i<v.items.size();++i) {
            if (i) out<<',';
            if (obj) out<<SkinLibrary::jsonEscapeString(v.keys[i])<<':';
            encode(v.items[i],out);
        }
        out<<(obj?'}':']');
    }
}
inline const V& child(const V& obj, const char* key) {
    static const V nullValue;
    const V* value=obj.get(key);
    return value?*value:nullValue;
}
inline V* field(V& obj,const char* key) {
    for (size_t i=0;i<obj.keys.size();++i) if (obj.keys[i]==key) return &obj.items[i];
    return nullptr;
}
inline bool numeric(const V& parent, const char* key, double low, double high) {
    const V& v=child(parent,key);
    return v.type==V::JNumber && v.n>=low && v.n<=high;
}
inline bool textField(const V& parent,const char* key,size_t limit,bool required=false) {
    if (!parent.get(key)) return !required;
    const auto& v=child(parent,key);
    if (v.type!=V::JString || v.s.size()>4*limit || utf8ToWide(v.s).size()>limit ||
        v.s.find("://")!=std::string::npos || v.s.find_first_of("<>\\")!=std::string::npos) return false;
    bool visible=false;
    for (unsigned char c:v.s) {
        if (c<32 || c==127) return false;
        if (c>32) visible=true;
    }
    return visible || !required;
}
inline bool identifier(const std::string& s) {
    return s.size()>=2 && s.size()<=32 && s.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyz_-")==std::string::npos &&
           s!="__proto__" && s!="prototype" && s!="constructor";
}
inline bool color(const V& v) {
    return v.type==V::JString && v.s.size()==7 && v.s.front()=='#' && v.s.find_first_not_of("0123456789abcdefABCDEF",1)==std::string::npos;
}
inline bool keyboardSpec(const V& obj) {
    for (auto key:{"case","plate","keycaps","rgb","mouse"}) if (child(obj,key).type!=V::JObject) return false;
    for (auto key:{"alpha","accent","mod"}) {
        const V& cap=child(child(obj,"keycaps"),key);
        for (auto k:{"top","topLit","leftWall","frontWall","wallLit","legend","legendLit"}) if (!color(child(cap,k))) return false;
    }
    for (auto k:{"case","plate","mouse"}) {
        const V& ramp=child(child(obj,k), std::string(k)=="plate"?"fill":"top");
        if (color(ramp)) continue;
        if (ramp.type!=V::JArray || ramp.items.empty() || ramp.items.size()>16) return false;
        for (const V& c:ramp.items) if (!color(c)) return false;
    }
    const auto& rgb=child(obj,"rgb");
    return color(child(rgb,"glowColor")) && (!rgb.get("brightness") || numeric(rgb,"brightness",0,1)) &&
           (!rgb.get("speed") || numeric(rgb,"speed",0.1,5));
}
inline bool geometry(const V& obj) {
    for (auto k:{"parts","proportions","palette","anchors","physics","placements","neckWarp","mouth"})
        if (child(obj,k).type!=V::JObject) return false;
    auto& proportions=child(obj,"proportions");
    if (!numeric(proportions,"bodyScale",0.4,1.8) || !numeric(proportions,"headScale",0.5,1.8) ||
        !numeric(proportions,"pawWidthScale",0.5,1.8)) return false;
    for (auto k:{"ink","furPrimary","legPrimary","legShade","nose","eyeFill","tongueTop","tongueBottom"})
        if (!color(child(child(obj,"palette"),k))) return false;
    const auto& anchors=child(obj,"anchors");
    for (auto k:{"tailPivot","bodyBase","neckPivot","nearShoulder","farShoulder","muzzleAnchor","nearRestStage","farRestStage"}) {
        const auto& point=child(anchors,k);
        if (!numeric(point,"x",-50,540) || !numeric(point,"y",-50,472)) return false;
    }
    for (auto k:{"leftEye","rightEye"}) {
        const auto& e=child(anchors,k);
        if (!numeric(e,"cx",0,416)||!numeric(e,"cy",0,416)||!numeric(e,"rx",1,60)||!numeric(e,"ry",1,60)) return false;
    }
    for (auto k:{"tail","earLeft","earRight"}) {
        if (child(child(obj,"parts"),k).type==V::JNull && std::string(k)!="tail") continue;
        const auto& p=child(child(obj,"placements"),k);
        if (!numeric(p,"x",-200,600)||!numeric(p,"y",-200,600)||!numeric(p,"w",1,500)||!numeric(p,"h",1,500)) return false;
    }
    return true;
}
// Validate chunk bounds, transparency and integrity before handing any PNG
// to GDI+. The workshop can transcode WebP sources without a system codec.
inline bool png(const std::vector<uint8_t>& data, size_t& pixels) {
    int w=0,h=0;
    if (!skinjson::pngSize(data,w,h) || w>2048 || h>2048 || (pixels+=size_t(w*h))>16*MiB) return false;
    bool transparent=(data[25]==4 || data[25]==6),body=false;
    auto num=[&](size_t o){return (uint32_t(data[o])<<24)|(uint32_t(data[o+1])<<16)|(uint32_t(data[o+2])<<8)|data[o+3];};
    for (size_t off=8;off+12<=data.size();) {
        const size_t size=num(off);
        if (size>data.size()-off-12 || (off==8 && size!=13)) return false;
        const std::string name(reinterpret_cast<const char*>(data.data()+off+4),4);
        if (name=="acTL" || archive::crc32(std::string(reinterpret_cast<const char*>(data.data()+off+4),size+4))!=num(off+size+8)) return false;
        if (name=="tRNS") transparent=true;
        if (name=="IDAT") body=true;
        off+=size+12;
        if (name=="IEND") return !size && off==data.size() && body && transparent;
    }
    return false;
}
struct Images {
    const archive::Files& files;
    std::set<std::string> used{"manifest.json"};
    size_t bytes=0, pixels=0;
    bool convert(V& group,bool poses) {
        if (group.type!=V::JObject || group.keys.size()>=64) return false;
        const std::string prefix="data:image/png;base64,";
        for (size_t i=0;i<group.items.size();++i) {
            const auto& key=group.keys[i]; auto& src=group.items[i];
            if (poses ? !identifier(key) : (key!="core" && key!="tail" && key!="earLeft" && key!="earRight")) return false;
            if (!poses && src.type==V::JNull) continue;
            if (src.type!=V::JString) return false;
            std::vector<uint8_t> data;
            if (src.s.compare(0,prefix.size(),prefix)==0) {
                if (src.s.size()>3*MiB || !skinjson::base64Decode(src.s,data)) return false;
            } else {
                auto it=files.find(src.s);
                if (it==files.end() || src.s=="manifest.json") return false;
                data.assign(it->second.begin(),it->second.end());
                used.insert(it->first);
                src.s=prefix+archive::base64(it->second);
            }
            if (data.size()>2*MiB || (bytes+=data.size())>8*MiB || !png(data,pixels)) return false;
        }
        return true;
    }
};
inline bool decode(V& root,const archive::Files& files,bool local,Entry& out,std::wstring& error) {
    error=message(L"犬包格式或字段不符合 v1。请用犬工坊检查。",L"Invalid v1 dog pack. Check the fields in Dog Studio.");
    if (!safeKeys(root)) return false;
    V* obj=&root;
    if (root.get("sangouDogProject")) {
        if (!numeric(root,"sangouDogProject",1,1) || root.keys.size()!=2 || !(obj=field(root,"pack")) || !files.empty()) return false;
        local=true;
    }
    if (!numeric(*obj,"schemaVersion",1,1) || !identifier(child(*obj,"id").s) ||
        !textField(*obj,"name",64,true) || !textField(*obj,"author",256) || !textField(*obj,"nameEn",256)) return false;
    const bool kb=obj->get("keycaps")!=nullptr;
    const std::string type=kb?"keyboard-theme":"skin";
    if (obj->get("packType") && child(*obj,"packType").s!=type) return false;
    if (!obj->get("packType")) {
        V value; value.type=V::JString; value.s=type;
        obj->keys.push_back("packType"); obj->items.push_back(value);
    }
    for (const auto& k:obj->keys) if (!local && k[0]=='_') return false;
    if (kb) {
        if (!files.empty() || !keyboardSpec(*obj)) return false;
    } else {
        if (!geometry(*obj)) return false;
        Images images{files};
        auto& parts=*field(*obj,"parts");
        error=message(L"请检查犬包分件。WebP 请用犬工坊导入并重新导出 PNG 犬包。",L"Check parts. For WebP, import and re-export a PNG pack in Dog Studio.");
        if (child(parts,"core").type!=V::JString || child(parts,"tail").type!=V::JString || !images.convert(parts,false)) return false;
        if (auto* fr=field(*obj,"frisbee")) {
            if (auto* poses=field(*fr,"poses")) if (!images.convert(*poses,true)) return false;
        }
        if (!files.empty() && files.size()!=images.used.size()) return false;
        if (local) {
            if (auto* base=field(*obj,"_studioBase")) {
                if (base->get("_studioBase") || !geometry(*base) || !Images{files}.convert(*field(*base,"parts"),false)) return false;
            }
            if (auto* replacements=field(*obj,"_studioParts")) if (!Images{files}.convert(*replacements,false)) return false;
        }
    }
    std::ostringstream serialized;
    serialized.imbue(std::locale::classic());
    serialized<<std::setprecision(17);
    encode(*obj,serialized);
    out={};
    out.name=child(*obj,"name").s; out.nameEn=child(*obj,"nameEn").s;
    out.author=child(*obj,"author").s; out.keyboard=kb;
    out.json=serialized.str();
    if (out.json.size()>36*MiB) return false;
    out.id=std::string(kb?"kb_":"dog_")+std::to_string(archive::crc32(out.json));
    error.clear();
    return true;
}
} // namespace detail
inline bool isDogFile(const std::wstring& path) {
    using namespace detail;
    for (auto ext:{L".potepup",L".potepup.json",L".potepup-kb",L".sangou-dog-project.json",L".zip"}) if (ends(path,ext)) return true;
    if (!ends(path,L".json")) return false;
    std::string raw; V root;
    if (!readFile(path,raw,12*MiB) || !parse(raw,root)) return false;
    return root.get("sangouDogProject") || (root.get("schemaVersion") &&
        (child(root,"packType").s=="keyboard-theme" || (root.get("anchors") && root.get("placements") && root.get("parts")) ||
         (root.get("keycaps") && root.get("plate") && root.get("mouse"))));
}
struct Library {
    std::vector<Entry> entries;
    static std::wstring dir() { return SkinLibrary::baseDir()+L"\\DogStore"; }
    static std::wstring pathFor(const std::string& id) { return dir()+L"\\"+utf8ToWide(id)+L".json"; }
    const Entry* find(const std::string& id) const {
        for (const auto& e:entries) if (e.id==id) return &e;
        return nullptr;
    }
    bool inspect(const std::wstring& path, Entry& out, std::wstring& error, bool stored=false) const {
        using namespace detail;
        error=message(L"无法读取犬包，请检查格式和文件大小。",L"Cannot read dog pack. Check the file size and format.");
        std::string raw;
        const bool project=ends(path,L".sangou-dog-project.json");
        if (!readFile(path,raw,(project||stored?36:12)*MiB)) return false;
        archive::Files files;
        V root;
        if (raw.compare(0,2,"PK")==0) {
            if (stored || ends(path,L".json") || ends(path,L".potepup-kb") || !archive::read(raw,files) || !parse(files.at("manifest.json"),root)) return false;
        } else if (ends(path,L".zip") || !parse(raw,root)) return false;
        if (project && !root.get("sangouDogProject")) return false;
        if (!decode(root,files,stored,out,error)) return false;
        if ((out.keyboard && (ends(path,L".potepup") || ends(path,L".potepup.json"))) || (!out.keyboard && ends(path,L".potepup-kb"))) {
            error=message(L"犬包类型与扩展名不符。",L"Pack type does not match its file name."); return false;
        }
        return true;
    }
    void order() {
        std::sort(entries.begin(),entries.end(),[](const Entry& a,const Entry& b){
            return a.name==b.name?a.id<b.id:a.name<b.name;
        });
    }
    void reload() {
        entries.clear();
        WIN32_FIND_DATAW data{};
        HANDLE h=FindFirstFileW((dir()+L"\\*.json").c_str(),&data);
        if (h==INVALID_HANDLE_VALUE) return;
        do {
            if (data.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)) continue;
            const std::string file=wideToUtf8(data.cFileName),id=file.substr(0,file.size()-5);
            if (!detail::identifier(id) || (id.find("dog_")!=0 && id.find("kb_")!=0)) continue;
            Entry item; std::wstring error;
            if (inspect(pathFor(id),item,error,true)) {
                item.id=id; item.loadPin(); entries.push_back(std::move(item));
            }
        } while (FindNextFileW(h,&data));
        FindClose(h);
        order();
    }
    bool add(Entry& item, std::wstring& error) {
        using namespace detail;
        error=message(L"无法写入犬包收藏夹。",L"Could not save to your dog collection.");
        if (item.json.empty() || item.json.size()>36*MiB || !SkinLibrary::ensureDir(dir())) return false;
        // A roaming profile may lose a file while the pet is running.
        // A duplicate is only installed if its on-disk copy is still there.
        bool repair=false;
        for (const auto& e:entries) if (e.json==item.json) {
            const auto path=pathFor(e.id);
            DWORD attr=GetFileAttributesW(path.c_str());
            if(attr==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND){
                repair=true;item.id=e.id;break;
            }
            std::string stored;
            if(attr==INVALID_FILE_ATTRIBUTES||attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE)
               ||!readFile(path,stored,36*MiB)||stored!=item.json)return false;
            item.id=e.id;error.clear();return true;
        }
        if(!repair){
            const std::string base=std::string(item.keyboard?"kb_":"dog_")+std::to_string(archive::crc32(item.json));
            item.id=base;
            for (int i=1;find(item.id)||GetFileAttributesW(pathFor(item.id).c_str())!=INVALID_FILE_ATTRIBUTES;++i) {
                if (i>1000) return false;
                item.id=base+"_"+std::to_string(i);
            }
        }
        const auto path=pathFor(item.id), temp=path+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
        HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (h==INVALID_HANDLE_VALUE) return false;
        DWORD written=0;
        const bool ok=WriteFile(h,item.json.data(),DWORD(item.json.size()),&written,nullptr) && written==item.json.size() && FlushFileBuffers(h);
        CloseHandle(h);
        if (!ok || !MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH)) { DeleteFileW(temp.c_str());return false; }
        if(!repair){entries.push_back(item);order();}
        error.clear();
        return true;
    }
    bool markImported(const std::string& id,std::wstring& error) {
        for(auto& e:entries)if(e.id==id){
            if(e.placement==Entry::Imported||e.placement==Entry::ImportedPin)return true;
            if(e.place(e.pinned()?Entry::ImportedPin:Entry::Imported))return true;
            break;
        }
        error=detail::message(L"无法更新导入状态。",L"Could not mark the imported copy.");
        return false;
    }
    bool setPin(const std::string& id,bool pin,std::wstring& error,bool fromStudio=false) {
        for(auto& item:entries)if(item.id==id&&!item.keyboard){
            if(item.pinned()==pin)return true;
            const bool imported=!fromStudio&&(item.placement==Entry::Imported||item.placement==Entry::ImportedPin);
            auto next=pin?(imported?Entry::ImportedPin:Entry::Pinned):(imported?Entry::Imported:Entry::Workshop);
            if(item.place(next))return true;
            break;
        }
        error=detail::message(L"未能保存固定状态，已保留原装扮。",L"Could not save the pin. Previous outfit kept.");
        return false;
    }
    bool remove(const std::string& id,std::wstring& error) {
        for (auto it=entries.begin();it!=entries.end();++it) if (it->id==id && detail::identifier(id)) {
            const auto path=pathFor(id);
            if(GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES){
                if(GetLastError()!=ERROR_FILE_NOT_FOUND)break;
            }else{
                Entry actual;
                if(!inspect(path,actual,error,true)||it->json!=actual.json||!DeleteFileW(path.c_str()))break;
            }
            if(!it->keyboard)RegDeleteKeyValueW(HKEY_CURRENT_USER,Entry::pinPath,utf8ToWide(id).c_str());
            entries.erase(it);
            error.clear();
            return true;
        }
        error=detail::message(L"无法移除此犬包。",L"Could not remove dog pack.");
        return false;
    }
};
} // namespace dogstore
