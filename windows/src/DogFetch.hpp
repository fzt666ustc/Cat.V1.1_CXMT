#pragma once
#include "DogFetchFlight.hpp"
#include "CjkFace.hpp"

namespace dogfetch {

// Two owned, nonactivating, fully click-through layers. The moving windows do
// not change the desk's hit test, z-order policy or screen-capture protection.
class Panel {
    HWND hwnd=nullptr;
    HDC dc=nullptr;
    HBITMAP dib=nullptr;
    HGDIOBJ saved=nullptr;
    BYTE* pixels=nullptr;
    int width=0,height=0,left=0,top=0;
    DWORD affinity=0;
    void discard(){
        if(dc&&saved)SelectObject(dc,saved);
        if(dib)DeleteObject(dib);
        if(dc)DeleteDC(dc);
        dc=nullptr;dib=nullptr;saved=nullptr;pixels=nullptr;
        width=height=0;
    }
    bool layer(HWND parent,bool replace=false){
        if(hwnd&&(replace||!IsWindow(hwnd))){
            if(IsWindow(hwnd))DestroyWindow(hwnd);
            hwnd=nullptr;
        }
        bool created=!hwnd;
        if(!hwnd){
            hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
                L"STATIC",L"",WS_POPUP,0,0,1,1,parent,nullptr,GetModuleHandleW(nullptr),nullptr);
            if(!hwnd)return false;
        }
        DWORD restriction=affinity;
        if(!GetWindowDisplayAffinity(parent,&restriction))restriction=affinity;
        if(restriction!=affinity||(created&&restriction)){
            if(!SetWindowDisplayAffinity(hwnd,restriction))return false;
            affinity=restriction;
        }
        return true;
    }
    bool prepare(HWND parent,Box need){
        if(!layer(parent))return false;
        int w=(int(std::ceil(need.w()))+127)&~63,h=(int(std::ceil(need.h()))+95)&~63;
        if(w<1||h<1||w>8192||h>8192||w*h>12*1024*1024)return false;
        if(!dc||width<w||height<h){
            w=max(width,w);h=max(height,h);
            if(w*h>12*1024*1024)return false;
            discard();
            BITMAPINFO info{};
            auto& b=info.bmiHeader;
            b.biSize=sizeof(b);b.biWidth=w;b.biHeight=-h;b.biPlanes=1;b.biBitCount=32;b.biCompression=BI_RGB;
            void* data=nullptr;
            dc=CreateCompatibleDC(nullptr);
            dib=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&data,nullptr,0);
            if(!dc||!dib||!data||!(saved=SelectObject(dc,dib))){discard();return false;}
            pixels=static_cast<BYTE*>(data);width=w;height=h;
        }
        if(need.x<left||need.r>left+width||need.y<top||need.b>top+height){
            left=int(std::floor(need.mid().x-width*.5));top=int(std::floor(need.mid().y-height*.5));
        }
        return true;
    }
public:
    Panel()=default;
    Panel(const Panel&)=delete;
    Panel& operator=(const Panel&)=delete;
    ~Panel(){close();}
    void hide(){if(hwnd&&IsWindowVisible(hwnd))ShowWindow(hwnd,SW_HIDE);}
    void close(){
        if(hwnd&&IsWindow(hwnd))DestroyWindow(hwnd);
        hwnd=nullptr;affinity=0;discard();
    }
    template<typename Brush>
    bool show(HWND parent,Box need,Box work,Brush paint,const Panel* above=nullptr){
        if(!prepare(parent,need))return false;
        {
            Gdiplus::Bitmap canvas(width,height,width*4,PixelFormat32bppPARGB,pixels);
            G g(&canvas);
            if(g.Clear(Color(0,0,0,0))!=Gdiplus::Ok)return false;
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
            g.TranslateTransform(float(-left),float(-top));
            g.SetClip(Gdiplus::RectF(float(work.x),float(work.y),float(work.w()),float(work.h())));
            paint(g);
        }
        POINT dest{left,top},src{};SIZE size{width,height};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        // DWM can invalidate an existing layer during a display handoff.
        // Reuse the already painted surface, with the parent's protection.
        auto send=[&](){return UpdateLayeredWindow(hwnd,nullptr,&dest,&size,dc,&src,0,&blend,ULW_ALPHA);};
        if(!send()&&(!layer(parent,true)||!send()))return false;
        if(!IsWindowVisible(hwnd)){
            ShowWindow(hwnd,SW_SHOWNOACTIVATE);
            if(above&&above->hwnd&&IsWindowVisible(above->hwnd))
                SetWindowPos(hwnd,above->hwnd,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
        }
        return true;
    }
};

