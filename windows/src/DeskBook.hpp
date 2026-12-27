#pragma once
// The user's workspace is independent of skins. All time arguments are supplied
// by the caller, so an inactive desktop can neither catch up nor spend a visit.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>

namespace catdesk {
enum Kind : int {
  Tree, Sun, Tulip, Clover, Cactus, Sakura, Kumquat, Evening,
  Goldfish, Latte, Betta, Clown, Angel, Tancho, Guppy, Neon, Puffer,
  Americano, Iced, Cappuccino, Espresso, Matcha, Mocha, Count
};
enum Act : int { Sow, Watch, Water, Tap, Sniff, Catch, Sweep, Cuddle, Sneeze, Present, Celebrate, Actions };
constexpr int Limit=10,Capacity=3;
constexpr int days[]={60,30,45,14,21,90,120,45};
constexpr int glazes[]={1,0,3,2,2,4,1,4,4,0,1,4,0,1,3,4,2,1,4,3,2,1,0};
constexpr int hours[]={56,56,40,56,84,28,28,40};
constexpr float duration[]={5.8f,4.8f,6.2f,5.2f,5.6f,6,5.9f,8.5f,6.3f,7.4f,5.6f};
constexpr float contact[]={2.55f,2.3f,2.6f,2.08f,2.8f,3.1f,3.07f,3.74f,3.17f,4.33f,2.3f};
constexpr bool plant(int k){return k>=0 && k<8;}
constexpr bool fish(int k){return k==Goldfish || (k>=Betta && k<=Puffer);}
constexpr int species(int k){return k==Goldfish?0:k-9;}
constexpr bool cup(int k){return k==Latte || (k>=Americano && k<=Mocha);}
constexpr bool cold(int k){return k==Iced || k==Matcha;}
constexpr bool warm(int k){return cup(k)&&!cold(k);}
constexpr float aroma(int k){
  constexpr float y[]={-29,-8,-19,-14,-8,-38};
  return k>=Americano && k<Count?y[k-Americano]:-22;
}
struct Pos { float x=0,y=0; };
struct Box {
  float x,y,w,h;
  bool overlaps(Box b) const {return x<b.x+b.w && x+w>b.x && y<b.y+b.h && y+h>b.y;}
};
constexpr int maxPercent(int k){return fish(k)?150:115;}
// A bowl (32 units above its origin) and a cold drink (37) don't need a
// tree's 80 units of canopy. The elevated shelf ends 31 units below them.
constexpr float above(int k){return fish(k)?34.f:cold(k)?39.f:80.f;}
constexpr float below(int k){return fish(k)||cold(k)?31.f:30.f;}
struct Place {
  float x=82,y=199,scale=1;
  float side() const {return x<184?-1.f:1.f;}
  bool shelf() const {return y<169;}
  Pos world(Pos q) const {return {x+side()*q.x*scale,y+q.y*scale};}
  Box box(float inset=0,int k=-1) const {
    return {x-34*scale+inset,y-above(k)*scale+inset,68*scale-2*inset,(above(k)+below(k))*scale-2*inset};
  }
  Place bound(int k=-1) const {
    const float z=std::clamp(scale,.72f,fish(k)?1.50f:1.15f);
    const bool left=x<184;
    return {left?std::clamp(x,38*z,119-17*z):std::clamp(x,247+17*z,360-38*z),
            std::clamp(y,(above(k)+(fish(k)||cold(k)?1:5))*z,(left?231:233)-30*z),z};
  }
  bool same(Place b) const {return x==b.x && y==b.y && scale==b.scale;}
  bool valid(int k=-1) const {return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(scale)&&same(bound(k));}
  bool hit(int k,Pos q) const {
    float u=(q.x-x)/scale*side(),v=(q.y-y)/scale,a=std::abs(u);
    if(fish(k)){
      if(k==Goldfish||k==Guppy||k==Puffer) return std::hypot(u,v+5)<24||(a<16&&v>=16&&v<=23);
      const float surf=k==Tancho?-17.8f:(k==Betta?-23.4f:-21.2f);
      return a<(k==Tancho?std::max(16.f,29-.29f*(v+18)):(k==Betta?23.6f:26.4f))&&v>=surf-4&&v<=23;
    }
    if(cold(k)) return (a<14.5f&&v>=(k==Iced?-31:-24)&&v<=18)||(a<21&&v>=17&&v<=24);
    if(cup(k)){
      bool high=k==Americano||k==Mocha,small=k==Espresso;
      return (v>=(high?-21:small?-7:-10)&&v<=20&&a<(high?16.5f:small?13.4f:20.f))||
        (a<(high||small?24:26)&&v>=17&&v<=24)||
        std::hypot(u-(high?23:small?18:21),v-(high?-3:small?5:4))<(high?7:small?6:8);
    }
    return v>=-3&&v<=25&&a<20-.19f*std::max(0.f,v-4);
  }
};
struct Obstacles {
  std::array<Box,8> list{};
  int count=0;
  void add(float x,float y,float width,float height,float degrees){
    if(count>=int(list.size()))return;
    const float a=degrees*.01745329252f,c=std::abs(std::cos(a)),s=std::abs(std::sin(a));
    const float w=width*c+height*s,h=width*s+height*c;
    list[count++]={x-w*.5f,y-h*.5f,w,h};
  }
  bool clear(Place p,int k=-1) const {
    for(int i=0;i<count;i++) if(p.box(0,k).overlaps(list[i]))return false;
    return true;
  }
};
struct Reach {
  float spacing=1,width=1,length=1,rootY=0,head=1;
  Pos left{186,190},right{214,184};
  bool dog=false;
};
inline bool hasBlade(int k,int stage){
  return plant(k)&&stage>=2&&k!=Cactus&&k!=Clover&&k!=Tulip;
}
inline Pos bladeBase(int k,int stage){
  return {stage==2?-.4f:k==Sun||(k==Tree&&stage==3)?1.8f:-.55f,stage==2?-14.f:-9.f-(stage-3)*2};
}
inline Pos tip(int k,int stage,bool leaf){
  if(!plant(k))return {0,fish(k)?-6.f:aroma(k)};
  if(leaf){
    if(hasBlade(k,stage))return stage==2?Pos{-16,-22}:Pos{-25,bladeBase(k,stage).y-9};
    if(k==Clover&&stage>2)return {-19,stage==3?-20.f:-25.f};
    if(k==Tulip&&stage>2)return {-21,-29};
  }
  constexpr float heights[]={4,14,26,36,50};
  if(stage<5)return {stage==0?0.f:stage<3?-4.f:-6.f,-heights[stage]+(stage<3?2:6)};
  constexpr Pos tips[]={{-15,-50},{-7,-57},{-15,-47},{-14,-34},{-10,-42},{-15,-51},{-18,-40},{-14,-46}};
  return {tips[k].x,tips[k].y*(stage==6?1:.8f)};
}
struct Target {
  int id=-1,stage=0;
  Place p{};
  bool bloom=false;
  Pos leaf()const {return p.world(tip(id,stage,true));}
  Pos flower()const {return p.world(tip(id,stage,false));}
  float dogDistance(Pos q,Reach shape)const {
    const Pos shoulder=p.side()<0?shape.left:shape.right;
    return std::hypot(q.x-shoulder.x,q.y-shoulder.y);
  }
  Pos dogTouch(Reach shape)const {
    const Pos q=leaf();
    return dogDistance(q,shape)<=112?q:p.world({-17,1});
  }
  bool dogReachable(Reach shape)const {
    return dogDistance(dogTouch(shape),shape)<=(p.side()<0?134:128);
  }
  bool dogCan(int a,Reach shape)const {
    if(a==Watch)return true;
    if(!dogReachable(shape))return false;
    if(a==Tap)return plant(id)&&id!=Cactus&&stage>=2&&dogDistance(dogTouch(shape),shape)<=(p.side()<0?127:125);
    return a==Sniff&&((plant(id)&&stage>=3)||warm(id));
  }
  bool can(int a,Reach shape)const{
    if(a==Watch)return true;
    float dx=std::abs(p.x-184);
    if(!plant(id))return warm(id)&&a==Sniff&&!p.shelf()&&dx<=113;
    if(dx>123||p.y<176)return false;
    float lost=std::max(0.f,1-shape.length)*60+std::max(0.f,.87f-shape.spacing*shape.width)*33;
    float low=std::max(0.f,shape.rootY-5)*.54f+std::max(0.f,shape.head-1.16f)*35;
    float rise=std::max(0.f,198-p.y),lx=std::abs(leaf().x-184),fx=std::abs(flower().x-184);
    bool safe=id!=Cactus;
    switch(a){
      case Sweep:return stage>=3&&safe&&p.y>=183&&dx+lost+.3f*low<=133;
      case Cuddle:return stage>=1&&stage<=2&&dx<=106&&safe&&p.y>=186&&dx+6*p.scale+lost+.5f*low<=119;
      case Sneeze:return bloom&&fx<100;
      case Present:return stage>=4&&safe&&fx<98&&lx+lost+low<=113;
      case Celebrate:return stage>=4;
      case Sow:return dx<=109&&stage==0&&p.y>=182&&dx+lost+low+rise*.55f<=124;
      case Tap:return stage>=2&&safe&&lx<98&&lx+lost+low+std::max(0.f,161-leaf().y)*.52f<=107;
      case Sniff:return stage>=3&&fx<100;
      case Water:return dx<=117&&p.y>=182&&dx+.7f*lost+low+rise*.48f<=141;
      case Catch:return bloom&&flower().y<164&&safe;
      default:return false;
    }
  }
};
// Match the actual animation's contact test at every stage, including
// future night blossoms. Nothing recorded in DeskV1 changes shape here.
constexpr bool nearby(int k){return plant(k)||warm(k);}
inline bool blooms(int k,int stage,bool dark){
  return plant(k)&&k!=Tree&&k!=Clover&&(k==Kumquat?stage==4:k==Sakura?stage>=5:stage==6&&(k!=Evening||dark));
}
inline bool reachable(int k,Place p,Reach r) {
  // The dog's shoulders sit well above its keyboard. The cat's full
  // watering / hugging envelope would force both pots through the paws.
  // Use the current dog's actual silhouette and recheck each action at
  // play time, including the rim fallback on an elevated shelf.
  if(r.dog||!nearby(k))return true;
  if(warm(k))return Target{k,0,p,false}.can(Sniff,r);
  if(p.shelf()||p.y<(k==Cactus?182:186))return false;
  for(int stage=0;stage<=6;stage++){
    Target obj{k,stage,p,blooms(k,stage,true)};
    if(!obj.can(Water,r) || (!stage&&!obj.can(Sow,r)) || (stage>=3&&!obj.can(Sniff,r)) ||
       (obj.bloom&&!obj.can(Sneeze,r)))return false;
    if(k!=Cactus && (((stage==1||stage==2)&&!obj.can(Cuddle,r)) || (stage>=2&&!obj.can(Tap,r)) ||
       (stage>=3&&!obj.can(Sweep,r)) || (stage>=4&&!obj.can(Present,r)) ||
       (obj.bloom&&!obj.can(Catch,r))))return false;
  }
  return true;
}
inline bool constrain(int k,Place& loc,Reach r){
  Place p=loc.bound(k);
  if(reachable(k,p,r)){loc=p;return true;}
  const float minY=warm(k)?169.f:k==Cactus?182.f:186.f;
  float maxY=(p.side()<0?231.f:233.f)-30*p.scale;
  if(plant(k)&&k!=Cactus)
    for(int stage=0;stage<=6;stage++)if(blooms(k,stage,true))
      maxY=std::min(maxY,163.99f-tip(k,stage,false).y*p.scale);
  if(minY>maxY)return false;
  p.y=std::clamp(p.y,minY,maxY);
  if(reachable(k,p,r)){loc=p;return true;}
  Place close=p;
  close.x=p.side()<0?119-17*p.scale:247+17*p.scale;
  if(!reachable(k,close,r)){
    close.y=maxY;
    if(!reachable(k,close,r))return false;
    float lo=p.y,hi=maxY;
    for(int i=0;i<10;i++){
      Place q=close;q.y=(lo+hi)*.5f;
      if(reachable(k,q,r))hi=q.y;else lo=q.y;
    }
    close.y=hi;
  }
  float outerX=p.x;
  for(int i=0;i<12;i++){
    Place q=close;q.x=(outerX+close.x)*.5f;
    if(reachable(k,q,r))close=q;else outerX=q.x;
  }
  loc=close;
  return true;
}
struct Layout {
  struct Object {int id=-1;Place p;};
  Object items[Capacity]{};
  int count=0;
  int index(int k) const {for(int i=0;i<count;i++) if(items[i].id==k)return i;return -1;}
  bool fits(int k,Place p,const Obstacles& props) const {
    if(!props.clear(p,k))return false;
    for(int i=0;i<count;i++)
      if(items[i].id!=k&&p.box(1,k).overlaps(items[i].p.box(1,items[i].id)))return false;
    return true;
  }
  bool closeSpot(int k,Place& loc,const Obstacles& props,Reach shape)const{
    const Place q=loc.bound();
    float last=0;
    for(float z:{q.scale,std::min(q.scale,.87f),std::min(q.scale,.8f),.72f}){
      if(z==last)continue;
      last=z;
      for(float side:{q.side(),-q.side()}){
        bool occupied=false;
        for(int j=0;j<count;j++)if(items[j].id!=k&&items[j].p.side()==side&&nearby(items[j].id))occupied=true;
        if(occupied&&!shape.dog)continue;
        Place want{184+side*std::abs(q.x-184),q.y,z},trial=want;
        if(constrain(k,trial,shape)&&fits(k,trial,props)){loc=trial;return true;}
        if(!props.count&&!count)continue;
        // Probe the edges of the occupied rectangles as well as the corners.
        constexpr int n=2*(8+Capacity)+4;
        float xs[n]={want.x,184+side*65,184+side*115},ys[n]={q.y,169,199,222};
        int nx=3,ny=4;
        auto avoid=[&](Box b){
          xs[nx++]=b.x-34*z-.1f;xs[nx++]=b.x+b.w+34*z+.1f;
          ys[ny++]=b.y-30*z-.1f;ys[ny++]=b.y+b.h+80*z+.1f;
        };
        for(int i=0;i<props.count;i++)avoid(props.list[i]);
        for(int i=0;i<count;i++)if(items[i].id!=k)avoid(items[i].p.box(0,items[i].id));
        float best=1e9f;
        for(int j=0;j<ny;j++){
          Place edge{184+side*(shape.dog?184.f:115.f),ys[j],z};
          if(!constrain(k,edge,shape))continue;
          for(int i=0;i<nx;i++)if((xs[i]-184)*side>0){
            Place p=Place{side<0?std::max(xs[i],edge.x):std::min(xs[i],edge.x),edge.y,z}.bound();
            float cost=std::hypot(p.x-want.x,p.y-want.y);
            if(shape.dog&&!Target{k,0,p}.dogReachable(shape))cost+=300;
            if(cost<best&&fits(k,p,props)&&reachable(k,p,shape)){best=cost;loc=p;}
          }
        }
        if(best<1e9f)return true;
      }
    }
    return false;
  }
  bool free(int k,Place& loc,const Obstacles& props,Reach shape={}) const {
    if(nearby(k))return closeSpot(k,loc,props,shape);
    const Place q=loc.bound(k);
    if(fits(k,q,props)){loc=q;return true;}
    // Search *all* usable edges at this size first. Reducing the zoom
    // must never win just because the smaller object is closer to home.
    for(int percent=int(std::lround(q.scale*100));percent>=72;--percent){
      float z=std::min(q.scale,percent/100.f);
      constexpr int n=2*(8+Capacity)+5;
      float xs[n]={q.x,0,119,247,360},ys[n]={q.y,0,233};
      int nx=5,ny=3;
      auto avoid=[&](Box b){
        xs[nx++]=b.x-34*z-.05f;xs[nx++]=b.x+b.w+34*z+.05f;
        ys[ny++]=b.y-below(k)*z-.05f;ys[ny++]=b.y+b.h+above(k)*z+.05f;
      };
      for(int i=0;i<props.count;i++)avoid(props.list[i]);
      for(int i=0;i<count;i++)if(items[i].id!=k)avoid(items[i].p.box(0,items[i].id));
      float best=1e9f;
      for(int a=0;a<nx;a++)for(int b=0;b<ny;b++){
        Place p=Place{xs[a],ys[b],z}.bound(k);
        float dx=p.x-q.x,dy=p.y-q.y,cost=dx*dx+dy*dy;
        if(cost<best&&fits(k,p,props)){best=cost;loc=p;}
      }
      if(best<1e9f)return true;
    }
    return false;
  }
};
struct Item {
  Place place;
  int kept=0,on=0,glaze=0,today=0,swim=0;
  int age=1,points=0,stage=0,seconds=0;
  int last=0,lastKind=-1,lastOther=0,lastBloomGesture=0,firstBloomGesture=0;
  int actions[Actions]{};
  int fishAge(int k)const {return fish(k)?std::min(180,swim*180/(hours[species(k)]*3600)):180;}
  bool flowering(int k,bool dark)const {
    return blooms(k,stage,dark);
  }
  void advance(int k,int amount){
    if(!plant(k))return;
    int unit=days[k]*8;
    points=std::min(unit,points+amount);
    if(stage==0&&age==1&&seconds<300)return;
    const int cut[]={0,5,std::max(13,unit/10),unit/4,unit/2,unit*3/4,unit};
    while(stage<6&&(stage==0||points>=cut[stage+1]))stage++;
  }
  void morning(int k){
    age=std::min(age+1,1000000);seconds=0;advance(k,4);
  }
  bool spend(int k,int dt){
    if(plant(k)&&seconds<14400){
      int was=seconds;seconds=std::min(seconds+dt,14400);
      if((was<300&&seconds>=300)||was/7200!=seconds/7200)advance(k,2*(seconds/7200-was/7200));
      return true;
    }
    if(fish(k)&&on&&swim<hours[species(k)]*3600){
      swim=std::min(swim+dt,hours[species(k)]*3600);return true;
    }
    return false;
  }
  void accept(int k,int act){
    if(plant(k)&&act==Watch&&last==age)return;
    last=age;lastKind=act;
    if(act==Water&&actions[Water]!=age)advance(k,1);
    if(act!=Water)lastOther=age;
    if(act==Present||act==Sneeze||act==Celebrate||act==Catch){
      lastBloomGesture=age;
      if(!firstBloomGesture)firstBloomGesture=age;
    }
    actions[act]=age;
  }
  bool valid(int k) const {
    auto day=[&](int n){return n>=0 && n<=age;};
    if(kept<0||kept>1||on<0||on>kept||!place.valid(k)||glaze<0||glaze>4||today<0||
       today>(cup(k)?4000000:0)||swim<0||swim>(fish(k)?hours[species(k)]*3600:0)||
       age<1||age>1000000||stage<0||stage>(plant(k)?6:0)||points<0||points>(plant(k)?days[k]*8:0)||
       seconds<0||seconds>(plant(k)?14400:0)||!day(last)||!day(lastOther)||!day(firstBloomGesture)||
       !day(lastBloomGesture)||lastKind < -1||lastKind>=Actions)return false;
    for(int d:actions)if(!day(d))return false;
    return true;
  }
};
struct Book {
  int enabled=1,care=1,day=0,strokes=0,total=0,serial=0;
  std::int64_t lastStroke=0,lastVisit=0;
  int visitors[Limit]{};
  Item data[Count]{};
  // The original record prefix remains fixed. Preferred sizes survive
  // temporary skin and space constraints.
  std::array<uint8_t,Count> preferred{};
  int percent(int k) const {return preferred[k]?preferred[k]:int(std::lround(data[k].place.scale*100));}
  // Legacy workspaces can have three plants. Keep all records, project
  // only two of those plants, and settle the choice on explicit desk edits.
  int rested()const{
    int n=0;
    for(int k=0;k<Count;k++)if(data[k].on&&nearby(k)&&++n>2)return k;
    return -1;
  }
  Layout layout(const Obstacles& props={},Reach shape={})const {
    if(!enabled)return {};
    int hands[2]={},nh=0,loose[Capacity]={},nf=0;
    for(int k=0;k<Count;k++)if(data[k].on){
      if(nearby(k)){if(nh<2)hands[nh++]=k;}
      else if(nf<Capacity)loose[nf++]=k;
    }
    // Prioritize contact positions. Try alternatives only if an item
    // would disappear or shrink. With at most three objects this is bounded.
    Layout fit;
    int best=-1;
    auto arrange=[&](bool reverse,bool edge,bool compact=false){
      Layout q;int score=0;
      auto append=[&](int k){
        Place p=data[k].place;
        if(edge)p.y=nearby(k)?233.f:(q.count%2?0.f:233.f);
        // Extremely high dog tails can cover the entire left shelf.
        // As a last resort, stack two nearby objects on the opposite
        // shelf. Only this transient layout uses the smaller scale.
        if(compact&&nearby(k)){p.scale=.72f;p.y=q.count?0.f:233.f;}
        if(q.count<Capacity&&q.free(k,p,props,shape)){
          q.items[q.count++]={k,p};
          score+=1000-std::max(0,int(std::lround((data[k].place.scale-p.scale)*100)));
        }
      };
      for(int i=0;i<nh;i++)append(hands[reverse?nh-1-i:i]);
      for(int i=0;i<nf;i++)append(loose[i]);
      if(score>best){best=score;fit=q;}
      return score==1000*(nh+nf);
    };
    if(!arrange(false,false)&&nh+nf>1){
      do {
        if((nh==2&&arrange(true,false))||arrange(false,true)||
           (nh==2&&arrange(true,true)))break;
      } while(std::next_permutation(loose,loose+nf)&&!arrange(false,false));
    }
    if(shape.dog&&nh==2&&fit.count<nh+nf){
      arrange(false,false,true);
      if(fit.count<nh+nf)arrange(true,false,true);
    }
    Layout ordered;
    for(int k=0;k<Count;k++)if(int i=fit.index(k);i>=0)ordered.items[ordered.count++]=fit.items[i];
    return ordered;
  }
  bool fitSizes() {
    Book desired=*this;desired.enabled=1;
    int count=0;
    for(int k=0;k<Count;k++)if(data[k].on){
      ++count;
      if(preferred[k])desired.data[k].place.scale=preferred[k]/100.f;
    }
    if(count>Capacity||rested()>=0)return false;
    const auto standard=desired.layout();
    if(standard.count!=count)return false;
    for(int j=0;j<count;j++){
      const auto& item=standard.items[j];
      const int k=item.id, want=percent(k);
      preferred[k]=std::lround(item.p.scale*100)==want?0:uint8_t(want);
      data[k].place=item.p;
    }
    return true;
  }
  bool hasPreferences()const{
    return std::any_of(preferred.begin(),preferred.end(),[](uint8_t z){return z!=0;});
  }
  bool move(int k,Place p,const Layout& current,const Obstacles& props,Reach shape) {
    if(current.index(k)<0||!constrain(k,p,shape)||!current.fits(k,p,props))return false;
    Book trial=*this;trial.data[k].place=p;
    // The pointer moves the size currently drawn. A temporary fit around
    // this skin's props is not a user request to permanently shrink it.
    if(std::lround(p.scale*100)<percent(k))trial.preferred[k]=uint8_t(percent(k));
    // A parked V1.12 plant must not keep its invisible old footprint.
    // As with a .catdesk edit, settle it only on a successful move.
    if(int parked=trial.rested();parked>=0)trial.data[parked].on=0;
    if(!trial.valid())return false;
    auto result=trial.layout(props,shape);
    if(result.count!=current.count)return false;
    for(int i=0;i<current.count;i++){
      const auto& old=current.items[i];int j=result.index(old.id);
      if(j<0||!result.items[j].p.same(old.id==k?p:old.p))return false;
    }
    *this=trial;return true;
  }
  bool valid(bool legacy=false) const {
    if(day<0||day>4000000||enabled<0||enabled>1||care<0||care>1||total<0||total>Limit||
       strokes<0||strokes>10||lastStroke<0||lastVisit<0||serial<0||serial>999999999)return false;
    Layout q;
    for(int k=0;k<Count;k++){
      if(!data[k].valid(k)||(legacy&&!data[k].place.valid())||(preferred[k]&&(!data[k].kept||preferred[k]<72||preferred[k]>maxPercent(k))))return false;
      if(data[k].on){
        if(q.count>=Capacity)return false;
        if(legacy){
          for(int j=0;j<q.count;j++)
            if(data[k].place.box(1).overlaps(q.items[j].p.box(1)))return false;
        }else if(!q.fits(k,data[k].place,{}))return false;
        q.items[q.count++]={k,data[k].place};
      }
    }
    for(int i=0;i<total;i++)if(visitors[i]<0||visitors[i]>=Count||!data[visitors[i]].kept)return false;
    return true;
  }
  void visibleItemsOnly(){
    if(!enabled)for(auto& p:data)p.on=0;
    enabled=care=1;
  }
  bool any() const {for(const auto& p:data)if(p.kept)return true;return false;}
  bool begin(int today){
    bool changed=false;
    // One-day cups expire even when the whole workspace is hidden.
    for(auto& p:data)if(p.on&&p.today&&today>p.today){p.on=0;changed=true;}
    if(changed&&hasPreferences())fitSizes();
    if(!enabled||today<=day)return changed;
    if(day)for(int k=0;k<Count;k++)if(data[k].kept)data[k].morning(k);
    day=today;strokes=total=0;std::fill(std::begin(visitors),std::end(visitors),0);
    return true;
  }
  bool spend(int dt){
    if(!enabled||dt<=0||dt>6)return false;
    bool changed=false;
    for(int k=0;k<Count;k++)if(data[k].kept)changed|=data[k].spend(k,dt);
    return changed;
  }
  bool pet(std::int64_t t,int today){
    if(!enabled||today<1||today>4000000||t<0)return false;
    bool have=false;for(int k=0;k<8;k++)have|=data[k].kept!=0;
    if(!have)return false;
    const bool changed=begin(today);
    if(day!=today||t-lastStroke<30||strokes>=10)return changed;
    lastStroke=t;
    if(++strokes==10)for(int k=0;k<8;k++)if(data[k].kept)data[k].advance(k,1);
    return true;
  }
  bool mark(int k,int act,std::int64_t t,int today){
    if(k<0||k>=Count||act<0||act>=Actions||!enabled||!care||!data[k].on||day!=today||total>=Limit||
       (!plant(k)&&act!=Watch&&!(warm(k)&&act==Sniff)))return false;
    data[k].accept(k,act);
    visitors[total++]=k;lastVisit=t;return true;
  }
};
static_assert(offsetof(Book,preferred)==2656,"DeskV1 compatibility");
static_assert(std::is_trivially_copyable<Book>::value,"Only fixed-sized local state");
} // namespace catdesk
