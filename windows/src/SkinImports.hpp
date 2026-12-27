#pragma once
// Shared by the Explorer picker and WM_DROPFILES. One user action can
// change the current outfit at most once, even when retrying failed files.
namespace skin_import {
using Paths=std::vector<std::wstring>;
struct Batch {
    AppState& app;
    TextDialog input;
    const bool en;
    const unsigned epoch;
    bool wore=false;
    unsigned added=0;
    explicit Batch(AppState& a):app(a),input(a),en(a.settings.isEnglish),epoch(a.protectionEpoch){app.importing=true;}
    ~Batch(){app.importing=false;}
    Batch(const Batch&)=delete;
    bool live()const{return epoch==app.protectionEpoch&&!companion::deliveryBlocked(app);}
    HWND owner()const{return app.settingsWnd&&IsWindowVisible(app.settingsWnd)?app.settingsWnd:app.hwnd;}
    const wchar_t* tr(const wchar_t* zh,const wchar_t* english)const{return en?english:zh;}
    std::wstring one(const std::wstring& path){
        auto& s=app.settings;
        if(hasExtensionIgnoreCase(path,L"catdesk")){
            app.desk.useSkin(activeSkin(app));
            const auto result=app.desk.receive(path,false);
            using R=catdesk::Result;
            if(result==R::Applied||result==R::Old){
                deskResult(app,result,true);return {};
            }
            if(result==R::NoRoom)return tr(L"请先收起或移开一个摆件。",L"Move or put away an item first.");
            if(result==R::Locked)return tr(L"请到「桌面偏好」重新读取工位后再导入。",L"Reload the workspace in Desktop preferences and import again.");
            if(result==R::Storage)return tr(L"工位未能保存，原布置已保留。",L"Could not save. Previous layout kept.");
            return tr(L"请从当前工厂重新生成 .catdesk 文件。",L"Export a fresh .catdesk file from the workshop.");
        }
        if(app.libraries.pending())return tr(L"皮肤正在加载，请稍后重试。",L"Skins are loading. Retry shortly.");
        if(dogstore::detail::ends(path,L".kurocat-layers.json"))
            return tr(L"这是分层原稿，请在猫咪皮肤离线工厂打开，再导出 .kurocat。",
                      L"Open the layered project in the cat Skin Workshop and export a .kurocat.");
        const auto fail=tr(L"无法预览，请检查作品和完整安装包。",L"Could not preview. Check the file and the complete package.");
        const auto stored=tr(L"已导入，但暂时无法换上。请从设置重新选择。",L"Imported. Select it from Settings to try wearing it again.");
        if(dogstore::isDogFile(path)){
            companion::ensureLibrary(app);
            dogstore::Entry entry;
            std::wstring error;
            if(!app.dogs.inspect(path,entry,error))return error.empty()?std::wstring(fail):error;
            const int choice=dogart::preview(owner(),companion::assets(),companion::label(entry,en),entry.keyboard,
                             entry.json,s.breed,s.dogKeyboard,en,!wore,s,
                             std::any_of(app.dogs.entries.begin(),app.dogs.entries.end(),
                                [&](const auto& e){return e.json==entry.json;}));
            if(!live()||!choice)return {};
            if(choice<0)return fail;
            if(!app.dogs.add(entry,error)||!app.dogs.markImported(entry.id,error))return error;
            ++added;
            if(choice==2&&!wore){
                auto o=companion::planned(app,true);
                (entry.keyboard?o.keys:o.skin)=entry.id;
                if(!companion::change(app,o))return stored;
                wore=true;
            }
            return {};
        }
        const bool gear=KeyboardSkinLibrary::looksLikeKeyboardFile(path);
        if(!gear&&!hasExtensionIgnoreCase(path,L"kurocat"))
            return tr(L"不支持此文件，请使用猫犬皮肤、键鼠或工位文件。",L"Unsupported file. Choose a cat or dog skin, keyboard or workspace.");
        // Keep the exact bytes the user previewed, even if the source file
        // changes while the dialog is open.
        std::string bytes,error,id;
        KeyboardSkinSpec keyboard;
        SkinSpec cat;
        const bool ok=gear?(KeyboardSkinLibrary::readFile(path,bytes,error)&&KeyboardSkinSpec::parse(bytes,keyboard,error))
                          :(SkinLibrary::readFile(path,bytes,error)&&SkinSpec::parse(bytes,cat,error));
        if(!ok){
            if(!error.empty()&&(!en||std::none_of(error.begin(),error.end(),[](unsigned char c){return c>=0x80;})))
                return utf8ToWide(error);
            return gear?tr(L"请检查键鼠文件（上限 256 KB）。",L"Check the keyboard file (256 KB limit).")
                       :tr(L"请检查猫皮肤文件（上限 2 MB）。",L"Check the cat skin (2 MB limit).");
        }
        dogart::preview_ui::DialogData state;
        state.en=en;state.keyboard=gear;state.allowWear=!wore;state.switchesForm=s.dog;
        state.appearance(s,false);
        state.reuse=gear?app.kbLibrary.find(keyboard.id)!=nullptr:app.skins.find(cat.id)!=nullptr;
        if(gear)state.catGear=&keyboard;else state.catSkin=&cat;
        const companion::CatTitles titles(app,gear);
        auto label=gear?titles.title(keyboard):titles.title(cat);
        const auto& author=gear?keyboard.author:cat.author;
        if(auto text=pet_names::cut(utf8ToWide(author),64);!text.empty())label+=L" · "+text;
        const int choice=dogart::runPreview(owner(),state,label);
        if(!live()||!choice)return {};
        if(choice<0)return fail;
        if(!(gear?app.kbLibrary.importBytes(bytes,id,error):app.skins.importBytes(bytes,id,error)))
            return en?L"Could not save to the collection. Check free space and permissions.":utf8ToWide(error);
        ++added;
        if(choice==2&&!wore){
            if(!companion::catChoice(app,-2,id,gear))return stored;
            wore=true;
        }
        return {};
    }
    void run(Paths pending){
        while(live()&&!pending.empty()){
            Paths failed;
            std::wstring detail;
            for(const auto& path:pending){
                if(!live())return;
                auto error=one(path);
                if(!live())return;
                if(error.empty())continue;
                failed.push_back(path);
                if(failed.size()<=6){
                    auto file=path.substr(path.find_last_of(L"\\/")+1);
                    detail+=L"\n\n"+pet_names::cut(file,90)+L" · "+pet_names::cut(error,150);
                }
            }
            if(added)refreshSettingsWindow(app);
            if(failed.empty())break;
            std::wstring text=tr(L"未导入 ",L"Could not import ");
            text+=std::to_wstring(failed.size())+tr(L" 项。重试只处理失败项。",L" item(s). Retry processes only the failed items.");
            if(failed.size()>6)text+=tr(L"以下显示前 6 项。",L" Showing the first six.");
            text+=detail;
            if(MessageBoxW(owner(),text.c_str(),tr(L"导入皮肤",L"Import Skin"),MB_RETRYCANCEL|MB_ICONWARNING|MB_DEFBUTTON2)!=IDRETRY)return;
            pending=std::move(failed);
        }
        if(added&&live()&&!app.waiting){
            auto summary=tr(L"已导入 ",L"Imported ")+std::to_wstring(added)+tr(L" 项",L" item(s)");
            if(wore)summary+=tr(L" · 已换上所选装扮",L" · Selected outfit applied");
            companion::notify(app,summary);
        }
    }
};
inline void append(Paths& files,std::wstring path){
    if(!path.empty()&&std::none_of(files.begin(),files.end(),[&](const auto& old){return !_wcsicmp(old.c_str(),path.c_str());}))
        files.push_back(std::move(path));
}
} // namespace skin_import

