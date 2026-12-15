#pragma once
#include "DeskCare.hpp"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <memory>
#include <vector>

namespace catdesk {
inline std::string readLocal(const std::wstring& path,DWORD limit,bool unique=false){
  HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                       FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
  if(f==INVALID_HANDLE_VALUE)return {};
  BY_HANDLE_FILE_INFORMATION info{};
  std::string s;
  if(GetFileType(f)==FILE_TYPE_DISK&&GetFileInformationByHandle(f,&info)&&
     !(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE))&&
     (!unique||info.nNumberOfLinks==1)&&!info.nFileSizeHigh&&info.nFileSizeLow>0&&info.nFileSizeLow<=limit){
    s.resize(info.nFileSizeLow);
    DWORD got=0;
    if(!ReadFile(f,s.data(),(DWORD)s.size(),&got,nullptr)||got!=s.size())s.clear();
  }
  CloseHandle(f);
  return s;
}

// Reuse the exact same local PNG tables as the workshop. Read only data
// records of the expected dimensions. No JS execution or browser dependency.
class Plates {
  struct Sheet {
    std::string_view bytes;
    std::unique_ptr<Gdiplus::Bitmap> bitmap;
    bool touched=false;
  };
  std::string data;
  Sheet sheets[21];
  bool tried=false;
  static unsigned decode(char c){
    if(c>='a'&&c<='z')return c-'a'+26;
    if(c>='A'&&c<='Z')return c-'A';
    if(c>='0'&&c<='9')return c-'0'+52;
    return c=='+'?62:c=='/'?63:64;
  }
  bool locate(){
    if(tried)return !sheets[20].bytes.empty();
    tried=true;
    std::wstring path(32768,0);
    DWORD n=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));
    if(!n||n>=path.size())return false;
    path.resize(n);auto end=path.find_last_of(L"\\/");
    if(end==std::wstring::npos)return false;
    data=readLocal(path.substr(0,end)+L"\\SkinWorkshop\\assets\\desk-ink.js",3000000);
    std::string_view rest=data;
    constexpr std::string_view code="\"data:image/png;base64,";
    for(auto& row:sheets){
      auto pos=rest.find(code);if(pos==std::string_view::npos)return false;
      rest.remove_prefix(pos+code.size());auto finish=rest.find('"');
      if(finish>400000||finish<44||finish%4)return false;
      row.bytes=rest.substr(0,finish);rest.remove_prefix(finish+1);
    }
    return true;
  }
public:
  void trim(bool all=false){
    for(auto& row:sheets){
      if(all||!row.touched)row.bitmap.reset();
      row.touched=false;
    }
    if(all){data.clear();for(auto& row:sheets)row.bytes={};tried=false;}
  }
  Gdiplus::Bitmap* get(int sheet){
    using namespace Gdiplus;
    if(sheet<0||sheet>=21||!locate())return nullptr;
    auto& row=sheets[sheet];row.touched=true;
    if(row.bitmap)return row.bitmap.get();
    if(row.bytes.empty())return nullptr;
    std::vector<BYTE> bytes;bytes.reserve(row.bytes.size()*3/4);
    uint32_t bits=0;int left=0;
    for(char c:row.bytes){
      if(c=='=')break;
      unsigned v=decode(c);if(v>=64)return nullptr;
      bits=(bits<<6)|v;left+=6;
      if(left>=8){left-=8;bytes.push_back(BYTE(bits>>left));}
    }
    int width=sheet<8?2400:sheet<12?2448:sheet==12?1008:1320;
    int height=sheet<8?252:sheet<12?624:sheet==12?576:720;
    auto word=[&](int off){return int((uint32_t(bytes[off])<<24)|(bytes[off+1]<<16)|(bytes[off+2]<<8)|bytes[off+3]);};
    if(bytes.size()<33||std::memcmp(bytes.data(),"\x89PNG\r\n\x1a\n",8)!=0||word(16)!=width||word(20)!=height)return nullptr;
    IStream* stream=nullptr;
    if(FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&stream)))return nullptr;
    ULONG written=0;LARGE_INTEGER zero{};
    if(SUCCEEDED(stream->Write(bytes.data(),ULONG(bytes.size()),&written))&&written==bytes.size()&&SUCCEEDED(stream->Seek(zero,STREAM_SEEK_SET,nullptr))){
      Bitmap png(stream);
      if(png.GetLastStatus()==Ok&&int(png.GetWidth())==width&&int(png.GetHeight())==height){
        std::unique_ptr<Bitmap> pixels(new Bitmap(width,height,PixelFormat32bppPARGB));
        Graphics dst(pixels.get());
        dst.SetCompositingMode(CompositingModeSourceCopy);
        dst.SetInterpolationMode(InterpolationModeNearestNeighbor);
        dst.SetPixelOffsetMode(PixelOffsetModeHalf);
        if(dst.DrawImage(&png,0,0,width,height)==Ok)row.bitmap=std::move(pixels);
      }
    }
    stream->Release();
    return row.bitmap.get();
  }
};

