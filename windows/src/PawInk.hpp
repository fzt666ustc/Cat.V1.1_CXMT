#pragma once
#include "PawBook.hpp"
#include "PawPanelInk.hpp"
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <memory>

namespace paw::ink {
using namespace Gdiplus;
using P=PointF;
using Box=RectF;
inline Color tint(unsigned rgb,int alpha=255) {return Color((UINT(alpha)<<24) | rgb);}
inline void shape(GraphicsPath& path,Box b,float r) {
    float d=std::min({2*r,b.Width,b.Height});
    path.AddArc(b.X,b.Y,d,d,180.f,90.f);path.AddArc(b.GetRight()-d,b.Y,d,d,270.f,90.f);
    path.AddArc(b.GetRight()-d,b.GetBottom()-d,d,d,0.f,90.f);
    path.AddArc(b.X,b.GetBottom()-d,d,d,90.f,90.f);path.CloseFigure();
}
inline void fill(Graphics& g,GraphicsPath& p,Color c) {SolidBrush b(c);g.FillPath(&b,&p);}
inline void outline(Graphics& g,GraphicsPath& p,Color c,float w=1) {Pen pen(c,w);pen.SetLineJoin(LineJoinRound);g.DrawPath(&pen,&p);}
inline void rect(Graphics& g,Box r,float rad,Color c) {GraphicsPath p;shape(p,r,rad);fill(g,p,c);}
inline void dot(Graphics& g,float x,float y,float rx,float ry,Color c) {SolidBrush b(c);g.FillEllipse(&b,x-rx,y-ry,2*rx,2*ry);}
inline void line(Graphics& g,P a,P b,Color c,float w=1) {
    Pen pen(c,w);pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);g.DrawLine(&pen,a,b);
}
// Keep layout independent of the matrix inherited from the pet or the
// appearance preview. GDI+ DrawString can scale fallback CJK glyphs twice
// under rotation. Rasterize in an untransformed DC and transform the ink
// just once. A grayscale mask also avoids ClearType halos on transparent notes.
struct Lettering {
    std::wstring label;
    int width=0,height=0,size=0;
    bool bold=false;
    ARGB color=0;
    std::vector<ARGB> pixels;
    static constexpr int factor=3;

    bool raster() {
        int w=width+size*2,h=height+size*2;
        HDC dc=CreateCompatibleDC(nullptr);
        if(!dc)return false;
        BITMAPINFO bi{};
        bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
        bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
        void* raw=nullptr;
        HBITMAP image=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&raw,nullptr,0);
        if(!image){DeleteDC(dc);return false;}
        auto oldImage=SelectObject(dc,image);
        SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
        auto src=static_cast<ARGB*>(raw);
        std::fill(src,src+w*h,0u);
        const bool latin=std::all_of(label.begin(),label.end(),[](wchar_t ch){return ch<128;});
        auto fontName=latin?L"Segoe UI" : ::paw::paper::cjkFace();
        const int limit=std::max(1,size*9/10);
        for(int px=size;px>=limit;) {
            HFONT f=CreateFontW(-px,0,0,0,bold?FW_BOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,fontName);
            if(!f)break;
            auto oldFont=SelectObject(dc,f);
            auto measure=[&](const std::wstring& s){
                SIZE extent{};GetTextExtentPoint32W(dc,s.c_str(),int(s.size()),&extent);return extent;
            };
            std::wstring s=label;
            auto extent=measure(s);
            if(extent.cx>width && px>limit) {
                SelectObject(dc,oldFont);DeleteObject(f);
                px=std::max(limit,int(px*width/extent.cx));
                continue;
            }
            // Trim by grapheme rather than cutting a surrogate/combined glyph.
            if(extent.cx>width) {
                size_t end=label.size();
                do {
                    int clusters=length(label.substr(0,end));
                    while(end) {
                        int reduced=length(label.substr(0,--end));
                        if(reduced>=0&&reduced<clusters)break;
                    }
                    s=label.substr(0,end)+L"…";extent=measure(s);
                }while(end&&extent.cx>width);
            }
            TextOutW(dc,(w-extent.cx)/2,(h-extent.cy)/2,s.c_str(),int(s.size()));
            SelectObject(dc,oldFont);DeleteObject(f);break;
        }
        GdiFlush();
        int l=w,t=h,r=-1,b=-1;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x)if(src[y*w+x]&0xffffff) {
            l=std::min(l,x);r=std::max(r,x);t=std::min(t,y);b=std::max(b,y);
        }
        if(l<=r&&t<=b) {
            pixels.assign(width*height,0u);
            int dx=(width-1-l-r)/2,dy=(height-1-t-b)/2;
            for(int y=t;y<=b;++y)for(int x=l;x<=r;++x) {
                if(x+dx<0||x+dx>=width||y+dy<0||y+dy>=height)continue;
                unsigned alpha=((src[y*w+x]&255)*(color>>24)+127)/255;
                auto c=[&](int shift){return ((((color>>shift)&255)*alpha+127)/255)<<shift;};
                pixels[(y+dy)*width+x+dx]=(alpha<<24)|c(16)|c(8)|c(0);
            }
        }
        SelectObject(dc,oldImage);DeleteObject(image);DeleteDC(dc);
        return !pixels.empty();
    }
};
inline void text(Graphics& g,const std::wstring& value,Box box,float size,Color color,bool strong=true) {
    if(value.empty())return;
    constexpr int k=Lettering::factor;
    int w=int(std::lround(k*box.Width)),h=int(std::lround(k*box.Height)),px=int(std::lround(k*size));
    // Seven two-line notes, the lifted reminder and small tray/undo labels.
    // Cache raw pixels only, never own a GDI object beyond a frame.
    static Lettering cache[24];
    static unsigned next=0;
    Lettering* tile=nullptr;
    for(auto& c:cache)if(c.size==px&&c.width==w&&c.height==h&&c.bold==strong&&
            c.color==color.GetValue()&&c.label==value&&!c.pixels.empty()){tile=&c;break;}
    if(!tile) {
        tile=&cache[next++%24];
        *tile={value,w,h,px,strong,color.GetValue(),{}};
        if(!tile->raster())return;
    }
    Bitmap img(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(tile->pixels.data()));
    auto state=g.Save();
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.DrawImage(&img,box,0.f,0.f,float(w),float(h),UnitPixel);
    g.Restore(state);
}

