#pragma once
#include "DogArtMotion.hpp"

namespace dogart {
class Renderer {
    std::unique_ptr<Rig> dog;
    HitMap regular,tucked;
    std::vector<Rect> footprint;
    DeckState deckState;
    Motion motion,resting;
    Pt focus{202,62};
    Pt lastCursor{},tailPivot{};
    float tailLength=0;
    bool tracking=false;
    struct Camera {
        bool valid=false,level=false,flip=false,outline=false,phones=false;
        float degrees=0;
        Mat stage;
    } camera;
    static Mat orientation(const CatSettings& s){
        float rot=s.rotationDeg*rad;
        float fit=1-.14f*std::abs(std::sin(rot));
        return pivot({180,160},rot,fit,fit)*(s.flipHorizontal?tr(360,0)*scale(-1,1):Mat{});
    }
    static int samples(Graphics& g){
        Gdiplus::Matrix matrix;
        Gdiplus::REAL v[6]={};g.GetTransform(&matrix);matrix.GetElements(v);
        return std::hypot(v[0],v[1])>.68f?2:1;
    }
    // Camera fitting is stable throughout a head turn. Only an outfit,
    // orientation, outline or device-layout change rebuilds the envelope.
    Mat fit(const CatSettings& s,bool phones){
        if(camera.valid&&camera.level==s.levelKeyboard&&camera.flip==s.flipHorizontal&&
           camera.outline==s.whiteOutline&&camera.degrees==s.rotationDeg&&camera.phones==phones)return camera.stage;
        Mat base=tr(0,8.f/3)*scale(2.f/3,2.f/3);
        Mat view=orientation(s);
        auto& rig=*dog;
        float l=360,t=320,r=0,b=0;
        auto add=[&](Pt v,float pad){
            auto q=(view*base)(v);
            l=std::min(l,q.x-pad);t=std::min(t,q.y-pad);
            r=std::max(r,q.x+pad);b=std::max(b,q.y+pad);
        };
        auto piece=[&](const Texture& tex,Mat matrix,float pad){
            for(int y=0;y<tex.h;y+=3){
                int x=0,end=tex.w-1;
                while(x<tex.w && tex.pixels[y*tex.w+x]<0x40000000u)++x;
                while(end>x && tex.pixels[y*tex.w+end]<0x40000000u)--end;
                if(x<=end){
                    add(matrix({float(x)/tex.w,float(y)/tex.h}),pad);
                    add(matrix({float(end)/tex.w,float(y)/tex.h}),pad);
                }
            }
        };
        float hs=clamp(num(rig.prop,"headScale",1),.65f,1.4f);
        Mat head=rig.shape*pivot(rig.neck,0,hs,hs);
        piece(rig.core,rig.shape*scale(416,416),10);
        piece(rig.earL,head*rig.placement("earLeft"),10);
        piece(rig.earR,head*rig.placement("earRight"),10);
        piece(rig.tail,rig.shape*rig.placement("tail"),11);
        if(phones)add(head(offset(rig.eyes,0,-78)),8);
        auto mouse=offset(pt(rig.prop,"mouseOffset"),459,286);
        add(mouse,32);
        for(float x:{0.f,212.f})for(float y:{0.f,92.f})for(float z:{-17.f,7.f})
            add(deck(s.levelKeyboard)(plane(x,y,z)),s.whiteOutline?4:2);
        float size=std::min({1.f,356/(r-l),316/(b-t)});
        float dx=std::max(0.f,2-size*l)-std::max(0.f,size*r-358);
        float dy=std::max(0.f,2-size*t)-std::max(0.f,size*b-318);
        camera={true,s.levelKeyboard,s.flipHorizontal,s.whiteOutline,phones,s.rotationDeg,
                view.inv()*tr(dx,dy)*scale(size,size)*view*base};
        return camera.stage;
    }
    void ears(Frame& frame,Mat head,const Motion& m,bool back)const{
        bool floppy=at(at(dog->skin,"components"),"earType").s=="floppy";
        if(floppy==back)frame.piece(dog->earR,head*pivot(pt(dog->anc,"rightEarPivot"),m.earR)*dog->placement("earRight"),true);
        if(!back)frame.piece(dog->earL,head*pivot(pt(dog->anc,"leftEarPivot"),m.earL)*dog->placement("earLeft"),true);
    }
    Mat seat(Frame& frame,const CatPhysics& p,const CatSettings& s,Mat stage,const Hands& hands,const Motion& m,bool track=false){
        auto& d=*dog;
        float drag=clamp(p.scruffDrag.value);
        Mat mount=stage*d.shape*tr(-p.scruffSwing.value*9,-16*drag)*pivot(d.neck,p.scruffSwing.value*.14f);
        float reach=hands.farP.x-d.shape(pt(d.anc,"farShoulder")).x;
        float bend=s.levelKeyboard&&hands.nearPress>0&&hands.farPress>0?
            clamp((hands.farP.x-hands.nearP.x-105)/52)*clamp((reach-64)/43)*(1-drag):0;
        float w=1+m.breath*.0085f;
        float h=1+m.breath*.0165f+clamp(p.bodySquash.value-1,-.16f,.16f)*.34f-m.rest*.115f;
        Mat body=tr(m.lean*.45f+bend*7,m.pitch*.6f+bend*2)*pivot(d.base,p.bodyTilt.value*.08f,w,h);
        float hs=clamp(num(d.prop,"headScale",1),.65f,1.4f);
        float tx=m.yaw*7.2f+std::max(0.f,m.pitch)*2.6f+m.lean*.45f+bend*6-m.rest*6;
        float ty=m.pitch*5.2f-m.breath*1.05f+p.headOffsetY.value*.55f+m.rest*38;
        Mat head=mount*tr(tx,ty)*pivot(d.neck,m.roll,hs,hs);
        Pt pivotPt=pt(d.anc,"tailPivot");
        Mat wag=tr(pivotPt.x+m.lean*.34f,pivotPt.y-m.breath*1.2f)*rot(m.tail)*
            Mat{1,0,m.skew,1,0,0}*tr(-pivotPt.x,-pivotPt.y);
        Mat tail=mount*wag*d.placement("tail");
        frame.piece(d.tail,tail,false,track);
        if(track){
            tailPivot=(mount*wag)(pivotPt);
            tailLength=std::max(std::hypot(tail.a,tail.b),std::hypot(tail.c,tail.d));
        }
        headset(frame.g,d,p,head,true);ears(frame,head,m,true);
        auto inv=d.shape.inv();
        bool carrying=p.secret.id==SecretPose::notePose||p.secret.id==catdesk::CarePose;
        bool farGrip=carrying&&p.secret.rightWeight()>.35f,nearGrip=carrying&&p.secret.leftWeight()>.35f;
        auto farLeg=[&]{leg(frame.g,d,mount,body(pt(d.anc,"farShoulder")),inv(hands.farP),false,hands.farPress,m.rest,farGrip);};
        if(!farGrip)farLeg();
        frame.mesh(d,head,mount*body);
        if(farGrip)farLeg();
        leg(frame.g,d,mount,body(pt(d.anc,"nearShoulder")),inv(hands.nearP),true,hands.nearPress,m.rest,nearGrip);
        ears(frame,head,m,false);
        face(frame.g,d,p,m,head,false);
        headset(frame.g,d,p,head,false);
        return head;
    }
    void bubbles(Graphics& g,const CatPhysics& p,const CatSettings& s,Mat stage,bool vacant)const{
        if(!vacant){
            for(auto& q:p.sparkles){
                float t=clamp(q.age/std::max(.01f,q.lifetime));
                auto saved=g.Save();
                g.TranslateTransform(focus.x+42+q.velocity.x*t*.5f,focus.y-10-26*t);
                label(g,q.isSleepZ?L"Z":L"\u2665",11+4*t,opacity(Color(q.isSleepZ?0xff8aa6d6u:0xffef8096u),1-t),s.flipHorizontal);
                g.Restore(saved);
            }
            if(p.sleepiness>.5f && p.sparkles.empty()){
                float t=std::fmod(p.time*.58f,1.f);
                auto saved=g.Save();g.TranslateTransform(focus.x+48+10*t,focus.y-14-22*t);
                label(g,L"Z",10+6*t,opacity(Color(0xff809bd0u),std::sin(180*rad*t)),s.flipHorizontal);g.Restore(saved);
            }
        }
        if(s.keyboardPrivacy!=KeyboardPrivacy::Off)return;
        auto& items=p.floatingKeycaps;
        size_t start=0;
        if(badges==1){
            int count=0;
            for(size_t i=items.size();i>0;--i)if(!items[i-1].isMouseBadge && ++count==3){start=i-1;break;}
        }
        for(size_t i=0;i<items.size();++i){
            auto& q=items[i];
            if(q.isMouseBadge?!s.showMouseClickBubbles:badges==2||i<start||!s.showKeyBadges)continue;
            Key key=q.key;
            bool arrow=key==Key::ArrowUp||key==Key::ArrowDown||key==Key::ArrowLeft||key==Key::ArrowRight;
            const auto text=q.isMouseBadge||cell(key)||arrow?q.label:L"\u2022";
            Pt point;
            if(q.isMouseBadge){
                Pt o=q.mouseAtPress;
                point=stage(offset(pt(dog->prop,"mouseOffset"),459+clamp(o.x*1.4f,-13,13),286+clamp(o.y*1.4f,-10,10)));
                point=offset(point,q.position.x-CatPhysics::MouseBaseCenter.x-o.x,
                                   q.position.y-CatPhysics::MouseBaseCenter.y-o.y);
                point.x=clamp(point.x,20,340);point.y=clamp(point.y,16,304);
            }else{
                Pt origin=stage(deck(s.levelKeyboard)(keyPoint(key,s,1)));
                point=q.center(origin);
            }
            float a=q.opacity();
            auto saved=g.Save();g.TranslateTransform(point.x,point.y);
            g.RotateTransform(q.rotation*q.launch()/rad+(q.isMouseBadge?0:(s.flipHorizontal?s.rotationDeg:-s.rotationDeg)));
            g.ScaleTransform(q.popScale(),q.popScale());
            float w=clamp(float(text.size())*4.2f+7,10,32);
            Path path;path.AddArc(-w,-10.f,12.f,20.f,90.f,180.f);path.AddArc(w-12,-10.f,12.f,20.f,270.f,180.f);path.CloseFigure();
            fill(g,path,opacity(Color(0xfffff4ddu),a));line(g,path,opacity(dog->ink,a),1.5f);
            label(g,text,11,opacity(dog->ink,a),s.flipHorizontal);g.Restore(saved);
        }
    }
public:
    int idle=0,badges=0;
    bool ready()const{return bool(dog);}
    void adopt(Renderer&& checked){cleanup();dog=std::move(checked.dog);}
    bool load(const std::wstring& exeDir,int breed,int keyboard,const Json* skin,const Json* kb){
        auto next=std::make_unique<Rig>();
        if(!next->import(exeDir,breed,keyboard,skin,kb))return false;
        cleanup();dog=std::move(next);return true;
    }
    bool load(const std::wstring& exeDir,int breed=0,int keyboard=0,const std::string& skin={},const std::string& kb={}){
        Json a,b;
        if((!skin.empty()&&!parse(skin,a))||(!kb.empty()&&!parse(kb,b)))return false;
        return load(exeDir,breed,keyboard,skin.empty()?nullptr:&a,kb.empty()?nullptr:&b);
    }
    void cleanup(){
        dog.reset();regular={};tucked={};footprint.clear();deckState={};motion={};resting={};camera={};idle=0;tracking=false;tailLength=0;
    }
    void draw(Graphics& g,const CatPhysics& p,const CatSettings& s,catdesk::Scene* desk=nullptr,bool vacant=false){
        if(!dog)return;
        auto save=g.Save();
        auto stage=fit(s,p.musicIntensity>.03f);
        Frame f(regular,360,320,samples(g));
        orientation(s).apply(g);
        bool care=desk&&!vacant&&p.secret.id==catdesk::CarePose;
        if(desk)desk->draw(g,false,care);
        auto controls=deckState.controls(*dog,p,s,stage,motion.elapsed(p.time));
        float elapsed=p.time-p.dogTailStart;
        float glance=elapsed>=0&&elapsed<.64f&&s.petInteraction&&!s.fullClickThrough&&!p.isScruffDragging_?
            std::sin(elapsed*180*rad/.64f):0;
        motion.advance(p,*dog,p.dogPulse,idle,false,glance);
        drawDeck(f.g,*dog,p,s,controls,stage);
        f.present(g,s.whiteOutline,HitMap::Peripheral,!vacant);
        if(!vacant){
            bool left=care&&desk->director.m.side()<0;
            Pt wrist=stage(left?controls.nearP:controls.farP);
            if(care){
                desk->draw(g,true,true);
                desk->watering(g,left,{wrist.x,wrist.y},false);
            }
            Mat head=seat(f,p,s,stage,controls,motion,true);
            focus=head(dog->eyes);
            f.present(g,s.whiteOutline,HitMap::Body);
            soundWaves(g,*dog,p,head);
            if(care){
                desk->watering(g,left,{wrist.x,wrist.y},true);
                desk->foreground(g,{focus.x,focus.y});
            }
        }
        regular.bands(footprint);
        bubbles(g,p,s,stage,vacant);
        g.Restore(save);
        if(s.isEditMode)CatRenderer::drawEditOverlay(g,s.scale,s.rotationDeg,s.flipHorizontal);
    }
    void drawSeat(Graphics& g,const CatPhysics& p,const CatSettings& s){
        if(!dog)return;
        auto save=g.Save();HitMap discard;
        Frame f(discard,360,320,samples(g));orientation(s).apply(g);
        auto stage=fit(s,p.musicIntensity>.03f);
        Motion pose=motion;DeckState controls;
        pose.advance(p,*dog,0,0,false);
        Mat head=seat(f,p,s,stage,controls.controls(*dog,p,s,stage,0),pose);
        f.present(g,s.whiteOutline,HitMap::Body);soundWaves(g,*dog,p,head);g.Restore(save);
    }
    void drawPeek(Graphics& g,const CatPhysics& p,const CatSettings& s,bool left=false){
        if(!dog)return;
        resting.advance(p,*dog,0,idle,true);
        renderRest(g,p,s,left,tucked,resting);
    }
    void previewRest(Graphics& g,const CatPhysics& p,const CatSettings& s){
        // Settings must never change the live edge pose or its hit map.
        HitMap sample;
        if(dog)renderRest(g,p,s,false,sample,Motion{});
    }
    void renderRest(Graphics& g,const CatPhysics& p,const CatSettings& s,bool left,HitMap& target,Motion m){
        auto& d=*dog;
        Frame f(target,130,139,samples(g));
        auto& cfg=at(d.skin,"_peek");
        Pt a=pt(d.anc,"leftEye"),b=pt(d.anc,"rightEye");
        float turn=-m.pitch*.168f+m.yaw*.048f+m.roll*.23f;
        float size=.57f*(1+m.breath*.006f)*clamp(num(cfg,"headScale",1),.72f,1.25f);
        Pt pos{92+clamp(num(cfg,"headX"),-20,20),73+clamp(num(cfg,"headY"),-20,20)+m.pitch*3-m.love*1.7f};
        Mat side=left?tr(130,0)*scale(-1,1):Mat{};
        Mat profile=rot(-77*rad+turn)*scale(s.dogPeekFlipped()?-size:size,size)*rot(-std::atan2(b.y-a.y,b.x-a.x))*tr(-d.eyes.x,-d.eyes.y);
        auto snout=profile(pt(d.anc,"muzzleAnchor"));
        auto& mouth=at(d.skin,"mouth");
        auto jaw=profile({num(mouth,"tipX"),num(mouth,"tipY")});
        pos.x=std::min(pos.x,116-std::max(snout.x,jaw.x));
        Mat head=side*tr(pos.x,pos.y)*profile;
        auto local=[&](float x,float y){return Pt{clamp((x*head.a+y*head.b)/size,-1,1),clamp((x*head.c+y*head.d)/size,-1,1)};};
        Pt look=local(m.gx,m.gy),pose=local(m.yaw,m.pitch);
        m.gx=look.x;m.gy=look.y;m.yaw=pose.x;m.pitch=pose.y;
        headset(f.g,d,p,head,true);ears(f,head,m,true);
        f.piece(d.core,head*scale(416,416),true);
        ears(f,head,m,false);face(f.g,d,p,m,head,true);headset(f.g,d,p,head,false);
        f.present(g,s.whiteOutline,HitMap::Head,true);
        soundWaves(g,d,p,head,true);
        auto saved=f.g.Save();side.apply(f.g);
        for(bool nearP:{true,false}){
            float y=(nearP?115.f:29.f)+num(cfg,nearP?"nearY":"farY")+m.breath*1.5f;
            float x=123+num(cfg,nearP?"nearX":"farX")-((nearP?p.leftPawTyping:p.rightPawTyping)?6:0);
            oval(f.g,{x,y},16,12,d.ink);oval(f.g,{x,y},14,10,d.leg);
            for(float dy:{-3.f,3.f}){
                Path crease;quad(crease,{x-13,y+dy},{x-10,y+dy-1},{x-8,y+dy});line(f.g,crease,d.ink,1.65f);
            }
        }
        f.g.Restore(saved);f.present(g,s.whiteOutline,HitMap::Body);
    }
    void updateTailHover(CatPhysics& p,const CatSettings& s,const Pt* at){
        if(!at||!dog||!s.dog||!s.petInteraction||s.fullClickThrough||p.isScruffDragging_||
           p.sleepiness>=.05f||p.isYawning_||p.isMusicPlaying||tailLength<=0){
            tracking=false;return;
        }
        if(!tracking){tracking=true;lastCursor=*at;return;}
        float travel=std::hypot(at->x-lastCursor.x,at->y-lastCursor.y);
        if(travel<2)return;
        lastCursor=*at;
        if(travel>=80||p.time-p.dogTailStart<=3||regular.read(*at)!=HitMap::Tail||
           std::hypot(at->x-tailPivot.x,at->y-tailPivot.y)<=tailLength*.46f)return;
        BOOL enabled=TRUE;
        if(SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0)&&!enabled)return;
        p.dogTailStart=p.time;
    }
    CatHitZone hitTest(Pt p)const{return regular.hit(p);}
    CatHitZone peekHitTest(Pt p)const{return tucked.hit(p);}
    bool pettable(Pt p)const{return regular.read(p)>=HitMap::Body;}
    Pt headPosition()const{return focus;}
    // Use the outfit's eye anchor for stationery placement, independent of
    // breathing, tracking and temporary head turns.
    Pt seatedFace(const CatSettings& s,bool phones){
        if(!dog)return {202,62};
        float hs=clamp(num(dog->prop,"headScale",1),.65f,1.4f);
        return (fit(s,phones)*dog->shape*pivot(dog->neck,0,hs,hs))(dog->eyes);
    }
    Pt shoulder(bool nearP)const{
        if(!dog)return nearP?Pt{184,189.33f}:Pt{210.67f,182.67f};
        Mat stage=camera.valid?camera.stage:tr(0,8.f/3)*scale(2.f/3,2.f/3);
        return (stage*dog->shape)(pt(dog->anc,nearP?"nearShoulder":"farShoulder"));
    }
    const std::vector<Rect>& occupied()const{return footprint;}
};
} // namespace dogart