struct Hint {
    Box rect;
    V direction;
    const wchar_t* label=nullptr;
    float size=11.5f;
    bool english=false;
    void place(const Stage& a,V at,V velocity,bool manual,bool cancel,bool en,
               const std::function<bool(POINT)>& blocked){
        en=en||!paw::paper::hasSpeechFace();
        english=en;
        size=a.pet.w()<240?10.f:11.5f;
        direction=cancel?V{}:velocity;
        const double w=cancel?(en?102:72):manual?(en?80:60):(en?68:72),h=24;
        const Box inner=a.area.inset(w*.5+2,h*.5+2);
        const Box margin=Box::around(at,34*a.s+2,21*a.s+2);
        if(inner.w()<0||inner.h()<0)return;
        auto attempt=[&](V point){
            Box q=Box::around(inner.pin(point),w*.5,h*.5),overlap=q.intersect(margin);
            if(overlap.w()>0&&overlap.h()>0)return false;
            if(blocked)for(int j=0;j<=2;j++)for(int i=0;i<=4;i++)
                if(blocked(V{q.x+q.w()*i/4,q.y+q.h()*j/2}.point()))return false;
            label=cancel?(en?L"Return disc":L"松手放回"):manual?(en?L"Manual":L"手投"):(en?L"Auto":L"自动投");
            rect=q;return true;
        };
        double dx=(34*a.s+5+w*.5)*(at.x<a.area.mid().x?1:-1),dy=21*a.s+5+h*.5;
        for(V v:{V{0,-dy},V{0,dy},V{dx,0},V{-dx,0}})if(attempt(at+v))return;
        for(double y:{-dy,dy,-2*dy,2*dy,-3*dy,3*dy})for(double x:{0.,dx,-dx})
            if(attempt(at+V{x,y}))return;
        // Keep the grab surface small, including on multi-monitor desktops.
        for(double x:{-2*dx,2*dx})for(double y:{0.,dy,-dy,2*dy,-2*dy})
            if(attempt(at+V{x,y}))return;
        // On a crowded desktop, try each edge along an axis first. A single
        // narrow layer can reach a distant hint without covering the screen.
        for(double y:{inner.b,inner.y,inner.mid().y,inner.mid().y-inner.h()*.25,inner.mid().y+inner.h()*.25})
            if(attempt({at.x,y}))return;
        for(double x:{inner.x,inner.r,inner.mid().x})if(attempt({x,at.y}))return;
    }
    void draw(G& g)const{
        if(!label)return;
        auto save=g.Save();
        g.TranslateTransform(float(rect.x),float(rect.y));
        float w=float(rect.w()),h=float(rect.h());
        Gdiplus::GraphicsPath path;
        path.AddArc(0.f,0.f,20.f,20.f,180.f,90.f);path.AddArc(w-20,0.f,20.f,20.f,270.f,90.f);
        path.AddArc(w-20,h-20,20.f,20.f,0.f,90.f);path.AddArc(0.f,h-20,20.f,20.f,90.f,90.f);
        path.CloseFigure();
        Gdiplus::SolidBrush fill(Color(245,48,38,34)),white(Color(255,255,255));
        Gdiplus::Pen border(Color(160,255,245,221),1.f);
        g.FillPath(&fill,&path);g.DrawPath(&border,&path);
        bool arrow=direction.length()>.01;
        Gdiplus::Font font(english?paw::paper::latinFace():paw::paper::speechFace(),size,Gdiplus::FontStyleBold,Gdiplus::UnitPixel);
        Gdiplus::StringFormat format;
        format.SetAlignment(Gdiplus::StringAlignmentCenter);
        format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        format.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString(label,-1,&font,Gdiplus::RectF(0,0,w-(arrow?20.f:0.f),h),&format,&white);
        if(arrow){
            g.TranslateTransform(w-15,h*.5f);
            g.RotateTransform(float(std::atan2(direction.y,direction.x)/rad));
            Gdiplus::Pen pen(Color(255,195,118),2.f);
            pen.SetLineCap(Gdiplus::LineCapRound,Gdiplus::LineCapRound,Gdiplus::DashCapRound);
            g.DrawLine(&pen,-6,0,6,0);g.DrawLine(&pen,6,0,1,-5);g.DrawLine(&pen,6,0,1,5);
        }
        g.Restore(save);
    }
};

