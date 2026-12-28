#pragma once
#include "DogArtDeck.hpp"

namespace dogart {
struct Motion {
    float time=-1,wag=0,energy=0,tail=0,skew=0,love=0,breath=0,sleep=0,rest=0,gx=0,gy=0,yaw=0,pitch=0,roll=0,lean=0;
    float earL=0,earR=0,springL=0,springR=0,velL=0,velR=0,started=0;
    int idle=0;
    float elapsed(float now)const{return time<0?0:clamp(now-time,0,.2f);}
    void advance(const CatPhysics& p,const Rig& dog,float pulse,int action,bool peek,float glance=0){
        float dt=elapsed(p.time);time=p.time;
        if(action!=idle){idle=action;started=time;}
        float age=time-started;
        auto& q=p.secret;
        float gain=peek?0:q.gain;
        sleep=peek?0:clamp(p.sleepiness);
        rest=std::max(sleep,rest*std::exp(-8*dt));if(rest<.002f)rest=0;
        love=std::max(p.petHeadIntensity,p.petBodyIntensity*.36f);
        breath=clamp(p.breathingOffset()/1.6f,-1.8f,1.8f);
        auto& tailSpec=at(dog.phys,"tail");
        auto& ear=at(dog.phys,"earSpring");
        auto& head=at(dog.phys,"head");
        float other=clamp(std::max({p.angerIntensity.value,.58f*p.petHeadIntensity,
                 .93f*p.petBodyIntensity,.35f*gain}));
        energy=std::max(peek?0.f:p.dogTyping.energy,other);
        float hz=num(tailSpec,"idleHz",.85f);
        hz+=(num(tailSpec,"fastHz",3.8f)-hz)*std::max(pulse,other);
        wag=std::fmod(wag+dt*hz*360*rad*(1-sleep*.78f),360*rad);
        float amp=num(tailSpec,"idleAmpDeg",6);
        amp+=(num(tailSpec,"fastAmpDeg",19)-amp)*energy;
        amp*=rad*(1-.65f*sleep);
        tail=std::sin(wag)*amp+(q.tailX-q.tailY)*gain*.003f+p.scruffTailSwing.value*.15f;
        skew=std::cos(wag-.55f)*amp*num(tailSpec,"skewRatio",.28f);
        auto gaze=p.eyeGaze.point();
        gx=clamp(gaze.x+(q.gazeX-gaze.x)*clamp(q.gaze*gain),-1,1);
        gy=clamp(gaze.y+(q.gazeY-gaze.y)*clamp(q.gaze*gain),-1,1);
        float turn=clamp(q.turn*gain);
        yaw=clamp((p.headYaw.value*(1-turn)+q.yaw*turn)*num(head,"maxYawDeg",20)/20,-1.15f,1.15f);
        float pitchGain=p.headPitch.value<0?num(head,"maxPitchUpDeg",16):num(head,"maxPitchDownDeg",18);
        pitch=clamp((p.headPitch.value*(1-turn)+q.pitch*turn)*pitchGain/16,-1.1f,1.2f);
        float rollGain=p.leftPawTyping||p.rightPawTyping?num(head,"typingRollGain",5.2f):num(head,"rollGain",7.8f);
        roll=clamp(p.headTilt.value*rollGain/7.8f+q.tilt*gain+pitch*.083f+rest*.16f,-.21f,.255f);
        lean=0;
        if(!peek){
            gx+=(-1-gx)*glance;
            yaw+=(-.92f-yaw)*glance;
            pitch=clamp(pitch-.34f*p.petHeadIntensity,-1.1f,1.2f);
            roll=clamp(roll-.07f*glance,-.21f,.255f);
            lean=p.bodyShiftX.value*.38f+yaw*2.5f+q.x*gain-7*p.petBodyIntensity;
            if(p.leftPawOnMouse)lean+=num(dog.person,"mouseLeanPx",4);
        }
        if(p.musicIntensity>0)roll+=.047f*p.musicIntensity*std::sin(p.musicPhase);
        float flick=at(dog.person,"idleEarTwitch").b?std::pow(std::max(0.f,std::cos(time*1.12f)),32.f)*std::sin(18*time)*.09f:0;
        float sweep=at(dog.person,"earSweepOnExcite").b?energy*.06f:0;
        float fold=std::max(love,p.earFold.value)*.14f+sweep+num(ear,"pitchDroopGain",1.5f)*std::max(0.f,pitch)*rad+(peek?.028f:0.f);
        float inertia=p.earTwitch.value-roll*.24f+flick;
        float limit=clamp(num(ear,"maxDeg",10)*rad,0,.35f);
        auto spring=[&](float& pos,float& v,float goal){
            float omega=clamp(num(ear,"omega",12),2,32),z=clamp(num(ear,"zeta",1.1f),.3f,2.2f),w=omega*dt;
            v=(v+(clamp(goal,-limit,limit)-pos)*omega*w)/(1+2*z*w+w*w);pos+=v*dt;
        };
        spring(springL,velL,inertia-fold+q.earL*gain);spring(springR,velR,-inertia+fold+q.earR*gain);
        earL=springL;earR=springR;
        if(action && !peek){
            // Preserve the three 2.65 s Mac idle gestures independently of
            // the ear spring. A finished gesture must leave no stored torque.
            auto pulseAt=[&](float start,float peak,float end){return smooth((age-start)/(peak-start))*smooth((end-age)/(end-peak));};
            float lift=smooth(age/.48f)*smooth((2.55f-age)/.62f),tilt=pulseAt(.05f,.7f,1.98f);
            float ears=pulseAt(0,.17f,.58f)+.68f*pulseAt(.66f,.82f,1.18f);
            if(action==1){
                roll+=.18f*tilt-.065f*pulseAt(1.28f,1.9f,2.52f);pitch-=.31f*lift;
                yaw-=.35f*tilt;earL-=.18f*ears;earR+=.09f*lift;
            }else if(action==2){
                earL-=.21f*ears;earR+=.18f*(pulseAt(.24f,.43f,.8f)+pulseAt(1.01f,1.18f,1.56f));
                pitch-=.28f*tilt;roll-=.095f*lift;yaw+=.43f*pulseAt(.52f,1.24f,2.26f);
            }else{
                tail+=.27f*lift*std::sin(age*15.5f);
                lean+=2.3f*lift*std::sin(age*7.75f-.3f);roll+=.055f*lift*std::sin(age*7.75f);
                pitch-=.22f*tilt;earL-=.1f*ears;
            }
            roll=clamp(roll,-.24f,.27f);pitch=clamp(pitch,-1.1f,1.2f);yaw=clamp(yaw,-1.15f,1.15f);
            earL=clamp(earL,-.35f,.35f);earR=clamp(earR,-.35f,.35f);
        }
    }
};
inline void curve(Path& path,Pt a,Pt b,Pt c,Pt d){path.AddBezier(a.x,a.y,b.x,b.y,c.x,c.y,d.x,d.y);}
inline void quad(Path& path,Pt a,Pt b,Pt c){curve(path,a,mix(a,b,2.f/3),mix(c,b,2.f/3),c);}
inline void leg(Graphics& g,const Rig& dog,Mat root,Pt shoulder,Pt target,bool front,float pressure,float rest,bool holding=false){
    auto saved=g.Save();
    root.apply(g);
    Pt p=offset(target,0,front?-5.2f:-4.6f);
    float dx=p.x-shoulder.x,dy=p.y-shoulder.y;
    float width=clamp(num(dog.prop,"pawWidthScale",1),.5f,1.8f);
    float size=(front?1:.85f)*width,squash=pressure*num(dog.person,"heavyPawSquash",1);
    if(holding&&dy<28){
        // Notes and care props can be above the shoulder. Bend the elbow
        // down, then approach the actual handle from the side. This avoids
        // crossing the two wrist rails when a paw turns upward.
        float length=std::hypot(dx,dy),sign=dx<0?-1.f:1.f;
        float arc=clamp(length*.54f,12,56),radius=(front?15.2f:13.4f)*clamp(width,.85f,1.25f);
        Pt grip=target;
        Path arm;curve(arm,shoulder,offset(shoulder,-sign*6,arc),
            offset(grip,-sign*length*.31f,arc*.64f),grip);
        line(g,arm,dog.ink,2*radius+6);line(g,arm,dog.shade,2*radius);
        line(g,arm,dog.leg,2*radius-4);
        Color paw=at(at(dog.diy,"pawSocks"),"enabled").b?col(at(dog.diy,"pawSocks"),"color",0xfffdf9):dog.leg;
        (tr(grip.x,grip.y)*rot(-sign*.28f)*scale(sign*size,size)).apply(g);
        oval(g,{},19.5f,15.6f,dog.ink);oval(g,{},16.2f,12.3f,paw);
        Path toes;
        for(float y:{-4.f,5.f}){
            toes.StartFigure();quad(toes,{15,y},{11,y+1},{8,y-1});
        }
        line(g,toes,dog.ink,2.2f);
        g.Restore(saved);return;
    }
    float tilt=clamp((dx-21)*.0042f-rest*.14f,-.22f,.28f);
    Mat foot=tr(p.x,p.y)*rot(tilt)*scale(size,size);
    Pt bl=foot({-13.2f,8+squash*.85f}),br=foot({11.4f,7.4f+squash*.85f}),instep=foot({12,-12});
    float radius=(front?16:13.8f)*clamp(width,.8f,1.27f);
    Pt wrist=offset(p,-9*size,-15*size);
    float angle=std::atan2(wrist.x-shoulder.x,std::max(5.f,wrist.y-shoulder.y))*.74f;
    Pt l=offset(wrist,-std::cos(angle)*radius,std::sin(angle)*radius);
    Pt r=offset(wrist,std::cos(angle)*radius,-std::sin(angle)*radius);
    float sw=(front?22.5f:16)*clamp(width,.9f,1.15f);
    Pt a=offset(shoulder,-sw,front?0:19),b=offset(shoulder,sw*.9f,front?-2:-6);
    float bend=clamp((std::abs(dx)-24)*.14f,0,14);
    auto joint=[=](Pt a,Pt b,float t,float bias){return offset(mix(a,b,t),bias-10*rest,bend*(1-t)+6*rest);};
    Pt l1=joint(a,l,.36f,-5),l2=joint(a,l,.72f,-2.5f),r1=joint(b,r,.34f,-3),r2=joint(b,r,.74f,-1.6f);
    float engage=front?0:clamp((26-dy)/28)*clamp((dx-40)/72);
    auto finish=[&](Path& path){
        curve(path,l,offset(l,2+engage*7,(10-9*engage)*size),mix(foot({-26,2}),mix(l,bl,.6f),engage),bl);
        float floor=p.y+(front?9.5f:8.4f)*std::min(1.08f,width)+squash;
        curve(path,bl,{p.x-5,floor},{p.x+5,floor},br);
        curve(path,br,foot({24,5+squash}),foot({25,-8}),instep);
        curve(path,instep,foot({8-engage*3,-19}),offset(r,2+engage*7,7-6*engage),r);
    };
    Path area;
    curve(area,a,l1,l2,l);finish(area);curve(area,r,r2,r1,b);area.CloseFigure();
    // Fade the upper arm into the shoulder rather than covering the curved
    // ink and hair with an opaque strip. The shepherd also projects a short
    // sample of this particular coat along the arm, up to the wrist.
    float length=std::max(1.f,std::hypot(dx,dy));
    bool shepherd=at(at(dog.skin,"components"),"faceMaskType").s=="black_muzzle_saddle";
    float fade=clamp((front?22.f:32.f)/length,.12f,.58f);
    auto gradient=[&](Path& path,Color color,float initial,float final,float depth){
        Gdiplus::LinearGradientBrush brush(Gdiplus::PointF(shoulder.x,shoulder.y),Gdiplus::PointF(p.x,p.y),
            opacity(color,initial),opacity(color,final));
        Gdiplus::REAL factors[4]={0,.72f,1,1},positions[4]={0,depth*.5f,depth,1};
        brush.SetBlend(factors,positions,4);
        brush.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
        g.FillPath(&brush,&path);
    };
    if(shepherd){
        auto clip=g.Save();g.SetClip(&area);
        Gdiplus::Bitmap image(dog.core.w,dog.core.h,dog.core.w*4,PixelFormat32bppPARGB,
            reinterpret_cast<BYTE*>(const_cast<Pixel*>(dog.core.pixels.data())));
        auto source=g.Save();
        auto sample=pt(dog.anc,front?"nearShoulder":"farShoulder");
        (tr(shoulder.x,shoulder.y)*rot(-std::atan2(dx,dy))*scale(1,1.65f)*tr(-sample.x,-sample.y+9)).apply(g);
        g.DrawImage(&image,0.f,0.f,416.f,416.f);g.Restore(source);g.Restore(clip);
        gradient(area,dog.leg,.06f,1,clamp(fade*1.8f,.25f,.84f));
    }else if(front&&dy>40)gradient(area,dog.leg,0,1,fade);
    else fill(g,area,dog.leg);
    auto clip=g.Save();g.SetClip(&area);
    Path shade;curve(shade,mix(a,b,.64f),mix(shoulder,wrist,.56f),wrist,foot({1,-7}));
    quad(shade,foot({1,-7}),foot({10,1}),foot({2,9}));
    auto ext=foot({55,15});shade.AddLine(ext.x,ext.y,std::max(b.x,r.x)+36,b.y-8);shade.CloseFigure();
    gradient(shade,dog.shade,front?0:.18f,front?.38f:.5f,fade);
    g.Restore(clip);
    auto& socks=at(dog.diy,"pawSocks");
    if(at(socks,"enabled").b){
        auto clip=g.Save();g.SetClip(&area);
        float t=clamp(num(socks,"length",.34f),.12f,.85f);
        float radius=std::max(19.f,std::hypot(dx,dy)*t);
        oval(g,p,radius,radius,col(socks,"color",0xfffdf9));g.Restore(clip);
    }
    Path seam;
    curve(seam,mix(a,l,front?.28f:.05f),mix(l1,l2,front?.34f:.08f),l2,l);finish(seam);
    curve(seam,r,r2,mix(r1,r2,front?.2f:0),mix(b,r,front?.15f:0));
    float stroke=clamp(num(dog.prop,"legStrokeScale",1),.5f,2);
    line(g,seam,dog.ink,stroke*(front?4.2f:4.05f));
    Path toes;
    for(float u:{-2.f,8.f}){
        toes.StartFigure();
        quad(toes,foot({u,7+squash}),foot({u-1,1.5f}),foot({u-4.8f,-2.5f}));
    }
    line(g,toes,dog.ink,3.1f*stroke);g.Restore(saved);
}
inline Mat earMount(const Rig& dog,const CatPhysics& p,Mat head){
    auto& spec=at(dog.skin,"headphoneSpec");
    Pt left=pt(dog.anc,"leftEye"),right=pt(dog.anc,"rightEye");
    return head*tr(dog.eyes.x,dog.eyes.y)*rot(std::atan2(right.y-left.y,right.x-left.x))*
           tr(num(spec,"uCenter"),num(spec,"vCup",-14)-24*(1-p.musicIntensity));
}
// Paint the two moving arcs after the solid pet layer. They must not
// enlarge its drag target, sticker outline or note avoidance footprint.
inline void soundWaves(Graphics& g,const Rig& dog,const CatPhysics& p,Mat head,bool edge=false){
    if(p.musicIntensity<.03f)return;
    const auto saved=g.Save();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    auto mount=earMount(dog,p,head);
    mount.apply(g);
    const float span=num(at(dog.skin,"headphoneSpec"),"halfSpan",68);
    for(float side:{-1.f,1.f})for(int i=0;i<2;++i){
        const float phase=p.musicPhase/(360*rad)+i*.5f+(side>0?.22f:0.f);
        const float t=phase-std::floor(phase);
        const float alpha=std::sin(t*180*rad)*smooth(p.musicIntensity);
        if(alpha<.03f)continue;
        float x=side*(span+19+t*(edge?16:24)),y=-2-t*9,h=7+t*12;
        Pt a{x,y-h},b{x+side*h*.82f,y},c{x,y+h};
        if(edge){
            // The lower cup sits close to the short edge of the 130x139
            // peek surface. Fan the arcs towards the band, clear of the paw.
            a=offset(a,-side*7,-14);b=offset(b,-side*7,-14);c=offset(c,-side*7,-14);
            Pt pa=mount(a),pb=mount(b),pc=mount(c);
            float top=std::min({pa.y,pb.y,pc.y}),bottom=std::max({pa.y,pb.y,pc.y});
            float dy=std::max(0.f,5-top)-std::max(0.f,bottom-130);
            if(dy){
                auto inv=mount.inv();
                a=inv(offset(pa,0,dy));b=inv(offset(pb,0,dy));c=inv(offset(pc,0,dy));
            }
        }
        Path wave;quad(wave,a,b,c);
        line(g,wave,opacity(Color(0xff251c31u),.86f*alpha),6.f);
        line(g,wave,opacity(Color(0xffffcb70u),alpha),3.4f);
    }
    g.Restore(saved);
}
inline void headset(Graphics& g,const Rig& dog,const CatPhysics& p,Mat head,bool back){
    if(p.musicIntensity<.03f)return;
    auto saved=g.Save();auto& spec=at(dog.skin,"headphoneSpec");
    float span=num(spec,"halfSpan",68),height=num(spec,"archV",50);
    earMount(dog,p,head).apply(g);
    auto tint=[&](Pixel v){return opacity(Color(v),p.musicIntensity);};
    if(back){
        Path arc;curve(arc,{-span,8},{-span,-height*1.36f},{span,-height*1.36f},{span,8});
        line(g,arc,tint(0x261e2c),11);line(g,arc,tint(0x635772),6);
    }else for(float sign:{-1.f,1.f}){
        auto old=g.Save();g.TranslateTransform(sign*span,4.f);g.RotateTransform(-9*sign);
        oval(g,{0,0},14,24,tint(0x241d2a));oval(g,{sign*2,0},10,20,tint(0x5a546e));
        oval(g,{sign*4,0},6,13,tint(0x211b2a));float pulse=std::fabs(std::sin(p.musicPhase));
        oval(g,{sign*4,0},4,8+2*pulse,opacity(Color(0xffffbd64u),(.72f+.28f*pulse)*p.musicIntensity));
        g.Restore(old);
    }
    g.Restore(saved);
}
inline void face(Graphics& g,const Rig& dog,const CatPhysics& p,const Motion& m,Mat head,bool peek){
    auto save=g.Save();head.apply(g);
    float dx=(peek?2.4f:m.yaw<0?5.4f:2.6f)*m.yaw,dy=(peek?2.5f:m.pitch<0?3.6f:5.4f)*m.pitch;
    g.TranslateTransform(dx,dy);
    bool almond=at(dog.skin,"eyeStyle").s=="almond",whale=at(dog.skin,"eyeStyle").s=="almond_whale";
    auto& makeup=dog.diy;
    auto& mask=at(makeup,"muzzle");
    auto styled=[](const Json& obj){auto& style=at(obj,"style").s;return !style.empty()&&style!="none";};
    Pt nose=pt(dog.anc,"noseGeom",pt(dog.anc,"muzzleAnchor"));
    if(styled(mask))oval(g,offset(nose,num(mask,"offsetX"),num(mask,"offsetY",4)),num(mask,"rx",28),num(mask,"ry",22),opacity(col(mask,"color"),num(mask,"opacity",.92f)));
    for(bool left:{true,false}){
        auto key=left?"leftEye":"rightEye";
        auto& eye=at(dog.anc,key);
        Pt c=pt(dog.anc,key);
        float size=almond?1.084f:whale?1.098f:1.28f;
        float x=clamp(num(eye,"rx",6.5f),1,40)*size,y=clamp(num(eye,"ry",6.5f),1,40)*size;
        auto& cheeks=at(makeup,"cheeks");auto& brows=at(makeup,"brows");
        float sign=left?-1.f:1.f;
        auto spot=[&](Pt pos,float w,float h,Color color,float strength){
            for(int j=0;j<6;++j){
                float k=1-j*.12f;oval(g,pos,w*k,h*k,opacity(color,strength*(.07f+j*.045f)));
            }
        };
        if(styled(cheeks)){
            float w=clamp(num(cheeks,"size",1),.1f,3);
            spot(offset(c,sign*12,16),13*w,8*w,col(cheeks,"color"),num(cheeks,"opacity",.55f));
        }
        if(m.love>.01f)spot(offset(c,sign*(whale?3:12),16),whale?19:15,whale?11:8,Color(0xfffc857fu),m.love*(whale?.78f:.56f));
        if(styled(brows)){
            float w=clamp(num(brows,"size",1),.1f,3);
            Pt pos=offset(c,num(brows,"offsetX")-sign*3,-14+num(brows,"offsetY"));
            Color color=opacity(col(brows,"color"),num(brows,"opacity",.92f));
            if(at(brows,"style").s=="arch_brows"){
                Path arch;quad(arch,offset(pos,-7.8f*w,0),offset(pos,0,-6*w),offset(pos,7.8f*w,0));
                line(g,arch,color,2.9f*w);
            }else oval(g,pos,5.4f*w,3.8f*w,color);
        }
        float gx=clamp(m.gx+num(dog.person,"guiltySideEyeBiasX")*.72f,-1,1);
        if(!almond&&!whale)c=offset(c,gx*2,m.gy*1.75f);
        auto local=g.Save();
        (tr(c.x,c.y)*rot(num(eye,"tiltDeg")*rad)).apply(g);
        float close=clamp(std::max(p.effectiveEyeClosure(true),m.sleep));
        Color ink=col(dog.pal,"eyeFill",0x16110d);
        Color iris=almond?col(dog.skin,"irisColor",col(dog.pal,"irisColor",0xa6581e).GetValue()):ink;
        if(dog.coat==9)iris=Color(0xff6e3714u);
        iris=col(at(makeup,"eyes"),left?"leftColor":"rightColor",iris.GetValue());
        bool smile=p.petHeadIntensity>.74f&&!p.isMeetingOvertime;
        if(close>.58f||smile){
            Path lid;quad(lid,{-x*.92f,smile?1.6f:.65f},{0,smile?-y*.96f:y*.62f},{x*.94f,smile?.9f:-.55f});
            line(g,lid,dog.ink,smile?3.25f:2.95f);
        }else{
            g.ScaleTransform(1.f,1-close*1.08f);
            float pupil=clamp(1+(p.pupilScale.value-1)*.22f,.84f,1.16f);
            Pt center{};
            bool custom=!at(at(makeup,"eyes"),left?"leftColor":"rightColor").s.empty();
            Path opening;
            if(almond||whale){
                curve(opening,{-x,y*.14f},{-.56f*x,-1.19f*y},{.5f*x,-1.12f*y},{x,0});
                curve(opening,{x,0},{.52f*x,.96f*y},{-.42f*x,1.02f*y},{-x,y*.14f});
                center={gx*x*(whale?.46f:peek?.34f:.18f),m.gy*y*(whale?.30f:peek?.34f:.21f)};
                x=clamp(num(eye,"pupilR",x*.96f/size)*size*num(eye,"irisScaleX",1)*pupil,1,40);
                y=clamp(std::max(y*(whale?.66f:1.04f),x*.92f)*num(eye,"irisScaleY",1),1,40);
            }else{
                x*=pupil;y*=pupil;opening.AddEllipse(-x,-y,2*x,2*y);
            }
            fill(g,opening,whale?Color(0xffffffffu):ink);
            auto clip=g.Save();g.SetClip(&opening);
            if(almond||custom){
                Gdiplus::LinearGradientBrush color(Gdiplus::PointF(center.x,center.y-y),Gdiplus::PointF(center.x,center.y+y),
                                                   ink,iris);
                g.FillEllipse(&color,center.x-x,center.y-y,2*x,2*y);
                oval(g,offset(center,0,-y*.04f),x*.56f,y*.60f,Color(0xff180f0du));
            }else{
                oval(g,center,x,y,iris);
                if(whale)oval(g,center,x*.63f,y*.68f,Color(0xff1c0f09u));
            }
            float glint=std::max(1.55f,std::min(x,y)*.29f);
            oval(g,offset(center,-x*.31f-m.gx*.4f,-y*.30f),glint,glint,Color(0xffffffffu));
            oval(g,offset(center,x*.32f,y*.30f),glint*.42f,glint*.42f,Color(0x8fffffffu));
            g.Restore(clip);
            if(whale||almond||custom)line(g,opening,ink,whale?2.15f:1.36f);
        }
        g.Restore(local);
    }
    g.TranslateTransform(dx*(whale?-.64f:.18f),dy*(whale?-.55f:.25f));
    auto& cfg=at(dog.skin,"mouth");
    float duration=clamp(num(dog.person,"idlePantDurSec",2.4f),.1f,6);
    float period=clamp((num(dog.person,"idlePantMinSec",11)+num(dog.person,"idlePantMaxSec",15))*.5f,4,120);
    float t=std::fmod(m.time,period+duration)-period;
    float pant=t>0?std::sin(t/duration*180*rad):0;
    float play=peek||at(dog.person,"tightLipped").b?0:std::max(pant,m.energy*1.16f)*(1-m.sleep);
    float open=clamp(std::max(p.yawnAmount,play*.78f));
    float lift=num(dog.person,"closedSmileLift",1)*(1-open)+m.love*1.6f;
    Pt a{num(cfg,"lx"),num(cfg,"ly")-lift},b{num(cfg,"mx"),num(cfg,"my")+lift*.5f};
    Pt c{num(cfg,"rx"),num(cfg,"ry")-lift*.5f},tip{num(cfg,"tipX"),num(cfg,"tipY")-lift};
    Path lip;quad(lip,a,b,c);quad(lip,c,offset(tip,-2.4f,4.6f),tip);
    if(open>.025f){
        float drop=open*19+p.yawnAmount*12;
        Path jaw;jaw.AddPath(&lip,FALSE);
        curve(jaw,tip,{tip.x-6,c.y+drop+5},{b.x-7,b.y+drop*1.26f},a);
        fill(g,jaw,col(dog.pal,"oralCavity",0x392219));line(g,jaw,dog.ink,1.7f);
        float x=num(cfg,"tonguePivotX",c.x-5),y=num(cfg,"tonguePivotY",c.y);
        float end=y+(22+std::sin(m.time*12)*1.8f)*std::max(play,p.yawnAmount*.55f);
        float w=std::min(12.f,std::hypot(tip.x-a.x,tip.y-a.y)*.26f);
        Path tongue;
        curve(tongue,{x-w,y+1},{x-w,y+5},{x-w,end+1},{x+2,end});
        curve(tongue,{x+2,end},{x+w,end},{x+w,y+4},{x+w,y-1});
        fill(g,tongue,col(dog.pal,"tongueTop",0xfdae9e));line(g,tongue,dog.ink,1.5f);
        Path crease;quad(crease,{x,y+1},{x+2,y+4},{x+2,y+(end-y)*.48f});
        line(g,crease,col(dog.pal,"tongueBottom",0xf28b80),2);
    }
    line(g,lip,dog.ink,2.8f);
    auto& geom=at(dog.anc,"noseGeom");
    float x=clamp(num(geom,"rx",10.7f),1,40),y=clamp(num(geom,"ry",8.6f),1,40);
    g.TranslateTransform(nose.x,nose.y);g.RotateTransform(-12.f);
    Path shape;curve(shape,{-x,0},{-x*1.22f,-y*1.28f},{x*1.22f,-y*1.28f},{x,0});
    curve(shape,{x,0},{x*.52f,y*1.29f},{-x*.6f,y*1.29f},{-x,0});
    fill(g,shape,col(dog.pal,"nose",0x1a130e));oval(g,{-x*.26f,-y*.4f},x*.41f,y*.16f,Color(0x68ffffffu));
    g.Restore(save);
}
} // namespace dogart
