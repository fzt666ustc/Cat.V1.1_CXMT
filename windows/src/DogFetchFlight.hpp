#pragma once
#include "DogFetchArt.hpp"

// Flight profile, gesture thresholds and lay-down timing adapted from the
// native KuroCat DogFetch and PotePup 0.2.0. All distances are screen pixels.
namespace dogfetch {
struct Stage {
    const Atlas* sprites=nullptr;
    Box area,pet,field,track;
    V home,dock;
    double s=1,art=1,side=1,radius=0;
    V jaw(double sign,double dip=0,double pivot=0)const{
        const Frame& f=sprites->frames[Trot];
        return (f.mouth-f.center).rotate(dip*27*rad-f.balance*pivot).facing(sign)*art;
    }
    Box bounds(const Pose& p)const {
        auto ink=sprites->frames[p.frame()].ink(p,art);
        auto box=ink.inset(-9*art,-9*art);
        box.b=max(box.b,ink.b+p.shadowLift()+6);
        if(p.held){
            double margin=p.flash>0?48:32;
            box.add(p.joint-V{margin,margin});box.add(p.joint+V{margin,margin});
        }
        return {p.dog.x+box.x*s-2,p.dog.y+box.y*s-2,p.dog.x+box.r*s+2,p.dog.y+box.b*s+2};
    }
    V fit(const Pose& p)const{
        const Box r=bounds(p);
        return {p.dog.x+max(0.,area.x-r.x)-max(0.,r.r-area.r),
                p.dog.y+max(0.,area.y-r.y)-max(0.,r.b-area.b)};
    }
    bool build(Box visible,Box frame,bool flipped,const Atlas& bank){
        auto local=visible.intersect(frame);
        if(local.w()<76||local.h()<48||visible.w()<240||visible.h()<200)return false;
        sprites=&bank;area=visible;pet=frame;side=flipped?-1:1;
        s=frame.w()/360;
        if(s<=0||s>10||visible.w()<=100*s+8||visible.h()<=100*s+8)return false;
        field=visible.inset(33*s+2,19*s+2);
        art=bank.size;
        // Fit the worst registered pose once. Never stretch the body during a
        // stride or when the mouth reverses direction in the turn.
        for(int attempt=0;attempt<5;attempt++){
            double factor=1;radius=0;
            auto include=[&](const Pose& p){
                Box r=bounds(p);radius=max({radius,std::abs(r.x),std::abs(r.r)});factor=min({factor,(area.w()-2)/r.w(),(area.h()-2)/r.h()});
            };
            for(int i=0;i<=32;i++){
                const double t=i/32.;
                Pose p;p.held=true;p.phase=Phase::Turn;p.pivot=t;p.step=1;
                p.joint=jaw(1,0,t);p.flash=t<.32?1:0;include(p);
                p.phase=Phase::Scoop;p.pivot=p.step=0;p.dip=t;p.joint=jaw(1,t);p.flash=1;include(p);
                p.phase=Phase::Jump;p.dip=0;p.jump=t;p.joint=jaw(1);include(p);
                p.phase=Phase::Return;p.jump=p.flash=0;p.stride=t*2*pi;p.reach=1;include(p);
                p.phase=Phase::Sprint;p.held=false;include(p);
            }
            if(factor>=1)break;
            if(attempt==4)return false;
            art*=factor*.99;
        }
        radius=std::ceil(radius+4);
        track=area.inset(min(area.w()*.46,(180*art+12)*s+2),min(area.h()*.44,(145*art+12)*s+2));
        home=track.pin({pet.mid().x,pet.b-pet.h()*.42});
        dock=field.pin({pet.mid().x-side*pet.w()*.25,pet.b-24*s});
        return true;
    }
    // Always translate from the original launch frame, even when several
    // drag events arrive between render ticks. Screen clamping cannot drift.
    Stage following(Box frame)const{
        Stage moved=*this;
        moved.pet=frame;
        moved.home=track.pin({frame.mid().x,frame.b-frame.h()*.42});
        moved.dock=field.pin(dock+(frame.mid()-pet.mid()));
        return moved;
    }
    Box plateBox()const{return Box::around(dock,32*s,19*s);}
    bool clearAt(V center,const std::function<bool(POINT)>& blocked)const{
        if(!area.intersect(pet).inset(33*s+2,19*s+2).contains(center))return false;
        if(!blocked)return true;
        for(double dx:{0.,-16.,16.,-31.,31.})for(double dy:{0.,-17.,17.}){
            if(blocked((center+V{dx,dy}*s).point()))return false;
        }
        return true;
    }
    bool park(const std::function<bool(POINT)>& blocked,bool keep=false){
        if(keep&&clearAt(dock,blocked))return true;
        auto local=area.intersect(pet).inset(33*s+2,19*s+2);
        if(local.w()<=0||local.h()<=0)return false;
        double best=1e30;
        auto tryPoint=[&](V v,bool fallback){
            v=local.pin(v);
            if(!fallback&&std::abs(v.x-home.x)<74*s)return;
            double gap=v.x>home.x?v.x-area.x:area.r-v.x;
            double score=.4*max(0.,home.y-v.y);
            score+=fallback?std::abs(v.y-home.y)-.3*std::abs(v.x-home.x):
                18*max(0.,(364*art+90)*s-gap)+2*max(0.,143*s-std::abs(v.x-pet.mid().x))+.6*std::abs(v.y-home.y-40*s);
            if(score>=best||!clearAt(v,blocked))return;
            dock=v;best=score;
        };
        for(int h:{24,44,72,106,148,196,244,289,335})
            for(double sign:{-side,side})for(int x:{143,132,114,90,74})
                tryPoint({pet.mid().x+x*s*sign,pet.b-h*s},false);
        if(best==1e30)for(int j=0;j<=12;j++)for(int i=0;i<=14;i++)
            tryPoint({local.x+i*local.w()/14,local.y+j*local.h()/12},true);
        return best<1e30;
    }
};

// Gesture samples only exist during the local user grab. No global pointer
// polling or storage. Stationary release decays speed but retains direction.
struct Grip {
    struct Sample {V p;double t;};
    V start,point,aim,unit;
    std::vector<Sample> samples;
    double reach=0,aimTime=0,peak=0;
    bool left=false,cancel=false;
    void begin(V p,double t){*this=Grip{};start=point=p;samples.push_back({p,t});}
    void move(V p,double t,const Stage& a){
        point=p;reach=max(reach,(p-start).length());samples.push_back({p,t});
        while(samples.size()>24||(samples.size()>2&&samples[1].t<t-.082))samples.erase(samples.begin());
        if(!a.plateBox().inset(-10*a.s,-10*a.s).contains(p))left=true;
        cancel=left&&a.plateBox().contains(p);
        // A click often drifts by a pixel or two on a touchpad. A
        // fast one-pixel release should still use the automatic arc.
        if(reach<4){peak=0;return;}
        if(reach<16)peak=0;
        if(peak>0&&(p-aim).length()<6)return;
        if(samples.size()<2)return;
        Sample first=samples.front();
        for(size_t i=samples.size()-1;i>0;--i){first=samples[i-1];if(t-first.t>=.06)break;}
        double distance=(p-first.p).length(),speed=distance/max(.014,t-first.t);
        V from=first.p;double velocity=limit(220+speed*.24,240,380);
        if(!(speed>=45&&(peak==0||distance>=6))){
            if(peak>0)from=aim;
            else if(reach>=16){from=start;velocity=limit(240+reach*.55,240,380);}
            else return;
        }
        const V d=p-from;
        if(d.length()>.01){unit=d*(1/d.length());aim=p;aimTime=t;peak=velocity;}
    }
    V velocity(double now)const{
        return peak>0?unit*(peak-(peak-240)*ease((now-aimTime-.04)/.14)):V{};
    }
};

struct Round {
    Stage origin;
    std::vector<V> path;
    V start,target,launchVelocity;
    double sign=1,glide=0,catchTime=0,back=0,settle=0,align=0,duration=0;
    double elevation=0,brake=0,spinRate=0;
    bool air=false,planted=false,directed=false;
    double homeSide=0;
    Box homeScreen;
    int bounces=0;
    static Pose intercept(const Stage& a,V q,double side,bool leap){
        Pose p;p.phase=leap?Phase::Jump:Phase::Scoop;p.side=side;p.dog=q;
        p.jump=leap?1:0;p.dip=leap?0:1;p.flash=1;p.held=true;p.joint=a.jaw(side,p.dip);
        p.dog=a.fit(p);p.plate=p.dog+p.joint*a.s;
        return p;
    }
    static V autoAim(const Stage& a,bool leap,double dir){
        auto q=a.track.pin(a.home+V{dir*min(530.,390*a.s),-(leap?68:24)*a.s});
        return intercept(a,q,dir,leap).plate;
    }
    static double preferred(const Stage& a){return a.area.mid().x>=a.home.x?1.:-1.;}
    bool plan(const Stage& a,V from,V velocity,bool tryAir){
        if(velocity.length()>0)return compute(a,from,velocity,tryAir,false);
        for(bool leap:{tryAir,!tryAir})for(double direction:{preferred(a),-preferred(a)}){
            V aim=autoAim(a,leap,direction);
            if((aim.x-a.home.x)*direction>0&&compute(a,from,aim-from,leap,true))return true;
        }
        return false;
    }
    bool compute(const Stage& a,V from,V velocity,bool wantAir,bool automatic){
        origin=a;start=a.home;bounces=0;directed=false;homeScreen=a.area;
        double mag=velocity.length(),speed=limit(mag,240,380);
        double s=a.s,reachScale=std::sqrt(s);
        V aim=from+velocity;
        glide=automatic?max((aim-a.home).length()/(440*reachScale)+.25,limit(mag/(340*reachScale),.96,2.65)):
            1.74+.52*(speed-240)/140;
        const int count=int(std::ceil(glide*100));
        spinRate=(velocity.x<0?-1:1)*(180+speed*1.9)*rad;
        V p=a.field.pin(from),d=mag>.01?velocity*(1/mag):V{1,0};
        const double gain=wantAir?1.6:2;
        const double peak=min(182*s,max(0.,min(p.y,aim.y)-a.field.y));
        launchVelocity=automatic?(velocity*gain-V{0,4*peak})*(1/glide):velocity;
        path.clear();path.reserve(count+1);path.push_back(p);
        double attenuation=1;
        for(int i=1;i<=count;i++){
            double u=double(i)/count;
            if(automatic){
                V q=mix(p,aim,u*(gain-(gain-1)*u));q.y-=4*u*(1-u)*peak;
                path.push_back(a.field.pin(q));
            }else{
                p=p+d*(speed*attenuation*(1-std::pow(u-.5/count,1.75))*glide/count);
                if(p.x<a.field.x||p.x>a.field.r){d.x=-d.x;attenuation*=.76;++bounces;}
                if(p.y<a.field.y||p.y>a.field.b){d.y=-d.y;attenuation*=.76;++bounces;}
                p=a.field.pin(p);
                path.push_back(a.field.pin(p-V{0,std::sin(pi*u)*(24+speed*.062)*s}));
            }
        }
        int index=count;
        auto approach=[&](int i,bool jump){
            V at=path[i];double when=glide*i/count+(jump?0:.38);
            double dir=at.x>=a.home.x?1:-1;
            V q=at-a.jaw(dir,jump?0:1)*s;
            if((!automatic&&!a.track.contains(q))||(q-a.home).length()>(when-.24)*440*(automatic?reachScale:1))return false;
            auto pose=intercept(a,q,dir,jump);
            if((pose.dog-q).length()>.001)return false;
            target=q;sign=dir;catchTime=when;air=jump;index=i;return true;
        };
        bool found=approach(count,automatic&&wantAir);
        if(!automatic&&(wantAir||!found))for(int i=int(count*.68);i<=int(count*.90);i+=2)
            if(approach(i,true)){found=true;break;}
        // Bend only the last part of the glide toward the nearest feasible
        // pickup if a rebound finishes too close to a monitor edge.
        if(!found){
            double best=1e30;V goal;
            double preferred=path.back().x>=a.home.x?1.:-1.;
            for(double dir:{preferred,-preferred}){
                auto q=a.track.pin(path.back()-a.jaw(dir,1)*s);
                auto pose=intercept(a,q,dir,false);
                double gap=(pose.plate-path.back()).length();
                if(gap<best&&a.field.contains(pose.plate)){
                    best=gap;target=pose.dog;goal=pose.plate;sign=dir;
                }
            }
            if(best==1e30)return false;
            air=false;catchTime=glide+.38;
            V adjust=goal-path.back();
            int startIndex=int(.52*count);
            for(int i=startIndex+1;i<=count;i++)path[i]=a.field.pin(path[i]+adjust*ease(double(i-startIndex)/(count-startIndex)));
        }
        double reach=a.jaw(1,air?0:1).x*s;
        double incoming=path.front().x-a.home.x,run=(target.x-a.home.x)*sign;
        bool inbound=incoming*velocity.x<0&&std::abs(incoming)>reach*.6;
        if(!automatic&&(run<0||(inbound&&run<reach*.5))){
            double dir=inbound?(incoming<0?-1:1):sign;
            double step=inbound?limit((std::abs(incoming)-reach)*.25,0,36*s):0;
            double inset=min(a.area.w()*.5,a.radius+6*s);
            auto pose=intercept(a,{limit(a.home.x+dir*step,a.area.x+inset,a.area.r-inset),target.y},dir,air);
            if(a.field.contains(pose.plate)){
                target=pose.dog;sign=dir;
                if((target.x-a.home.x)*dir<0)start.x=target.x;
                const double x0=path[0].x,x1=path[index].x,x2=pose.plate.x;
                double ratio=x1==x0?0:(x2-x0)/(x1-x0);
                for(int i=1;i<=index;i++){
                    double u=double(i)/index,x=path[i].x;
                    if(inbound&&ratio>0&&ratio<1){
                        double t=limit((x-x0)/(x1-x0));x=x0+(x2-x0)*t/(ratio+(1-ratio)*t);
                    }else if(inbound)x=x0+(x-x0)*(1-ease(u/.36))+(x2-x0)*ease(u);
                    else x+=(x2-x1)*ease((u-.52)/.48);
                    path[i].x=limit(x,a.field.x,a.field.r);
                }
            }
        }
        elevation=min((air?38:16)*s,max(0.,a.track.b-target.y));
        brake=min(.20,(catchTime-.24)*.25);
        double distance=(target-start).length();planted=!automatic&&distance<reach*.6;
        back=catchTime+.8;settle=back+limit(distance/201,.38,3.6);
        homeSide=-sign;align=(a.dock.x-a.home.x)*sign>0?.56:0;duration=settle+align+.84;
        return true;
    }
    // Only for a removed or resized launch display. Apply the same uniform
    // transform to the entire flight, including the mouth and pickup point.
    // No time, phase or direction is reset.
    void relocate(Box area){
        const Box from=origin.area;
        double k=min({1.,area.w()/from.w(),area.h()/from.h()});
        auto translate=[&](V p){return area.mid()+(p-from.mid())*k;};
        auto rect=[&](Box b){return Box::around(translate(b.mid()),b.w()*k*.5,b.h()*k*.5);};
        for(auto& v:path)v=translate(v);
        start=translate(start);target=translate(target);elevation*=k;launchVelocity=launchVelocity*k;
        origin.pet=rect(origin.pet);origin.field=rect(origin.field);origin.track=rect(origin.track);
        origin.home=translate(origin.home);origin.dock=translate(origin.dock);
        origin.s*=k;origin.radius*=k;homeScreen=origin.area=area;
    }
    V sample(double t)const{
        double u=limit(t/glide)*(path.size()-1);
        size_t i=min(size_t(u),path.size()-2);
        return mix(path[i],path[i+1],u-i);
    }
    static double travel(double u,double ramp){
        double r=min(.4,ramp),t=limit(u),end=min(t,1-t),k=limit(end/r);
        double d=end<r?r*k*k*k*(1-.5*k):end-.5*r;
        return t<.5?d/(1-r):1-d/(1-r);
    }
    // Freeze the pickup in launch-screen coordinates. At the top of the
    // turn choose the outgoing foot and pace once, never restarting a throw.
    void direct(const Stage& desk,double elapsed){
        homeScreen=desk.area;
        if(directed||elapsed<catchTime+.52)return;
        directed=true;
        auto distance=(desk.home-target).length();
        if((desk.home.x-target.x)*sign>32*desk.s)homeSide=sign;
        if((desk.home-origin.home).length()>1){
            if(distance>60*desk.s)planted=false;
            settle=back+limit(distance/201,.38,3.6);
        }
        align=(desk.dock.x-desk.home.x)*homeSide<0?.56:0;
        duration=settle+align+.84;
    }
    // A straight diagonal between staggered displays may pass through a
    // region with no pixels. Route through the common seam. For disjoint
    // work areas, skip only their unpaintable gap (for example a taskbar).
    static V across(V a,V b,double u,Box src,Box dst,double scale){
        if(src.x==dst.x&&src.y==dst.y&&src.r==dst.r&&src.b==dst.b)return mix(a,b,u);
        if(src.r>dst.x&&dst.r>src.x&&src.b>dst.y&&dst.b>src.y)return mix(a,b,u);
        auto seam=[&](double x,double y,double edge,double start,double end){
            double q=std::abs(b.x-a.x)<.001?.5:limit((edge-a.x)/(b.x-a.x));
            double margin=min(134*scale,max(0.,(end-start)*.45));
            return limit(x+(y-x)*q,start+margin,end-margin);
        };
        V p,q;
        if(src.r<=dst.x||dst.r<=src.x){
            p.x=src.r<=dst.x?src.r:src.x;q.x=src.r<=dst.x?dst.x:dst.r;
            double lo=max(src.y,dst.y),hi=min(src.b,dst.b);
            if(lo<hi){
                p.y=q.y=seam(a.y,b.y,p.x,lo,hi);
                // Enter the shared vertical band before the muzzle reaches
                // the seam. The disc may lead the dog's centre by 150 px.
                const double dir=src.r<=dst.x?1:-1;
                p.x-=dir*min(210*scale,max(0.,(p.x-a.x)*dir*.86));
                q.x+=dir*min(210*scale,max(0.,(b.x-q.x)*dir*.86));
            }
            else{p.y=limit(b.y,src.y,src.b);q.y=limit(a.y,dst.y,dst.b);}
        }else{
            auto flip=[](Box box){return Box{box.y,box.x,box.b,box.r};};
            auto v=across({a.y,a.x},{b.y,b.x},u,flip(src),flip(dst),scale);
            return {v.y,v.x};
        }
        double first=(p-a).length(),second=(b-q).length(),middle=(q-p).length();
        double gap=max(0.,max(src.x-dst.r,dst.x-src.r));
        double d=(first+second+middle-gap)*u;
        if(d<first)return mix(a,p,d/max(.001,first));
        if(d<first+middle-gap){
            double t=d-first;
            if(t>std::abs((src.r<=dst.x?src.r:src.x)-p.x))t+=gap;
            return mix(p,q,t/max(.001,middle));
        }
        return mix(q,b,(d-first-middle+gap)/max(.001,second));
    }
    V rest(const Stage& a,double dir)const{
        V q=a.dock-(a.jaw(dir,1)+V{dir*31,32})*a.s;
        Pose p;p.phase=Phase::SetDown;p.dog=q;p.side=dir;p.dip=1;p.held=true;p.joint=a.jaw(dir,1);
        return a.fit(p);
    }
    Pose pose(double t,const Stage& a)const{
        t=limit(t,0,duration);
        const double s=a.s,since=t-catchTime;
        const V shift=t>=back?a.home-origin.home:V{};
        const V takeoff=start+shift,landing=target+V{0,elevation};
        Pose p;p.dog=takeoff;p.plate=sample(t);p.side=since<.52?sign:homeSide;
        p.spin=spinRate*min(t,glide);p.angle=-.11*sign+std::sin(p.spin)*.065;
        if(t<back){
            double u=limit((t-.24)/(catchTime-.24));
            double turn=limit((since-.24)/.56);
            p.dog=mix(takeoff,landing,air?u*(.75+.25*u):travel(u,brake/(catchTime-.24)));
            p.stride=(t-.24)*18.8;p.reach=ease((t-.18)/.17)*(1-ease((since+.05)/.3));
            if(t<.24)p.dip=.28*std::sin(pi*t/.24);
            else if(since<-.24)p.phase=planted?Phase::Ready:Phase::Sprint;
            else if(since<=.24){
                p.phase=air?Phase::Jump:Phase::Scoop;
                double lift=1-ease(std::abs(since)/.24);
                p.dog.y-=elevation*lift;
                if(air)p.jump=lift;else p.dip=lift;
            }else{
                p.phase=Phase::Turn;p.pivot=ease(1-std::abs(2*turn-1));
                p.step=std::pow(std::sin(pi*turn),2);p.dog.y-=(7*p.pivot+8*p.step)*s;
            }
            if(planted&&since<0){
                p.reach=0;
                if(!air)p.dip+=.32*ease((t-.24)/(catchTime-.48))*(1-p.dip);
                else if(since>-.46&&since<-.24){
                    Pose leap=p;leap.phase=Phase::Jump;leap.joint=a.jaw(sign);
                    p.dog.y+=(a.fit(leap).y-p.dog.y)*ease((since+.46)/.22);
                }
            }
            if(since>=0){
                double room=sign>0?a.track.r-landing.x:landing.x-a.track.x;
                double stride=min(max(0.,room),min((air?24:7)*s,std::abs(target.x-start.x)*.1));
                p.dog.x+=sign*stride*(air?1-std::pow(1-limit(since/.24),2):ease(since/.24))*(1-ease(turn));
            }
        }else if(t<settle){
            p.phase=Phase::Return;double u=(t-back)/(settle-back);
            p.stride=(t-back)*13.2;p.dog=across(landing,takeoff,travel(u,.21/(settle-back)),origin.area,homeScreen,s);
            double room=min(p.dog.x-a.area.x,a.area.r-p.dog.x);
            p.reach=planted?0:.74*ease(u*8)*ease((1-u)*8)*ease((room-a.radius)/(6*s));
        }else if(t<settle+align){
            p.phase=Phase::Turn;double u=(t-settle)/align;
            p.pivot=ease(1-std::abs(2*u-1));p.step=std::pow(std::sin(pi*u),2);
            p.dog.y-=(7*p.pivot+8*p.step)*s;if(u>=.5)p.side=-homeSide;
        }else{
            p.phase=Phase::SetDown;double u=t-settle-align;
            if(align>0)p.side=-homeSide;
            p.dip=ease(u/.20)*(1-ease((u-.42)/.18));
            V release=rest(a,p.side);
            p.dog=mix(takeoff,release,ease(u/.20));
            p.dog.x-=p.side*60*a.art*s*ease((u-.20)/.105);
            p.dog.y+=(a.home.y-release.y)*ease((u-.415)/.25);
            p.dog=mix(p.dog,a.home,ease((u-.69)/.15));
        }
        p.dog.y-=s*std::pow(std::sin(p.stride),2)*5*p.reach*(1-p.jump)*(1-p.dip);
        p.joint=a.jaw(p.side,p.dip,p.pivot);
        double drop=ease((t-settle-align-.20)/.27);
        p.held=since>=0&&drop==0;
        if(since>=0&&since<.34)p.flash=std::sin(pi*since/.34);
        p.dog=a.fit(p);
        if(since<0){
            double tilt=(air?12:27)*rad+a.sprites->frames[air?Leap:Trot].tilt;
            p.angle+=(p.side*tilt-p.angle)*ease((since+.14)/.14);
        }else{
            p.plate=p.dog+p.joint*s;
            if(t>=back&&t<settle&&!origin.area.contains(p.plate)&&!homeScreen.contains(p.plate)){
                // Very narrow monitor overlaps and taskbar gaps can still
                // catch the leading rim. Move the complete bite, never the
                // plate alone, to the nearer usable edge.
                V one=origin.area.inset(2,2).pin(p.plate),two=homeScreen.inset(2,2).pin(p.plate);
                V safe=(one-p.plate).length()<(two-p.plate).length()?one:two;
                p.dog=p.dog+(safe-p.plate);p.plate=safe;
            }
            if(drop>0){
                const V from=rest(a,p.side)+a.jaw(p.side,1)*s;
                p.plate=a.field.pin(mix(from,a.dock,drop)+V{p.side*29,-6}*(s*std::sin(pi*drop)));
            }
            p.angle=p.side*(27*rad+a.sprites->frames[Trot].tilt)*(1-drop)-.11*drop;p.spin=0;
        }
        return p;
    }
};
// Destination updates never alter Round::origin, path, catchTime or target.
// A single fast mouse-up is treated like a full series of WM_MOUSEMOVE events.
struct Home {
    Stage base,desk;
    V smooth;
    double previous=0;
    void reset(const Stage& a){base=desk=a;smooth=a.home;previous=0;}
    Stage follow(Round& r,Box area,Box frame,bool flipped,double t){
        const Stage& a=r.origin;
        auto same=[](Box x,Box y){return x.x==y.x&&x.y==y.y&&x.r==y.r&&x.b==y.b;};
        auto matches=[&](const Stage& candidate){
            return candidate.side==(flipped?-1:1)&&same(area,candidate.area)&&frame.w()==candidate.pet.w()&&frame.h()==candidate.pet.h();
        };
        if(matches(a))desk=a.following(frame);
        else{
            if(!matches(base)){
                Stage next;
                if(next.build(area,frame,flipped,*a.sprites)){
                    // Preserve the local slot even across a monitor DPI change.
                    next.dock=frame.mid()+(a.dock-a.pet.mid()).facing(next.side*a.side)*(next.s/a.s);
                    base=next;
                }
            }
            desk=base.following(frame);
        }
        auto dt=max(0.,t-previous);
        r.direct(desk,t);
        // The dog starts at its real seat, even if the user begins dragging
        // while the take-off transition or the first 240 ms are still visible.
        if(t<r.back){previous=t;smooth=desk.home;return a;}
        Stage display=desk;
        if(t<r.settle){
            double u=limit((t-r.back)/(r.settle-r.back));
            if(previous<=r.back||!same(a.area,desk.area))smooth=desk.home;
            else smooth=mix(smooth,desk.home,max(1-std::exp(-dt*18),ease((u-.8)/.2)));
            display.home=smooth;
            display.s=a.s+(desk.s-a.s)*ease(u);
            display.art=a.art+(desk.art-a.art)*ease(u);
            display.area.add({a.area.x,a.area.y});display.area.add({a.area.r,a.area.b});
        }
        previous=t;
        return display;
    }
};
} // namespace dogfetch
