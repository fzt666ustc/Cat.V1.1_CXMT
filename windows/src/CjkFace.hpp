#pragma once
#include <windows.h>
#include <algorithm>
#include <cwchar>
#include <initializer_list>
#include <objidl.h>
using std::min;
using std::max;
#include <gdiplus.h>

namespace paw::paper {
// A translated Windows install or Wine may silently substitute a Latin-only
// typeface for a missing requested family. Verify an actual CJK glyph first.
inline const wchar_t* chooseCjkFace(bool forSpeech){
    const wchar_t* choice=forSpeech?L"Arial":L"Microsoft YaHei UI";
    auto dc=CreateCompatibleDC(nullptr);
    if(!dc)return choice;
    for(auto face:{L"Microsoft YaHei UI",L"Microsoft YaHei",L"Noto Sans CJK SC",
                   L"SimHei",L"SimSun",L"PingFang SC",L"Heiti SC",L"Arial Unicode MS"}){
        if(forSpeech){
            // A working HFONT can still be unavailable to GDI+ (e.g. a
            // substituted OpenType family). Never display an empty pill.
            Gdiplus::Font trial(face,18,Gdiplus::FontStyleBold,Gdiplus::UnitPixel);
            if(trial.GetLastStatus()!=Gdiplus::Ok)continue;
        }
        HFONT f=CreateFontW(-16,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,face);
        if(!f)continue;
        auto old=SelectObject(dc,f);
        WORD glyphs[2]={};
        DWORD count=GetGlyphIndicesW(dc,L"猫签",2,glyphs,GGI_MARK_NONEXISTING_GLYPHS);
        SelectObject(dc,old);DeleteObject(f);
        if(count==2&&glyphs[0]!=0xffff&&glyphs[1]!=0xffff&&glyphs[0]!=glyphs[1]){choice=face;break;}
    }
    DeleteDC(dc);return choice;
}
inline const wchar_t* cjkFace(){
    static const wchar_t* name=chooseCjkFace(false);
    return name;
}
inline const wchar_t* speechFace(){
    static const wchar_t* name=chooseCjkFace(true);
    return name;
}
// A GDI family name may be silently substituted in standard controls while
// GDI+ rejects the very same name. Select once, after GDI+ startup.
inline const wchar_t* latinFace(){
    static const wchar_t* face=[]{
        for(auto family:{L"Segoe UI",L"Arial",L"Tahoma",L"Liberation Sans",L"DejaVu Sans"}){
            Gdiplus::Font trial(family,14,Gdiplus::FontStyleBold,Gdiplus::UnitPixel);
            if(trial.GetLastStatus()==Gdiplus::Ok)return family;
        }
        return speechFace();
    }();
    return face;
}
inline bool hasSpeechFace(){return std::wcscmp(speechFace(),L"Arial")!=0;}
// Compact mouse labels must still identify the button on Latin-only systems.
inline const wchar_t* badgeText(const wchar_t* text){
    if(!text||*text<0x4e00||hasSpeechFace())return text;
    if(!wcscmp(text,L"左键"))return L"LMB";
    if(!wcscmp(text,L"中键"))return L"MMB";
    if(!wcscmp(text,L"右键"))return L"RMB";
    return text;
}
}
