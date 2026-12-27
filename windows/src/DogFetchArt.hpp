#pragma once
// Action artwork and upper-muzzle masks from PotePup 0.2.0.
// Copyright (c) 2026 chanke17 and PotePup Contributors, MIT. See DogFetch/LICENSE.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <algorithm>
using std::min;
using std::max;
#include <gdiplus.h>
#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "../../shared/SkinSpec.hpp"

namespace dogfetch {
using G = Gdiplus::Graphics;
using Color = Gdiplus::Color;
using Image = std::unique_ptr<Gdiplus::Bitmap>;
using JSON = skinjson::Value;
constexpr double pi = 3.14159265358979323846;
constexpr double rad = pi / 180;
inline double limit(double x, double lo = 0, double hi = 1) { return std::max(lo,std::min(hi,x)); }
inline double ease(double u) { double t=limit(u); return t*t*(3-2*t); }
// All world coordinates are physical screen pixels with y increasing downward.
// Only the final parked disc is painted in the owner's unrotated 360 x 320 canvas.
struct V {
    double x=0, y=0;
    V operator+(V b) const { return {x+b.x,y+b.y}; }
    V operator-(V b) const { return {x-b.x,y-b.y}; }
    V operator*(double n) const { return {x*n,y*n}; }
    V facing(double sign) const { return {sign*x,y}; }
    V rotate(double a) const { double c=std::cos(a),s=std::sin(a);return {x*c-y*s,x*s+y*c}; }
    double length() const { return std::hypot(x,y); }
    POINT point() const { return {std::lround(x),std::lround(y)}; }
};
inline V vec(POINT p) {return {double(p.x),double(p.y)};}
inline V mix(V a,V b,double t){return a+(b-a)*t;}
struct Box {
    double x=0,y=0,r=0,b=0;
    double w() const {return r-x;}
    double h() const {return b-y;}
    V mid() const {return {(x+r)*.5,(y+b)*.5};}
    bool contains(V p) const {return p.x>=x&&p.x<=r&&p.y>=y&&p.y<=b;}
    Box inset(double dx,double dy) const {return {x+dx,y+dy,r-dx,b-dy};}
    Box intersect(Box a) const {return {max(x,a.x),max(y,a.y),min(r,a.r),min(b,a.b)};}
    V pin(V p) const {return {limit(p.x,x,r),limit(p.y,y,b)};}
    void add(V p) {x=min(x,p.x);y=min(y,p.y);r=max(r,p.x);b=max(b,p.y);}
    static Box around(V p,double dx,double dy){return {p.x-dx,p.y-dy,p.x+dx,p.y+dy};}
    static Box from(RECT q){return {double(q.left),double(q.top),double(q.right),double(q.bottom)};}
};

inline const JSON& field(const JSON& obj,const char* key) {
    static const JSON blank;
    const auto* v=obj.get(key); return v?*v:blank;
}
inline double num(const JSON& obj,const char* key,double def=0){
    const auto& n=field(obj,key);return n.type==JSON::JNumber&&std::isfinite(n.n)?n.n:def;
}
inline V pairOf(const JSON& obj) {return {num(obj,"x"),num(obj,"y")};}
inline int rgb(const JSON& val, int def=-1) {
    const auto& s=val.s;
    if(s.size()!=7||s[0]!='#')return def;
    int out=0;
    for(size_t i=1;i<7;i++){
        char c=s[i];
        int n=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;
        if(n<0)return def;
        out=out*16+n;
    }
    return out;
}

enum FrameId { Extended,Gathered,Leap,Trot,CarryingLong,CarryingShort,FrameCount };
enum class Phase { Ready,Sprint,Jump,Scoop,Turn,Return,SetDown };
struct Pose {
    V dog,plate,joint;
    Phase phase=Phase::Ready;
    double side=1,pivot=0,step=0,stride=0,reach=0,dip=0,jump=0,spin=0,angle=-.11,flash=0;
    bool held=false;
    double shadowLift()const{return phase==Phase::Jump?25*jump:phase==Phase::Sprint?8*reach:8*step;}
    FrameId frame() const {
        if(phase==Phase::Sprint)return std::sin(stride)>=-.05?Extended:Gathered;
        if(phase==Phase::Jump)return Leap;
        if(phase!=Phase::Return||reach<=.12)return Trot;
        constexpr FrameId sequence[]={CarryingLong,Trot,CarryingShort,Trot};
        return sequence[int(std::abs(stride)*2/pi)%4];
    }
};

// Project each dye into full pose coordinates, including the cropped upper
// muzzle. Alpha and dark outline pixels are preserved. No source file changes.
struct Coat {
    enum Zone { Fur,Face,Chest,Hind,Saddle,Crown,Ear,Inner,Tail,Tip,Socks,Muzzle,Cheeks };
    struct Dye {Zone zone; double color[3],strength,depth;};
    std::vector<Dye> dyes;
    bool shepherd;
    void add(Zone z,int color,double strength,double depth=.5){
        if(color<0||strength<=0)return;
        dyes.push_back({z,{double(color&255),double((color>>8)&255),double(color>>16)},limit(strength),limit(depth)});
    }
    Coat(int id,int breed,const JSON& pack):shepherd(breed==5){
        static constexpr int original[]={0xfee3c4,0xfefdfb,0x888081,0x9a7b6d,0xfff8ef,0xd98f4b};
        static constexpr int gallery[]={0xf0c594,0xfbf0e2,0xb87252,0xd98f4b};
        int base=rgb(field(field(pack,"palette"),"furPrimary"),id>=6?gallery[id-6]:original[breed]);
        if(base!=original[breed])add(Fur,base,.78);
        const JSON& diy=field(pack,"diyZones");
        const char* zones[]={"faceBase","chestBelly","hindLeg","backSaddle","crown","earsOuter","earsInner","tailBase","tailTip","pawSocks"};
        for(int i=0;i<10;++i){
            auto& z=field(i==9?diy:field(diy,"furZones"),zones[i]);
            if(field(z,"enabled").b)add(Zone(i+1),rgb(field(z,"color")),num(z,"strength",.85),
                                     num(z,"depth",num(z,"length",num(z,"ratio",.5))));
        }
        const auto& m=field(diy,"muzzle");const auto& c=field(diy,"cheeks");
        if(!field(m,"style").s.empty()&&field(m,"style").s!="none")
            add(Muzzle,rgb(field(m,"color"),0x2a221f),num(m,"opacity",.92),num(m,"rx",28)/56);
        if(!field(c,"style").s.empty()&&field(c,"style").s!="none")
            add(Cheeks,rgb(field(c,"color"),0xf29b9b),num(c,"opacity",.55),num(c,"size",1)/2);
    }
    static double weight(const Dye& d,double x,double y,V crown,V nose){
        double dx=x-crown.x,dy=y-crown.y;
        auto soft=[](double t){return limit(t*12+.5);};
        double head=soft(.215-std::hypot(dx,dy*.73)),tail=soft(.29-x)*soft(.55-y);
        switch(d.zone){
            case Face:return head;
            case Crown:return head*soft(.08-dy);
            case Saddle:return (1-head)*(1-tail)*soft(.27+.45*d.depth-y);
            case Chest:return (1-head)*soft(x-.34)*soft(y-.38)*soft(.78-y);
            case Hind:return soft(.46-x)*soft(y-.5);
            case Ear:return head*soft(-.04-dx)*soft(.13-dy);
            case Inner:return head*soft(-.075-dx)*soft(.065-dy);
            case Tail:return tail;
            case Tip:return tail*soft(.29*d.depth-x);
            case Socks:return soft(y-1+.45*d.depth);
            case Muzzle:return limit(2.1*(1-std::hypot((x-nose.x+.019)/.07,(y-nose.y+.049)/.079)/(.55+.9*d.depth)));
            case Cheeks:{
                double cx=crown.x+(nose.x-crown.x)*.24,cy=crown.y+(nose.y-crown.y)*.79;
                return limit(1.5*(1-std::hypot((x-cx)/.045,(y-cy)/.041)/(.55+.9*d.depth)));
            }
            default:return 1;
        }
    }
    void apply(BYTE* p,double x,double y,V crown,V nose,FrameId id) const {
        if(p[3]<8||(!shepherd&&dyes.empty()))return;
        double col[]={double(p[0]),double(p[1]),double(p[2])};
        double light=(.299*col[2]+.587*col[1]+.114*col[0])/255;
        if(light<.20)return;
        if(shepherd&&!(col[2]-col[1]>38&&col[2]>155)){
            double depth=id==Extended||id==CarryingLong?.52+(x-.5)*.08:
                         id==Gathered||id==CarryingShort?.47+(.5-x)*.22:
                         id==Leap?.48+(.5-x)*.63:.49+(.5-x)*.13;
            double jaw=ease((1.13-std::hypot((x-nose.x+.015)/.13,(y-nose.y+.046)/.15))*1.9);
            double mask=max(jaw,max(ease((.34-x)/.11),ease((depth-y+.11)/.19))*ease((.78-light)/.20));
            constexpr double ink[]={.84,.94,1.12},tan[]={86,154,224};
            for(int k=0;k<3;k++)col[k]=tan[k]*limit(.32+light*.74,.38,1.08)*(1-mask)+ink[k]*255*limit(light*.34,.11,.26)*mask;
        }
        if(!(x>.74&&col[2]>140&&col[2]-col[1]>35&&col[1]-col[0]<25)){
            for(const auto& d:dyes){
                double w=weight(d,x,y,crown,nose)*d.strength*limit((light-.2)*6);
                for(int k=0;k<3;k++)col[k]+=(d.color[k]*(.32+.84*light)-col[k])*w;
            }
        }
        for(int k=0;k<3;k++)p[k]=BYTE(std::lround(limit(col[k],0,255)));
    }
};

inline Image readPng(const std::string& uri){
    std::vector<uint8_t> bytes;
    int w=0,h=0;
    if(uri.size()>512*1024||!skinjson::base64Decode(uri,bytes)||
       !skinjson::pngSize(bytes,w,h)||w>512||h>512)return {};
    IStream* stream=nullptr;
    if(FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&stream)))return {};
    ULONG written=0;
    LARGE_INTEGER zero{};
    Image pixels;
    if(SUCCEEDED(stream->Write(bytes.data(),ULONG(bytes.size()),&written))&&written==bytes.size()&&
        SUCCEEDED(stream->Seek(zero,STREAM_SEEK_SET,nullptr))){
        Gdiplus::Bitmap src(stream);
        if(src.GetLastStatus()==Gdiplus::Ok&&int(src.GetWidth())==w&&int(src.GetHeight())==h){
            pixels.reset(src.Clone(0,0,w,h,PixelFormat32bppARGB));
            if(!pixels||pixels->GetLastStatus()!=Gdiplus::Ok||pixels->GetPixelFormat()!=PixelFormat32bppARGB){
                Image out(new Gdiplus::Bitmap(w,h,PixelFormat32bppARGB));
                G g(out.get());
                g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
                g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
                g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
                if(g.DrawImage(&src,0,0,w,h)==Gdiplus::Ok)pixels=std::move(out);else pixels.reset();
            }
        }
    }
    stream->Release();
    return pixels;
}