// Only the internal sitting dog is rendered here. The desktop, text, user
// notes and keyboard never enter the bitmap. Occupied scan bands leave room
// for a disc below a raised tail and either side of the paws.
struct Seat {
    Image image;
    std::vector<Box> bands;
    V center;
    void update(const std::function<void(G&)>& render,double zoom){
        if(!render)return;
        const int density=zoom>.55?2:1,w=density*360,h=density*320;
        Image next(new Gdiplus::Bitmap(w,h,PixelFormat32bppPARGB));
        {
            G g(next.get());
            g.Clear(Color(0,0,0,0));g.ScaleTransform(float(density),float(density));
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
            render(g);
        }
        Gdiplus::Rect rect(0,0,w,h);Gdiplus::BitmapData map{};
        if(next->LockBits(&rect,Gdiplus::ImageLockModeRead,PixelFormat32bppPARGB,&map)!=Gdiplus::Ok)return;
        std::vector<Box> blocks;
        double mass=0;V sum;
        for(int y=0;y<h;y+=16){
            int l=w,r=-1;
            for(int j=y;j<min(y+16,h);j++){
                auto* row=static_cast<BYTE*>(map.Scan0)+map.Stride*j;
                for(int i=0;i<w;i++){
                    double alpha=row[4*i+3];if(alpha<16)continue;
                    sum=sum+V{i+.5,j+.5}*alpha;mass+=alpha;l=min(l,i);r=max(r,i);
                }
            }
            if(r>=l)blocks.push_back(Box{l/double(w),y/double(h),(r+1)/double(w),(y+16)/double(h)}.inset(-4./360,-5./320));
        }
        next->UnlockBits(&map);
        if(mass<1)return;
        center={sum.x/(mass*w),sum.y/(mass*h)};
        image=std::move(next);bands=std::move(blocks);
    }
    bool covers(const Stage& a,POINT p)const{
        if(!image||!a.pet.contains(vec(p)))return false;
        V where{(p.x-a.pet.x)/a.pet.w(),(p.y-a.pet.y)/a.pet.h()};
        for(auto b:bands)if(b.contains(where))return true;
        return false;
    }
    // Exchange intact drawings while shifting their centres of gravity. The
    // runner keeps its original size through both ends of the transition.
    bool transition(Pose& p,const Stage& a,double mixAmount,bool landing,Box& clip)const{
        if(!image||mixAmount<=0)return false;
        V here{a.pet.x+a.pet.w()*center.x,a.pet.y+a.pet.h()*center.y};
        const auto& f=a.sprites->frames[p.frame()];
        V actor=p.dog+(p.joint+(f.center-f.mouth).rotate(f.pitch(p)).facing(p.side)*a.art)*a.s;
        V center=mix(actor,here,landing?mixAmount*mixAmount:mixAmount);
        if(mixAmount>=.5){
            V shift=center-here;
            shift.x=limit(shift.x,min(0.,a.area.x-a.pet.x),max(0.,a.area.r-a.pet.r));
            shift.y=limit(shift.y,min(0.,a.area.y-a.pet.y),max(0.,a.area.b-a.pet.b));
            clip=Box::around(a.pet.mid()+shift,a.pet.w()*.5,a.pet.h()*.5);
            return true;
        }
        p.dog=p.dog+(center-actor);p.dog=a.fit(p);clip=a.bounds(p);
        return false;
    }
};

