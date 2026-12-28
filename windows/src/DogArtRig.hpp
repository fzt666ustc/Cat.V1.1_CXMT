#pragma once
// PotePup pack geometry. The desktop renderer and the offline workshop use
// identical PNG bytes. Script wrappers are stripped as data, never evaluated.
#include "CatRenderer.hpp"

#if defined(__clang__) && defined(CAT_COMPACT_BUILD)
#define DOG_SAMPLE_INLINE [[clang::always_inline]]
#else
#define DOG_SAMPLE_INLINE
#endif

namespace dogart {
using Json = skinjson::Value;
using Pixel = Gdiplus::ARGB;
using Graphics = Gdiplus::Graphics;
using Color = Gdiplus::Color;
using Rect = Gdiplus::RectF;
using Path = Gdiplus::GraphicsPath;
constexpr float rad = 0.01745329252f;
inline float clamp(float x,float a=0,float b=1){return std::clamp(x,a,b);}
inline float smooth(float x){x=clamp(x);return x*x*(3-2*x);}
inline Pt mix(Pt a,Pt b,float t){return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};}
inline Pt offset(Pt p,float x,float y){return {p.x+x,p.y+y};}

struct Mat {
    float a=1,b=0,c=0,d=1,x=0,y=0;
    DOG_SAMPLE_INLINE Pt operator()(Pt p)const{return {a*p.x+c*p.y+x,b*p.x+d*p.y+y};}
    Mat operator*(Mat r)const{
        Pt q=(*this)({r.x,r.y});
        return {a*r.a+c*r.b,b*r.a+d*r.b,a*r.c+c*r.d,b*r.c+d*r.d,q.x,q.y};
    }
    Mat inv()const{
        float det=a*d-b*c;
        return {d/det,-b/det,-c/det,a/det,(c*y-d*x)/det,(b*x-a*y)/det};
    }
    void apply(Graphics& g)const{Gdiplus::Matrix m(a,b,c,d,x,y);g.MultiplyTransform(&m);}
};
inline Mat tr(float x,float y){return {1,0,0,1,x,y};}
inline Mat scale(float x,float y){return {x,0,0,y};}
inline Mat rot(float r){float c=std::cos(r),s=std::sin(r);return {c,s,-s,c};}
inline Mat pivot(Pt p,float r,float sx=1,float sy=1){return tr(p.x,p.y)*rot(r)*scale(sx,sy)*tr(-p.x,-p.y);}
inline const Json& at(const Json& data,const char* name){
    static const Json empty;
    const Json* v=data.get(name);
    return v?*v:empty;
}
inline float num(const Json& data,const char* name,float d=0){
    const Json& v=at(data,name);
    return v.type==Json::JNumber && std::isfinite(v.n)?float(std::clamp(v.n,-8192.,8192.)):d;
}
inline Pt pt(const Json& obj,const char* name,Pt def={}){
    auto& v=at(obj,name);
    return {num(v,"x",num(v,"cx",def.x)),num(v,"y",num(v,"cy",def.y))};
}
inline Color col(const Json& obj,const char* name,Pixel fallback=0x302219,size_t i=0){
    auto& v=at(obj,name);
    const auto& s=(v.type==Json::JArray && i<v.items.size())?v.items[i].s:v.s;
    Pixel rgb=fallback;
    if(s.size()==7 && s[0]=='#'){
        char* e=nullptr;
        auto v=std::strtoul(s.c_str()+1,&e,16);
        if(e==s.c_str()+7)rgb=v;
    }
    return Color(rgb|0xFF000000u);
}
inline Color opacity(Color c,float weight){
    return Color(BYTE(clamp(weight)*255),c.GetR(),c.GetG(),c.GetB());
}
inline Color tone(Color a,Color b,float t){
    t=clamp(t);
    auto f=[=](float a,float b){return BYTE(a+(b-a)*t);};
    return Color(255,f(a.GetR(),b.GetR()),f(a.GetG(),b.GetG()),f(a.GetB(),b.GetB()));
}
inline bool parse(const std::string& s,Json& out){
    if(s.size()>36*1024*1024)return false;
    std::string err;
    return skinjson::Parser(s).parseDocument(out,err);
}
inline bool builtin(const std::wstring& where,bool keyboard,int index,Json& obj){
    std::wstring path=where+(keyboard?L"\\DogArt\\keyboards.js":L"\\DogArt\\packs.js");
    auto file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER size{};
    DWORD n=0;
    std::string s;
    if(GetFileSizeEx(file,&size) && size.QuadPart>4 && size.QuadPart<8*1024*1024){
        s.resize(size.LowPart);
        if(!ReadFile(file,s.data(),size.LowPart,&n,nullptr))n=0;
    }
    CloseHandle(file);
    const std::string prefix=keyboard?"window.SangouDogKeyboards=":"window.SangouDogPacks=";
    if(n!=s.size()||s.compare(0,prefix.size(),prefix)!=0||s.back()!='\n'||s[s.size()-2]!=';')return false;
    Json list;
    if(!parse(s.substr(prefix.size(),s.size()-prefix.size()-2),list)||list.type!=Json::JArray||
       index<0||size_t(index)>=list.items.size())return false;
    obj=std::move(list.items[size_t(index)]);
    return true;
}