// Greetings, the clock and paper reminders share the same geometry, ink
// and entrance/exit curves. Reminder text stays out of greeting history.
inline float speechAlpha(double age,double duration) {
    return float(std::clamp(std::min(age/.4,(duration-age)/.4),0.,1.));
}
struct SpeechBubble {
    std::wstring label;
    RectF measured{};
    float width=0,height=0;
    bool showClock=false,fullText=false;
    float scaleX=0,scaleY=0;
    static constexpr float clockSize=12,clockGap=8,textLimit=294;
    float iconSpace=0;

    static void center(StringFormat& format) {
        format.SetAlignment(StringAlignmentCenter);
        format.SetLineAlignment(StringAlignmentCenter);
    }
    bool empty() const {return label.empty();}
    void clear() {*this={};}
    void start(std::wstring value,bool clock,bool keepAll) {
        label=std::move(value);
        showClock=clock;fullText=keepAll;
        iconSpace=showClock?clockSize+clockGap:0;
        scaleX=scaleY=0;
    }
    void measureAt(float sx,float sy) {
        // Glyph metrics depend on the pixel grid at the current pet scale.
        // Measure again on resize, not on every frame of the 40 second hold.
        if(empty() || (sx==scaleX && sy==scaleY))return;
        scaleX=sx;scaleY=sy;
        Bitmap probe(1,1,PixelFormat32bppPARGB);
        Graphics g(&probe);
        g.ScaleTransform(sx,sy);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Font font(paper::speechFace(),18,FontStyleBold,UnitPixel);
        StringFormat format;center(format);
        // Measure all rows after substituting a name. A wide name or a
        // second occasion can push a greeting beyond the old three lines.
        // Private reminders have a separate surface outside the pet canvas.
        measured={};
        g.MeasureString(label.c_str(),-1,&font,RectF(0,0,textLimit-iconSpace,fullText?512.f:278.f),&format,&measured);
        width=std::clamp(measured.Width+iconSpace+40.f,95.f,340.f);
        height=std::clamp(measured.Height+26.f,32.f,fullText?538.f:304.f);
    }
    float left(float headX,float canvasWidth) const {
        return std::clamp(headX-width/2,10.f,canvasWidth-width-10.f);
    }
    float top(float headY,float headScale) const {
        return std::max(3.f,headY-38.f*headScale-height-16.f);
    }
    RectF textBounds(float x,float y,bool health) const {
        // Keep deliberately balanced health lines in the same centered layout
        // width used by MeasureString. A tighter second pass can wrap them again.
        if (health) return RectF(x+(width-textLimit)*.5f,y+3,textLimit,height-6);
        return RectF(x+10+iconSpace,y+3,width-20-iconSpace,height-6);
    }
    void drawGreeting(Graphics& g,float x,float top,double age,double duration,bool health=false) const {
        const float alpha=speechAlpha(age,duration);
        if(label.empty()||alpha<.01f)return;
        const float y=top+(1-alpha)*5.f;
        Font font(paper::speechFace(),18,FontStyleBold,UnitPixel);
        StringFormat format;center(format);
        GraphicsPath pill;
        constexpr float corner = 24.0f;
        pill.AddArc(x, y, corner, corner, 180, 90);
        pill.AddArc(x + width - corner, y, corner, corner, 270, 90);
        pill.AddArc(x + width - corner, y + height - corner, corner, corner, 0, 90);
        pill.AddArc(x, y + height - corner, corner, corner, 90, 90);
        pill.CloseFigure();
        SolidBrush backdrop(Color(static_cast<BYTE>(230 * alpha), 24, 24, 26));
        SolidBrush foreground(Color(static_cast<BYTE>(255 * alpha), 255, 255, 255));
        const auto state = g.Save();
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.FillPath(&backdrop, &pill);
        if (showClock) {
            const float iconX = x + (width - measured.Width - iconSpace) / 2.0f;
            const float middleY = y + height / 2.0f;
            const float iconY = middleY - clockSize / 2.0f;
            const float middleX = iconX + clockSize / 2.0f;
            Pen clock(Color(static_cast<BYTE>(255 * alpha), 255, 255, 255), 1.35f);
            clock.SetStartCap(LineCapRound);
            clock.SetEndCap(LineCapRound);
            g.DrawEllipse(&clock, iconX, iconY, clockSize, clockSize);
            g.DrawLine(&clock, middleX, middleY - 3.0f, middleX, middleY);
            g.DrawLine(&clock, middleX, middleY, middleX + 2.5f, middleY + 1.5f);
            g.DrawLine(&clock, iconX + 0.1f, iconY + 0.5f, iconX + 2.0f, iconY - 1.0f);
            g.DrawLine(&clock, iconX + 10.0f, iconY - 1.0f, iconX + 11.9f, iconY + 0.5f);
        }
        g.DrawString(label.c_str(), -1, &font, textBounds(x,y,health),
            &format, &foreground);
        g.Restore(state);
    }
};