struct Frame {
    Image body,snout,border;
    Box full,mask;
    V mouth,center;
    double tilt=0,balance=0,registration=0;
    std::vector<V> bounds;
    bool load(const JSON& m,FrameId id,V adjust,const Coat& coat,bool outline){
        full={0,0,num(m,"w"),num(m,"h")};
        if(full.w()<1||full.h()<1||full.w()>640||full.h()>640)return false;
        auto& jaw=field(m,"mouthAnchor");
        V nose=pairOf(jaw),head=pairOf(field(m,"headCrown"));
        mouth=nose+adjust;tilt=num(jaw,"rot")*rad;
        nose={nose.x/full.w(),nose.y/full.h()};
        head={head.x/full.w(),head.y/full.h()};
        auto& crop=field(m,"snoutBox");
        double x=num(crop,"x"),y=num(crop,"y");
        mask={x,y,x+num(crop,"w"),y+num(crop,"h")};
        body=readPng(field(m,"img").s);
        if(!body)return false;
        if(id!=Extended&&id!=Gathered){
            if(mask.w()<1||mask.h()<1||mask.x<0||mask.y<0||mask.r>full.w()+1||mask.b>full.h()+1)return false;
            snout=readPng(field(m,"snoutMask").s);
            if(!snout)return false;
        }
        double mass=0;center={};bounds.clear();
        for(auto* image:{body.get(),snout.get()}){
            if(!image)continue;
            const bool main=image==body.get();
            const int w=int(image->GetWidth()),h=int(image->GetHeight());
            const Box area=main?full:mask;
            std::vector<BYTE> alpha(size_t(w*h));
            Gdiplus::BitmapData map{};
            Gdiplus::Rect rect(0,0,w,h);
            if(image->LockBits(&rect,Gdiplus::ImageLockModeRead|Gdiplus::ImageLockModeWrite,PixelFormat32bppARGB,&map)!=Gdiplus::Ok)return false;
            for(int i=0;i<w;i++){
                int top=-1,bottom=-1;
                for(int j=0;j<h;j++){
                    auto* p=static_cast<BYTE*>(map.Scan0)+j*map.Stride+i*4;
                    if(p[3]<8)continue;
                    V pixel{area.x+(i+.5)*area.w()/w,area.y+(j+.5)*area.h()/h};
                    coat.apply(p,pixel.x/full.w(),pixel.y/full.h(),head,nose,id);
                    if(!main||p[3]<16)continue;
                    if(top<0)top=j;
                    bottom=j;mass+=p[3];center=center+pixel*double(p[3]);
                    alpha[j*w+i]=p[3];
                }
                if(bottom>=0){
                    double u=(i+.5)*area.w()/w;
                    bounds.push_back({u,top*area.h()/h});bounds.push_back({u,(bottom+1)*area.h()/h});
                }
            }
            image->UnlockBits(&map);
            if(main&&outline&&!makeBorder(w,h,alpha))return false;
        }
        if(mass<1)return false;
        center=center*(1/mass);
        balance=std::atan2(mouth.x-center.x,center.y-mouth.y);
        return true;
    }
    bool makeBorder(int w,int h,const std::vector<BYTE>& alpha){
        // A small opaque sticker border. Seam-free even while rotating
        // the source frame and the snout together.
        Image output(new Gdiplus::Bitmap(w+8,h+8,PixelFormat32bppARGB));
        Gdiplus::BitmapData map{};
        Gdiplus::Rect padded(0,0,w+8,h+8);
        if(output->LockBits(&padded,Gdiplus::ImageLockModeWrite,PixelFormat32bppARGB,&map)!=Gdiplus::Ok)return false;
        for(int j=-4;j<h+4;j++){
            auto* row=static_cast<BYTE*>(map.Scan0)+(j+4)*map.Stride;
            for(int i=-4;i<w+4;i++){
                int a=0;
                for(int dy=-3;dy<=3&&a<255;dy++)for(int dx=-3;dx<=3;dx++){
                    if(i+dx<0||i+dx>=w||j+dy<0||j+dy>=h||dx*dx+dy*dy>10)continue;
                    a=max(a,int(alpha[(j+dy)*w+i+dx]));
                }
                auto* p=row+4*(i+4);p[0]=p[1]=p[2]=255;p[3]=BYTE(a);
            }
        }
        if(output->UnlockBits(&map)!=Gdiplus::Ok)return false;
        border=std::move(output);
        return true;
    }
    bool ensureBorder(){
        if(border)return true;
        if(!body)return false;
        const int w=int(body->GetWidth()),h=int(body->GetHeight());
        std::vector<BYTE> alpha(size_t(w*h));
        Gdiplus::Rect r(0,0,w,h);
        Gdiplus::BitmapData map{};
        if(body->LockBits(&r,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&map)!=Gdiplus::Ok)return false;
        for(int y=0;y<h;++y){
            const auto* row=static_cast<const BYTE*>(map.Scan0)+y*map.Stride;
            for(int x=0;x<w;++x)if(row[4*x+3]>=16)alpha[y*w+x]=row[4*x+3];
        }
        if(body->UnlockBits(&map)!=Gdiplus::Ok)return false;
        return makeBorder(w,h,alpha);
    }
    double pitch(const Pose& p)const{
        switch(p.phase){
            case Phase::Sprint:return -3.8*rad*std::sin(p.stride);
            case Phase::Jump:return p.held?registration+(12*rad-registration)*p.jump:(4+8*p.jump)*rad;
            case Phase::Turn:return -balance*p.pivot;
            case Phase::Return:return registration-(.8+4.3*std::cos(p.stride))*p.reach*rad;
            default:return 27*rad*p.dip;
        }
    }
    Box ink(const Pose& p,double art)const{
        const auto pin=snout?mouth:center;
        const auto delta=snout?p.joint:V{};
        const double angle=pitch(p),s=std::sin(angle)*art,c=std::cos(angle)*art;
        Box box{1e6,1e6,-1e6,-1e6};
        for(auto q:bounds){
            q=q-pin;
            box.add({delta.x+p.side*(c*q.x-s*q.y),delta.y+s*q.x+c*q.y});
        }
        return box;
    }
};