// PotePup 0.2.0 gallery curves, in unpremultiplied sRGB. An imported dog
// carries its own baked palette, even if its id matches a gallery preset.
inline Pixel gallery(Pixel c,int coat){
    float a=float(c>>24);
    if(!a||coat<6||coat>9)return c;
    float r=((c>>16)&255)*255/a,g=((c>>8)&255)*255/a,b=(c&255)*255/a;
    float l=(.299f*r+.587f*g+.114f*b)/255;
    if(coat==9){r*=1.01f;g*=.99f;b*=.96f;}
    else if(coat==8){
        if(l<.23f||l>.86f||std::max({r,g,b})-std::min({r,g,b})>64)return c;
        float mid=std::sin((l-.23f)/.63f*180*rad);
        r*=1+.28f*mid;g*=1-.04f*mid;b*=1-.24f*mid;
    }else{
        float w=clamp((l-.24f)/.25f);
        r*=1-(coat==6?.04f:.01f)*w;g*=1-(coat==6?.13f:.06f)*w;b*=1-(coat==6?.25f:.14f)*w;
    }
    auto mul=[=](float v){return Pixel(clamp(v,0,255)*a/255+.5f);};
    return (c&0xFF000000u)|(mul(r)<<16)|(mul(g)<<8)|mul(b);
}
struct Texture {
    int w=0,h=0;
    std::vector<Pixel> pixels;
    bool read(const Json& src,int coat){
        std::vector<uint8_t> bytes;
        if(src.s.size()>4*1024*1024||!skinjson::base64Decode(src.s,bytes)||
           !skinjson::pngSize(bytes,w,h)||w<2||h<2||w>2048||h>2048)return false;
        IStream* stream=nullptr;
        if(FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&stream)))return false;
        ULONG count=0;
        bool ok=SUCCEEDED(stream->Write(bytes.data(),ULONG(bytes.size()),&count)) && count==bytes.size()
            && SUCCEEDED(stream->Seek({},STREAM_SEEK_SET,nullptr));
        if(ok){
            Gdiplus::Bitmap image(stream,FALSE);
            ok=image.GetLastStatus()==Gdiplus::Ok && int(image.GetWidth())==w && int(image.GetHeight())==h;
            if(ok){
                Gdiplus::BitmapData locked{};
                Gdiplus::Rect bounds(0,0,w,h);
                ok=image.LockBits(&bounds,Gdiplus::ImageLockModeRead,PixelFormat32bppPARGB,&locked)==Gdiplus::Ok;
                if(ok){
                    pixels.resize(w*h);
                    for(int y=0;y<h;++y){
                        auto row=reinterpret_cast<const Pixel*>(static_cast<BYTE*>(locked.Scan0)+y*locked.Stride);
                        for(int x=0;x<w;++x)pixels[y*w+x]=gallery(row[x],coat);
                    }
                    image.UnlockBits(&locked);
                }
            }
        }
        stream->Release();
        return ok && std::any_of(pixels.begin(),pixels.end(),[](Pixel p){return p>0x10000000u;});
    }
    DOG_SAMPLE_INLINE static Pixel lerp(Pixel a,Pixel b,unsigned f){
        constexpr unsigned m=0x00ff00ffu;
        return ((((a&m)*(256-f)+(b&m)*f)>>8)&m)|
            (((((a>>8)&m)*(256-f)+((b>>8)&m)*f))&0xff00ff00u);
    }
    DOG_SAMPLE_INLINE Pixel sample(float u,float v)const{
        // Keep the final row and column addressable when blending four samples.
        u = u < 0 ? 0 : u > w-1 ? float(w-1) : u;
        v = v < 0 ? 0 : v > h-1 ? float(h-1) : v;
        int x = u > w-2 ? w-2 : int(u), y = v > h-2 ? h-2 : int(v);
        const auto* p=pixels.data()+y*w+x;
        unsigned f=unsigned((u-x)*256);
        return lerp(lerp(p[0],p[1],f),lerp(p[w],p[w+1],f),unsigned((v-y)*256));
    }
};

