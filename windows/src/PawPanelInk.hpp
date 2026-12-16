#pragma once
// Vector artwork and DPI-independent geometry shared by all four pages.
// Build our own window shape and marks. No symbol font or DWM theme is required.
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <objidl.h>
using std::max;
using std::min;
#include <gdiplus.h>

namespace paw {
namespace paper {

using Text = std::wstring;
using RGB24 = unsigned;
using Gdiplus::Color;
using Gdiplus::Graphics;
using Gdiplus::GraphicsPath;
using Gdiplus::Pen;
using Gdiplus::SolidBrush;

inline Color rgb(RGB24 v) {return Color(0xff000000u|v);}
inline COLORREF native(RGB24 v) {return RGB((v>>16)&255,(v>>8)&255,v&255);}
inline RGB24 blend(RGB24 a,RGB24 b,int percent) {
    auto chan=[&](int shift){return ((((a>>shift)&255)*(100-percent)+((b>>shift)&255)*percent)/100)<<shift;};
    return chan(16)|chan(8)|chan(0);
}

struct Theme {
    RGB24 sheet=0xfffbf3,card=0xfffdf9,soft=0xf3ede2,ink=0x362f26,detail=0x6e6458,rule=0xe5dcce,
          accent=0x82491e,onAccent=0xfffdf9,danger=0xa43536,pool=0xe4f2f8,water=0x205c78,leaf=0xe4f2e9,stretch=0x296044;
    RGB24 tape[4]={0xf3ce74,0x91c9e8,0xf0a8b8,0x97d1ae};
    static Theme current() {
        DWORD light=1,size=sizeof(light);
        RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"AppsUseLightTheme",RRF_RT_REG_DWORD,nullptr,&light,&size);
        Theme t;
        HIGHCONTRASTW hc={sizeof(hc)};
        if (SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0) && (hc.dwFlags&HCF_HIGHCONTRASTON)) {
            auto swatch=[](int which){return RGB24(native(GetSysColor(which)));};
            t.sheet=t.pool=t.leaf=t.soft=t.card=swatch(COLOR_WINDOW);
            t.ink=t.detail=t.water=t.stretch=t.rule=t.danger=swatch(COLOR_WINDOWTEXT);
            t.accent=swatch(COLOR_HIGHLIGHT);t.onAccent=swatch(COLOR_HIGHLIGHTTEXT);
        } else if (!light) {
            t={0x292824,0x35332e,0x403d36,0xfcf5e9,0xc9c0b4,0x514d46,0xffd097,0x422209,
               0xffa6a5,0x233d4b,0xb4e6ff,0x233e34,0xb0eacc,{0xf4ce7a,0x97ccec,0xf2abbd,0x9fd6b5}};
        }
        return t;
    }
};

struct Rect {
    int x,y,w,h;
    bool contains(int u,int v) const{return u>=x&&u<x+w&&v>=y&&v<y+h;}
    Rect inset(int k) const{return {x+k,y+k,w-2*k,h-2*k};}
};

enum class Mark { close,check,water,leaf,bell,muted,tune,more,trash,sort,back,enter,up,down };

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
inline HFONT makeFont(int px,bool english,bool bold) {
    return CreateFontW(-px,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,
        english?L"Segoe UI":((bold&&!wcscmp(cjkFace(),L"PingFang SC"))?L"PingFang SC Semibold":cjkFace()));
}

class Canvas {
    struct Face { int px; bool bold,latin; HFONT font; };
    std::vector<Face> fonts;
    bool english;
    HFONT face(float size,bool bold,bool latin) {
        int px=std::max(1,physical(size));
        for (const auto& f:fonts) if (f.px==px&&f.bold==bold&&f.latin==latin) return f.font;
        fonts.push_back({px,bold,latin,makeFont(px,latin,bold)});
        return fonts.back().font;
    }

public:
    Graphics g;
    float scale;
    int clipTop=0,clipBottom=1000;
    Canvas(HDC dc,float scale,bool english):english(english),g(dc),scale(scale) {
        g.SetPageUnit(Gdiplus::UnitPixel);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.ScaleTransform(scale,scale);
    }
    ~Canvas(){for(auto& f:fonts) DeleteObject(f.font);}
    int physical(float logical) const {return int(std::lround(logical*scale));}

