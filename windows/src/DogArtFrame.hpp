#pragma once
#include "DogArtRig.hpp"
#include "CjkFace.hpp"

// Preserve normal per-pixel inlining in size-optimized Clang builds.
#if defined(__clang__) && defined(CAT_COMPACT_BUILD)
#define DOG_FRAME_INLINE [[clang::always_inline]]
#else
#define DOG_FRAME_INLINE
#endif

namespace dogart {
inline void fill(Graphics& g,Path& p,Color c){Gdiplus::SolidBrush brush(c);g.FillPath(&brush,&p);}
inline void line(Graphics& g,Path& p,Color c,float width){
    Gdiplus::Pen pen(c,width);
    pen.SetLineJoin(Gdiplus::LineJoinRound);pen.SetStartCap(Gdiplus::LineCapRound);pen.SetEndCap(Gdiplus::LineCapRound);
    g.DrawPath(&pen,&p);
}
inline void oval(Graphics& g,Pt p,float rx,float ry,Color c){
    if(rx<=0||ry<=0)return;
    Gdiplus::SolidBrush brush(c);g.FillEllipse(&brush,p.x-rx,p.y-ry,rx*2,ry*2);
}
inline void label(Graphics& g,const std::wstring& s,float px,Color color,bool flip){
    if(s.empty())return;
    auto saved=g.Save();
    if(flip)g.ScaleTransform(-1.f,1.f);
    const auto* text=paw::paper::badgeText(s.c_str());
    Gdiplus::FontFamily font(*text>=0x4e00&&*text<=0x9fff?paw::paper::speechFace():paw::paper::latinFace());
    Gdiplus::Font type(font.IsAvailable()?&font:Gdiplus::FontFamily::GenericSansSerif(),
                       px,Gdiplus::FontStyleBold,Gdiplus::UnitPixel);
    Gdiplus::StringFormat format;
    format.SetAlignment(Gdiplus::StringAlignmentCenter);
    format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap|Gdiplus::StringFormatFlagsNoClip);
    Gdiplus::SolidBrush ink(color);
    g.DrawString(text,-1,&type,Gdiplus::PointF(0,0),&format,&ink);
    g.Restore(saved);
}
struct HitMap {
    int w=0,h=0;
    enum Kind:BYTE {Empty,Peripheral,Body,Tail,Head};
    std::vector<BYTE> mask;
    void reset(int width,int height){w=width;h=height;mask.assign(w*h,Empty);}
    BYTE read(Pt p)const{
        return p.x<0||p.y<0||p.x>=w||p.y>=h?BYTE(Empty):mask[int(p.y)*w+int(p.x)];
    }
    CatHitZone hit(Pt p)const{
        BYTE z=read(p);
        return z==Empty?CatHitZone::None:z==Head?CatHitZone::Head:CatHitZone::Body;
    }
    void bands(std::vector<Rect>& result)const{
        result.clear();
        // Preserve empty columns between the dog and a detached mouse.
        DOG_FRAME_INLINE for(int y=0;y<h;y+=8){
            int end=std::min(y+8,h),first=-1;
            for(int x=0;x<=w;++x){
                bool used=false;
                for(int j=y;j<end && x<w && !used;++j)used=mask[j*w+x]!=Empty;
                if(used && first<0)first=x;
                if(!used && first>=0){
                    result.emplace_back(float(first),float(y),float(x-first),float(end-y));
                    first=-1;
                }
            }
        }
    }
};

