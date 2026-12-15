#pragma once
#include "SecretPose.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include "SecretVector.hpp"

// The same two 60 Hz passes recorded from the desktop cat, expanded on demand.
namespace secretart {
using namespace Gdiplus;

struct Contact {
    bool live=false;
    float x=0, y=0, tilt=0;
};

struct Ink {
    Color body = Color(255,0,0,0), edge = Color(255,0,0,0), shadow;
    float alpha=1, width=1, dx=0, dy=0, blur=0;
    GraphicsState saved{};
    Color shade(Color c, float intensity=1) const {
        return Color(BYTE(c.GetA()*alpha*intensity+.5f),c.GetR(),c.GetG(),c.GetB());
    }
};

struct Reader {
    const Word* src;
    float value(float scale=64) { return static_cast<std::int16_t>(*src++) / scale; }
    PointF point() { float x=value(); return PointF(x,value()); }
    RectF rect() {
        auto a=point(), size=point();
        return RectF(a.X,a.Y,size.X,size.Y);
    }
    Color color() {
        Word rg=*src++, ba=*src++;
        return Color(BYTE(ba),BYTE(rg>>8),BYTE(rg),BYTE(ba>>8));
    }
};

inline void inkPath(Graphics& g, GraphicsPath& path, const Ink& ink, int mode) {
    if (mode!=22) {
        if (ink.blur>0) {
            auto saved=g.Save();
            g.TranslateTransform(ink.dx,ink.dy);
            SolidBrush shade(ink.shade(ink.shadow,.62f));
            g.FillPath(&shade,&path);
            for(int i=3;i>=1;--i) {
                Pen rim(ink.shade(ink.shadow,.15f),ink.blur*.68f*i);
                rim.SetLineJoin(LineJoinRound);
                g.DrawPath(&rim,&path);
            }
            g.Restore(saved);
        }
        SolidBrush brush(ink.shade(ink.body));
        g.FillPath(&brush,&path);
    }
    if (mode!=21) {
        Pen pen(ink.shade(ink.edge),ink.width);
        pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        pen.SetLineJoin(LineJoinRound);
        g.DrawPath(&pen,&path);
    }
    path.Reset();
}

inline void glow(Graphics& g,Reader& r,const Ink& ink) {
    PointF center=r.point(), end=r.point();
    float radius=r.value();
    auto c=ink.shade(r.color());
    if(radius<=0 || !c.GetA()) return;
    GraphicsPath disk;
    disk.AddEllipse(end.X-radius,end.Y-radius,radius*2,radius*2);
    PathGradientBrush brush(&disk);
    brush.SetCenterPoint(center);
    brush.SetCenterColor(c);
    Color edge(0,c.GetR(),c.GetG(),c.GetB());
    INT n=1;
    brush.SetSurroundColors(&edge,&n);
    g.FillPath(&brush,&disk);
}

inline void replay(Graphics& g, const Word* words, unsigned size, Contact live, bool darkPortrait) {
    Reader r{words};
    const auto entry=g.Save();
    Ink stack[MaxDepth];
    unsigned depth=0;
    GraphicsPath path(FillModeWinding);
    PointF current{};
    while (r.src<words+size) {
        Ink& ink=stack[depth];
        Word op=*r.src++;
        switch(op) {
        case 1:
            stack[depth+1]=ink;
            stack[++depth].saved=g.Save();
            break;
        case 2:g.Restore(ink.saved);--depth;break;
        case 3:{ auto q=r.point();g.TranslateTransform(q.X,q.Y);break; }
        case 4:{
            float x=r.value(1024), y=r.value(1024);
            g.ScaleTransform(x==0?.0001f:x,y==0?.0001f:y);
            break;
        }
        case 5:g.RotateTransform(r.value(4096)*57.29578f); break;
        case 6:ink.alpha=r.value(1024); break;
        case 7:ink.alpha=1; break; // Group opacity is applied once by draw().
        case 8:break;
        case 9:{
            ink.body=r.color();
            if(darkPortrait && ink.body.GetValue()==0xffffdfa5u) ink.body=Color(255,0x35,0x30,0x44);
            break;
        }
        case 10:{
            ink.edge=r.color();
            // Dedicated portrait eye swatch, independent from the frame outline.
            if(ink.edge.GetValue()==0xff523947u) ink.edge=darkPortrait ? Color(255,255,226,170) : Color(255,82,57,70);
            break;
        }
        case 11:ink.width=r.value();break;
        case 12:current=r.point();path.StartFigure();break;
        case 13:{auto p=r.point();path.AddLine(current,p);current=p;break;}
        case 14:{
            auto a=r.point(),b=r.point(),p=r.point();
            path.AddBezier(current,a,b,p);
            current=p;
            break;
        }
        case 15:{
            auto a=r.point(),p=r.point();
            PointF b((current.X+2*a.X)/3,(current.Y+2*a.Y)/3);
            PointF c((p.X+2*a.X)/3,(p.Y+2*a.Y)/3);
            path.AddBezier(current,b,c,p);
            current=p;
            break;
        }
        case 16:path.CloseFigure();break;
        case 17:path.Reset();break;
        case 18:path.AddEllipse(r.rect());break;
        case 19:case 20:{
            SolidBrush brush(ink.shade(ink.body));
            if (op==19) g.FillEllipse(&brush,r.rect());
            else g.FillRectangle(&brush,r.rect());
            break;
        }
        case 21:case 22:case 23:inkPath(g,path,ink,op);break;
        case 24:g.SetClip(&path,CombineModeIntersect);path.Reset();break;
        case 25:g.SetClip(r.rect(),CombineModeIntersect);break;
        case 26:ink.dx=r.value();ink.dy=r.value();ink.blur=r.value();ink.shadow=r.color();break;
        case 27:glow(g,r,ink);break;
        case 28:{
            auto reference=r.point();
            float k=r.value(1024);
            if(live.live) g.TranslateTransform((live.x-reference.X)*k,(live.y-reference.Y)*k);
            break;
        }
        case 29:{
            float angle=r.value(4096),k=r.value(1024);
            if(live.live) g.RotateTransform((live.tilt-angle)*k*57.29578f);
            break;
        }
        }
    }
    g.Restore(entry);
}

inline void draw(Graphics& g,const SecretPose& p,bool behind,bool darkCoat,Contact contact={}) {
    if (p.id<0 || p.id>=70 || p.gain<=0 || !std::isfinite(p.elapsed)) return;
    if(p.dreamClock>=0 && p.isSleep()) {
        // The archived vector track includes its own opening/closing fades.
        // Loop inside the fully drawn interval, dissolving into its first beat.
        SecretPose a=p;
        a.dreamClock=-1;
        const float start=1.82f, last=static_cast<float>(cs_duration(p.id))-1.86f;
        constexpr float fade=.54f;
        const float period=last-start-fade;
        a.elapsed=p.dreamClock<last ? p.dreamClock :
            start+fade+std::fmod(p.dreamClock-last,period);
        draw(g,a,behind,darkCoat,contact);
        if(a.elapsed>last-fade){
            float k=(a.elapsed-last+fade)/fade;
            a.elapsed=start+k*fade;
            a.gain*=k*k*(3-2*k);
            draw(g,a,behind,darkCoat,contact);
        }
        return;
    }
    auto track=Tracks[p.id*2+(behind?1:0)];
    if(!track.frames) return;
    Word words[MaxWords];
    unsigned size=unpack(words,track,p.elapsed);
    if(!size) return;
    // The recorded tracks contain at most one group per layer and no painting
    // outside that group. A single composite keeps overlapping shapes together
    // while fading a thought cloud or interrupting a clip.
    static constexpr unsigned char args[]={0,0,0,2,2,1,1,0,0,2,2,1,2,2,6,4,0,0,4,4,4,0,0,0,0,4,5,7,3,2};
    float alpha=std::min(1.f,p.gain);
    for(unsigned i=0;i<size;i+=1+args[words[i]]) {
        if(words[i]==6 && i+2<size && words[i+2]==7) {
            alpha*=words[i+1]/1024.f;
            break;
        }
    }
    bool dark=darkCoat && p.is("snapshot");
    if (alpha<=0) return;
    if (alpha>=.999f) {replay(g,words,size,contact,dark);return;}
    Bitmap bitmap(720,640,PixelFormat32bppPARGB);
    {
        Graphics layer(&bitmap);
        layer.Clear(Color(0,0,0,0));
        layer.ScaleTransform(2.f,2.f);
        layer.SetSmoothingMode(SmoothingModeHighQuality);
        layer.SetPixelOffsetMode(PixelOffsetModeHighQuality);
        replay(layer,words,size,contact,dark);
    }
    ColorMatrix matrix{};
    for(int i=0;i<5;++i) matrix.m[i][i]=i==3?alpha:1.f;
    ImageAttributes attr;
    attr.SetColorMatrix(&matrix);
    g.DrawImage(&bitmap,RectF(0.f,0.f,360.f,320.f),0.f,0.f,720.f,640.f,UnitPixel,&attr);
}
} // namespace secretart