class Game {
    enum class Mode { Off,Parked,Held,Playing };
    Mode mode=Mode::Off;
    HWND owner=nullptr;
    Stage stage;
    Atlas atlas;
    Seat seat;
    bool returnedSeat=false,requestedBorder=true;
    Grip grip;
    Round round;
    Home home;
    Panel dog,plate;
    std::wstring notice;
    bool flipped=false,english=false,once=false,manualOnce=false;
    bool previewAir=false,dirty=false,deferLayout=false,recheckScreen=false;
    double lostAt=-1,suspendedAt=-1;
    double last=0,parkedAt=0,checkAt=0,consumeDoubleUntil=0;
    static bool same(Box a,Box b){return a.x==b.x&&a.y==b.y&&a.r==b.r&&a.b==b.b;}
    static bool tryAir(){
        // Independent from the main app's idle and notification random state.
        LARGE_INTEGER n{};QueryPerformanceCounter(&n);return n.QuadPart%100<42;
    }
    bool geometry(Box& area,Box& frame)const{
        if(!owner||!IsWindowVisible(owner)||IsIconic(owner))return false;
        MONITORINFO mi{};mi.cbSize=sizeof(mi);
        RECT r{};
        if(!GetWindowRect(owner,&r)||!GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&mi))return false;
        frame=Box::from(r);area=Box::from(mi.rcWork);return true;
    }
    bool fail(const wchar_t* zh,const wchar_t* en){stop();notice=english?en:zh;return false;}
    bool noSpace(){return fail(L"飞盘空间不足，请试试缩小桌宠。",L"Fetch needs more room. Try a smaller pet.");}
    bool noDock(){return fail(L"没有空位放飞盘，试试移动桌牌或鱼缸。",L"No room for the disc. Move a sign or tank.");}
    bool noLayer(){return fail(L"暂时无法显示飞盘。",L"Could not display the fetch animation.");}
    bool changed(){bool result=dirty;dirty=false;return result;}
    void finish(Mode next,double now){
        bool release=grabbing()&&GetCapture()==owner;
        mode=next;dirty=true;
        if(release)ReleaseCapture();
        dog.hide();plate.hide();
        parkedAt=now;checkAt=0;grip=Grip{};round=Round{};
    }
    bool occupied(POINT p)const{return seat.covers(stage,p)||(blocked&&blocked(p));}
    bool park(bool keep=false){return stage.park([&](POINT p){return occupied(p);},keep);}
    bool hold(double now){
        Grip forecast=grip;forecast.move(grip.point,now,stage);
        V center=stage.field.pin(grip.point),velocity=forecast.velocity(now);
        const bool manual=velocity.length()>.01;
        if(!manual&&!forecast.cancel){
            Round plan;
            if(plan.plan(stage,center,{},previewAir))velocity=plan.launchVelocity;
            if(velocity.length()<.01)velocity={Round::preferred(stage),0};
        }
        Hint hint;
        hint.place(stage,center,velocity,manual,forecast.cancel,english,[&](POINT p){return occupied(p);});
        auto region=Box::around(center,36*stage.s,22*stage.s);
        if(hint.label){region.add({hint.rect.x-2,hint.rect.y-2});region.add({hint.rect.r+2,hint.rect.b+2});}
        return plate.show(owner,region,stage.area,[&](G& g){
            hint.draw(g);
            g.TranslateTransform(float(center.x),float(center.y));
            g.ScaleTransform(float(stage.s),float(stage.s));disc(g,-.11,0);
        });
    }
    bool display(double elapsed,const Stage& a){
        Pose p=round.pose(elapsed,a);
        const float s=float(a.s);
        double weight=elapsed<.24?1-ease(elapsed/.24):ease(1+(elapsed-round.duration)/.30);
        bool landing=elapsed>.24;
        if(landing&&weight>0&&!returnedSeat){seat.update(seated,a.s);returnedSeat=true;}
        Box clip=a.bounds(p);
        bool seatedFrame=seat.transition(p,a,weight,landing,clip);
        if(!dog.show(owner,clip,a.area,[&](G& g){
            if(seatedFrame){blit(g,seat.image.get(),clip);return;}
            g.TranslateTransform(float(p.dog.x),float(p.dog.y));g.ScaleTransform(s,s);
            runner(g,atlas,a.art,p);
        },&plate))return false;
        if(p.held){plate.hide();return true;}
        Box rect=Box::around(p.plate,34*s,34*s);
        V trail[2];bool moving=elapsed>0&&elapsed<min(round.glide,round.catchTime);
        if(moving)for(int i=0;i<2;i++){
            trail[i]=round.sample(elapsed-(i?.08:.12))+V{0,i?-4.:4.}*s;
            rect.add(trail[i]);
        }
        return plate.show(owner,rect.inset(-3*s,-3*s),a.area,[&](G& g){
            if(moving)for(int i=0;i<2;i++){
                V q=trail[i];
                Gdiplus::Pen pen(Color(179,255,246,199),(i?2:3)*s);
                pen.SetStartCap(Gdiplus::LineCapRound);
                g.DrawLine(&pen,float(q.x),float(q.y),float(p.plate.x),float(p.plate.y));
            }
            g.TranslateTransform(float(p.plate.x),float(p.plate.y));
            g.ScaleTransform(s,s);disc(g,p.angle,p.spin,p.flash);
        });
    }
    bool launch(V center,V velocity,bool air,double now){
        if(!round.plan(stage,center,velocity,air)){
            bool left=Round::preferred(stage)<0;
            if(once&&!manualOnce)stop();else finish(Mode::Parked,now);
            notice=left?(english?L"Out of reach. Try throwing left.":L"这次够不到，朝左边空处再投一次。"):
                        (english?L"Out of reach. Try throwing right.":L"这次够不到，朝右边空处再投一次。");
            return false;
        }
        bool release=grabbing()&&GetCapture()==owner;
        if(!once||manualOnce)seat.update(seated,stage.s);
        home.reset(stage);returnedSeat=false;mode=Mode::Playing;dirty=true;last=now;
        if(release)ReleaseCapture();
        grip=Grip{};
        if(!display(0,stage))return noLayer();
        return true;
    }