// A single premultiplied surface keeps neck triangles seamless and lets a
// transparent hole in a custom skin remain click-through on the desktop.
struct Frame {
    HitMap& hits;
    int k,w,h;
    std::vector<Pixel> pixels;
    Gdiplus::Bitmap image;
    Graphics g;
    Frame(HitMap& m,int width,int height,int sampling):hits(m),k(sampling),w(width*k),h(height*k),
        pixels(w*h),image(w,h,w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(pixels.data())),g(&image){
        m.reset(width,height);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g.ScaleTransform(float(k),float(k));
    }
    void flush(){g.Flush(Gdiplus::FlushIntentionSync);}
    void present(Graphics& dst,bool outline,BYTE kind,bool clear=false){
        flush();
        // The sticker is the dilated *external* silhouette, never separate
        // borders on each triangle or an opaque rectangle around a texture.
        if(outline){
            int r=k*2;
            std::vector<BYTE> alpha(w*h,0);
            DOG_FRAME_INLINE for(int y=0;y<h;++y){
                int start=-1;
                for(int x=0;x<=w;++x){
                    bool on=x<w && pixels[y*w+x]>=0x60000000u;
                    if(on && start<0)start=x;
                    if(!on && start>=0){
                        int lo=std::max(0,start-r),hi=std::min(w,x+r);
                        std::memset(alpha.data()+y*w+lo,255,hi-lo);
                        start=-1;
                    }
                }
            }
            DOG_FRAME_INLINE for(int y=0;y<h;++y)for(int x=0;x<w;++x){
                auto& v=pixels[y*w+x];
                unsigned add=255-(v>>24);
                if(!add)continue;
                if(alpha[(y-r>=0?y-r:0)*w+x]||alpha[y*w+x]||alpha[std::min(y+r,h-1)*w+x])
                    v+=add*0x01010101u;
            }
        }
        DOG_FRAME_INLINE for(int y=0;y<h;++y)for(int x=0;x<w;++x)if(pixels[y*w+x]>0x12000000u){
            BYTE& z=hits.mask[(y/k)*hits.w+x/k];
            z=std::max(z,kind);
        }
        auto saved=dst.Save();
        dst.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
        dst.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        Gdiplus::Matrix matrix;Gdiplus::REAL tx[6]={};
        dst.GetTransform(&matrix);matrix.GetElements(tx);
        if(k==2&&std::hypot(tx[0],tx[1])<=1.05f){
            // GDI+ may collapse a small rotated keyboard to a point sample.
            // Resolve all four premultiplied samples before scaling to 1x.
            std::vector<Pixel> half(hits.w*hits.h);
            DOG_FRAME_INLINE for(int y=0;y<hits.h;++y)for(int x=0;x<hits.w;++x){
                auto* q=pixels.data()+2*(y*w+x);
                constexpr unsigned mask=0x00ff00ff;
                auto avg=[&](int shift){
                    return (((((q[0]>>shift)&mask)+((q[1]>>shift)&mask)+
                        ((q[w]>>shift)&mask)+((q[w+1]>>shift)&mask)+0x00020002)>>2)&mask)<<shift;
                };
                half[y*hits.w+x]=avg(0)|avg(8);
            }
            Gdiplus::Bitmap low(hits.w,hits.h,hits.w*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(half.data()));
            dst.DrawImage(&low,0.f,0.f,float(hits.w),float(hits.h));
        }else dst.DrawImage(&image,Rect(0,0,float(hits.w),float(hits.h)),0.f,0.f,float(w),float(h),Gdiplus::UnitPixel);
        dst.Restore(saved);
        if(clear)std::fill(pixels.begin(),pixels.end(),0);
    }
    // Affine pieces share the same premultiplied texel convention as the mesh.
    void piece(const Texture& tex,Mat m,bool head,bool tail=false){
        if(tex.pixels.empty()||std::abs(m.a*m.d-m.b*m.c)<.001f)return;
        flush();
        m=scale(float(k),float(k))*m;
        Pt a=m({0,0}),b=m({1,0}),c=m({1,1}),d=m({0,1});
        Mat inv=m.inv();
        int l=std::max(0,int(std::floor(std::min({a.x,b.x,c.x,d.x}))));
        int r=std::min(w,int(std::ceil(std::max({a.x,b.x,c.x,d.x}))));
        int t=std::max(0,int(std::floor(std::min({a.y,b.y,c.y,d.y}))));
        int bot=std::min(h,int(std::ceil(std::max({a.y,b.y,c.y,d.y}))));
        DOG_FRAME_INLINE for(int y=t;y<bot;++y)for(int x=l;x<r;++x){
            Pt q=inv({x+.5f,y+.5f});
            if(q.x<0||q.x>1||q.y<0||q.y>1)continue;
            paint(x,y,tex.sample(q.x*tex.w-.5f,q.y*tex.h-.5f),head,tail);
        }
    }
    DOG_FRAME_INLINE void paint(int x,int y,Pixel src,bool head,bool tail=false){
        unsigned a=(src>>24);
        if(!a)return;
        auto& dst=pixels[y*w+x];
        dst=(a==255||!dst)?src:src+Texture::lerp(dst,0,a+1);
        if(a>18){
            auto& hit=hits.mask[(y/k)*hits.w+x/k];
            if(head)hit=HitMap::Head;
            else if(tail)hit=HitMap::Tail;
            else if(hit==HitMap::Tail)hit=HitMap::Body;
        }
    }
    struct Node {Pt p;float u,v;};
    void triangle(const Texture& tex,const Node& a,const Node& b,const Node& c,float neck){
        Mat tri{b.p.x-a.p.x,b.p.y-a.p.y,c.p.x-a.p.x,c.p.y-a.p.y,a.p.x,a.p.y};
        if(std::fabs(tri.a*tri.d-tri.b*tri.c)<.0001f)return;
        Mat inv=tri.inv();
        int l=std::max(0,int(std::floor(std::min({a.p.x,b.p.x,c.p.x}))));
        int r=std::min(w,int(std::ceil(std::max({a.p.x,b.p.x,c.p.x}))));
        int t=std::max(0,int(std::floor(std::min({a.p.y,b.p.y,c.p.y}))));
        int d=std::min(h,int(std::ceil(std::max({a.p.y,b.p.y,c.p.y}))));
        DOG_FRAME_INLINE for(int y=t;y<d;++y)for(int x=l;x<r;++x){
            Pt q=inv({x+.5f,y+.5f});
            if(q.x<-.0001f||q.y<-.0001f||q.x+q.y>1.0001f)continue;
            float u=a.u+(b.u-a.u)*q.x+(c.u-a.u)*q.y;
            float v=a.v+(b.v-a.v)*q.x+(c.v-a.v)*q.y;
            paint(x,y,tex.sample(u,v),v<neck);
        }
    }
    void mesh(const Rig& dog,Mat head,Mat body){
        flush();
        constexpr int columns=24,bands=12,face=6,chest=7;
        Node rows[2][columns+1];
        const auto& tex=dog.core;
        for(int j=0;j<=face+bands+chest;++j){
            float t=clamp(float(j-face)/bands),weight=smooth(t);
            float v=j<face?dog.top*j/face:j>face+bands?dog.bottom+(416-dog.bottom)*(j-face-bands)/chest:
                dog.top+(dog.bottom-dog.top)*t;
            Node *r=rows[j%2],*s=rows[1-j%2];
            for(int i=0;i<=columns;++i){
                float u=416.f*i/columns;
                Pt pos=mix(head({u,v}),body({u,v}),weight);
                r[i]={{k*pos.x,k*pos.y},u*tex.w/416-.5f,v*tex.h/416-.5f};
                if(i && j){
                    float neck=(dog.top*.85f+dog.bottom*.15f)*tex.h/416;
                    triangle(tex,s[i-1],s[i],r[i],neck);
                    triangle(tex,s[i-1],r[i],r[i-1],neck);
                }
            }
        }
    }
};
} // namespace dogart
#undef DOG_FRAME_INLINE