inline void drawSecretArt(Gdiplus::Graphics& g,const SecretPose& p,bool behindPaws,bool darkCoat) {
    secretart::draw(g,p,behindPaws,darkCoat);
}

// Follow the live head rather than the recorded neutral reference when a
// feather or a snowflake touches a nose, or when a leaf lands on a crown.
template<class Physics,class Skin,class Point>
inline void drawSecretArt(Gdiplus::Graphics& g,const SecretPose& p,bool behindPaws,bool darkCoat,
                          const Physics& f,const Skin& skin,Point center) {
    bool crown=p.is("leaf");
    if(!crown && !p.is("feather") && !p.is("icicle")) {
        drawSecretArt(g,p,behindPaws,darkCoat);
        return;
    }
    float yaw=f.headYaw.value*.5f, pitch=f.headPitch.value*.36f;
    float x=29*std::sin(yaw), y=8.2f*std::cos(pitch)+29*std::cos(yaw)*std::sin(pitch);
    if (crown) { x=6*std::sin(yaw); y=-34.2f+4*std::sin(pitch); }
    else if(skin.hasPhotoHead) {
        for(const auto& d:skin.decorations) {
            if(!d.photoHead || d.pixelWidth<=0 || d.pixelHeight<=0) continue;
            x=d.offsetX+(d.photoNose.x-.5f)*d.pixelWidth*d.scale*.5f+14*std::sin(yaw);
            y=11+d.offsetY+(d.photoNose.y-.5f)*d.pixelHeight*d.scale*.5f+15*std::sin(pitch);
            break;
        }
    }
    float tilt=f.headTilt.value, scale=skin.shape.headScale;
    float u=center.x+scale*(x*std::cos(tilt)-y*std::sin(tilt));
    float v=center.y+scale*(y*std::cos(tilt)+x*std::sin(tilt));
    secretart::draw(g,p,behindPaws,darkCoat,{true,u,v,tilt});
}