struct Scene {
  using G=Gdiplus::Graphics;
  static constexpr float Pi=3.14159265f;
  Book book{};
  Layout layout{};
  Director director{};
  Plates plates{};
  float time=0;
  bool night=false,gold=false,moving=false;
  int hit(Pos at)const{
    for(int i=layout.count-1;i>=0;i--){
      const auto& it=layout.items[i];
      if(director.m.carried()&&director.m.target.id==it.id)continue;
      if(it.p.hit(it.id,at))return it.id;
    }
    return -1;
  }
  static Gdiplus::Color rgb(unsigned c,float alpha=1){
    return Gdiplus::Color((c&0xffffff)|(uint32_t(saturate(alpha)*255+.5f)<<24));
  }
  static void dot(G& g,float x,float y,float r,float h,unsigned c,float a=1){
    if(r<=0||h<=0||a<=0)return;
    Gdiplus::SolidBrush b(rgb(c,a));g.FillEllipse(&b,x-r,y-h,2*r,2*h);
  }
  static void ring(G& g,float x,float y,float r,float h,float w,unsigned c,float a){
    if(w<=0||a<=0)return;
    Gdiplus::Pen pen(rgb(c,a),w);g.DrawEllipse(&pen,x-r,y-h,2*r,2*h);
  }
  template<class F>static void local(G& g,float x,float y,float rad,float sx,float sy,F fn){
    if(std::abs(sx)<.001f||std::abs(sy)<.001f)return;
    auto st=g.Save();g.TranslateTransform(x,y);
    if(rad!=0)g.RotateTransform(rad*57.2957795f);g.ScaleTransform(sx,sy);
    fn();g.Restore(st);
  }
  void piece(G& g,int sheet,int index,float x=0,float y=0){
    auto src=plates.get(sheet);if(!src)return;
    int cols=sheet<8?10:sheet<12?8:sheet==12?6:15;
    float z=sheet<=12?3:2,w=sheet<8?80:sheet<12?102:sheet==12?56:44;
    float h=sheet<8?84:sheet<12?104:sheet==12?48:36;
    x-=sheet<8?40:sheet<12?51:sheet==12?14:24;
    y-=sheet<8?52:sheet<12?96:sheet==12?19:18;
    // The tiles have transparent gutters on all four sides.
    g.DrawImage(src,Gdiplus::RectF(x,y,w,h),index%cols*w*z,index/cols*h*z,w*z,h*z,Gdiplus::UnitPixel);
  }
  void tool(G& g,int which,Pos pos,float rad=0,float size=1,float sign=1){
    local(g,pos.x,pos.y,rad,sign*size,size,[&]{piece(g,12,which);});
  }
  void surface(G& g,int k,int glaze,bool shelf){
    if(shelf){
      float w=plant(k)?27:31;
      Gdiplus::SolidBrush wood(rgb(0x935e48)),honey(rgb(0xe0ad79)),lit(rgb(0xffe3bb));
      g.FillRectangle(&wood,-w,24.f,2*w,5.f);
      g.FillRectangle(&honey,-w,23.f,2*w,4.f);
      g.FillRectangle(&lit,-w+4,23.8f,w+8,.9f);
      for(float side:{-1.f,1.f})g.FillRectangle(&wood,side*(w-9)-2.5f,27.f,5.f,4.f);
    }
    int id=(plant(k)?0:k-7)*5+glaze;
    piece(g,id/10,id%10);
  }
  void foliage(G& g,int k,int stage,const Moment* active){
    float seed=1,wind=0,bend=0,wet=0;
    if(active){
      const auto& m=*active;float t=m.t;
      switch(m.act){
        case Sow:seed=1-(1-m.rise(2.43,2.55))*m.blend;break;
        case Tap:{
          auto response=[&](float start,float release){
            float d=t-release;
            return d<=0?m.rise(start,release):std::exp(-4.9f*d)*std::cos(15.5f*d);
          };
          float q=response(1.98,2.23)+.68f*response(2.9,3.13);
          bend=-.24f*q;wind=(hasBlade(k,stage)?-.017f:-.079f)*q;break;
        }
        case Water:wet=m.hold(2.38,2.72,4.37,6.18);wind=.015f*wet*std::sin(9.6f*t);break;
        case Sneeze:{float d=std::max(0.f,t-3.1f);wind=.11f*std::exp(-2.7f*d)*std::sin(11*d);break;}
        case Sweep:wind=-.04f*m.beat(.22,.51,1.06);break;
        case Present:wind=.035f*m.beat(1.13,1.47,2.1);break;
        case Celebrate:wind=.041f*m.beat(.57,.91,1.28)-.029f*m.beat(1.28,1.68,2.02);break;
        case Sniff:wind=.035f*(m.beat(1.79,2.27,2.8)+m.beat(2.83,3.1,3.76));break;
        case Catch:wind=.038f*m.beat(.18,.59,1.3)-.023f*m.beat(1.3,1.68,2.09);break;
      }
      wind*=m.blend;bend*=m.blend;wet*=m.blend;
    }
    if(wet>0)dot(g,-7,0,7,2,0x1d181b,.57f*wet);
    if(stage==6&&((k==Tree&&gold)||(k==Evening&&night)))stage=7;
    local(g,0,0,wind,1,1,[&]{
      piece(g,8+stage/2,(stage%2)*8+k);
      if(!stage){
        dot(g,-3,0,4.6f,1.5f,0x37211c,.66f);
        tool(g,1,{-3,-1.42f},0,seed);
        dot(g,-3,.92f,3.2f,.83f,0x93613f);
      }
      if(hasBlade(k,stage)){
        Pos root=bladeBase(k,std::min(stage,6));
        int part=9+(stage>2?3:0)+(k==Kumquat?1:k==Evening?2:0);
        local(g,root.x,root.y,bend,1,1,[&]{piece(g,12,part,-17);});
      }
    });
  }
  void aquarium(G& g,int k,int age,float attention){
    const Swim f(time,k,attention,age);
    // Bank with the body in depth. The tail turns independently. The three
    // tetras orbit in formation and pass in front of one another.
    int yaw=int(std::lround(std::abs(f.yaw)*14)),row=f.young>=.5f?5:0;
    auto draw=[&](float x,float y,float zoom,float wave){
      int phase=std::clamp(int(std::lround(wave*2))+2,0,4);
      float size=f.size*zoom;
      local(g,x,y,f.tilt*f.yaw,size*(f.yaw<0?-1:1),size*(1+.066f*f.young),[&]{
        piece(g,13+species(k),(row+phase)*15+yaw);
      });
    };
    float surf=k==Tancho?-17.8f:k==Betta?-23.4f:-21.2f;
    auto saved=g.Save();
    Gdiplus::GraphicsPath water;
    if(k==Goldfish||k==Guppy||k==Puffer)water.AddEllipse(-26.8f,-29.8f,53.6f,49.6f);
    else if(k==Tancho){
      water.AddBezier(-30.f,-23.f,-30.f,-9.f,-27.f,9.f,-17.6f,17.f);
      water.AddBezier(-17.6f,17.f,-6.f,20.f,6.f,20.f,17.6f,17.f);
      water.AddBezier(17.6f,17.f,27.f,9.f,30.f,-9.f,30.f,-23.f);water.CloseFigure();
    }else{
      float w=k==Betta?25.2f:28.f;
      water.AddRectangle(Gdiplus::RectF(-w,surf-6,2*w,22.8f-surf));
    }
    g.SetClip(&water,Gdiplus::CombineModeIntersect);
    g.SetClip(Gdiplus::RectF(-30,surf+.15f,60,41),Gdiplus::CombineModeIntersect);
    if(k==Neon){
      float shift=-7.8f*f.yaw,lift=std::sin(time*1.42f)*.84f;
      draw(f.pt.x+shift,f.pt.y-5.8f+lift,.56f,f.flick*.81f);
      draw(f.pt.x+shift*.79f,f.pt.y+6.1f-lift,.6f,-f.flick);
    }
    draw(f.pt.x,f.pt.y,k==Neon?.66f:1.f,f.flick);
    bool old=k==Goldfish;
    for(int j=0;j<3;j++){
      float q=old?fract(time/5.9f+j*.187f+.081f):fract(time*.146f+j*.161f+.11f),r=q/(old?.7f:.63f);
      if(r>=1)continue;
      float a=std::sin(Pi*r),z=old?.65f+.26f*j+r*.59f:.48f+j*.29f+.49f*r;
      float x=old?13.2f+1.53f*std::sin(12*q+j):(k==Neon?-19.f:16.f)+1.52f*std::sin(q*15+j);
      float y=old?8-r*25.44f:9+(surf-7.8f)*r;
      ring(g,x,y,z,z,.68f,0xe6fcff,a);dot(g,x-z*.33f,y-z*.33f,z*.46f,z*.35f,0xffffff,a);
    }
    g.Restore(saved);
  }
  void cafe(G& g,int k,float attention){
    if(cold(k)){
      for(int j=0;j<2;j++){
        Dew d(time,j);float x=d.pt.x,y=d.pt.y,z=j?.7f:1.f;
        dot(g,x+.25f,y+.39f,1.79f*z,2.54f,0x364962,.49f*d.alpha);
        dot(g,x,y,1.64f*z,2.25f,0xbadcec,.73f*d.alpha);dot(g,x-.39f,y-1.03f,.76f*z,.78f,0xffffff,d.alpha);
        if(!j&&attention>0)tool(g,16,{x-.63f,y-1.51f},0,attention*d.alpha*.33f);
      }
      return;
    }
    local(g,0,aroma(k)+22,0,k==Espresso?.69f:1.f,k==Espresso?.76f:1.f,[&]{
      for(int j=0;j<2;j++){
        float q=fract(time*.18f+j*.5f+.28f),drift=std::sin(q*6.28f+j*1.2f)*3.05f-attention*(4.4f+4*q);
        float x=j*9-5-5.1f*q*attention,y=-10-24*q*q,a=std::sin(q*Pi),w=.68f+a*1.94f;
        Gdiplus::GraphicsPath path;
        path.AddBezier(x,y,x-7+drift,y-6,x+3+drift,y-7,x+drift,y-13);
        path.AddBezier(x+drift,y-13,x-2.1f+drift,y-15.5f,x-2.5f+drift,y-18.5f,x-1.4f+drift,y-22);
        for(int light:{0,1}){
          Gdiplus::Pen p(rgb(light?0xfff8e8:0x866349,a*(light?.78f:.23f)),light?w:w+.96f);
          p.SetStartCap(Gdiplus::LineCapRound);p.SetEndCap(Gdiplus::LineCapRound);
          g.DrawPath(&p,&path);
        }
      }
    });
  }
  void draw(G& g,bool front,bool animate){
    if(!layout.count)return;
    auto state=g.Save();g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    for(int i=0;i<layout.count;i++){
      int k=layout.items[i].id;Place p=layout.items[i].p;const auto& item=book.data[k];
      const auto& moment=director.m;
      const Moment* m=animate&&moment.target.id==k?&moment:nullptr;
      bool carried=m&&m->carried();
      if(front!=carried)continue;
      Pos q=carried?m->held():Pos{p.x,p.y};
      local(g,q.x,q.y,0,p.side()*p.scale,p.scale,[&]{
        surface(g,k,item.glaze,p.shelf());
        if(plant(k))foliage(g,k,item.stage,m);
        else if(fish(k))aquarium(g,k,item.fishAge(k),m?m->attention():0);
        else cafe(g,k,m?m->attention():0);
      });
    }
    g.Restore(state);
  }
  // Both the handle and the emitter use the actual solved wrist. A short
  // custom foreleg should never let go of the can in midair.
  void watering(G& g,bool left,Pos wrist,bool waterOnly){
    const auto& m=director.m;float s=m.side();
    if(m.act!=Water||(s<0)!=left)return;
    float show=m.hold(.7,1.18,4.63,5.19)*m.blend;
    if(show<=.001f)return;
    float tilt=m.tiltCan(),z=ease(show)*(.76f+.24f*show);
    if(!waterOnly){
      // The paw covers the grip only. A bent or wide foreleg must not hide
      // the entire can at the moment it is tipped towards the plant.
      local(g,wrist.x,wrist.y,s*tilt,s*z,z,[&]{
        Gdiplus::GraphicsPath grip;grip.AddEllipse(-7.1f,-7.1f,14.2f,14.2f);
        g.SetClip(&grip,Gdiplus::CombineModeExclude);
        piece(g,12,0);
      });
      return;
    }
    if(m.t<2||m.t>=4.91||show<.5f)return;
    Pos start={wrist.x+s*z*(35*std::cos(tilt)+7*std::sin(tilt)),wrist.y+z*(35*std::sin(tilt)-7*std::cos(tilt))};
    for(int j=0;j<12;j++){
      float dt=m.t-2.06f-.167f*j;if(dt<0||dt>.79f)continue;
      Pos end=m.target.p.world({-9+2.9f*std::sin(j*2.67f),.2f+.55f*std::cos(float(j))});
      float drop=std::max(0.f,end.y-start.y),span=std::clamp(std::sqrt(drop/223),.21f,.51f),q=dt/span;
      if(q<1){
        float x=start.x+(end.x-start.x)*q+s*3.1f*std::sin(Pi*q),y=start.y+drop*(.12f*q+.88f*q*q);
        float r=-std::atan2(end.x-start.x+s*9.7f*std::cos(Pi*q),drop*(.12f+1.76f*q));
        tool(g,2,{x,y},r,(.82f+.16f*std::cos(2.f*j))*show);
      }else{
        float f=(dt-span)/.26f;if(f>=1)continue;
        ring(g,end.x,end.y,1.4f+f*4.1f,.57f+f*.92f,1-f,0x91dffd,show);
        for(float a:{-1.f,1.f})dot(g,end.x+f*a*6,end.y-16*f*(1-f),1.21f*(1-f),1.14f*(1-f),0x98e2fa,show);
      }
    }
  }
  void foreground(G& g,Pos head){
    const auto& m=director.m;int k=m.target.id;
    if(!plant(k))return;
    auto st=g.Save();g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    float s=m.side(),t=m.t,a=m.blend;
    Pos flower=m.target.flower();
    int petal=k==Sun||k==Evening?4:k==Kumquat?5:3;
    switch(m.act){
      case Sow:{
        auto h=m.sowHand();h.x+=8*s;h.y+=5;float q=saturate((t-1.94f)/.56f);
        auto v=mix(h,m.seedSite(),q);v.y-=24*q*(1-q);
        tool(g,1,v,q*3.64f,a*m.hold(1.46,1.67,2.42,2.55));break;
      }
      case Catch:{
        float away=m.rise(4.5,5.37);auto p=m.petal();p.x+=16*s*away;p.y-=31*away;
        tool(g,petal,p,std::sin(5.72f*t)*(1-.7f*m.rise(2.7,3.1))+away*3,a*m.hold(.45,.94,4.51,5.25));break;
      }
      case Watch:{
        float q=m.beat(2.1,2.61,3.17)*a;
        tool(g,15,{flower.x-s*3,flower.y-8},0,.72f*q);tool(g,16,{flower.x-s*3,flower.y-8},0,.45f*q);break;
      }
      case Sniff:case Sneeze:{
        bool sneeze=m.act==Sneeze;
        for(int j=0;j<(sneeze?6:3);j++){
          float q=sneeze?(t-.95f-j*.175f)/1.52f:(t-.94f-.62f*j)/1.56f;
          if(q<=0||q>=1)continue;
          auto p=mix(flower,{head.x+s*33,head.y+12},q);float h=std::sin(Pi*q);
          if(sneeze){float r=(1.3f+j*.15f)*h*a;dot(g,p.x,p.y+std::sin(5.f*j)*6-12*h,r,r,0xf0bc53,.94f);}
          else{p.y+=4*std::sin(6.2f*q)-14*h;tool(g,15,p,0,(.46f+.094f*j)*h*a);}
        }
        if(sneeze)for(int j=0;j<7;j++){
          float q=(t-3.09f-.018f*j)/1.21f;if(q<=0||q>=1)continue;
          float x=flower.x+s*((37+4.3f*j)*(1-(1-q)*(1-q)*(1-q))+6*std::sin(float(j)));
          float y=flower.y-16+4*j+36*q*q-(11+3.4f*j)*q;
          tool(g,petal,{x,y},s*(12*q+j),.78f*a*saturate(q*6)*saturate(4*(1-q)));
        }
        break;
      }
      case Sweep:{
        float turn=std::sin(6.7f*t)*(1-m.rise(2.08,2.41))+1.9f*m.rise(2.68,3.54);
        float scale=m.hold(.21,.57,4.57,5.41)*a;auto q=m.drift();
        local(g,q.x,q.y,turn*s,s*scale,.87f*scale,[&]{piece(g,12,8,-9,2);});break;
      }
      case Present:{
        auto w=m.gift();float size=m.hold(1.31,1.89,5.57,6.18)*a*(.78f+.29f*m.hold(1.93,3.69,5.5,6.32));
        local(g,w.x,w.y+2,-s*(.26f+.07f*std::sin(t*3)),size,size,[&]{
          Gdiplus::Pen pen(rgb(0x438654),1.8f);
          g.DrawBezier(&pen,0.f,0.f,2.f,-5.f,2.f,-9.f,0.f,-19.f);
          local(g,1,-7,.1f,-.57f,.65f,[&]{piece(g,12,6,-17);});
          if(m.target.bloom)piece(g,12,16+k,-13,-25);
          else if(k==Kumquat&&m.target.stage==6){dot(g,0,-19,6,6,0xf0992f);dot(g,-2,-22,1.8f,1,0xffec97);}
          else if(k==Clover){
            for(int i=0;i<4;i++)local(g,0,-19,i*Pi/2,.57f,.65f,[&]{piece(g,12,6,-17);});
          }else piece(g,12,gold?8:6,-16,-15);
        });
        float sparkle=m.beat(3.27,3.91,4.65)*a;
        tool(g,15,{w.x+13,w.y-19},0,.8f*sparkle);tool(g,15,{w.x-17,w.y-27},0,.5f*sparkle);break;
      }
      case Cuddle:{
        float q=(t-3.15f)/2.34f;
        if(q<=0||q>=1)break;
        float size=saturate(4*q)*saturate(4*(1-q))*a*(.83f+.22f*m.beat(3.69,4.11,4.71));
        local(g,head.x+s*(55+10*q),head.y-15-22*q,s*.26f,size,size,[&]{
          Gdiplus::GraphicsPath h;h.AddBezier(0,7,-19,-4,-5,-12,0,-4);h.AddBezier(0,-4,6,-12,18,-4,0,7);
          Gdiplus::SolidBrush b(rgb(0xee8584));g.FillPath(&b,&h);dot(g,-3,-3.9f,1.4f,1.13f,0xffead9);
        });break;
      }
      case Celebrate:{
        for(int j=0;j<12;j++){
          float q=(t-.53f-.14f*j)/1.92f;if(q<=0||q>=1)continue;
          float r=std::sin(Pi*q)*a;
          Pos p={head.x+(j%2?1:-1)*(49+20*q+6*std::sin(j*2+3*q)),head.y-22-46*std::sin(Pi*q)+8*std::sin(4.f*j)};
          tool(g,15,p,0,(2.1f+j%3)*r*.2f);tool(g,16,p,0,(1.46f+j%3)*r*.2f);
        }break;
      }
    }
    g.Restore(st);
  }
};
} // namespace catdesk