// Original v1 recipes can arrive unbaked from the Mac workshop. Resolve their
// watercolor masks once at import, never on top of the studio's baked pixels.
// PotePup zone_tinter.js, MIT, © 2026 chanke17 and PotePup Contributors.
inline void dye(Texture& tex,const Json& recipe,const Json& anc,int part){
    if(tex.pixels.empty())return;
    constexpr const char* names[]={"faceBase","chestBelly","hindLeg","backSaddle","crown",
                                    "earsOuter","earsInner","tailBase","tailTip"};
    constexpr Pixel defaults[]={0xe5b37a,0xecc08b,0xe4b278,0x332925,0x3b302b,0x352b27,0xe6a98a,0x352b27,0xfff9f0};
    struct Dye {int id;float rgb[3],strength,depth,ratio,light;};
    std::vector<Dye> zones;
    int first=part==0?0:part==1?7:5,count=part==0?5:2;
    for(int i=first;i<first+count;++i){
        auto& z=at(recipe,names[i]);if(!at(z,"enabled").b)continue;
        auto color=col(z,"color",defaults[i]);
        float r=color.GetR(),g=color.GetG(),b=color.GetB();
        zones.push_back({i,{r,g,b},clamp(num(z,"strength",.85f)),clamp(num(z,"depth",.52f)),
                          clamp(num(z,"ratio",.38f),.04f,.96f),(.299f*r+.587f*g+.114f*b)/255});
    }
    if(zones.empty())return;
    int w=tex.w,h=tex.h,x0=w,y0=h,x1=0,y1=0,hist[256]{},total=0;
    std::vector<float> lum(w*h,-1);
    for(int i=0;i<w*h;++i){
        auto p=tex.pixels[i];float a=float(p>>24);if(a<10)continue;
        int x=i%w,y=i/w;
        x0=std::min(x0,x);y0=std::min(y0,y);x1=std::max(x1,x);y1=std::max(y1,y);
        float l=(.299f*((p>>16)&255)+.587f*((p>>8)&255)+.114f*(p&255))/a;
        lum[i]=l;
        if(a>=165&&l>.27f){++hist[std::min(255,int(l*255))];++total;}
    }
    float median=.78f;
    if(total>16)for(int i=0,n=0;i<256;++i)if((n+=hist[i])>=total/2){median=clamp(i/255.f,.36f,.94f);break;}
    float bw=std::max(1,x1-x0),bh=std::max(1,y1-y0),tx=x0+bw*.86f,ty=y0+bh*.68f;
    float tailRadius=1,maxRim=6;
    std::vector<float> rim;
    if(part==1){
        for(int y=y0;y<=y1;y+=2)for(int x=x0;x<=x1;x+=2)
            if(lum[y*w+x]>=0)tailRadius=std::max(tailRadius,std::hypot(x-tx,y-ty));
    }else if(part>1){
        rim.resize(w*h);
        for(int i=0;i<w*h;++i)if(lum[i]>=0){
            rim[i]=1e6f;
            if(i%w)rim[i]=std::min(rim[i],rim[i-1]+1);
            if(i>=w)rim[i]=std::min(rim[i],rim[i-w]+1);
            if(i>=w&&i%w)rim[i]=std::min(rim[i],rim[i-w-1]+1.414f);
        }
        for(int i=w*h-1;i>=0;--i)if(rim[i]>0){
            if(i%w<w-1)rim[i]=std::min(rim[i],rim[i+1]+1);
            if(i+w<w*h)rim[i]=std::min(rim[i],rim[i+w]+1);
            if(i+w<w*h&&i%w<w-1)rim[i]=std::min(rim[i],rim[i+w+1]+1.414f);
            maxRim=std::max(maxRim,rim[i]);
        }
    }
    auto le=pt(anc,"leftEye"),re=pt(anc,"rightEye"),eyes=mix(le,re,.5f);
    auto neck=pt(anc,"neckPivot"),shoulder=pt(anc,"nearShoulder"),tail=pt(anc,"tailPivot"),base=pt(anc,"bodyBase");
    float angle=std::atan2(re.y-le.y,re.x-le.x),ux=std::cos(angle),uy=std::sin(angle);
    Pt spine=offset(neck,-30,4),hip=offset(tail,10,-12),mid=mix(spine,hip,.51f);
    float len=std::max(1.f,std::hypot(hip.x-spine.x,hip.y-spine.y)),along=std::max(62.f,len*.71f);
    Pt axis{(hip.x-spine.x)/len,(hip.y-spine.y)/len};
    Pt normal=axis.y>0?Pt{axis.y,-axis.x}:Pt{-axis.y,axis.x};
    float rib=clamp(((shoulder.x-mid.x)*normal.x+(shoulder.y-mid.y)*normal.y)/100,.82f,1.12f);
    auto edge=[](float a,float b,float x){return smooth((x-a)/(b-a));};
    for(int py=y0;py<=y1;++py)for(int px=x0;px<=x1;++px){
        int i=py*w+px;float light=lum[i];if(light<=.22f)continue;
        float weight=edge(.22f,.33f,light);
        if(light<.33f&&px>1&&py>1&&px+2<w&&py+2<h){
            float total=0,n=0;
            for(int offset:{-2,2,-2*w,2*w})if(lum[i+offset]>=0){total+=lum[i+offset];++n;}
            if(n>=3)weight*=1-edge(.1f,.22f,total/n-light)*.85f;
        }
        auto p=tex.pixels[i];float alpha=(p>>24)/255.f;
        float rgb[]={((p>>16)&255)/alpha,((p>>8)&255)/alpha,(p&255)/alpha};
        float x=(px+.5f)*416/w,y=(py+.5f)*416/h,shade=clamp(std::pow(light/median,.78f),.46f,1.34f);
        for(auto& z:zones){
            float mask=0;
            switch(z.id){
                case 0:{
                    float r=std::hypot((x-eyes.x+8)/86,(y-eyes.y-18)/80);
                    mask=(1-edge(neck.y-6,neck.y+26,y))*(1-edge(.86f,1.18f,r));break;
                }
                case 1:{
                    float front=(x-base.x-4)*.84f+(y-neck.y-62)*.16f;
                    float rear=(1-edge(base.x-18,base.x+26,x))*edge(shoulder.y+12,shoulder.y+42,y);
                    mask=edge(neck.y-4,neck.y+24,y)*edge(-16,26,front)*(1-rear);break;
                }
                case 2:{
                    float r=std::hypot((x-tail.x*.42f-base.x*.58f)/76,(y-base.y+32)/62);
                    mask=(1-edge(base.x+14,base.x+46,x))*edge(shoulder.y-22,shoulder.y+16,y)*(1-edge(.82f,1.18f,r));break;
                }
                case 3:{
                    float dx=x-mid.x,dy=y-mid.y;
                    float u=(dx*axis.x+dy*axis.y)/along,v=dx*normal.x+dy*normal.y;
                    float flank=(v+12+14*u*u-6*u)/((39+110*z.depth)*rib);
                    mask=1-edge(.76f,1.22f,std::hypot(u,flank));break;
                }
                case 4:{
                    float u=(x-eyes.x)*ux+(y-eyes.y)*uy,v=(x-eyes.x)*uy-(y-eyes.y)*ux;
                    mask=edge(.5f,14.5f,v)*(1-edge(48,74,std::abs(u+6)))*(1-edge(neck.y-14,neck.y+8,y));break;
                }
                case 5:case 6:{
                    float r=std::hypot(((px-x0)/bw-(part==3?.51f:.54f))/.27f,((py-y0)/bh-.56f)/.31f);
                    float inner=(1-edge(.62f,1.08f,r))*edge(.14f,.42f,rim[i]/maxRim);
                    mask=z.id==6?inner:1-inner*(zones.back().id==6?.45f:.82f);break;
                }
                default:{
                    float t=1-zones.back().ratio;
                    float tip=edge(std::max(0.f,t-.13f),std::min(.99f,t+.13f),std::hypot(px-tx,py-ty)/tailRadius);
                    mask=z.id==8?tip:zones.back().id==8?1-tip*.65f:1;break;
                }
            }
            float f=mask*weight*z.strength;if(f<=.001f)continue;
            float lift=std::min(.34f,(shade-1)*.86f)*(.42f+.58f*z.light);
            for(int c=0;c<3;++c){
                float target=shade<=1?z.rgb[c]*(.3f+.7f*shade):z.rgb[c]+(255-z.rgb[c])*lift;
                rgb[c]+=(target-rgb[c])*f;
            }
        }
        auto premul=[&](int j){return Pixel(clamp(rgb[j],0,255)*alpha+.5f);};
        tex.pixels[i]=(p&0xff000000u)|(premul(0)<<16)|(premul(1)<<8)|premul(2);
    }
}

