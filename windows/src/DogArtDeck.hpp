#pragma once
#include "DogArtFrame.hpp"

namespace dogart {
using Key = PhysicalKey;
struct Cell {Key key;float u,v,w;};
inline const std::vector<Cell>& cells(){
    static const auto result=[]{
        const std::vector<Key> rows[]={
            {Key::LeftControl,Key::LeftCommand,Key::LeftOption,Key::Space,Key::RightOption,Key::RightCommand,Key::Fn,Key::RightControl},
            {Key::LeftShift,Key::Z,Key::X,Key::C,Key::V,Key::B,Key::N,Key::M,Key::Comma,Key::Period,Key::Slash,Key::RightShift},
            {Key::CapsLock,Key::A,Key::S,Key::D,Key::F,Key::G,Key::H,Key::J,Key::K,Key::L,Key::Semicolon,Key::Quote,Key::Enter},
            {Key::Tab,Key::Q,Key::W,Key::E,Key::R,Key::T,Key::Y,Key::U,Key::I,Key::O,Key::P,Key::LeftBracket,Key::RightBracket,Key::Backslash},
            {Key::Escape,Key::K1,Key::K2,Key::K3,Key::K4,Key::K5,Key::K6,Key::K7,Key::K8,Key::K9,Key::K0,Key::Minus,Key::Equal,Key::Backspace}
        };
        std::vector<Cell> out;
        for(int row=0;row<5;++row){
            float u=7.4f,unit=(197.2f-1.85f*(rows[row].size()-1))/15;
            for(auto key:rows[row]){
                float n=row==0?1.25f:1;
                switch(key){
                    case Key::Space:n=6.25f;break;
                    case Key::LeftShift:case Key::Enter:n=2.25f;break;
                    case Key::RightShift:n=2.75f;break;
                    case Key::CapsLock:n=1.75f;break;
                    case Key::Tab:case Key::Backslash:n=1.5f;break;
                    case Key::Backspace:n=2;break;
                    default:break;
                }
                out.push_back({key,u,6.9f+row*16.09f,n*unit});
                u+=n*unit+1.85f;
            }
        }
        return out;
    }();
    return result;
}
inline const Cell* cell(Key key){
    for(auto& c:cells())if(c.key==key)return &c;
    return nullptr;
}
inline Mat deck(bool level){
    return level?tr(383,415)*rot(std::atan2(.518027f,.855364f))*tr(-355,-362):Mat{};
}
inline Pt plane(float u,float v,float z){
    return {238+.855364f*u+.57f*v,410-.518027f*u+.445f*v-(10.6f+5.4f*v/92)-z};
}
inline float rail(Key k,const CatSettings& s){
    if(s.keyboardPrivacy!=KeyboardPrivacy::Off || (k!=Key::ArrowLeft && k!=Key::ArrowRight))return 106;
    return ((k==Key::ArrowLeft)==s.flipHorizontal)?194.f:18.f;
}
inline Pt keyPoint(Key key,const CatSettings& s,float press){
    auto* c=cell(key);
    return c?plane(c->u+c->w/2,c->v+6.745f,6.55f-press*4.35f):plane(rail(key,s),3,1);
}
struct Hands {
    Pt nearP,farP,mouse;
    float nearPress=0,farPress=0;
    bool mouseActive=false;
};
struct DeckState {
    struct Strike {float strength=0,start=-1;};
    std::unordered_map<Key,Strike> recent;
    KeyboardPrivacy privacy=KeyboardPrivacy::Off;
    Pt lastN,lastF;
    bool initialized=false,keepNear=false;
    Key lastKey=Key::None;
    Hands controls(const Rig& dog,const CatPhysics& p,const CatSettings& s,Mat stage,float dt){
        // Both streams are already remapped by CatPhysics in high privacy.
        // Forget the preceding stroke when the privacy map changes.
        bool reset=privacy!=s.keyboardPrivacy;
        if(reset){recent.clear();keepNear=false;initialized=false;}
        privacy=s.keyboardPrivacy;
        float latest=-1;
        for(auto& pair:p.keyGlow){
            auto& state=recent[pair.first];
            if(pair.second>state.strength){state.start=p.time;}
            state.strength=pair.second;
            latest=std::max(latest,state.start);
        }
        for(auto it=recent.begin();it!=recent.end();){
            if(!p.keyGlow.count(it->first))it=recent.erase(it);
            else ++it;
        }
        std::vector<Key> targets;
        for(auto k:p.dogPressed)targets.push_back(k);
        if(targets.size()<2 && latest>=0 && p.time-latest<.10f){
            std::vector<Key> taps;
            for(auto& pair:recent)if(pair.second.start==latest && std::find(targets.begin(),targets.end(),pair.first)==targets.end())
                taps.push_back(pair.first);
            std::sort(taps.begin(),taps.end());
            for(auto k:taps)if(targets.size()<2)targets.push_back(k);
        }
        auto farSide=[&](Key k){auto* c=cell(k);return k!=Key::Space && (c?c->u:rail(k,s)==106?0:rail(k,s))>=95;};
        Key key=targets.empty()?Key::None:targets.back();
        if(p.dogPressed.size()!=1||p.dogPressed.back()!=lastKey)keepNear=false;
        lastKey=key;
        Hands h;
        auto m=pt(dog.prop,"mouseOffset"),motion=p.mouseOffset.point();
        h.mouse=offset(m,459+clamp(motion.x*1.4f,-13,13),286+clamp(motion.y*1.4f,-10,10));
        h.nearP=pt(dog.anc,"nearRestStage",{318,377});h.farP=pt(dog.anc,"farRestStage",{364,349});
        float click=clamp(std::max({p.mousePressLeft.value,p.mousePressRight.value,p.mousePressMiddle.value}));
        bool hover=(p.leftPawOnMouse && targets.size()<2)||p.isScrollReadingActive();
        h.mouseActive=click>.055f||(s.levelKeyboard&&keepNear)||(hover&&!(s.levelKeyboard&&targets.size()==1&&farSide(key)));
        auto contact=[&](Key k){
            auto* c=cell(k);
            if(!c)return plane(rail(k,s),3,1);
            float pressure=1;
            if(std::find(p.dogPressed.begin(),p.dogPressed.end(),k)==p.dogPressed.end()){
                auto it=p.keyGlow.find(k);
                pressure=it==p.keyGlow.end()?0:clamp(it->second);
            }
            return plane(c->u+c->w*.5f,c->v+6.92f,6.55f-3.6f*pressure);
        };
        float width=num(dog.prop,"pawWidthScale",1)*dog.shape.a;
        if(targets.size()>=2&&!h.mouseActive){
            Key other=targets[targets.size()-2];
            h.nearP=contact(other);h.farP=contact(key);
            auto along=[](Pt p){return .855364f*p.x-.518027f*p.y;};
            if(along(h.nearP)>along(h.farP))std::swap(h.nearP,h.farP);
            if(rail(key,s)==106&&rail(other,s)==106){
                if(!cell(other)&&!cell(key)){
                    h.nearP=plane(81,3,1);h.farP=plane(131,3,1);
                }else if(!cell(other)||!cell(key)){
                    Pt named=contact(cell(other)?other:key);
                    if(named.x<plane(116,3,1).x){h.nearP=named;h.farP=plane(173,3,1);}
                    else{h.nearP=plane(50,3,1);h.farP=named;}
                }else{
                    float dx=h.farP.x-h.nearP.x,dy=h.farP.y-h.nearP.y;
                    float distance=40*clamp(width,.72f,1.25f);
                    if(std::hypot(dx,dy)<distance){
                        float cross=-.518027f*dx-.855364f*dy;
                        float shift=(std::sqrt(std::max(0.f,distance*distance-cross*cross))-along({dx,dy}))*.5f;
                        h.nearP=offset(h.nearP,-.855364f*shift,.518027f*shift);
                        h.farP=offset(h.farP,.855364f*shift,-.518027f*shift);
                    }
                }
            }
            h.nearPress=h.farPress=1;
        }else if(key!=Key::None){
            if(h.mouseActive&&p.dogPressed.size()==1&&p.dogPressed.front()==key)keepNear=true;
            if(keepNear||h.mouseActive||!farSide(key)){h.nearP=contact(key);h.nearPress=1;}
            else{h.farP=contact(key);h.farPress=1;}
        }
        Mat deckMat=deck(s.levelKeyboard);
        h.nearP=deckMat(h.nearP);h.farP=deckMat(h.farP);
        if(h.mouseActive){
            h.farP=offset(h.mouse,-5+(p.mousePressRight.value-p.mousePressLeft.value)*4,-10+click*3+p.scrollPawFlick_);
            h.farPress=click;
        }
        if(p.secret.id==SecretPose::notePose||p.secret.id==catdesk::CarePose){
            auto& q=p.secret;
            h.nearP=mix(h.nearP,stage.inv()({q.targetL.x,q.targetL.y}),clamp(q.leftWeight()));
            h.farP=mix(h.farP,stage.inv()({q.targetR.x,q.targetR.y}),clamp(q.rightWeight()));
        }
        float drag=clamp(p.scruffDrag.value);
        h.nearP=mix(h.nearP,{271,363},drag);h.farP=mix(h.farP,{330,352},drag);
        auto swing=[&](Pt& last,Pt goal){
            float gain=!initialized||dt<=0?1:1-std::exp(-dt*44);
            float travel=std::hypot(last.x-goal.x,last.y-goal.y);
            last=mix(last,goal,gain);
            return offset(last,0,-clamp(travel/80)*std::sin(rad*180*gain)*12);
        };
        h.nearP=swing(lastN,h.nearP);h.farP=swing(lastF,h.farP);initialized=true;
        return h;
    }
};
inline void poly(Graphics& g,Pt a,Pt b,Pt c,Pt d,Color color,float stroke=0,Color border=Color(0xff281c16u)){
    Path path;
    path.AddLine(a.x,a.y,b.x,b.y);path.AddLine(c.x,c.y,d.x,d.y);path.CloseFigure();
    fill(g,path,color);
    if(stroke>0)line(g,path,border,stroke);
}
inline void block(Graphics& g,float x,float y,float w,float h,float z,float bottom,
        Color top,Color side,Color front,Color border,float width){
    Pt a=plane(x,y,z),b=plane(x+w,y,z),c=plane(x+w,y+h,z),d=plane(x,y+h,z);
    float t=z-bottom;
    auto low=[=](Pt q){return offset(q,0,t);};
    poly(g,a,d,low(d),low(a),side,width,border);
    poly(g,d,c,low(c),low(d),front,width,border);
    poly(g,a,b,c,d,top,width,border);
}
inline void drawDeck(Graphics& g,const Rig& dog,const CatPhysics& p,const CatSettings& s,const Hands& h,Mat stage){
    auto save=g.Save();
    (stage*deck(s.levelKeyboard)).apply(g);
    auto& shell=at(dog.theme,"case");
    auto& plate=at(dog.theme,"plate");
    auto& rgb=at(dog.theme,"rgb");
    Color border=col(shell,"border"),glow=col(rgb,"glowColor",0xFFBB55);
    block(g,0,0,212,92,0,-15,col(shell,"top",0xfff6e5,1),col(shell,"wallLeft",0xdeb78f,1),
          col(shell,"wallFront",0xac7855,1),border,3.2f);
    block(g,5.8f,5.3f,200.4f,81.4f,.1f,0,col(plate,"fill",0x312317,1),border,border,border,1);
    bool privacy=s.keyboardPrivacy==KeyboardPrivacy::High;
    float brightness=clamp(num(rgb,"brightness",.85f));
    float phase=p.time*num(rgb,"speed",1.1f);
    const auto& mode=at(rgb,"defaultMode").s;
    float intensity=mode=="breathe"?.55f+.42f*std::sin(phase*2.2f):mode=="reactive"?0.f:.7f;
    if(mode=="reactive")for(auto& pair:p.keyGlow)intensity=std::max(intensity,pair.second);
    for(auto& c:cells()){
        Key key=c.key;
        auto it=p.keyGlow.find(key);
        bool held=std::find(p.dogPressed.begin(),p.dogPressed.end(),key)!=p.dogPressed.end();
        float press=held?1:it==p.keyGlow.end()?0:clamp(it->second);
        const char* role=key==Key::Space?"space":key==Key::Escape||key==Key::Enter?"accent":c.w>13?"mod":"alpha";
        auto& k=at(at(dog.theme,"keycaps"),role);
        float x=c.u+c.w*.5f,y=c.v+6.74f;
        float u=x/212,travel=p.marqueePhase,dx=std::abs(u-(travel*1.4f-.2f));
        if(p.effectiveMarqueeMode==KeyboardMarqueeMode::Loop){
            float dist=std::abs(u-travel);dx=std::min(dist,1-dist);
        }else if(p.effectiveMarqueeMode==KeyboardMarqueeMode::Ripple)dx=std::abs(std::abs(u-.5f)*2-travel);
        float band=clamp(1-dx/.28f);
        Color tint=glow;
        if(mode=="rainbow"){
            float h=std::fmod(phase*.18f+u*.82f,1.f)*6;
            auto hsv=[&](float t){return BYTE(255*(.23f+.77f*clamp(std::abs(std::fmod(h+t,6.f)-3)-1)));};
            tint=Color(255,hsv(0),hsv(4),hsv(2));
        }else if(mode=="wave" && u>.5f)tint=col(rgb,"glowSecondary",glow.GetValue());
        float wave=s.keyboardMarquee?brightness*smooth((band-.16f)/.78f)*.77f:0;
        Color top=tone(tone(col(k,"top",0xfffde8),tint,wave),col(k,"topLit",0xffd862),press);
        Color side=tone(col(k,"leftWall",0xe8d5bd),col(k,"wallLit",0xec9d42),press);
        Color front=tone(col(k,"frontWall",0xdcab8b),col(k,"wallLit",0xec9d42),press);
        float z=6.55f-4.35f*press;
        Pt a=plane(c.u,c.v,0),b=plane(c.u+c.w,c.v,0),c1=plane(c.u+c.w,c.v+13.84f,0),d=plane(c.u,c.v+13.84f,0);
        Pt ta=plane(c.u+1.24f,c.v+1.2f,z),tb=plane(c.u+c.w-1.24f,c.v+1.2f,z);
        Pt tc=plane(c.u+c.w-1.24f,c.v+12.29f,z),td=plane(c.u+1.24f,c.v+12.29f,z);
        poly(g,a,b,c1,d,border);
        poly(g,a,d,td,ta,side,.65f,border);
        poly(g,d,c1,tc,td,front,.65f,border);
        poly(g,ta,tb,tc,td,top,.84f,border);
        if(s.keyboardMarquee||press>.02f){
            Pt from=plane(c.u+2,c.v+13,1.75f),to=plane(c.u+c.w-1.6f,c.v+13,1.75f);
            Path beam;beam.AddLine(from.x,from.y,to.x,to.y);
            float glowStrength=s.keyboardMarquee?clamp(.14f*intensity+band*(.68f+.4f*intensity))*brightness:0;
            line(g,beam,opacity(tint,std::max(press,glowStrength)),1.55f+.9f*band);
        }
        if(!privacy && s.showKeyLegends){
            auto legend=key==Key::Space?std::wstring(L"SPACE"):keyBadgeLabel(key);
            Pt center=plane(x,y,z+.15f);
            auto state=g.Save();
            (tr(center.x,center.y)*rot(-.5446f)*scale(1,.76f)).apply(g);
            label(g,legend,legend.size()>=3?5.f:7.25f,tone(col(k,"legend"),col(k,"legendLit"),press),s.flipHorizontal);
            g.Restore(state);
        }
    }
    if(s.keyboardPrivacy!=KeyboardPrivacy::High)for(auto& kv:p.keyGlow)if(!cell(kv.first)){
        float u=rail(kv.first,s);
        auto a=plane(u-7,3,1),b=plane(u+7,3,1);
        Path path;path.AddLine(a.x,a.y,b.x,b.y);
        line(g,path,opacity(glow,kv.second),3.6f);
    }
    g.Restore(save);
    auto& mouse=at(dog.theme,"mouse");
    save=g.Save();
    float l=clamp(p.mousePressLeft.value),r=clamp(p.mousePressRight.value),mid=clamp(p.mousePressMiddle.value);
    (stage*tr(h.mouse.x,h.mouse.y+std::max(l,r)*1.2f)*rot(.66f)).apply(g);
    Color edge=col(mouse,"border"),aura=col(mouse,"aura",glow.GetValue());
    Path lower,upper;lower.AddEllipse(-30.f,-15.4f,60.f,30.8f);upper.AddEllipse(-35.f,-24.f,58.f,32.f);
    Gdiplus::LinearGradientBrush skirt(Gdiplus::PointF(-18,0),Gdiplus::PointF(18,6),
        col(mouse,"skirt",0xdfd3c7),col(mouse,"skirt",0xa79482,2));
    Gdiplus::LinearGradientBrush top(Gdiplus::PointF(-26,-21),Gdiplus::PointF(10,6),
        col(mouse,"top",0xffffff),col(mouse,"top",0xede0ce,3));
    skirt.SetWrapMode(Gdiplus::WrapModeTileFlipXY);top.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
    g.FillPath(&skirt,&lower);line(g,lower,edge,2.9f);
    g.FillPath(&top,&upper);line(g,upper,edge,2.55f);
    g.SetClip(&upper);
    if(l>.02f){Gdiplus::SolidBrush glowL(opacity(aura,l*.93f));g.FillRectangle(&glowL,-1,-27,27,19);}
    if(r>.02f){Gdiplus::SolidBrush glowR(opacity(aura,r*.93f));g.FillRectangle(&glowR,-1,-8,27,20);}
    Path split;split.AddBezier(0.f,-26.f,-3.33f,-14.67f,-3.33f,-2.67f,0.f,10.f);
    split.StartFigure();split.AddLine(-2.f,-8.f,24.f,-8.f);line(g,split,edge,1.6f);
    oval(g,{10,-9+mid},8.35f,4.45f,edge);
    oval(g,{10,-9+mid},6.85f,2.95f,tone(col(mouse,"wheel",0xdb955a,1),aura,mid));
    g.Restore(save);
}
} // namespace dogart