struct Atlas {
    std::array<Frame,FrameCount> frames;
    double size=1;
    bool showBorder=true;
    bool load(int id,const JSON* skin,bool outline){
        showBorder=outline;
        id=std::clamp(id,0,9);
        constexpr int base[]={0,1,2,3,4,5,0,1,2,5};
        const int breed=base[id];
        constexpr const char* names[]={"golden","samoyed","husky","malamute","jack_russell","husky"};
        constexpr const char* actions[]={"run_extend","run_gather","midair_leap","trot_carry","carry_extend","carry_gather"};
        static constexpr V offsets[]={{8,1},{8,1},{9,0},{9,1},{9,1},{9,0}};
        constexpr double scale[]={.900,.980,.990,1.020,.785,.865};
        wchar_t path[32768];
        DWORD n=GetModuleFileNameW(nullptr,path,32768);
        if(!n||n>=32768)return false;
        const std::wstring exe(path,n);
        const auto file=exe.substr(0,exe.find_last_of(L"\\/")+1)+L"DogFetch\\poses.js";
        HANDLE f=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        LARGE_INTEGER length{};DWORD got=0;
        std::string bytes;
        if(GetFileSizeEx(f,&length)&&length.QuadPart>20&&length.QuadPart<4*1024*1024){
            bytes.resize(size_t(length.QuadPart));
            if(!ReadFile(f,bytes.data(),DWORD(bytes.size()),&got,nullptr)||got!=bytes.size())bytes.clear();
        }
        CloseHandle(f);
        static const std::string prefix="window.DogFetchPoses=";
        if(bytes.compare(0,prefix.size(),prefix)!=0)return false;
        const auto end=bytes.find_last_of('}');if(end==std::string::npos)return false;
        bytes.resize(end+1);bytes.erase(0,prefix.size());
        JSON root,empty;
        std::string error;
        if(!skinjson::Parser(bytes).parseDocument(root,error))return false;
        const auto& poses=field(field(root,names[breed]),"poses");
        const auto& pack=skin?*skin:empty;
        const auto& prop=field(pack,"proportions");
        const double reference=breed==4?.8:1;
        size=scale[breed]*limit(num(prop,"bodyScale",reference),.3,2)/reference*std::sqrt(limit(num(prop,"headScale",1),.65,1.4));
        Coat coat(id,breed,pack);
        for(int i=0;i<FrameCount;i++){
            frames[i]=Frame{};
            if(!frames[i].load(field(poses,actions[i]),FrameId(i),offsets[breed],coat,outline))return false;
        }
        for(auto i:{Leap,CarryingLong,CarryingShort})frames[i].registration=frames[Trot].balance-frames[i].balance;
        return true;
    }
};

