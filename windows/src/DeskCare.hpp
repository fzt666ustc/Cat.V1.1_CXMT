#pragma once
#include "DeskBook.hpp"
#include "SecretPose.hpp"

namespace catdesk {
struct Visit {Target target{};int act=-1;};
inline Visit choose(const Book& b,const Layout& shown,int day,std::int64_t now,bool night,Reach reach,bool dog=false,int lastGlance=-1){
  if(!b.enabled||!b.care||b.total>=Limit||day!=b.day||now<b.lastVisit||!shown.count)return {};
  const auto dt=now-b.lastVisit;
  int ids[Capacity]{},n=0,obj=-1;
  auto make=[&](int k){
    const auto& it=b.data[k];
    return Target{k,it.stage,shown.items[shown.index(k)].p,it.flowering(k,night)};
  };
  if(dog){
    if(dt<1800)return {};
    const int choices=shown.count-(shown.count>1&&shown.index(lastGlance)>=0?1:0);
    int next=-1,hits=Limit+1;
    for(int i=0;i<shown.count;i++){
      const int k=shown.items[i].id;
      if(shown.count>1&&k==lastGlance)continue;
      if(choices>1&&b.total&&k==b.visitors[b.total-1])continue;
      const int times=int(std::count(b.visitors,b.visitors+b.total,k));
      if(times<hits){hits=times;next=k;}
    }
    if(next<0)return {};
    const auto target=make(next);
    for(int a:{Tap,Sniff})if(b.data[next].lastKind!=a&&target.dogCan(a,reach))return {target,a};
    return {target,Watch};
  }
  auto waiting=[&](int k,bool regular=false){const auto& p=b.data[k];return p.age-(regular?p.lastOther:p.last);};
  for(int i=0;i<shown.count;i++){
    int k=shown.items[i].id;
    if(plant(k))ids[n++]=k;
    else if(waiting(k)>0&&(obj<0||waiting(k)>waiting(obj)))obj=k;
  }
  auto order=[&](bool regular){
    for(int i=1;i<n;i++)for(int j=i;j>0&&waiting(ids[j],regular)>waiting(ids[j-1],regular);--j)
      std::swap(ids[j],ids[j-1]);
  };
  order(false);
  auto glance=[&](int k){
    Target t=make(k);return Visit{t,t.can(Sniff,reach)&&(!b.data[k].last||b.data[k].lastKind!=Sniff||waiting(k))?Sniff:Watch};
  };
  if(dt>=40)for(int i=0;i<n;i++){
    int k=ids[i];
    if(!b.data[k].stage&&!b.data[k].last){
      Target t=make(k);return {t,t.can(Sow,reach)?Sow:Watch};
    }
  }
  if(dt<1800)return {};
  for(int i=0;i<n;i++){
    auto t=make(ids[i]);
    if(((t.stage==6&&t.id!=Evening)||t.bloom)&&t.can(Celebrate,reach)&&!b.data[t.id].actions[Celebrate])return {t,Celebrate};
  }
  if(b.total%2&&obj>=0)return glance(obj);
  for(int i=0;i<n;i++){
    auto t=make(ids[i]);const Item& p=b.data[t.id];int last=p.actions[Water];
    if(t.stage>=1&&t.can(Water,reach)&&p.age-last>=(last?1+(last+t.id)%3:1))return {t,Water};
  }
  if(night&&shown.index(Evening)>=0){
    const auto t=make(Evening);const auto& it=b.data[Evening];
    if(t.stage==6&&it.age-it.lastBloomGesture>=3)
      for(int a:{Present,Sneeze,Catch}){
        int last=it.actions[a]?it.actions[a]:it.firstBloomGesture;
        if(it.age-last>=(a==Present?26:a==Sneeze?17:8)&&t.can(a,reach))return {t,a};
      }
  }
  order(true);
  for(int i=0;i<n;i++){
    int k=ids[i];const auto& p=b.data[k];if(!waiting(k,true))continue;
    Target t=make(k);
    auto due=[&](int a,int gap,int after=0){
      return p.age>=after&&t.can(a,reach)&&(!p.actions[a]||p.age-p.actions[a]>=gap);
    };
    int bloom=p.actions[Celebrate];
    if(k!=Evening&&due(Present,21+k,20+k))return {t,Present};
    if(due(Cuddle,8+k,2))return {t,Cuddle};
    if(k!=Evening&&due(Sneeze,12+k,std::max(12,bloom+3)))return {t,Sneeze};
    if(due(Sweep,5+k%3,5))return {t,Sweep};
    if(k!=Evening&&due(Catch,5,bloom+2))return {t,Catch};
    if(due(Sniff,t.bloom?2:4)&&(t.bloom||(p.age+k)%3==0))return {t,Sniff};
    if(due(Tap,2))return {t,Tap};
    return {t,Watch};
  }
  if(obj>=0)return glance(obj);
  int next=-1,hits=Limit+1;
  for(int i=0;i<shown.count;i++){
    int k=shown.items[i].id;
    if(shown.count>1&&b.total&&k==b.visitors[b.total-1])continue;
    int times=int(std::count(b.visitors,b.visitors+b.total,k));
    if(times<hits){hits=times;next=k;}
  }
  if(next<0)return {};
  auto target=make(next);
  return {target,warm(next)&&b.data[next].lastKind!=Sniff&&target.can(Sniff,reach)?Sniff:Watch};
}
inline float saturate(float v){return std::clamp(v,0.f,1.f);}
inline float ease(float v){v=saturate(v);return v*v*(3-2*v);}
inline float fract(double v){return float(v-std::floor(v));}
// All swim frequencies (including the neon school) repeat over 200*pi
// seconds. Reduce only at the point of use, keeping the same pose after
// days of uptime and the same phase for the fish and the cat's gaze.
inline float swimPhase(double seconds){return float(std::fmod(seconds,200.0*3.141592653589793));}
inline Pos mix(Pos a,Pos b,float f){return {a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f};}
struct Swim {
  Pos pt;float yaw,tilt,size,flick,young;
  Swim(float time,int k,float att,int age){
    struct Speed {float pace,range,depth,fins;};
    constexpr Speed movement[]={
      {.52f,10.25f,2.95f,5.1f},{.41f,8.9f,3.45f,3.6f},{.64f,11,3.3f,6.6f},{.34f,10.1f,2.9f,3.4f},
      {.43f,9.3f,2.5f,3.8f},{.74f,9.7f,3.43f,6.3f},{.79f,10.1f,3.2f,7.5f},{.33f,8.5f,4.7f,6.5f}
    };
    auto m=movement[species(k)];
    float a=m.pace*time+.16f*std::sin(.81f*time),d=std::cos(a),speed=d+.055f*std::cos(2.7f*time);
    float nearSide=att*.46f;
    pt={m.range*(std::sin(a)*(1-nearSide)-nearSide),-5.9f+m.depth*std::sin(2*a-.4f)+.74f*std::sin(1.85f*time)-1.25f*att};
    yaw=std::tanh((k==Neon||k==Guppy?4.3f:3.7f)*speed);
    tilt=(k==Puffer?.09f:.19f)*std::cos(2*a-.4f)+.052f*std::cos(1.85f*time);
    float v=age/180.f;
    young=(1-v)*(1-.38f*v);
    size=(.965f+.085f*d)*(1-(k==Neon?.21f:k==Puffer?.28f:.34f)*young);
    flick=std::sin(time*m.fins+std::sin(a*3))*(.65f+.35f*std::abs(d))*(1+.08f*young);
  }
};
struct Dew {
  Pos pt; float alpha;
  Dew(double time,int j=0){
    float phase=fract(time/8.6f+j*.397f+.134f),v=ease((phase-.21f)/.64f);
    pt={(j?6.3f:-10.f)*(1-.16f*v)+.52f*std::sin(10*v),(j?-20.f:-15.f)+30*v};
    alpha=saturate(std::min(phase*6,(1-phase)*7));
  }
};

// id 70 uses the existing skeleton only. It never indexes the 70 secret tracks.
constexpr int CarePose=70;
struct Moment : Visit {
  float t=0,blend=1;
  bool dog=false;
  Pos touch{};
  double clock=0;
  float rise(float a,float b)const{return ease((t-a)/(b-a));}
  float hold(float a,float b,float c,float d)const{return rise(a,b)*(1-rise(c,d));}
  float beat(float a,float b,float d)const{return hold(a,b,b,d);}
  float side()const{return target.p.side();}
  Pos offset(float x,float y)const{return {target.p.x+side()*x,target.p.y+y};}
  float attention()const{
    if(fish(target.id))return blend*hold(.48,2.02,2.78,4.4);
    if(cold(target.id))return blend*hold(.61,1.51,3.21,4.26);
    if(act==Sniff&&warm(target.id))return blend*(beat(1.69,2.18,2.69)+beat(2.63,3.06,3.68));
    return 0;
  }
  float tiltCan()const{return -.12f+.63f*hold(1.41,2.21,3.84,4.49)+.046f*std::sin(4.7f*t)*hold(2,2.4,3.4,4.1);}
  float gather()const{return hold(1.48,3.02,5.49,7.12);}
  bool carried()const{return act==Cuddle&&gather()*blend>0;}
  Pos held()const{
    float a=gather()*blend;
    Pos q=mix(offset(0,0),{184+3*side(),202+1.5f*beat(3.23,4.14,5.17)},a);
    q.y-=3.4f*std::sin(a*3.14159265f);
    return q;
  }
  Pos drift()const{
    float r=saturate((t-.31f)/1.96f),wind=std::sin(3.14159265f*r);
    Pos q=mix(target.leaf(),offset(-50+24*rise(2.67,3.41)+5*rise(3.46,4.17),20),r);
    q.x+=side()*14*std::sin(r*8.6f)*wind;q.y-=2.9f*std::sin(r*9.5f)*wind;
    return q;
  }
  Pos gift()const{
    float take=hold(.82,1.58,1.85,2.79),show=hold(2.04,3.71,5.44,6.56);
    Pos leaf=target.leaf(),a=mix({184+45*side(),191},{leaf.x-8*side(),std::max(165.f,leaf.y-5)},take);
    Pos h=mix(a,{184+side()*10,188-5.7f*beat(3.19,4.02,5.43)},show);
    h.y-=12*std::sin(3.14159265f*show);
    return h;
  }
  Pos sowHand()const{
    float reach=hold(.73,1.92,3.7,4.67),pat=beat(2.47,2.97,3.36)+.9f*beat(3.36,3.62,3.96);
    return offset(-49+31*reach+6*pat,-23-10*reach+26*pat);
  }
  Pos seedSite()const{return target.p.world({-3,-1.4f});}
  Pos landing()const{
    float lift=hold(3.32,4.18,4.5,5.27);
    return {184+side()*(52-19*lift),180+5*beat(2.88,3.1,3.47)-20*lift};
  }
  Pos petal()const{
    float q=saturate((t-.67f)/2.43f),a=3.14159265f*q;auto hand=landing();hand.y-=10;
    Pos b=mix(target.flower(),hand,q);
    b.x+=side()*13*std::sin(2.85f*a)*std::sin(a);b.y-=5.1f*std::sin(3*a)*(1-q);
    return b;
  }
  SecretPose pose(int fishAge=180)const {
    SecretPose v;
    if(act<0||act>=Actions)return v;
    v.id=CarePose;v.elapsed=t;v.gain=blend;v.smile=true;
    float end=duration[act],s=side(),lift=0,otherLift=0,lean=0,bow=0,roll=0,viewer=0;
    Pos hand=target.leaf(),focus=target.flower(),other{};
    switch(act){
      case Sow:{
        float a=hold(.73,1.92,3.7,4.67),b=beat(2.47,2.97,3.36)+.9f*beat(3.36,3.62,3.96);
        hand=sowHand();lift=hold(.5,1.48,3.85,4.87);focus=mix(hand,seedSite(),rise(1.91,2.47));
        bow=7*b+3*a;lean=1.06f*a;v.tailY=-14*a;v.closure=beat(4.03,4.45,4.93);v.pupil=.22f*a;
        break;
      }
      case Watch:{
        float a=hold(.81,1.73,2.81,3.85),b=beat(2.57,3.16,4.02);
        lean=.8f*a;bow=5*a-5.3f*b;roll=.23f*a-.14f*b;
        v.pupil=.39f*a;v.closure=beat(3.28,3.56,3.96);v.tailY=-19*b;
        if(fish(target.id)){
          auto pt=Swim(swimPhase(clock),target.id,attention(),fishAge).pt;
          focus=target.p.world(pt);float look=hold(.52,1.48,3.31,4.32);
          lean=.93f*look;roll=(.16f+pt.x*.016f)*look;bow=(6+pt.y*.45f)*look;
          v.pupil=.42f*look;v.closure=.81f*beat(3.66,3.94,4.27);v.tailY=-12*look;v.tailX=pt.x*.66f*look;
        }else if(cold(target.id)){
          Dew d(clock);focus=target.p.world(mix({-7,-10},d.pt,d.alpha));
          float look=hold(.53,1.49,3.18,4.24);
          lean=.92f*look;roll=(.17f+.036f*std::cos(2.3f*t))*look;bow=(5+.26f*d.pt.y*d.alpha)*look;
          v.pupil=.29f*look;v.closure=.68f*beat(3.48,3.79,4.23);v.tailY=-8*look;
        }
        break;
      }
      case Water:{
        float a=hold(.67,1.67,4.22,5.2),b=hold(1.58,2.29,3.81,4.62);
        lift=hold(.39,1.27,4.53,5.53);
        hand=offset(-46-8*a+1.6f*b,-14-23*a-5*b+std::sin(t*4.7f)*b);
        focus=mix(hand,target.p.world({-9,0}),rise(1.22,2.02));lean=.56f*b;
        bow=4.3f*b-2.9f*beat(4.17,4.71,5.32);roll=-.08f*b;
        v.tailY=-18*a;v.tailX=6*std::sin(2*t)*a;v.closure=beat(4.14,4.39,4.72);v.pupil=.19f*b;
        break;
      }
      case Tap:{
        lift=hold(.59,1.41,3.54,4.53);
        float a=hold(1.31,2,3.16,3.85),b=beat(1.91,2.18,2.43)+.68f*beat(2.83,3.09,3.27);
        if(dog)hand=touch;
        focus=hand;hand.x-=s*(19-12*a-8*b);hand.y+=-13+7*a+6*b+(dog?4:0);
        lean=a;roll=.096f*b;v.pupil=.28f*a;v.closure=.76f*beat(3.04,3.27,3.64);
        bow=4*b-2.5f*beat(3.45,3.97,4.76);v.tailY=-12*a-6*b;break;
      }
      case Sniff:{
        float a=hold(.61,1.89,3.34,4.75),b=beat(1.81,2.2,2.61)+beat(2.61,3.02,3.48),c=beat(3.43,4.01,4.72);
        lean=1.52f*a+.23f*b;bow=std::clamp((focus.y-130)*.3f,-3.f,9.f)*a-2.4f*b-4.9f*c;
        roll=-.088f*a+.2f*c;v.closure=.95f*hold(1.58,1.95,3.74,4.52);v.squash=.02f*b-.022f*c;
        v.breath=b;v.tailY=-18*c-12*a;v.fold=.17f*c;break;
      }
      case Catch:{
        lift=hold(1.25,2.44,4.67,5.63);hand=landing();focus=petal();
        v.exposePad=lift;v.pupil=.37f*hold(.47,1,3.19,3.87);
        float a=beat(2.74,3.18,3.81),b=hold(3.22,4.19,4.45,5.38);
        lean=.41f*lift+.62f*a;bow=4.5f*a-3.3f*b;roll=.17f*b;
        v.closure=beat(4.04,4.42,4.94);v.tailY=-22*lift;break;
      }
      case Cuddle:{
        float u=gather(),hug=hold(2.72,3.47,5.18,5.99),stretch=beat(.61,1.5,2.65)+beat(5.89,7.1,8.04);
        float rub=beat(3.12,3.8,4.45)+.73f*beat(4.42,4.9,5.47),z=target.p.scale;
        Pos q=held();float y=q.y+(8+3*u)*z;
        lift=hold(.36,1.46,7.11,8.09);otherLift=hold(1.92,2.99,5.52,6.44);
        hand={q.x+s*(6+10*u)*z,y-8*beat(.46,.9,1.46)-8*beat(7.11,7.61,8.21)};
        other={184-s*(40-27*u),y-2*u-8*std::sin(3.14159265f*otherLift)};
        focus=q;focus.y-=13;v.closure=hug;v.fold=.21f*rub;lean=11*stretch;
        v.squash=.028f*stretch-.024f*hug;bow=3.9f*stretch-5*hug+2*rub;
        v.tailY=-24*hug;v.tailX=6*std::sin(2.1f*t)*hug;
        if(s>0){float clear=hold(.13,1.4,7.21,8.33)*(1-.82f*u);v.tailX-=39*clear;v.tailY-=28*clear;}
        v.pupil=.16f*stretch;roll=.092f*stretch+.11f*std::sin((t-3)*3.79f)*hug;break;
      }
      case Sweep:{
        float a=hold(1.56,2.54,3.63,4.53),b=rise(2.67,3.41),c=beat(3.42,3.74,4.21);
        lift=hold(1.14,2.09,3.9,4.88);
        hand=offset(-61+24*b+4.6f*c,5+14*a-9*beat(3.97,4.35,4.8));focus=drift();lean=6*a;bow=4.8f*a+2.2f*c;
        roll=.16f*beat(.2,1.35,2.39)-.09f*c;v.pupil=.39f*beat(.56,1.48,3.43);v.tailY=-12*a;v.closure=beat(4.3,4.67,5.05);break;
      }
      case Sneeze:{
        float a=hold(.52,1.68,2.8,3.89),b=beat(.86,1.52,1.89)+beat(1.9,2.21,2.49);
        float inhale=beat(2.32,2.99,3.14),achoo=beat(3,3.18,3.68),up=beat(3.24,3.65,4.28);
        float shake=std::sin(15.6f*(t-4))*hold(3.88,4.07,4.41,4.94);
        v.pupil=.41f*inhale;v.smile=false;
        v.closure=.72f*b+hold(2.94,3.06,3.61,4.01)+.84f*beat(4.69,4.86,5.22);
        v.fold=.71f*achoo-.17f*inhale+.1f*shake;
        bow=2.3f*b-6.3f*inhale+10*achoo-2.3f*up;
        v.squash=.057f*inhale-.074f*achoo+.024f*up;roll=-.13f*inhale+.12f*achoo+.098f*shake;
        lean=9.4f*a+1.6f*b-8.2f*inhale+7.8f*achoo;v.tailY=-28*achoo-9*up;v.tailX=-9*up;
        focus.y+=28*achoo-28*inhale;viewer=hold(3.74,4.46,5.71,6.14);break;
      }
      case Present:{
        float a=hold(2.45,3.59,5.67,6.62);hand=gift();lift=hold(.45,1.37,5.95,6.98);
        focus=hand;focus.y-=16;lean=6.7f*beat(.51,1.58,2.44);
        bow=3.4f*beat(.83,1.74,2.51)-6.1f*a;v.tailY=-30*a;v.tailX=6*std::sin(3*t)*a;
        roll=.145f*beat(3.03,4.25,5.42);viewer=a;v.closure=hold(4.09,4.39,4.81,5.22);v.pupil=.28f*a;break;
      }
      case Celebrate:{
        lift=hold(.75,1.65,3.44,4.53);float l=beat(1.05,1.78,2.36),r=beat(1.85,2.52,3.19),again=beat(2.77,3.25,3.8);
        float bob=l+r+again*.63f;otherLift=hold(.85,1.94,3.57,4.66);
        hand={184+s*(44+6*r),177-17*(l+again)};other={184-s*(44+7*l),177-17*(r+.5f*again)};
        bow=3.1f*beat(.37,.81,1.25)-6*bob;v.tailY=-24*lift-4*bob;v.pupil=.47f*beat(.06,.56,1.28);
        v.squash=.038f*bob;v.exposePad=lift;roll=.115f*(r-l)+.18f*beat(3.51,3.98,4.75);
        viewer=hold(.51,1.42,3.51,4.76);v.closure=hold(1.64,1.98,3.13,3.66);break;
      }
    }
    float dx=focus.x-184,dy=focus.y-127,perk;
    if(act>=Sweep){
      v.gaze=hold(.02,.29,end-.81,end-.21);v.turn=hold(.17,.91,end-.88,end-.11);
      float view=1-viewer;
      v.yaw=.84f*dx/std::sqrt(dx*dx+2704)*view;v.pitch=.76f*dy/std::sqrt(dy*dy+2601)*view;
      v.gazeX=dx/std::sqrt(dx*dx+.33f*dy*dy+576)*view;v.gazeY=dy/std::sqrt(.23f*dx*dx+dy*dy+576)*view;
      v.lean=.012f*v.yaw*v.turn+s*lean*.0066f;v.tilt=s*roll;v.x=s*lean;perk=.32f*beat(.13,.51,.98);
    }else{
      v.gaze=hold(.025,.32,end-.75,end-.14);v.turn=hold(.18,.95,end-.99,end-.02);
      v.gazeX=dx/std::sqrt(dx*dx+.27f*dy*dy+690);v.gazeY=dy/std::sqrt(dy*dy+.25f*dx*dx+650);
      v.yaw=.91f*dx/std::sqrt(dx*dx+2116);v.pitch=.89f*dy/std::sqrt(dy*dy+2601);
      v.tilt=s*(.072f*v.turn+roll);v.lean=s*(.024f*v.turn+.047f*lean);v.x=s*(1.8f*v.turn+6.6f*lean);
      perk=.31f*beat(.32,.65,.99)+.23f*beat(end-1.5,end-1.29,end-.91);
    }
    v.y=bow;
    if(s<0){v.earL=-perk;v.pawL=lift;v.targetL={hand.x,hand.y};v.pawR=otherLift;v.targetR={other.x,other.y};}
    else{v.earR=perk;v.pawR=lift;v.targetR={hand.x,hand.y};v.pawL=otherLift;v.targetL={other.x,other.y};}
    return v;
  }
};
struct Director {
  double lastTick=-1,quiet=-1,started=0,stop=-1;
  bool tried=false,committed=false,drawn=false;
  int lastGlance=-1;
  void painted(){
    if(m.dog&&running()&&m.t>=contact[m.act]&&m.blend>.99f)drawn=true;
  }
  Moment m;
  bool running()const {return m.act>=0;}
  void pause(){m={};lastTick=quiet=stop=-1;committed=tried=drawn=false;}
  // Exactly one look per natural rest. An aborted approach does not spend
  // a slot. Losing focus, entering a meeting, etc. does not queue a visit.
  bool step(Book& b,const Layout& shown,double now,int day,std::int64_t stamp,
            bool dark,Reach reach,bool allowed,bool busy,double clock,bool dog=false){
    if(!allowed||!b.enabled||!b.care||!shown.count||day!=b.day||
        (lastTick>=0&&(now<lastTick||now-lastTick>=1.5))){pause();return false;}
    lastTick=now;
    if(running()){
      int k=m.target.id,i=shown.index(k);
      if(m.dog!=dog||i<0||!shown.items[i].p.same(m.target.p)){pause();return false;}
      if(busy&&stop<0)stop=now;
      m.blend=stop<0?1:1-ease(float((now-stop)/.19));
      m.t=float(now-started);m.clock=clock;
      if(m.blend<=0||m.t>=duration[m.act]){pause();return false;}
      if(!committed&&stop<0&&m.t>=contact[m.act]){
        // Dogs only use a visit after the contact was actually drawn. An
        // unreachable planter must not monopolize the next idle interval.
        if(dog&&!drawn)return false;
        if(dog&&m.act==Watch&&nearby(k)&&!m.target.dogReachable(reach)){
          lastGlance=k;return false;
        }
        committed=true;lastGlance=-1;
        return b.mark(k,m.act,stamp,day);
      }
      return false;
    }
    if(busy){quiet=-1;tried=false;return false;}
    if(quiet<0){quiet=now;return false;}
    if(tried||now-quiet<6)return false;
    tried=true;
    if(now-quiet>=9)return false;
    static_cast<Visit&>(m)=choose(b,shown,day,stamp,dark,reach,dog,lastGlance);
    m.dog=dog;drawn=false;
    if(dog&&m.act==Tap)m.touch=m.target.dogTouch(reach);
    started=now;m.clock=clock;return false;
  }
};
} // namespace catdesk