inline void pawprint(Graphics& g,float x,float y,float scale,Color c){
    auto state=g.Save();g.TranslateTransform(x,y);g.ScaleTransform(scale,scale);
    dot(g,0,2,4,2.8f,c);dot(g,0,.8f,2.4f,2,c);
    for(float s:{-1.f,1.f}){dot(g,1.8f*s,-3,1.25f,1.65f,c);dot(g,4.75f*s,-1,1.1f,1.4f,c);}
    g.Restore(state);
}
inline void tray(Graphics& g,int n,bool highlight) {
    auto rim=tint(0x875029),shine=tint(0xfff2c9);
    dot(g,1,17,22,3,tint(0x372110,65));
    GraphicsPath bin;shape(bin,{-22,-15,44,32},3.4f);
    fill(g,bin,tint(0xca944f));outline(g,bin,rim);
    for(int i=0;i<3;i++) {
        auto state=g.Save();g.RotateTransform(i==0?6.f:i==1?-4.f:2.f);
        GraphicsPath s;shape(s,{-19.f,-20.f+i*4.f,38,20},1.6f);
        fill(g,s,tint(i==0?0xffcc70:i==1?0xffe39d:0xfff0bf));
        outline(g,s,tint(0xb37839),.8f);
        line(g,{-17.f,-19.f+i*4.f},{17.f,-19.f+i*4.f},shine,.65f);
        g.Restore(state);
    }
    GraphicsPath pocket;pocket.AddLine(-22.f,-8.f,-10.f,-8.f);
    pocket.AddBezier(-10.f,-8.f,-7.f,-2.f,6.f,-2.f,10.f,-8.f);
    pocket.AddLine(10.f,-8.f,22.f,-8.f);pocket.AddLine(22.f,-8.f,21.f,14.f);
    pocket.AddArc(15.f,11.f,6.f,6.f,0.f,90.f);pocket.AddLine(18.f,17.f,-18.f,17.f);
    pocket.AddArc(-21.f,11.f,6.f,6.f,90.f,90.f);pocket.CloseFigure();
    LinearGradientBrush b(P(0,-8),P(0,18),tint(0xffdfa0),tint(0xd99a51));
    g.FillPath(&b,&pocket);outline(g,pocket,highlight?tint(0x5c9f62):rim,highlight?2:1);
    line(g,{-18,15.5f},{18,15.5f},tint(0xffdfac),.8f);
    pawprint(g,-5,5,.98f,tint(0x8e532b,179));
    dot(g,13,6,8.2f,8.2f,shine);line(g,{9,6},{17,6},rim,1.7f);line(g,{13,2},{13,10},rim,1.7f);
    if(n){
        dot(g,-16,-12,8.5f,8.5f,shine);dot(g,-16,-12,7.3f,7.3f,tint(0xad5931));
        text(g,std::to_wstring(n),{-23.7f,-20,15.4f,16},n>9?8.f:10.f,tint(0xffffff));
    }
}
inline void paperPath(GraphicsPath& shapePath,int style) {
    if(style==1) {
        shapePath.AddBezier(-43.f,12.f,-44.f,-8.f,-37.f,-25.f,-33.f,-23.f);
        shapePath.AddLine(-33.f,-23.f,-21.f,-16.f);
        shapePath.AddBezier(-21.f,-16.f,-12.f,-18.5f,12.f,-18.5f,21.f,-16.f);
        shapePath.AddLine(21.f,-16.f,33.f,-23.f);
        shapePath.AddBezier(33.f,-23.f,37.f,-25.f,44.f,-8.f,43.f,12.f);
        shapePath.AddBezier(43.f,12.f,43.f,26.f,26.f,23.f,0.f,23.f);
        shapePath.AddBezier(0.f,23.f,-26.f,23.f,-43.f,26.f,-43.f,12.f);
        shapePath.CloseFigure();
    } else if(style==0) {
        shapePath.AddArc(-43.f,-23.f,6.f,6.f,180.f,90.f);shapePath.AddArc(37.f,-23.f,6.f,6.f,270.f,90.f);
        shapePath.AddLine(43.f,14.f,34.f,23.f);shapePath.AddArc(-43.f,17.f,6.f,6.f,90.f,90.f);shapePath.CloseFigure();
    } else shape(shapePath,{-43,-23,86,46},5);
}