struct Rig {
    Json skin,theme;
    Json anc,prop,pal,phys,person,diy;
    Texture core,tail,earL,earR;
    Color ink,leg,shade;
    Pt eyes,neck,base;
    Mat shape;
    float top=0,bottom=0;
    int coat=-1;
    bool import(const std::wstring& dir,int i,int keyboard,const Json* dog,const Json* keys){
        constexpr int baseIndex[]={0,1,2,3,4,5,0,1,2,5};
        if(dog)skin=*dog;
        else if(i<0||i>=10||!builtin(dir,false,baseIndex[i],skin))return false;
        if(keys)theme=*keys;
        else if(!builtin(dir,true,keyboard,theme))return false;
        if(at(skin,"packType").s!="skin"||num(skin,"schemaVersion")!=1||
           at(theme,"packType").s!="keyboard-theme"||num(theme,"schemaVersion")!=1||
           !skin.get("anchors")||!skin.get("placements")||!theme.get("keycaps"))return false;
        anc=at(skin,"anchors");prop=at(skin,"proportions");pal=at(skin,"palette");
        phys=at(skin,"physics");person=at(phys,"personality");diy=at(skin,"diyZones");
        coat=dog?-1:i;
        auto& parts=at(skin,"parts");
        if(!core.read(at(parts,"core"),coat)||!tail.read(at(parts,"tail"),coat))return false;
        if(!at(parts,"earLeft").s.empty()&&!earL.read(at(parts,"earLeft"),coat))return false;
        if(!at(parts,"earRight").s.empty()&&!earR.read(at(parts,"earRight"),coat))return false;
        if(diy.get("enabled")&&!at(diy,"enabled").b)diy=Json{};
        if(dog && at(diy,"furZonesBaked").type==Json::JBool && !at(diy,"furZonesBaked").b){
            const auto& recipe=at(diy,"furZones");
            dye(core,recipe,anc,0);dye(tail,recipe,anc,1);dye(earL,recipe,anc,2);dye(earR,recipe,anc,3);
        }
        static constexpr Pixel legs[]={0xefc595,0xf9ecdc,0xfef9f4,0xd98f4b};
        static constexpr Pixel shadows[]={0xd9a06b,0xe6ceb4,0xebe0d6,0xa86127};
        leg=coat>=6?Color(legs[coat-6]|0xff000000u):col(pal,"legPrimary",0xfde0bd);
        shade=coat>=6?Color(shadows[coat-6]|0xff000000u):col(pal,"legShade",0xf3c391);
        ink=col(pal,"ink");
        eyes=mix(pt(anc,"leftEye"),pt(anc,"rightEye"),.5f);
        neck=pt(anc,"neckPivot");base=pt(anc,"bodyBase");
        auto off=pt(prop,"bodyOffset");
        float sz=clamp(num(prop,"bodyScale",1),.3f,2);
        shape=tr(18+off.x,6+off.y)*pivot(base,0,sz,sz);
        top=clamp(num(at(skin,"neckWarp"),"yTop",140)+10,20,366);
        bottom=clamp(num(at(skin,"neckWarp"),"yBot",220)+10,top+8,414);
        // Keep only the small runtime controls and decoded texels.
        for(auto key:{"parts","_studioBase","_studioParts","_studioColors","frisbee"}){
            if(auto* child=skin.get(key))skin.items[size_t(child-skin.items.data())]=Json{};
        }
        return true;
    }
    Mat placement(const char* name)const{
        auto& obj=at(at(skin,"placements"),name);
        return pivot({num(obj,"cx"),num(obj,"cy")},num(obj,"rotDeg")*rad)*
            tr(num(obj,"x"),num(obj,"y"))*scale(num(obj,"w"),num(obj,"h"));
    }
};
} // namespace dogart
#undef DOG_SAMPLE_INLINE