inline void oval(G& g,Color color,float x,float y,float rx,float ry){
    Gdiplus::SolidBrush brush(color);g.FillEllipse(&brush,x-rx,y-ry,2*rx,2*ry);
}
inline void disc(G& g,double angle,double spin,double flash=0){
    auto save=g.Save();
    g.RotateTransform(float(angle/rad));
    oval(g,Color(255,255,255),0,0,30.5f,15.5f);
    oval(g,Color(89,47,41),0,0,29,14);
    oval(g,Color(198,67,46),0,0,27.5f,12.2f);
    oval(g,Color(89,47,41),0,-2.7f,28.1f,10.9f);
    Gdiplus::LinearGradientBrush face(Gdiplus::PointF(0,-13),Gdiplus::PointF(0,8),Color(255,195,107),Color(255,97,63));
    g.FillEllipse(&face,-27.f,-12.9f,54.f,20.4f);
    Gdiplus::Pen ring(Color(255,240,199),2.1f),gloss(Color(255,255,255),2.6f);
    g.DrawEllipse(&ring,-20.f,-8.4f,40.f,12.8f);
    for(int i=0;i<3;i++)g.DrawArc(&gloss,-23.7f,-11.1f,47.4f,18.f,float(spin/rad+120*i),40.f);
    oval(g,Color(255,247,219),0,-1,4.1f,2);
    for(int i=-1;i<2;i++)oval(g,Color(255,247,219),3.8f*i,i? -4.f:-5.f,1.4f,1.1f);
    if(flash>.01){
        Gdiplus::Pen white(Color(255,255,255),5),yellow(Color(255,183,39),2.6f);
        for(int i=0;i<8;i++){
            float x=float(std::cos(i*pi*.25+.22)),y=float(std::sin(i*pi*.25+.22));
            for(auto* pen:{&white,&yellow})g.DrawLine(pen,x*35,y*24,x*float(35+flash*9),y*float(24+flash*9));
        }
    }
    g.Restore(save);
}
inline void blit(G& g,Gdiplus::Bitmap* img,Box rect){
    g.DrawImage(img,Gdiplus::RectF(float(rect.x),float(rect.y),float(rect.w()),float(rect.h())),
        0.f,0.f,float(img->GetWidth()),float(img->GetHeight()),Gdiplus::UnitPixel);
}
// Paint the orange disc under the upper muzzle, all in one transform. The
// physical diameter is independent of body and head customization.
inline void runner(G& g,const Atlas& atlas,double art,const Pose& p){
    const Frame& f=atlas.frames[p.frame()];
    const auto ink=f.ink(p,art);
    const auto anchor=f.snout?f.mouth:f.center;
    auto save=g.Save();
    oval(g,Color(BYTE(43-25*p.jump),56,42,32),float(ink.mid().x),float(ink.b+p.shadowLift()),
         float(ink.w()*(.46-.13*p.jump-.04*p.pivot)),float(5-2*p.jump));
    if(f.snout)g.TranslateTransform(float(p.joint.x),float(p.joint.y));
    g.ScaleTransform(float(p.side*art),float(art));
    g.RotateTransform(float(f.pitch(p)/rad));
    g.TranslateTransform(float(-anchor.x),float(-anchor.y));
    if(atlas.showBorder&&f.border)blit(g,f.border.get(),f.full.inset(-4*f.full.w()/f.body->GetWidth(),-4*f.full.h()/f.body->GetHeight()));
    blit(g,f.body.get(),f.full);
    if(p.held&&f.snout){
        auto inner=g.Save();
        g.TranslateTransform(float(f.mouth.x),float(f.mouth.y));
        g.ScaleTransform(float(1/art),float(1/art));
        disc(g,f.tilt*(1-p.pivot)+f.balance*p.pivot*p.pivot,0,p.flash);
        g.Restore(inner);
        blit(g,f.snout.get(),f.mask);
    }
    g.Restore(save);
}
} // namespace dogfetch