    void path(GraphicsPath& p,RGB24 fill,RGB24 edge,float width) {
        SolidBrush b(rgb(fill));g.FillPath(&b,&p);
        if(width>0){Pen pen(rgb(edge),width);pen.SetLineJoin(Gdiplus::LineJoinRound);g.DrawPath(&pen,&p);}
    }
    void box(Rect r,RGB24 col,float radius=0,RGB24 edge=0,float width=0) {
        float k=width*.5f,x=r.x+k,y=r.y+k,w=r.w-width,h=r.h-width;
        if(radius<=0){SolidBrush b(rgb(col));g.FillRectangle(&b,x,y,w,h);return;}
        float d=std::min({std::max(1.f,2*radius-width),w,h});
        GraphicsPath p;
        p.AddArc(x,y,d,d,180.f,90.f);p.AddArc(x+w-d,y,d,d,270.f,90.f);
        p.AddArc(x+w-d,y+h-d,d,d,0.f,90.f);p.AddArc(x,y+h-d,d,d,90.f,90.f);p.CloseFigure();
        path(p,col,edge,width);
    }
    void dot(float x,float y,float w,float h,RGB24 col) {
        SolidBrush b(rgb(col));g.FillEllipse(&b,x,y,w,h);
    }
    void line(float x,float y,float a,float b,RGB24 c,float width=1.25f) {
        Pen pen(rgb(c),width);pen.SetLineCap(Gdiplus::LineCapRound,Gdiplus::LineCapRound,Gdiplus::DashCapRound);
        g.DrawLine(&pen,x,y,a,b);
    }
    // DrawTextW gets native Chinese/English font linking and crisp text at fractional scales.
    void label(const Text& s,Rect r,RGB24 col,float size=13,bool bold=false,UINT align=DT_LEFT,bool wrap=false) {
        if(s.empty()||r.y>=clipBottom||r.y+r.h<=clipTop)return;
        HDC dc=g.GetHDC();
        int save=SaveDC(dc);
        IntersectClipRect(dc,physical(r.x),physical(clipTop),physical(r.x+r.w),physical(clipBottom));
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,native(col));
        RECT b={physical(r.x),physical(r.y),physical(r.x+r.w),physical(r.y+r.h)};
        SelectObject(dc,face(size,bold,english&&std::none_of(s.begin(),s.end(),[](wchar_t ch){return ch>=0x2e80;})));
        if(wrap){
            // DT_WORDBREAK alone can clip a complete long token in the archive.
            TEXTMETRICW metric{};
            GetTextMetricsW(dc,&metric);
            size_t pos=0;
            while(pos<s.size()&&b.top<b.bottom){
                int fit=0;
                SIZE extent{};
                if(!GetTextExtentExPointW(dc,s.data()+pos,int(s.size()-pos),b.right-b.left,&fit,nullptr,&extent))break;
                if(!fit)break;
                if(s[pos+fit-1]>=0xd800&&s[pos+fit-1]<=0xdbff)--fit;
                if(!fit)break;
                TextOutW(dc,b.left,b.top,s.data()+pos,fit);
                b.top+=metric.tmHeight;pos+=size_t(fit);
            }
        }else{
            UINT flags=DT_NOPREFIX|align|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS;
            DrawTextW(dc,s.c_str(),int(s.size()),&b,flags);
            TEXTMETRICW metric{};
            if(bold&&scale>1.5f&&GetTextMetricsW(dc,&metric)&&metric.tmWeight<FW_SEMIBOLD){
                OffsetRect(&b,1,0);
                DrawTextW(dc,s.c_str(),int(s.size()),&b,flags);
            }
        }
        RestoreDC(dc,save);g.ReleaseHDC(dc);
    }
    // Small tabby peeking over the box. Coordinates use the original 32 x 30 point outline.
    void cat() {
        auto saved=g.Save();g.TranslateTransform(17.f,11.f);
        const RGB24 ink=0x543824,fur=0xffd691,cream=0xfff7dc;
        GraphicsPath p;
        p.AddBezier(4,14,4,9,3,3,5,3);p.AddBezier(5,3,7,3,9,5,11,7);p.AddBezier(11,7,13,6,19,6,21,7);
        p.AddBezier(21,7,23,5,25,3,27,3);p.AddBezier(27,3,29,3,28,9,28,14);p.AddBezier(28,14,36,29,-4,29,4,14);
        p.CloseFigure();path(p,fur,ink,1.3f);
        dot(9.5f,15,13,8,cream);dot(9.2f,12.5f,2.6f,3.4f,ink);dot(20.2f,12.5f,2.6f,3.4f,ink);
        for(int i=12;i<=18;i+=3)dot(float(i),7.3f,2,i==15?4.f:2.5f,0xb48d5e);
        dot(14.5f,16.4f,3,2,ink);
        box({1,20,30,8},0xf3ce74,2.5f,ink,1.2f);
        for(float x:{8.5f,23.5f}) {dot(x-3.9f,17.8f,7.8f,6.9f,ink);dot(x-2.8f,18.9f,5.6f,4.7f,cream);}
        g.Restore(saved);
    }
    void mark(Mark m,int cx,int cy,RGB24 col,float side=16) {
        auto saved=g.Save();g.TranslateTransform(cx-side/2,cy-side/2);g.ScaleTransform(side/16,side/16);
        GraphicsPath p;
        auto bar=[&](float a,float b,float c,float d){line(a,b,c,d,col,1.3f);};
        Pen pen(rgb(col),1.22f);
        switch(m) {
        case Mark::close:bar(3,3,13,13);bar(3,13,13,3);break;
        case Mark::down:bar(2.5f,5.5f,8,11);bar(8,11,13.5f,5.5f);break;
        case Mark::up:bar(2.5f,10.5f,8,5);bar(8,5,13.5f,10.5f);break;
        case Mark::check:bar(2,8,6.5f,12);bar(6.5f,12,14,3);break;
        case Mark::water:p.AddBezier(8,1,6,4,0,10,5,14);p.AddBezier(5,14,7,16,15,15,12,8);p.CloseFigure();path(p,col,0,0);break;
        case Mark::leaf:p.AddBezier(1,2,5,5,15,0,14,10);p.AddBezier(14,10,12,7,8,9,5,6);p.AddBezier(5,6,7,10,13,7,16,14);
            p.AddLine(16,14,15,15);p.AddLine(15,15,12,12);p.AddBezier(12,12,5,16,-1,10,1,2);path(p,col,0,0);break;
        case Mark::tune:
            for(int n=0;n<3;++n){float y=4.f*n+4,x=10.f-5*(n%2);bar(1,y,x-2,y);bar(x+2,y,15,y);g.DrawEllipse(&pen,x-1.45f,y-1.45f,2.9f,2.9f);}break;
        case Mark::bell:case Mark::muted:
            p.AddBezier(2,12,6,10,2,3,8,2);p.AddBezier(8,2,14,3,10,10,14,12);p.CloseFigure();g.DrawPath(&pen,&p);
            bar(7,14,9,14);if(m==Mark::muted)bar(1,1,15,15);break;
        case Mark::more:for(int x=1;x<15;x+=5)dot(float(x),6.6f,2.8f,2.8f,col);break;
        case Mark::trash:bar(2,4,14,4);bar(6,2,10,2);bar(4,5,5,14);bar(12,5,11,14);bar(5,14,11,14);bar(8,7,8,12);break;
        case Mark::sort:bar(5,2,5,14);bar(2,5,5,2);bar(8,5,5,2);bar(11,2,11,14);bar(8,11,11,14);bar(14,11,11,14);break;
        case Mark::enter:case Mark::back:
            bar(2,9,12,9);bar(2,9,6,5);bar(2,9,6,13);bar(13,8,13,m==Mark::enter?3:14);
            if(m==Mark::enter)bar(9,3,13,3);break;
        }
        g.Restore(saved);
    }
};
} // namespace paper
} // namespace paw