public:
    std::function<bool(POINT)> blocked;
    std::function<void(G&)> seated;
    void refreshSeat(){if(mode==Mode::Parked)deferLayout=true;}
    // A keyboard swap does not move the dog. Keep the visible disc available
    // to a press queued before the next frame, then check the new footprint.
    void refreshKeyboard(){
        if(mode!=Mode::Parked||deferLayout)return;
        seat.update(seated,stage.s);
        checkAt=0;dirty=true;
    }
    void syncView(bool mirror,bool en,bool outline){
        if(!active())return;
        english=en;
        if(suspended())return;
        if(mirror!=flipped&&!grabbing()){
            flipped=mirror;returnedSeat=false;refreshSeat();dirty=true;
        }
        if(outline==requestedBorder)return;
        requestedBorder=outline;
        if(outline)for(auto& frame:atlas.frames)if(!frame.ensureBorder()){
            notice=en?L"Could not update the fetch outline.":L"暂时无法更新飞盘动作描边。";return;
        }
        atlas.showBorder=outline;returnedSeat=false;refreshSeat();dirty=true;
    }
    void displayChanged(){recheckScreen=running();}
    // Once a click-through exception ends, an existing chase may finish,
    // but its landing must not create a new clickable target over a document.
    bool resumePassThrough(){
        if(!active()||once)return false;
        if(running())once=true;
        else stop();
        return true;
    }
    bool active()const{return mode!=Mode::Off;}
    bool singleManualPending()const{return mode==Mode::Parked&&manualOnce;}
    bool grabbing()const{return mode==Mode::Held;}
    bool running()const{return mode==Mode::Playing;}
    bool animating()const{return grabbing()||running();}
    bool blocks(double now)const{return active()&&(animating()||now-parkedAt<12);}
    std::wstring takeNotice(){std::wstring text;text.swap(notice);return text;}
    bool start(HWND host,double now,int breed,bool mirror,bool en,bool automatic,bool singleManual,
               const JSON* pack=nullptr,bool outline=true){
        if(active())return false;
        owner=host;english=en;flipped=mirror;requestedBorder=outline;once=automatic||singleManual;manualOnce=singleManual;
        notice.clear();deferLayout=false;consumeDoubleUntil=0;lostAt=-1;recheckScreen=false;
        Box area,frame;
        if(!geometry(area,frame))return false;
        if(!atlas.load(breed,pack,outline))return fail(L"无法读取飞盘动作图。",L"Could not load the fetch artwork.");
        if(!stage.build(area,frame,flipped,atlas))return noSpace();
        seat.update(seated,stage.s);
        if(!park()&&(!automatic||singleManual))return noDock();
        parkedAt=now;checkAt=now+.32;dirty=true;mode=Mode::Parked;
        return !automatic||singleManual||launch(stage.dock,{},tryAir(),now);
    }
    // A screenshot prefix also selects text or switches input methods.
    // Hide both layers immediately, keep the same disc, and never replay a
    // half-complete mouse gesture when focus returns.
    bool suspended()const{return suspendedAt>=0;}
    void suspendForPrefix(double now){
        if(!active()||suspended())return;
        suspendedAt=now;
        putBack(now);
        dog.hide();plate.hide();dirty=true;
    }
    void resumeAfterPrefix(double now){
        if(!suspended())return;
        double gap=max(0.,now-suspendedAt);suspendedAt=-1;
        last+=gap;parkedAt+=gap;
        if(lostAt>=0)lostAt+=gap;
        checkAt=now;consumeDoubleUntil=0;
        displayChanged();dirty=true;
    }
    void stop(){
        suspendedAt=-1;
        finish(Mode::Off,0);
        dog.close();plate.close();
        stage=Stage{};seat=Seat{};atlas=Atlas{};owner=nullptr;deferLayout=false;
    }
    void putBack(double now){
        if(grabbing())finish(Mode::Parked,now);
    }
    bool hit(POINT screen)const{
        if(mode!=Mode::Parked||deferLayout||suspended())return false;
        V d=((vec(screen)-stage.dock)*(1/stage.s)).rotate(.11);
        return d.x*d.x/(30.5*30.5)+d.y*d.y/(15.5*15.5)<=1&&(!blocked||!blocked(screen));
    }
    void drawDock(G& g)const{
        if(mode!=Mode::Parked||suspended())return;
        auto save=g.Save();
        g.TranslateTransform(float((stage.dock.x-stage.pet.x)/stage.s),
                             float((stage.dock.y-stage.pet.y)*320/stage.pet.h()));
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        oval(g,Color(51,54,32,32),1,11,26,7);
        disc(g,-.11,.35);g.Restore(save);
    }
    bool input(UINT msg,WPARAM wp,LPARAM lp,double now){
        if(!active()||suspended())return false;
        if(msg==WM_CANCELMODE||msg==WM_CAPTURECHANGED){
            if(grabbing())putBack(now);
            return false;
        }
        if(msg==WM_KEYDOWN&&wp==VK_ESCAPE&&grabbing()){putBack(now);return true;}
        // A fast second click on a just-thrown disc belongs to the
        // throw. Do not let it enter edit mode and stop the round.
        if(msg==WM_LBUTTONDBLCLK&&running()&&now<consumeDoubleUntil)return true;
        bool down=msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK;
        if(!down&&(!grabbing()||(msg!=WM_MOUSEMOVE&&msg!=WM_LBUTTONUP)))return false;
        POINT screen{short(LOWORD(lp)),short(HIWORD(lp))};
        if(!ClientToScreen(owner,&screen))return false;
        if(down){
            if(mode!=Mode::Parked)return false;
            RECT frame{};
            if(GetWindowRect(owner,&frame)&&!same(stage.pet,Box::from(frame)))tick(now,false);
            if(!hit(screen))return false;
            SetCapture(owner);
            if(GetCapture()!=owner)return false;
            dirty=true;mode=Mode::Held;last=now;grip.begin(vec(screen),now);previewAir=tryAir();
            if(!hold(now))noLayer();
            return true;
        }
        if(GetCapture()!=owner||now-last>15||(msg==WM_MOUSEMOVE&&!(wp&MK_LBUTTON))){
            putBack(now);return true;
        }
        if(msg==WM_LBUTTONUP){
            // A display change can occur between the last tick and up.
            // Re-park in the new coordinates instead of throwing blindly.
            Box area,frame;
            if(!geometry(area,frame)||!same(frame,stage.pet)||!same(area,stage.area)){
                putBack(now);deferLayout=true;tick(now,false);return true;
            }
            consumeDoubleUntil=now+GetDoubleClickTime()*.001;
        }
        last=now;grip.move(vec(screen),now,stage);
        if(msg==WM_LBUTTONUP){
            if(grip.cancel)putBack(now);
            else launch(stage.field.pin(grip.point),grip.velocity(now),previewAir,now);
        }else if(!hold(now))noLayer();
        return true;
    }
    bool tick(double now,bool dragging){
        if(!active()||suspended())return changed();
        Box area,frame;
        if(!geometry(area,frame)){
            // Never delay a real hide. A monitor query during reconfiguration
            // can instead fail for a frame while the host is still visible.
            if(!owner||!IsWindowVisible(owner)||IsIconic(owner)){stop();return changed();}
            if(lostAt<0)lostAt=now;
            if(grabbing())putBack(now);
            if(now-lostAt>.4)fail(L"显示区域暂不可用，请重试。",L"Display unavailable. Please retry.");
            return changed();
        }
        if(lostAt>=0){
            if(running())last+=max(0.,now-lostAt);
            lostAt=-1;
        }
        const bool moved=!same(frame,stage.pet),different=!same(area,stage.area);
        bool keep=false;
        if(running()){
            if(recheckScreen){
                recheckScreen=false;
                const auto old=round.origin.area;
                MONITORINFO info{};info.cbSize=sizeof(info);
                auto origin=MonitorFromPoint(old.mid().point(),MONITOR_DEFAULTTONULL);
                // Moving between connected displays must never redirect a catch.
                if((!origin||!GetMonitorInfoW(origin,&info)||!same(old,Box::from(info.rcWork)))&&
                   !same(old,area)&&area.w()>=240&&area.h()>=200){
                    round.relocate(area);
                    home.reset(round.origin);
                }
            }
            const double elapsed=max(0.,now-last);
            // The moving desk is a destination. It never invalidates a live
            // flight, including a drag entirely between two render ticks.
            auto scene=home.follow(round,area,frame,flipped,elapsed);
            if(elapsed<round.duration){
                if(!display(elapsed,scene))noLayer();
                return changed();
            }
            if(once){stop();return changed();}
            stage=home.desk;keep=same(area,stage.area);
            finish(Mode::Parked,now);
        }
        if(grabbing()){
            if(dragging||moved||different){
                putBack(now);deferLayout=true;
            }else{
                if(now-last>15||GetCapture()!=owner)putBack(now);
                else if(!hold(now))noLayer();
                return changed();
            }
        }
        if(dragging){deferLayout=true;return changed();}
        if(moved||different||deferLayout||keep){
            deferLayout=false;dirty=true;
            if(!keep&&!stage.build(area,frame,flipped,atlas)){noSpace();return changed();}
            if(!keep)seat.update(seated,stage.s);
            if(!park(keep))noDock();
            checkAt=now+.32;
        }else if(now>=checkAt){
            checkAt=now+.32;
            auto prev=stage.dock;
            if(!park(true))noDock();
            else if((prev-stage.dock).length()>.01)dirty=true;
        }
        return changed();
    }
};
} // namespace dogfetch
