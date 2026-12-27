#pragma once
#include "DogArt.hpp"
#include "CatRenderer.hpp"
#include "PawPanelInk.hpp"
#include "SettingsAppearance.hpp"
#include "WindowsScreenshotAvoidance.hpp"

namespace dogart {
namespace preview_ui {
constexpr int saveID=1101,wearID=1102;
constexpr int width=412,height=402;
struct DialogData {
    Renderer art;
    const SkinSpec* catSkin=nullptr;
    const KeyboardSkinSpec* catGear=nullptr;
    bool switchesForm=false,reuse=false;
    CatSettings sample;
    void appearance(const CatSettings& source,bool dog){
        const auto pose=source.formGeometry(dog);
        sample.dog=dog;sample.dogAutoDirection=source.dogAutoDirection;
        sample.catPose.mirror=source.formGeometry(false).mirror;
        sample.flipHorizontal=pose.mirror;sample.levelKeyboard=pose.level;
        sample.keyboardTheme=source.keyboardTheme;sample.whiteOutline=source.whiteOutline;
        sample.keyboardMarquee=sample.showKeyBadges=sample.showMouseClickBubbles=false;
        sample.secretMoments=false;
    }
    bool keyboard=false,en=false,allowWear=true,dark=false;
    std::wstring name;
    float scale=1;
    HFONT title=nullptr,body=nullptr,action=nullptr;
    HWND cancel=nullptr,save=nullptr,wear=nullptr;
    settings_appearance::Colors colors{};
    ~DialogData(){
        if(title)DeleteObject(title);
        if(body)DeleteObject(body);
        if(action)DeleteObject(action);
    }
    int px(int logical)const{return int(std::lround(logical*scale));}
    const wchar_t* caption()const{
        if(catSkin)return en?L"Import cat skin":L"导入猫咪皮肤";
        if(catGear)return en?L"Import cat keyboard and mouse":L"导入猫键鼠";
        return keyboard?(en?L"Import dog keyboard and mouse":L"导入犬键鼠"):(en?L"Import dog skin":L"导入狗狗外观");
    }
    const wchar_t* button(int id)const{
        if(id==wearID&&switchesForm)
            return catSkin||catGear?(en?L"Apply to cat":L"切到猫并使用"):(en?L"Apply to dog":L"切到狗并使用");
        if(reuse&&id==wearID)return en?L"Wear existing":L"换上已有作品";
        if(reuse&&id==saveID)return en?L"Keep existing":L"保留已有作品";
        if(id==wearID)return en?L"Import and wear":L"导入并换上";
        if(id==saveID)return allowWear?(en?L"Import only":L"仅导入"):(en?L"Import":L"导入");
        return en?L"Cancel":L"取消";
    }
    void style(float dpi,bool isDark){
        dark=isDark;scale=dpi;colors=settings_appearance::colors(dark);
        title=paw::paper::makeFont(px(17),en,true);
        body=paw::paper::makeFont(px(14),en,false);
        action=paw::paper::makeFont(px(14),en,true);
    }
    void paint(HDC dc){
        RECT rect{0,0,px(width),px(height)};
        settings_appearance::fill(dc,rect,colors.canvas);
        {
            Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.ScaleTransform(scale,scale);
            settings_appearance::rounded(g,18,51,keyboard?width-36:250,280,13,colors.group,colors.border);
            CatPhysics pose;
            // Show an idle pose and the user's orientation, never the last
            // key, cursor or live desk. Use a separate right-edge viewport.
            if(keyboard){
                g.SetClip(Rect(20,54,width-40,274));
                if(catGear){
                    g.TranslateTransform(sample.flipHorizontal?-40.4f:-30.f,-164);
                    g.ScaleTransform(1.34f,1.34f);
                    CatRenderer::previewOutfit(g,nullptr,catGear,sample);
                }else{
                    g.TranslateTransform(sample.flipHorizontal?3.f:-224.f,-218.f);
                    g.ScaleTransform(1.76f,1.76f);
                    art.draw(g,pose,sample,nullptr,true);
                }
            }else{
                settings_appearance::rounded(g,280,51,114,280,13,colors.group,colors.border);
                auto home=g.Save();
                g.SetClip(Rect(20,90,246,233));g.TranslateTransform(21,90);g.ScaleTransform(.677f,.677f);
                if(catSkin)CatRenderer::previewOutfit(g,catSkin,nullptr,sample);
                else art.draw(g,pose,sample);
                g.Restore(home);
                g.SetClip(Rect(282,99,111,199));g.TranslateTransform(282,137);g.ScaleTransform(.85f,.85f);
                if(catSkin)CatRenderer::previewOutfit(g,catSkin,nullptr,sample,true);
                else art.previewRest(g,pose,sample);
            }
        }
        if(!keyboard){
            RECT a{px(22),px(64),px(264),px(88)},b{px(284),px(64),px(390),px(88)};
            settings_appearance::drawText(dc,body,en?L"Normal":L"日常",a,colors.muted,DT_CENTER);
            settings_appearance::drawText(dc,body,en?L"Side rest":L"右侧趴姿",b,colors.muted,DT_CENTER);
        }
        RECT titleRect{px(21),px(8),px(width-21),px(44)};
        settings_appearance::drawText(dc,title,name.empty()?caption():name.c_str(),titleRect,colors.text,DT_CENTER);
    }
    void paintButton(HDC dc,RECT rc,int id,UINT state)const{
        bool primary=id==(allowWear?wearID:saveID);
        bool down=(state&ODS_SELECTED)!=0,focus=(state&ODS_FOCUS)!=0;
        settings_appearance::fill(dc,rc,colors.canvas);
        {
            Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            COLORREF bg=primary?(down?colors.accentHover:colors.accent):(down?colors.pressed:colors.card);
            COLORREF edge=primary?bg:focus?colors.accent:colors.border;
            settings_appearance::rounded(g,.75f,.75f,rc.right-1.5f,rc.bottom-1.5f,8*scale,
                                         bg,edge,focus?1.6f*scale:1);
            if(primary&&focus)settings_appearance::rounded(g,3,3,rc.right-6.f,rc.bottom-6.f,6*scale,bg,colors.accentText);
        }
        settings_appearance::drawText(dc,primary?action:body,button(id),rc,primary?colors.accentText:colors.text,DT_CENTER);
    }
    bool create(HWND win){
        HWND owner=GetWindow(win,GW_OWNER);
        POINT reference{};
        RECT bounds{};
        if(owner&&IsWindowVisible(owner)&&!IsIconic(owner)&&GetWindowRect(owner,&bounds))
            reference={(bounds.left+bounds.right)/2,(bounds.top+bounds.bottom)/2};
        else GetCursorPos(&reference);
        HMONITOR mon=MonitorFromPoint(reference,MONITOR_DEFAULTTONEAREST);
        MONITORINFO info{};info.cbSize=sizeof(info);
        if(!GetMonitorInfoW(mon,&info))return false;
        RECT work=info.rcWork;
        using DpiProc=UINT (WINAPI*)(HWND);
        auto dpi=reinterpret_cast<DpiProc>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow"));
        float factor=dpi?dpi(owner&&IsWindow(owner)?owner:win)/96.f:1;
        factor=std::min({clamp(factor,1,4),(work.right-work.left-18.f)/width,(work.bottom-work.top-76.f)/height});
        DWORD light=1,bytes=sizeof(light);
        RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&light,&bytes);
        style(std::max(.65f,factor),!light);
        SetWindowTextW(win,caption());
        BOOL darkTitle=dark;
        if(FAILED(DwmSetWindowAttribute(win,20,&darkTitle,sizeof(darkTitle))))
            DwmSetWindowAttribute(win,19,&darkTitle,sizeof(darkTitle));
        if(!windows_screenshot::applyWindowCaptureExclusion(win,true))
            SetWindowDisplayAffinity(win,1u);
        RECT outer{},client{};
        if(!GetWindowRect(win,&outer)||!GetClientRect(win,&client))return false;
        int w=px(width)+outer.right-outer.left-client.right,h=px(height)+outer.bottom-outer.top-client.bottom;
        if(!SetWindowPos(win,HWND_TOP,work.left+std::max(0L,(work.right-work.left-w)/2),
                work.top+std::max(0L,(work.bottom-work.top-h)/2),w,h,SWP_NOACTIVATE))return false;
        auto make=[&](int id,int x,int w){
            return CreateWindowExW(0,L"BUTTON",button(id),WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,
                px(x),px(349),px(w),px(35),win,reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
        };
        cancel=make(IDCANCEL,18,91);
        save=make(saveID,allowWear?121:247,allowWear?112:147);
        if(allowWear)wear=make(wearID,245,149);
        if(!cancel||!save||(allowWear&&!wear))return false;
        SetFocus(cancel);
        return true;
    }
};
inline INT_PTR CALLBACK dialogProc(HWND win,UINT msg,WPARAM w,LPARAM l){
    auto* state=reinterpret_cast<DialogData*>(GetWindowLongPtrW(win,DWLP_USER));
    if(msg==WM_INITDIALOG){
        state=reinterpret_cast<DialogData*>(l);
        SetWindowLongPtrW(win,DWLP_USER,l);
        if(!state||!state->create(win))EndDialog(win,-1);
        return FALSE;
    }
    if(!state)return FALSE;
    switch(msg){
        case WM_CLOSE:EndDialog(win,0);return TRUE;
        case WM_COMMAND:{
            int id=LOWORD(w);
            if(id==IDOK)id=GetDlgCtrlID(GetFocus());
            if(id==IDCANCEL){EndDialog(win,0);return TRUE;}
            if(id==saveID){EndDialog(win,1);return TRUE;}
            if(id==wearID&&state->allowWear){EndDialog(win,2);return TRUE;}
            break;
        }
        case WM_ERASEBKGND:return TRUE;
        case WM_PAINT:{
            PAINTSTRUCT ps{};auto dc=BeginPaint(win,&ps);
            state->paint(dc);EndPaint(win,&ps);return TRUE;
        }
        case WM_DRAWITEM:{
            auto* item=reinterpret_cast<const DRAWITEMSTRUCT*>(l);
            if(item&&item->CtlType==ODT_BUTTON){
                state->paintButton(item->hDC,item->rcItem,int(item->CtlID),item->itemState);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}
} // namespace preview_ui

// 0 cancels, 1 imports, 2 imports and wears, -1 reports a preview error.
inline int runPreview(HWND owner, preview_ui::DialogData& state,const std::wstring& title){
    state.name=pet_names::cut(title,128);
    struct alignas(4) Template {DLGTEMPLATE dlg;WORD menu,windowClass,title;} data{};
    data.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|WS_CLIPCHILDREN|DS_MODALFRAME|DS_CENTER;
    data.dlg.dwExtendedStyle=WS_EX_CONTROLPARENT;
    data.dlg.cx=225;data.dlg.cy=218;
    INT_PTR choice=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&data.dlg,owner,
        preview_ui::dialogProc,reinterpret_cast<LPARAM>(&state));
    if(choice<0)return -1;
    return choice==1?1:choice==2&&state.allowWear?2:0;
}

inline int preview(HWND owner,const std::wstring& exeDir,const std::wstring& label,bool keyboard,
                   const std::string& json,int breed,int keys,bool en,bool allowWear,const CatSettings& source,bool reuse){
    preview_ui::DialogData state;
    state.keyboard=keyboard;state.en=en;state.allowWear=allowWear;state.switchesForm=!source.dog;
    state.appearance(source,true);state.reuse=reuse;
    breed=std::clamp(breed,0,9);keys=std::clamp(keys,0,6);
    if(json.empty()||!state.art.load(exeDir,breed,keys,keyboard?"":json,keyboard?json:""))return -1;
    return runPreview(owner,state,label);
}
} // namespace dogart