// A fast interior covers the text. Only probe the shared path near the
// outline, where the folded corner or two ears can expose another note.
inline bool onPaper(float x,float y,int style) {
    if(std::abs(x)>44 || y>24 || y< -27)return false;
    if(std::abs(x)<=38 && std::abs(y)<=15)return true;
    if(style==0 && y< -18) {
        constexpr float sn=.06975647f,cs=.99756405f;
        if(std::abs(x*cs-(y+22)*sn)<=12 && std::abs(x*sn+(y+22)*cs)<=3)return true;
    }
    if(style==2 && y< -22 && y>= -24.75f && std::abs(x)<=31 &&
       std::abs(std::remainder(x-6,12.f))<=.75f)return true;
    GraphicsPath outline;
    paperPath(outline,style);
    return outline.IsVisible(x,y)!=FALSE;
}
inline void paper(Graphics& g,const std::wstring& title,const std::wstring& time,int color,int style,bool late=false,bool pinned=false) {
    static constexpr unsigned palette[][4]={{0xfff9da,0xffe9a1,0xf0b452,0x74501c},{0xf0faff,0xc9e9fa,0x72bbeb,0x255e89},
                                          {0xfff4f5,0xffd2df,0xf49cb5,0x97465c},{0xeffff6,0xc9eedc,0x6dc7aa,0x216a59}};
    const auto* c=palette[std::clamp(color,0,3)];
    GraphicsPath shapePath;
    paperPath(shapePath,style);
    auto state=g.Save();g.TranslateTransform(.75f,2.f);fill(g,shapePath,tint(0x392419,48));g.Restore(state);
    LinearGradientBrush b(P(0,-24),P(0,24),tint(c[0]),tint(c[1]));
    g.FillPath(&b,&shapePath);outline(g,shapePath,tint(style==3?0x302f2c:c[3],style==3?255:155),style==3?1.25f:.8f);
    if(style==0) {
        auto tape=g.Save();g.TranslateTransform(0,-22);g.RotateTransform(-4);
        rect(g,{-12,-3,24,6},.65f,tint(c[2],222));
        for(float x=-10;x<11;x+=5)line(g,{x-1,-2.5f},{x+1,2.5f},tint(0xffffff,130),1.35f);
        g.Restore(tape);
        GraphicsPath folded;folded.AddLine(34.f,23.f,34.f,16.f);folded.AddLine(34.f,14.f,43.f,14.f);folded.CloseFigure();fill(g,folded,tint(c[2],166));
    } else if(style==1) {
        for(float x:{-1.f,1.f}){
            P p[]={{31*x,-18},{28*x,-14},{35*x,-11}};SolidBrush blush(tint(0xe68d87,142));g.FillPolygon(&blush,p,3);
            for(int j=0;j<2;j++)line(g,{30*x,-8.f+j*3},{36*x,-9.f+5*j},tint(c[3],140),.7f);
        }
    } else if(style==2){
        rect(g,{-42,-22,84,8},3,tint(c[2],145));
        for(float x=-30;x<=30;x+=12) {
            dot(g,x,-18,1.8f,1.8f,tint(c[3],160));
            line(g,{x,-24},{x,-18},tint(0x6d594a),1.45f);
        }
        line(g,{-37,0},{37,0},tint(c[3],61),.6f);
    }
    if(late||pinned) {
        line(g,{-31,-20},{-32,-15},tint(0x815435),1.4f);
        dot(g,-31,-20,4,4,tint(late?0xc34b39:0xce8b24));
        dot(g,-32,-21,1.25f,1.25f,tint(0xffe3c8));
    }
    const float top=style==2?-14.f:style==1?-15.f:-16.5f;
    const float tw=style==1?56.f:76.f;
    if(late) {
        // Keep the time and the title legible even on the smallest paper.
        outline(g,shapePath,tint(0xb53627),1.7f);
        const float width=style==1?55.f:69.f;
        rect(g,{-width*.5f,top,width,14.f},6.f,tint(0xad3024));
        text(g,time,{-width*.5f+1,top,width-2,14.f},10.75f,tint(0xffffff));
    } else text(g,time,{-tw*.5f,top,tw,14.f},style==3?12.f:10.75f,tint(c[3]));
    text(g,title,{-38,0,76,19},style==3?15.7f:12.75f,tint(0x29272a));
}
// Cache only the two built-in examples as premultiplied pixels. Their text
// and shapes stay sharp at maximum size without running font layout per move.
struct SamplePaper {
    static constexpr int k=4, width=94*k, height=58*k;
    std::vector<ARGB> pixels;
    int style=-1;
    bool english=false;
    void prepare(int i,int kind,bool en){
        if(style==kind&&english==en)return;
        pixels.assign(width*height,0);
        Bitmap tile(width,height,width*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data()));
        Graphics tmp(&tile);tmp.SetPageUnit(UnitPixel);tmp.SetSmoothingMode(SmoothingModeAntiAlias);
        tmp.TranslateTransform(width*.5f,height*.5f);tmp.ScaleTransform(k,k);
        paper(tmp,i?(en?L"Tea break":L"喝杯热茶"):(en?L"Water lily":L"记得浇花"),i?L"15:30":L"09:20",i?1:0,kind);
        tmp.Flush(FlushIntentionSync);
        style=kind;english=en;
    }
};
inline void sample(Graphics& g,const NotePreview& p,bool en){
    static SamplePaper cards[2];
    for(int i=0;i<2;i++){
        if(!(p.sheets&(1u<<i)))continue;
        auto s=g.Save();g.TranslateTransform(i?274.f:96.f,72);
        g.RotateTransform(i?p.tiltR:p.tiltL);
        g.ScaleTransform(p.size*.011f,p.size*.011f);
        auto& card=cards[i];card.prepare(i,p.style,en);
        Bitmap tile(card.width,card.height,card.width*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(card.pixels.data()));
        g.SetInterpolationMode(InterpolationModeBilinear);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        g.DrawImage(&tile,Box(-47.f,-29.f,94.f,58.f),0.f,0.f,float(card.width),float(card.height),UnitPixel);
        g.Restore(s);
    }
}
}