void importDroppedFiles(AppState& app,HDROP drop){
    skin_import::Paths files;
    if(!app.textDialogDepth&&!app.importing&&!companion::deliveryBlocked(app)){
        const UINT n=DragQueryFileW(drop,0xFFFFFFFF,nullptr,0);
        for(UINT i=0;i<n;++i){
            const auto length=DragQueryFileW(drop,i,nullptr,0);
            std::wstring path(size_t(length)+1,0);
            path.resize(DragQueryFileW(drop,i,path.data(),length+1));
            skin_import::append(files,std::move(path));
        }
    }
    DragFinish(drop);
    if(!files.empty())skin_import::Batch(app).run(std::move(files));
}

void chooseSkinFile(AppState& app){
    if(app.textDialogDepth||app.importing||companion::deliveryBlocked(app))return;
    skin_import::Batch batch(app);
    using Open=BOOL(WINAPI*)(LPOPENFILENAMEW);
    HMODULE dlg=LoadLibraryW(L"comdlg32.dll");
    auto getOpen=dlg?reinterpret_cast<Open>(GetProcAddress(dlg,"GetOpenFileNameW")):nullptr;
    if(!getOpen){
        if(dlg)FreeLibrary(dlg);
        MessageBoxW(batch.owner(),batch.tr(L"请把猫犬皮肤、键鼠或工位文件拖到桌宠身上。",L"Drop skins, keyboards or workspaces onto the pet."),
                    batch.tr(L"导入皮肤",L"Import Skin"),MB_OK|MB_ICONWARNING);
        return;
    }
    std::vector<wchar_t> buffer(65536);
    OPENFILENAMEW ofn{sizeof(ofn)};
    ofn.hwndOwner=batch.owner();
    ofn.lpstrFilter=batch.en?
        L"Cat and dog skins, keyboards and workspaces\0*.kurocat;*.catdesk;*.kurokb;*.potepup;*.potepup-kb;*.json;*.zip\0All files\0*.*\0":
        L"猫犬皮肤、键鼠与工位布置\0*.kurocat;*.catdesk;*.kurokb;*.potepup;*.potepup-kb;*.json;*.zip\0所有文件\0*.*\0";
    ofn.lpstrFile=buffer.data();ofn.nMaxFile=DWORD(buffer.size()-1);
    ofn.lpstrTitle=batch.tr(L"导入猫犬皮肤、键鼠或工位布置",L"Import Skins, Keyboards or Workspaces");
    ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY|OFN_DONTADDTORECENT|OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_ALLOWMULTISELECT;
    const BOOL ok=getOpen(&ofn);
    auto error=reinterpret_cast<DWORD(WINAPI*)()>(GetProcAddress(dlg,"CommDlgExtendedError"));
    DWORD failure=!ok&&error?error():0;
    FreeLibrary(dlg);
    if(!batch.live())return;
    if(!ok){
        if(failure)MessageBoxW(batch.owner(),batch.tr(L"未能读取所选文件。请减少数量，或拖到桌宠身上。",
            L"Could not read the selection. Choose fewer files or drop them onto the pet."),ofn.lpstrTitle,MB_OK|MB_ICONWARNING);
        return;
    }
    std::wstring first=buffer.data();
    skin_import::Paths files;
    size_t cursor=first.size()+1;
    if(cursor>=buffer.size()||!buffer[cursor])skin_import::append(files,std::move(first));
    else{
        if(!first.empty()&&first.back()!=L'\\')first+=L'\\';
        while(cursor<buffer.size()&&buffer[cursor]){
            std::wstring name=buffer.data()+cursor;
            cursor+=name.size()+1;
            skin_import::append(files,first+name);
        }
    }
    batch.run(std::move(files));
}
