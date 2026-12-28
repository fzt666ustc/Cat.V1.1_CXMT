#pragma once
#include "CatRenderer.hpp"
#include "DeskRuntime.hpp"
#include "SettingsAppearance.hpp"
#include <functional>
#include <map>
#include <set>
#include <cstring>

// Independent calendar boards. Workday and holiday rules are shared with
// DeskCountdown. A skin is a read-only source, never a settings file.
namespace catdesk {
namespace calendar {
using G=Gdiplus::Graphics;
using Bitmap=Gdiplus::Bitmap;
using Image=std::shared_ptr<Bitmap>;
using Text=std::wstring;
using Kind=DeskCountdown;
constexpr Kind kinds[]={Kind::Bonus,Kind::Payday,Kind::Offwork,Kind::Holiday};
constexpr float rad=3.14159265359f/180;
inline int index(Kind k){for(int i=0;i<4;i++)if(kinds[i]==k)return i;return -1;}
inline Text title(Kind k,bool en){
    constexpr const wchar_t* names[]={L"年终奖",L"发薪日",L"下班",L"节假日",L"Year-end bonus",L"Payday",L"Off work",L"Holiday"};
    return names[index(k)+(en?4:0)];
}
inline Text digits(int n){return std::to_wstring(100+n).substr(1);}
struct Caption {Text head,value,line;};
// Share one civil date and wall minute across every line in the same menu.
struct Clock {
    sangou::greetings::CivilDay day;
    int localMinute;
    static Clock now(){
        SYSTEMTIME t{};GetLocalTime(&t);
        return {sangou::greetings::todayInChina(),t.wHour*60+t.wMinute};
    }
};
inline Caption caption(Kind k,int target,bool en,Clock clock=Clock::now()){
    using namespace sangou::greetings;
    Caption result{title(k,en),{},{}};
    if(k==Kind::Offwork){
        int left=std::max(0,target-clock.localMinute);
        Text minutes=left>=60?digits(left%60):std::to_wstring(left);
        Text h=left>=60?std::to_wstring(left/60):L"";
        Text hours=left>=60?h+(en?L"h ":L"时"):L"";
        result.value=left?hours+minutes+(en?L"m":L"分"):(en?L"Done!":L"到点啦");
        Text time=(left>=60?h+(en?L" h ":L" 时 "):Text{})+minutes+(en?L" min":L" 分");
        result.line=left?(en?time+L" until work ends":L"距离下班还有 "+time):(en?L"Time to clock out!":L"下班时间到啦");
        return result;
    }
    auto day=clock.day;
    auto holiday=breaks::next(day);
    int n=k==Kind::Bonus?daysUntilBonus(day):k==Kind::Payday?daysUntilPayday(day):holiday.days;
    const bool estimate=k==Kind::Holiday?holiday.estimate:
        detail::ordinal(day)+n<detail::ordinal({2026,1,1})||detail::ordinal(day)+n>=detail::ordinal({2028,1,1});
    Text prefix=estimate?(en?L"Est. ":L"预计"):L"";
    Text line=estimate?(en?L"Estimated · ":L"预计 · "):L"";
    result.value=n?std::to_wstring(n)+(en?L"d":L"天"):(en?L"Today":L"今天");
    Text event;
    if(k==Kind::Holiday){
        constexpr const wchar_t* names[]={L"元旦",L"春节",L"清明",L"五一",L"端午",L"中秋",L"国庆",L"双节",
            L"New Year",L"Lunar NY",L"Qingming",L"May Day",L"Dragon",L"Mid-Aut.",L"National",L"Oct break",
            L"New Year’s Day",L"Spring Festival",L"Qingming",L"Labor Day",L"Dragon Boat Festival",L"Mid-Autumn Festival",L"National Day",L"October holidays"};
        result.head=prefix+names[holiday.name+(en?8:0)];
        event=names[holiday.name+(en?16:0)];
        if(!n){result.value=en?L"On break":L"放假中";line+=event+(en?L" · On holiday":L" · 放假中");}
    }else{
        bool bonus=k==Kind::Bonus;
        result.head=prefix+(bonus?(en?L"Bonus":L"年终奖"):(en?L"Payday":L"发薪"));
        event=bonus?(en?L"the year-end bonus":L"年终奖"):(en?L"payday":L"发薪日");
        // The menu already draws a banknote. GDI may render supplementary
        // characters as two missing glyphs, even when measuring succeeds.
        if(!n)line+=bonus?bonusCaption(day,en):paydayCaption(day,en);
    }
    if(n)line+=en?std::to_wstring(n)+(n==1?L" day until ":L" days until ")+event:L"距离"+event+L"还有 "+std::to_wstring(n)+L" 天";
    result.line=std::move(line);
    return result;
}
struct Position {
    float x=0,y=0,z=.88f,angle=0;
    int state=0; // 0 inherit, 1 explicit, 2 automatic
    bool valid()const{return x>=-500&&x<=860&&y>=-500&&y<=820&&z>=.05f&&z<=4&&
                              angle>=-180&&angle<=180&&state>=0&&state<=2;}
    Box box()const{
        float s=std::abs(std::sin(angle*rad)),c=std::abs(std::cos(angle*rad));
        float w=z*(80*c+68*s),h=z*(68*c+80*s);
        return {x-w/2,y-h/2,w,h};
    }
    bool contains(Pos p)const{
        float s=std::sin(angle*rad),c=std::cos(angle*rad),dx=p.x-x,dy=p.y-y;
        return std::abs(dx*c+dy*s)<=40*z&&std::abs(dy*c-dx*s)<=34*z;
    }
    // Constrain the projected copy only. A turn can move a valid desk
    // coordinate outside the pet window; turning back restores the original.
    bool fit(){
        const auto b=box();
        if(b.x>=0&&b.y>=0&&b.x+b.w<=360&&b.y+b.h<=320)return false;
        if(b.w>360||b.h>320)z*=std::min(354.f/b.w,308.f/b.h);
        pin();return true;
    }
    void pin(){
        auto b=box();float w=std::min(180.f,b.w*.5f+3),h=std::min(160.f,b.h*.5f+6);
        x=std::clamp(x,w,360-w);y=std::clamp(y,h,320-h);
    }
};
struct Row {
    Kind kind=Kind::Off;
    int minutes=1050;
    Position original;
    std::vector<uint8_t> background;
};
inline bool board(const SkinDecoration& d){
    return d.countdown!=Kind::Off&&d.pixelWidth==160&&d.pixelHeight==136&&d.anchor==SkinAnchorPoint::Desk;
}
struct Data {
    int menu=3,desk=0,own=0;
    std::vector<Row> rows;
    std::map<uint64_t,std::array<Position,11>> edits;
    void seed(const SkinSpec* source=nullptr,int minutes=1050){
        rows.clear();edits.clear();desk=0;own=source!=nullptr;
        if(source)for(const auto& d:source->decorations)if(board(d)&&rows.size()<8){
            rows.push_back({d.countdown,d.offworkMinutes,{184+d.offsetX,226+d.offsetY,d.scale,d.rotation,1},d.png});
            desk|=1<<index(d.countdown);
        }
        for(auto k:kinds)if(!(desk&(1<<index(k))))rows.push_back({k,minutes,{},{}});
    }
    int main()const{for(size_t i=0;i<rows.size();i++)if(rows[i].kind==Kind::Offwork)return int(i);return 0;}
    Text label(int i,bool en)const{
        int n=0,idx=0;auto k=rows[i].kind;
        for(size_t j=0;j<rows.size();j++)if(rows[j].kind==k){++n;if(int(j)<=i)++idx;}
        Text name=title(k,en);
        if(n>1)name+=i==main()?(en?L" · Main":L" · 主牌"):L" "+std::to_wstring(idx);
        return name;
    }
    Position position(int i,uint64_t scope)const{
        auto it=edits.find(scope);
        if(it!=edits.end()&&it->second[i].state)return it->second[i];
        return scope&1?Position{}:rows[i].original;
    }
    bool selected(int i)const{return (desk&(1<<index(rows[i].kind)))!=0;}
    // One bounded binary record, including copied backgrounds. A short write
    // or future version cannot overwrite an older usable personal calendar.
    static Text file(){
        wchar_t base[MAX_PATH]={};
        if(FAILED(SHGetFolderPathW(nullptr,CSIDL_APPDATA,nullptr,0,base))||!*base)return {};
        return Text(base)+L"\\KuroCat\\CountdownV3.bin";
    }
    bool save()const{
        Text path=file();if(path.empty()||edits.size()>128)return false;
        Text dir=path.substr(0,path.find_last_of(L'\\'));
        if(!CreateDirectoryW(dir.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
        std::string bytes="CAT-CD03";
        auto put=[&](auto value){bytes.append(reinterpret_cast<const char*>(&value),sizeof(value));};
        put(menu);put(desk);put(own);put(int(rows.size()));put(int(edits.size()));
        for(auto& r:rows){
            put(int(r.kind));put(r.minutes);put(r.original);put(int(r.background.size()));
            if(!r.background.empty())bytes.append(reinterpret_cast<const char*>(r.background.data()),r.background.size());
        }
        for(auto& pair:edits){put(pair.first);put(pair.second);}
        Text temp=path+L"."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64());
        HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(h==INVALID_HANDLE_VALUE)return false;
        DWORD n=0;bool ok=WriteFile(h,bytes.data(),DWORD(bytes.size()),&n,nullptr)&&n==bytes.size()&&FlushFileBuffers(h);
        CloseHandle(h);
        if(ok&&MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING))return true;
        DeleteFileW(temp.c_str());return false;
    }
    bool read(){
        Text path=file();if(path.empty())return false;
        if(GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES){
            DWORD e=GetLastError();return e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND;
        }
        auto bytes=readLocal(path,9*1024*1024);
        if(bytes.compare(0,8,"CAT-CD03"))return false;
        size_t pos=8;
        auto get=[&](auto& value){
            if(pos+sizeof(value)>bytes.size())return false;
            std::memcpy(&value,bytes.data()+pos,sizeof(value));pos+=sizeof(value);return true;
        };
        int n=0,m=0,mask=0;
        if(!get(menu)||!get(desk)||!get(own)||!get(n)||!get(m)||n<4||n>11||m<0||m>128||
           menu<0||menu>15||desk<0||desk>15||own<0||own>3||(!(own&1)&&desk))return false;
        rows.clear();edits.clear();
        for(int i=0;i<n;i++){
            int kind=0,length=0,w=0,h=0;Row r;
            if(!get(kind)||kind<1||kind>4||!get(r.minutes)||r.minutes<0||r.minutes>1439||
               !get(r.original)||!r.original.valid()||!get(length)||length<0||length>1048576||pos+length>bytes.size())return false;
            r.kind=Kind(kind);mask|=1<<index(r.kind);
            r.background.assign(bytes.data()+pos,bytes.data()+pos+length);pos+=length;
            if(length&&(!skinjson::pngSize(r.background,w,h)||w!=160||h!=136))return false;
            rows.push_back(std::move(r));
        }
        for(int i=0;i<m;i++){
            uint64_t id=0;
            if(!get(id)||edits.count(id)||!get(edits[id]))return false;
            for(auto p:edits[id])if(!p.valid())return false;
        }
        return pos==bytes.size()&&mask==15;
    }
};
inline uint64_t screen(HWND hwnd){
    MONITORINFOEXW info{};info.cbSize=sizeof(info);
    GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&info);
    uint64_t key=14695981039346656037ULL;
    for(wchar_t c:info.szDevice)key=(key^c)*1099511628211ULL;
    for(LONG v:{info.rcWork.right-info.rcWork.left,info.rcWork.bottom-info.rcWork.top})key=(key^v)*1099511628211ULL;
    return key<<1;
}
struct View {
    uint64_t id=0;
    float zoom=1,co=1,si=0;
    bool mirror=false;size_t bodyBoxes=0;
    std::vector<Box> obstacles;
    Pos project(Pos p)const{
        float x=(mirror?180-p.x:p.x-180)*zoom,y=(p.y-160)*zoom;
        return {180+x*co-y*si,160+x*si+y*co};
    }
    Position project(Position p)const{
        auto q=project(Pos{p.x,p.y});p.x=q.x;p.y=q.y;p.z*=zoom;return p;
    }
    Position restore(Position p)const{
        float x=(p.x-180)/zoom,y=(p.y-160)/zoom;
        p.x=180+(mirror?-1:1)*(x*co+y*si);p.y=160+y*co-x*si;
        p.z=std::clamp(p.z/zoom,.05f,4.f);p.state=1;return p;
    }
    void add(Box b){
        auto c=project(Pos{b.x+b.w*.5f,b.y+b.h*.5f});
        float w=zoom*(std::abs(b.w*co)+std::abs(b.h*si)),h=zoom*(std::abs(b.h*co)+std::abs(b.w*si));
        obstacles.push_back({c.x-w*.5f,c.y-h*.5f,w,h});
    }
    void setup(uint64_t key,const CatSettings& s,bool dog,const SkinSpec& skin,const Runtime* runtime){
        id=key|dog;obstacles.clear();
        auto pose=s.formGeometry(dog);
        mirror=pose.mirror;co=std::cos(pose.angle*rad);si=std::sin(pose.angle*rad);zoom=1-.14f*std::abs(si);
        if(dog){
            if(runtime&&runtime->dogBody.count){
                for(int i=0;i<runtime->dogBody.count;i++)add(runtime->dogBody.list[i]);
            }else add({86,61,189,166});
            add({64,222,242,60});bodyBoxes=obstacles.size();
        }else{
            const auto& a=skin.shape;
            float head=std::max(58.f,49*a.headScale*a.cheekFullness+6),body=std::max(59.f,58*a.bodyWidth);
            float crown=124-a.headScale*(36+22*a.earSize),ears=std::min(head,a.headScale*(20+27*a.earSpacing));
            add({184-body,145,2*body,89});add({184-head,80,2*head,83});add({184-ears,crown,2*ears,89-crown});
            add({56,234,234,69});bodyBoxes=obstacles.size();
            for(auto& item:skin.decorations)if(item.anchor==SkinAnchorPoint::Desk&&!board(item)){
                Obstacles extra;extra.add(184+item.offsetX,226+item.offsetY,item.pixelWidth*.5f*item.scale,item.pixelHeight*.5f*item.scale,item.rotation);
                add(extra.list[0]);
            }
        }
        if(runtime)for(int i=0;i<runtime->layout.count;i++){
            auto& obj=runtime->layout.items[i];add(obj.p.box(0,obj.id));
        }
        if(sangou::greetings::currentDailyDeskOrnament()!=sangou::greetings::DailyDeskOrnament::None)
            add(dog?Box{278,93,60,54}:Box{266,186,60,54});
    }
    bool same(const View& v)const{
        if(id!=v.id||mirror!=v.mirror||co!=v.co||si!=v.si||obstacles.size()!=v.obstacles.size())return false;
        for(size_t i=0;i<obstacles.size();i++){
            auto a=obstacles[i],b=v.obstacles[i];if(a.x!=b.x||a.y!=b.y||a.w!=b.w||a.h!=b.h)return false;
        }
        return true;
    }
};
struct Layout {
    using Slots=std::array<Position,11>;
    Slots slots{};
    std::array<bool,11> conflict{},fitted{};
    static bool free(Box q,const std::vector<Box>& taken){
        if(q.x<0||q.y<0||q.x+q.w>360||q.y+q.h>320)return false;
        for(auto b:taken)if(b.overlaps(q))return false;
        return true;
    }
    void arrange(const Data& data,const View& view){
        slots={};conflict={};fitted={};int n=int(data.rows.size());
        std::vector<int> floating;
        auto locked=view.obstacles;
        for(int i=0;i<n;i++)if(data.selected(i)){
            auto p=data.position(i,view.id);
            if(p.state==1){
                slots[i]=view.project(p);
                fitted[i]=slots[i].fit();
                locked.push_back(slots[i].box());
            }
            else floating.push_back(i);
        }
        static constexpr Pos cat[]={{62,56},{298,56},{62,131},{298,131}};
        static constexpr Pos dog[]={{62,48},{309,55},{308,120},{62,285}};
        static constexpr Pos snug[]={{27,291},{332,264},{128,291},{77,291}};
        for(float size:{.88f,.78f,.70f,.62f,.55f}){
            auto occupied=locked;
            size_t i=0;
            for(;i<floating.size();i++){
                const auto* anchors=view.id&1?(size==.55f?snug:dog):cat;
                Pos point=anchors[i%4];point.x+=18*(i/4);point.y+=22*(i/4);
                Pos base=view.project(point);
                Position p{base.x,base.y,size*view.zoom,0,1};
                // Search exact obstacle edges (DeskV3 / NoteSlot.placeTray).
                // A five-pixel grid can miss a narrow shelf entirely.
                float dx=40*p.z+2.5f,dy=34*p.z+std::max(3.5f,68*p.z*.105f-1);
                float l=dx+1,r=360-l,t=dy+3,b=320-t;
                std::vector<float> xs{std::clamp(p.x,l,r),l,r},ys{std::clamp(p.y,t,b),t,b};
                for(auto q:occupied){
                    if(q.w<=0||q.h<=0)continue;
                    xs.push_back(q.x-dx-.1f);xs.push_back(q.x+q.w+dx+.1f);
                    ys.push_back(q.y-dy-.1f);ys.push_back(q.y+q.h+dy+.1f);
                }
                float best=1e8f;
                for(float x:xs)if(x>=l&&x<=r)for(float y:ys)if(y>=t&&y<=b){
                    float d=(x-base.x)*(x-base.x)+(y-base.y)*(y-base.y);
                    if(d<best&&free({x-dx,y-dy,2*dx,2*dy},occupied)){best=d;p.x=x;p.y=y;}
                }
                if(best==1e8f){
                    if(size>.55f)break;
                    p.pin();conflict[floating[i]]=true;
                }
                slots[floating[i]]=p;occupied.push_back(p.box());
            }
            if(i==floating.size())break;
        }
        for(int i=0;i<n;i++)if(slots[i].state){
            auto q=slots[i].box();conflict[i]=conflict[i]||!free(q,view.obstacles);
            for(int j=0;j<n;j++)if(i!=j&&slots[j].state&&q.overlaps(slots[j].box()))conflict[i]=true;
        }
    }
    int hit(Pos at)const{
        for(int i=int(slots.size())-1;i>=0;i--)if(slots[i].state&&slots[i].contains(at))return i;
        return -1;
    }
};

inline Image render(const Row& row,bool english){
    using namespace Gdiplus;
    int slot=index(row.kind);
    constexpr unsigned ink[]={0x973315,0x144087,0x563568,0x145749};
    constexpr unsigned band[]={0xb23b21,0x1e559e,0x774982,0x187363};
    constexpr unsigned edge[]={0xf6c378,0xb8dbff,0xdeb1de,0x99ceb9};
    Image picture(new Bitmap(480,408,PixelFormat32bppPARGB));G g(picture.get());
    g.Clear(Color(0,0,0,0));g.ScaleTransform(3,3);
    g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    SolidBrush paper(Color(255,255,255)),stripe(Scene::rgb(band[slot])),text(Scene::rgb(ink[slot])),tab(Scene::rgb(edge[slot]));
    Pen pen(&text,4);
    bool imported=false;
    if(!row.background.empty()){
        IStream* st=nullptr;
        if(SUCCEEDED(CreateStreamOnHGlobal(nullptr,TRUE,&st))){
            LARGE_INTEGER start{};ULONG n=0;
            if(SUCCEEDED(st->Write(row.background.data(),ULONG(row.background.size()),&n))&&n==row.background.size()&&
               SUCCEEDED(st->Seek(start,STREAM_SEEK_SET,nullptr))){
                Bitmap art(st);
                if(art.GetLastStatus()==Ok&&art.GetWidth()==160&&art.GetHeight()==136)
                    imported=g.DrawImage(&art,0,0,160,136)==Ok;
            }
            st->Release();
        }
    }
    if(!imported){
        auto rounded=[&](float x,float y,float w,float h,float r,Brush& fill,bool header=false){
            GraphicsPath p;
            p.AddArc(x,y,r,r,180,90);p.AddArc(x+w-r,y,r,r,270,90);
            p.AddArc(x+w-r,y+h-r,r,r,0,90);p.AddArc(x,y+h-r,r,r,90,90);p.CloseFigure();
            g.FillPath(&fill,&p);
            if(header){auto save=g.Save();g.SetClip(&p);g.FillRectangle(&stripe,4,11,152,45);g.Restore(save);}
            g.DrawPath(&pen,&p);
        };
        rounded(7,17,146,116,32,tab);rounded(6,13,148,113,28,paper,true);
        for(float x:{27.f,123.f})rounded(x,2,10,21,10,tab);
    }
    FontFamily yahei(paw::paper::speechFace()),plain(L"Microsoft YaHei");
    const auto* family=yahei.IsAvailable()?&yahei:plain.IsAvailable()?&plain:FontFamily::GenericSansSerif();
    bool en=english||!paw::paper::hasSpeechFace()||(!yahei.IsAvailable()&&!plain.IsAvailable());
    auto words=caption(row.kind,row.minutes,en);
    auto write=[&](const Text& str,Brush& paint,float cx,float cy,float size,float available){
        Font f(family,size,family->IsStyleAvailable(FontStyleBold)?FontStyleBold:FontStyleRegular,UnitPixel);
        StringFormat format(StringFormat::GenericTypographic());format.SetAlignment(StringAlignmentCenter);
        format.SetLineAlignment(StringAlignmentCenter);format.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsNoClip);
        RectF measured;g.MeasureString(str.c_str(),-1,&f,PointF(0,0),&format,&measured);
        auto saved=g.Save();g.TranslateTransform(cx,cy);
        g.ScaleTransform(std::min(1.f,available/std::max(measured.Width,1.f)),1.f);
        g.DrawString(str.c_str(),-1,&f,PointF(0,0),&format,&paint);g.Restore(saved);
    };
    if(imported){
        g.FillRectangle(&stripe,48,24,100,31);
        g.FillRectangle(&paper,12,58,136,60);
        write(words.head,paper,98,39,24,95);
    }else{
        if(row.kind==Kind::Offwork){
            Scene::dot(g,32,39,11,11,0xffda88);Scene::ring(g,32,39,11,11,2,0xffffff,1);
            pen.SetWidth(3);g.DrawLine(&pen,32,31,32,39);g.DrawLine(&pen,32,39,38,43);
        }else if(row.kind==Kind::Holiday){
            Scene::dot(g,31,39,9,9,0xffda88);Scene::dot(g,37,36,6,6,0xffffff);
        }else{
            Scene::dot(g,31,39,10,10,0xffda88);Scene::ring(g,31,39,7,7,2,0xf29a3f,1);
        }
        write(words.head,paper,96,39,24,99);
    }
    write(words.value,text,80,88,words.value.size()>4?37.f:45.f,130);
    return picture;
}
inline void paint(G& g,const Data& data,const Layout& layout,bool en,std::array<Image,11>& images){
    auto saved=g.Save();
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
    for(size_t i=0;i<data.rows.size();i++){
        auto p=layout.slots[i];if(!p.state)continue;
        if(!images[i])images[i]=render(data.rows[i],en);
        auto s=g.Save();g.TranslateTransform(p.x,p.y);g.RotateTransform(p.angle);
        Gdiplus::RectF dest(-40*p.z,-34*p.z,80*p.z,68*p.z);
        g.DrawImage(images[i].get(),dest);
        g.Restore(s);
    }
    g.Restore(saved);
}
} // namespace calendar

class UserCountdown {
    using Data=calendar::Data;
    using View=calendar::View;
    using Positions=calendar::Layout;
    using Position=calendar::Position;
    using Text=calendar::Text;
    using Kind=calendar::Kind;
    Data data;
    View view;
    Positions layout;
    std::array<calendar::Image,11> images{};
    std::set<uint64_t> folded;
    bool loaded=false,locked=false,dirty=false,visible=false,english=false;
    std::time_t minute=-1;
    std::unique_ptr<SkinSpec> masked;
    HWND host=nullptr;
    const Runtime* runtime=nullptr;
    int drag=-1;Pos origin;Position initial;
    void load(){
        if(loaded)return;
        loaded=true;data.seed();
        Data value;value.seed();
        if(value.read())data=std::move(value);else locked=true;
    }
    bool canvas(POINT screen,Pos& position)const{
        RECT r{};
        if(!GetWindowRect(host,&r)||r.right<=r.left||r.bottom<=r.top)return false;
        position={360.f*(screen.x-r.left)/(r.right-r.left),320.f*(screen.y-r.top)/(r.bottom-r.top)};
        return true;
    }
    int defaultTime(const SkinSpec* skin)const{
        if(skin)for(auto& d:skin->decorations)
            if(calendar::board(d)&&d.countdown==Kind::Offwork)return d.offworkMinutes;
        int minutes=noteMinutes?noteMinutes():1050;
        return minutes>=0&&minutes<1440?minutes:1050;
    }
    struct Editor;
public:
    std::function<void(Gdiplus::Graphics&,bool)> previewPet;
    std::function<int()> noteMinutes;
    std::function<void(int)> syncNotes;
    std::vector<Box> obstacles()const{
        std::vector<Box> result;
        if(visible)for(auto& p:layout.slots)if(p.state)result.push_back(p.box());
        return result;
    }
    int offwork()const{return loaded&&data.own?data.rows[data.main()].minutes:-1;}
    const SkinSpec& filtered(const SkinSpec& skin){
        load();
        if(!(data.own&1)||!std::any_of(skin.decorations.begin(),skin.decorations.end(),calendar::board))return skin;
        if(!masked||masked->id!=skin.id){
            masked=std::make_unique<SkinSpec>(skin);auto& items=masked->decorations;
            items.erase(std::remove_if(items.begin(),items.end(),calendar::board),items.end());
        }
        return *masked;
    }
    void appendStatus(HMENU menu,bool en,const std::array<UINT,4>& ids,const SkinSpec* cat=nullptr){
        load();
        auto now=calendar::Clock::now();
        int minutes=data.own?offwork():defaultTime(cat);
        for(int i=0;i<4;i++)if(data.menu&(1<<i)){
            auto line=calendar::caption(calendar::kinds[i],minutes,en,now).line;
            AppendMenuW(menu,MF_STRING|MF_GRAYED,ids[i],line.c_str());
        }
    }
    bool tick(HWND owner,const CatSettings& settings,const SkinSpec& skin,const Runtime& desk,bool allowed){
        load();runtime=&desk;host=owner;
        bool update=dirty;dirty=false;
        bool show=allowed&&data.desk;
        if(show){
            uint64_t key=calendar::screen(host);
            show=!folded.count(key|settings.dog);
            if(show){
                View next;next.setup(key,settings,settings.dog,skin,&desk);
                if(!visible||update||!view.same(next)){
                    if(drag>=0)cancel();
                    view=std::move(next);layout.arrange(data,view);update=true;
                }
                auto m=std::time(nullptr)/60;
                if(minute!=m||settings.isEnglish!=english){minute=m;english=settings.isEnglish;images={};update=true;}
            }
        }
        if(!show&&drag>=0)cancel();
        if(show!=visible){visible=show;update=true;}
        return update;
    }
    void draw(Gdiplus::Graphics& g){if(visible)calendar::paint(g,data,layout,english,images);}
    bool hit(POINT p)const{Pos point{};return visible&&canvas(p,point)&&layout.hit(point)>=0;}
    bool dragging()const{return drag>=0;}
    void cancel(){
        if(drag<0)return;
        layout.slots[drag]=initial;drag=-1;dirty=true;
        if(GetCapture()==host)ReleaseCapture();
    }
    void cleanup(){cancel();images={};masked.reset();}
    bool input(UINT msg,WPARAM wp,LPARAM lp,bool allow){
        if(!visible){cancel();return false;}
        if(!allow||msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||
           (msg==WM_KEYDOWN&&wp==VK_ESCAPE)){cancel();return false;}
        const bool down=msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK;
        if(drag>=0){
            // A late repeat, wheel or second button belongs to the same grab.
            if(msg!=WM_MOUSEMOVE&&msg!=WM_LBUTTONUP)return msg>=WM_MOUSEFIRST&&msg<=WM_MOUSELAST;
            if(GetCapture()!=host||(msg==WM_MOUSEMOVE&&!(wp&MK_LBUTTON))){cancel();return true;}
        }else if(!down)return false;
        POINT screen{short(LOWORD(lp)),short(HIWORD(lp))};
        Pos p{};
        if(!ClientToScreen(host,&screen)||!canvas(screen,p)){cancel();return true;}
        if(down){
            int idx=layout.hit(p);if(idx<0)return false;
            SetCapture(host);if(GetCapture()!=host)return false;
            drag=idx;initial=layout.slots[idx];origin=p;return true;
        }
        auto& now=layout.slots[drag];now=initial;
        now.x+=p.x-origin.x;now.y+=p.y-origin.y;now.pin();
        if(msg==WM_LBUTTONUP){
            int i=drag;drag=-1;
            if(GetCapture()==host)ReleaseCapture();
            if(std::hypot(now.x-initial.x,now.y-initial.y)<2)now=initial;
            else{
                const float wanted=data.position(i,view.id).z;
                auto& previous=data.edits[view.id][i];auto old=previous;
                previous=view.restore(now);
                if(layout.fitted[i])previous.z=wanted;
                if(!data.save()){
                    previous=old;now=initial;
                    MessageBoxW(host,english?L"Could not save the board position.":L"未能保存桌牌位置。",L"Cat",MB_ICONWARNING);
                }
            }
            dirty=true;
        }
        return true;
    }
    void settings(HWND owner,const CatSettings& settings,const SkinSpec& cat);
};
} // namespace catdesk

namespace catdesk {
// The editor works on a copy. Both the imported skin and a user's existing
// boards survive Cancel, a rejected replacement and a failed file commit.
struct UserCountdown::Editor {
    enum Id { Menu=101,Desk=111,Clocks=121,Clock,Sync,Adopt,Pet,Board,X,Y,Size,Angle,Auto,Fold,Cat,Dog,Status,Follow,Policy,Face=140,Rule=144,Foot=148 };
    UserCountdown& target;
    const CatSettings& settings;
    const SkinSpec& source;
    Data draft;
    std::set<uint64_t> hidden;
    View views[2];
    Positions preview[2];
    std::array<calendar::Image,11> tiles{};
    calendar::Image bodies[2];
    HWND dlg=nullptr;
    HFONT font=nullptr;
    int form=0,item=0,clockIndex=0,clockBase=0,dpi=96;
    bool busy=false,changed=false;
    // A hidden personal board is intentional only after an explicit adoption
    // or a previously saved personal selection. A transient checkbox is not.
    bool personal=false;
    Editor(UserCountdown& t,const CatSettings& s,const SkinSpec& cat,HWND owner):
        target(t),settings(s),source(cat),draft(t.data),hidden(t.folded),form(s.dog){
        personal=(draft.own&1)!=0;
        if(!draft.own)draft.rows[draft.main()].minutes=target.defaultTime(&source);
        for(int k=0;k<2;k++)views[k].setup(calendar::screen(t.host?t.host:owner),s,k,cat,t.runtime);
    }
    const wchar_t* tr(const wchar_t* zh,const wchar_t* en)const{return settings.isEnglish?en:zh;}
    int px(int n)const{return MulDiv(n,dpi,96);}
    HWND get(int id)const{return GetDlgItem(dlg,id);}
    HWND add(const wchar_t* cls,int id,const wchar_t* caption,int x,int y,int w,int h,DWORD style=0){
        HWND child=CreateWindowExW(0,cls,caption,WS_CHILD|WS_VISIBLE|style,px(x),px(y),px(x+w)-px(x),px(y+h)-px(y),
                                  dlg,HMENU(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
        SendMessageW(child,WM_SETFONT,WPARAM(font),TRUE);return child;
    }
    void check(int id,bool flag){CheckDlgButton(dlg,id,flag?BST_CHECKED:BST_UNCHECKED);}
    bool checked(int id)const{return IsDlgButtonChecked(dlg,id)==BST_CHECKED;}
    void set(int id,const Text& text){SetDlgItemTextW(dlg,id,text.c_str());}
    void choose(int id,int n){SendDlgItemMessageW(dlg,id,CB_SETCURSEL,n,0);}
    int selected(int id)const{return int(SendDlgItemMessageW(dlg,id,CB_GETCURSEL,0,0));}
    void option(int id,const Text& text){SendDlgItemMessageW(dlg,id,CB_ADDSTRING,0,LPARAM(text.c_str()));}
    int rowFor(int kind)const{
        for(size_t i=0;i<draft.rows.size();i++)
            if(calendar::index(draft.rows[i].kind)==kind)return int(i);
        return 0;
    }
    void refreshClock(){
        tiles={};
        auto clock=calendar::Clock::now();
        for(int i=0;i<4;i++){
            auto& row=draft.rows[rowFor(i)];
            auto c=calendar::caption(row.kind,row.minutes,settings.isEnglish,clock);
            bool estimate=c.head.find(tr(L"预计",L"Est. "))==0;
            set(Rule+i,i==2?tr(L"当地时间 · 每天",L"Local · Daily"):
                estimate?tr(L"北京时间 · 推算",L"Beijing · Est."):tr(L"北京时间",L"Beijing time"));
            set(Face+i,c.line);
            InvalidateRect(get(Face+i),nullptr,FALSE);
        }
        for(int i=0;i<2;i++)InvalidateRect(get(Cat+i),nullptr,FALSE);
    }
    void update(bool fields=true){
        busy=true;
        for(int k=0;k<2;k++){preview[k].arrange(draft,views[k]);InvalidateRect(get(Cat+k),nullptr,FALSE);}
        bool active=draft.selected(item),folded=hidden.count(views[form].id)>0;
        auto p=preview[form].slots[item];
        const bool fitted=active&&preview[form].fitted[item];
        p.z=fitted?draft.position(item,views[form].id).z:p.z/views[form].zoom;
        if(fields){
            int values[]={int(std::lround(p.x)),int(std::lround(p.y)),int(std::lround(p.z*100)),int(std::lround(p.angle))};
            for(int i=0;i<4;i++){
                set(X+i,active?std::to_wstring(values[i]):L"");EnableWindow(get(X+i),active);
            }
        }
        bool own=personal||draft.desk;
        EnableWindow(get(Follow),own||draft.own);
        set(Policy,own?tr(L"使用个人牌，换肤时保留。",L"Personal boards stay when switching skins."):
            tr(L"跟随猫皮肤换牌，狗不显示皮肤牌。",L"Boards follow the cat skin. None on dogs."));
        EnableWindow(get(Auto),active);EnableWindow(get(Fold),draft.desk!=0);
        set(Fold,folded?tr(L"重新显示全部桌牌",L"Show all boards"):tr(L"临时收起全部桌牌",L"Hide all temporarily"));
        auto clash=[](const Positions& p){return std::any_of(p.conflict.begin(),p.conflict.end(),[](bool x){return x;});};
        Text pets=clash(preview[0])?tr(L"猫",L"Cat"):L"";
        if(clash(preview[1]))pets+=(pets.empty()?Text{}:L" / ")+tr(L"狗",L"Dog");
        set(Status,folded?tr(L"此形态的牌已收起，重启后恢复。",L"Hidden for this pet until the next restart."):
            !active?tr(L"请先勾选要编辑的桌面摆牌。",L"Select a board to show on the desk."):
            fitted?tr(L"桌牌已移回可见范围，保留原大小设置。橙框提示重叠。",L"Board fitted to view. Size kept. Orange marks overlap."):
            !pets.empty()?pets+tr(L" · 橙色虚线表示重叠，可移动或恢复自动。",L" · Orange shows overlap. Move or reset."):
            tr(L"蓝色实线标出当前选中的桌牌。",L"Solid outline marks the selected board."));
        RECT boardFields{px(430),px(326),px(815),px(415)};
        InvalidateRect(dlg,&boardFields,TRUE);
        busy=false;
    }
    void refresh(){
        busy=true;
        for(int i=0;i<4;i++){check(Menu+i,draft.menu&(1<<i));check(Desk+i,draft.desk&(1<<i));}
        for(int id:{Clocks,Board})SendDlgItemMessageW(dlg,id,CB_RESETCONTENT,0,0);
        item=0;bool first=true;
        for(int i=0;i<int(draft.rows.size());i++){
            Text name=draft.label(i,settings.isEnglish);option(Board,name);
            if(first&&draft.selected(i)){item=i;first=false;}
            if(draft.rows[i].kind==Kind::Offwork){
                LRESULT n=SendDlgItemMessageW(dlg,Clocks,CB_GETCOUNT,0,0);
                option(Clocks,name);SendDlgItemMessageW(dlg,Clocks,CB_SETITEMDATA,n,i);
            }
        }
        choose(Clocks,0);choose(Board,item);choose(Pet,form);
        clockIndex=draft.main();displayTime();refreshClock();update();
    }
    void syncCaption(){
        int mainTime=draft.rows[draft.main()].minutes;
        const auto time=calendar::digits(mainTime/60)+L":"+calendar::digits(mainTime%60);
        set(Sync,settings.isEnglish ? L"New notes use the main time ("+time+L")"
            : L"新便签的「下班前」使用主牌时间 "+time);
        EnableWindow(get(Sync),bool(target.syncNotes));
    }
    void displayTime(){
        clockBase=draft.rows[clockIndex].minutes;
        set(Clock,calendar::digits(clockBase/60)+L":"+calendar::digits(clockBase%60));
        syncCaption();
    }
    Text fieldText(int id)const{
        wchar_t buf[64]={};GetDlgItemTextW(dlg,id,buf,64);
        Text text(buf);
        for(auto& c:text){
            if(c>=L'０'&&c<=L'９')c=L'0'+(c-L'０');
            else if(c==L'：')c=L':';
            else if(c==L'－'||c==L'−')c=L'-';
            else if(c==L'＋')c=L'+';
            else if(c==L'　'||c==L'\t'||c==0xa0)c=L' ';
        }
        auto first=text.find_first_not_of(L' ');
        return first==Text::npos?Text{}:text.substr(first,text.find_last_not_of(L' ')-first+1);
    }
    bool readTime(bool previewOnly=false){
        const auto text=fieldText(Clock);
        int n=int(text.size());
        auto digit=[](wchar_t c){return c>=L'0'&&c<=L'9';};
        if((n==4||n==5)&&text[n-3]==L':'&&digit(text[n-1])&&digit(text[n-2])&&digit(text[n-4])&&(n==4||digit(text[0]))){
            int h=(n==4?0:10*(text[0]-L'0'))+text[n-4]-L'0',m=10*(text[n-2]-L'0')+text[n-1]-L'0';
            if(h<24&&m<60){
                if(draft.rows[clockIndex].minutes!=h*60+m){
                    draft.rows[clockIndex].minutes=h*60+m;refreshClock();syncCaption();
                }
                if(!previewOnly&&clockBase!=h*60+m){
                    changed=true;draft.own|=2;clockBase=h*60+m;
                }
                return true;
            }
        }
        if(previewOnly)return false;
        MessageBoxW(dlg,tr(L"请输入 00:00 到 23:59 之间的时间。",L"Enter a time from 00:00 to 23:59."),L"Cat",MB_ICONINFORMATION);
        SetFocus(get(Clock));return false;
    }
    bool values(int (&v)[4],bool warn){
        const int low[]={0,0,5,-180},high[]={360,320,400,180};
        for(int i=0;i<4;++i){
            const auto text=fieldText(X+i);
            const bool negative=!text.empty()&&text[0]==L'-';
            size_t pos=negative||(!text.empty()&&text[0]==L'+')?1:0;
            bool ok=pos<text.size();int number=0;
            for(;ok&&pos<text.size();++pos){
                const wchar_t c=text[pos];
                if(c<L'0'||c>L'9'||number>400)ok=false;
                else number=10*number+(c-L'0');
            }
            v[i]=negative?-number:number;
            if(ok&&v[i]>=low[i]&&v[i]<=high[i])continue;
            if(warn){
                Text msg=tr(L"请输入此范围内的整数  ",L"Enter a whole number in this range  ");
                msg+=std::to_wstring(low[i])+L" – "+std::to_wstring(high[i]);
                MessageBoxW(dlg,msg.c_str(),L"Cat",MB_ICONINFORMATION);
                SetFocus(get(X+i));SendMessageW(get(X+i),EM_SETSEL,0,-1);
            }
            return false;
        }
        return true;
    }
    bool adjust(){
        if(!draft.selected(item))return true;
        int v[4];if(!values(v,false))return false;
        // X and Y are screen-facing preview coordinates even on a rotated
        // pet. Scale and tilt remain independent of the pet transformation.
        auto p=views[form].restore({float(v[0]),float(v[1]),v[2]*.01f*views[form].zoom,float(v[3]),1});
        draft.edits[views[form].id][item]=p;
        changed=true;update(false);return true;
    }
    using Theme=settings_appearance::Colors;
    using Control=settings_appearance::Control;
    Theme theme{};
    HFONT heading=nullptr,hint=nullptr;

    ~Editor(){if(heading)DeleteObject(heading);if(hint)DeleteObject(hint);}
    void colors(){
        bool dark=settings_appearance::darkTheme();
        theme=settings_appearance::colors(dark);
        settings_appearance::titleBar(dlg,dark);
    }
    float scale()const{return dpi/96.f;}
    static bool editField(int id){return id==Clock||(id>=X&&id<=Angle);}
    static bool toggle(int id){return id==Sync||(id>=Menu&&id<Menu+4)||(id>=Desk&&id<Desk+4);}
    // Keep the actual Win32 controls for keyboard navigation, checked
    // state, selection, screen readers and text input. Only paint the skin.
    static LRESULT CALLBACK control(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR key,DWORD_PTR ref){
        auto& e=*reinterpret_cast<Editor*>(ref);
        int id=GetDlgCtrlID(h);
        if(m==WM_NCDESTROY){
            RemovePropW(h,L"CatCtrlHover");RemoveWindowSubclass(h,control,key);
            return DefSubclassProc(h,m,w,l);
        }
        if(m==WM_MOUSEMOVE&&!GetPropW(h,L"CatCtrlHover")){
            TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,h,0};
            if(TrackMouseEvent(&track))SetPropW(h,L"CatCtrlHover",HANDLE(1));
            InvalidateRect(h,nullptr,FALSE);
        }else if(m==WM_MOUSELEAVE){RemovePropW(h,L"CatCtrlHover");InvalidateRect(h,nullptr,FALSE);}
        if(!editField(id)){
            if(m==WM_ERASEBKGND)return TRUE;
            if(m==WM_PAINT||m==WM_PRINTCLIENT){
                PAINTSTRUCT paint{};
                auto dc=m==WM_PAINT?BeginPaint(h,&paint):reinterpret_cast<HDC>(w);
                if(dc)e.paintControl(h,dc,id);
                if(m==WM_PAINT)EndPaint(h,&paint);
                return 0;
            }
        }
        auto r=DefSubclassProc(h,m,w,l);
        if(!IsWindow(h))return r;
        switch(m){
        case WM_KILLFOCUS:case WM_SETFOCUS:case WM_ENABLE:
        case WM_KEYUP:case WM_KEYDOWN:case WM_CAPTURECHANGED:
        case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_SETTEXT:
            InvalidateRect(h,nullptr,FALSE);
            if(editField(id)){
                RECT box{};GetWindowRect(h,&box);MapWindowPoints(nullptr,e.dlg,(POINT*)&box,2);
                InflateRect(&box,e.px(8),e.px(7));InvalidateRect(e.dlg,&box,TRUE);
            }break;
        case BM_SETCHECK:case BM_SETSTATE:case CB_SETCURSEL:case CB_SHOWDROPDOWN:
            InvalidateRect(h,nullptr,FALSE);break;
        }
        return r;
    }
    void paintControl(HWND h,HDC dc,int id){
        using namespace settings_appearance;
        if(toggle(id)||id==Clocks||id==Pet||id==Board){
            drawControl(h,dc,theme,scale(),toggle(id)?Control::Switch:Control::Combo);
            return;
        }
        RECT r{};GetClientRect(h,&r);
        const bool primary=id==IDOK,enabled=IsWindowEnabled(h),focus=GetFocus()==h;
        const bool hover=enabled&&isControlHovered(h);
        const bool down=(SendMessageW(h,BM_GETSTATE,0,0)&BST_PUSHED)!=0;
        fill(dc,r,(primary||id==IDCANCEL)?theme.canvas:theme.card);
        auto bg=primary?(down||hover?theme.accentHover:theme.accent):
            !enabled?theme.card:down?theme.pressed:hover?theme.hover:theme.field;
        {
            Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            rounded(g,1,1,r.right-2.f,r.bottom-2.f,8*scale(),bg,
                    focus||hover||primary?theme.accent:theme.border,focus?2.f:1.f);
            if(primary&&focus)rounded(g,4,4,r.right-8.f,r.bottom-8.f,5*scale(),bg,theme.accentText);
        }
        wchar_t label[128]{};GetWindowTextW(h,label,128);
        drawText(dc,primary?heading:font,label,r,!enabled?theme.muted:primary?theme.accentText:theme.text,DT_CENTER);
    }
    void backdrop(HDC dc){
        using namespace settings_appearance;
        RECT r{};GetClientRect(dlg,&r);fill(dc,r,theme.canvas);
        Gdiplus::Graphics g(dc);g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        auto box=[&](int x,int y,int w,int h){
            rounded(g,px(x)+.5f,px(y)+.5f,px(w)-1.f,px(h)-1.f,12*scale(),theme.card,theme.border);
        };
        box(18,16,390,240);box(18,268,390,124);box(18,404,390,103);
        box(420,16,402,255);box(420,283,402,224);
        Gdiplus::Pen line(gdip(theme.border),1.f);
        for(int y:{54,102,150,198,318})g.DrawLine(&line,px(34),px(y),px(392),px(y));
        for(int id:{Clock,X,Y,Size,Angle}){
            if(!get(id))continue;
            RECT q{};GetWindowRect(get(id),&q);MapWindowPoints(nullptr,dlg,(POINT*)&q,2);
            InflateRect(&q,px(6),px(5));bool selected=GetFocus()==get(id);
            rounded(g,float(q.left),float(q.top),float(q.right-q.left),float(q.bottom-q.top),7*scale(),
                IsWindowEnabled(get(id))?theme.field:theme.card,selected?theme.accent:theme.border,selected?1.6f:1.f);
        }
    }
    INT_PTR brush(HDC dc,HWND child,UINT){
        int id=GetDlgCtrlID(child);
        auto f=HFONT(SendMessageW(child,WM_GETFONT,0,0));
        bool field=editField(id);
        COLORREF bg=field&&IsWindowEnabled(child)?theme.field:theme.card;
        if(id==Foot)bg=theme.canvas;
        COLORREF fg=f==hint||!IsWindowEnabled(child)?theme.muted:theme.text;
        SetTextColor(dc,fg);SetBkColor(dc,bg);SetDCBrushColor(dc,bg);
        return INT_PTR(GetStockObject(DC_BRUSH));
    }
    void init(){
        busy=true;
        SetWindowTextW(dlg,tr(L"倒计时",L"Countdowns"));
        SetWindowLongPtrW(dlg,GWL_STYLE,GetWindowLongPtrW(dlg,GWL_STYLE)|WS_CLIPCHILDREN);
        HDC dc=GetDC(dlg);dpi=GetDeviceCaps(dc,LOGPIXELSX);ReleaseDC(dlg,dc);
        MONITORINFO info{};info.cbSize=sizeof(info);
        if(!GetMonitorInfoW(MonitorFromWindow(target.host?target.host:dlg,MONITOR_DEFAULTTONEAREST),&info))
            SystemParametersInfoW(SPI_GETWORKAREA,0,&info.rcWork,0);
        auto r=info.rcWork;
        RECT border{};
        AdjustWindowRectEx(&border,DWORD(GetWindowLongPtrW(dlg,GWL_STYLE)),FALSE,DWORD(GetWindowLongPtrW(dlg,GWL_EXSTYLE)));
        int fw=border.right-border.left,fh=border.bottom-border.top;
        dpi=std::max(48,std::min({dpi,int((r.right-r.left-fw-16)*96/840),int((r.bottom-r.top-fh-16)*96/566)}));
        int w=px(840)+fw,h=px(566)+fh;
        SetWindowPos(dlg,nullptr,(r.left+r.right-w)/2,(r.top+r.bottom-h)/2,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
        colors();
        auto make=[&](int n,LONG weight){
            return CreateFontW(-px(n),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                         CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,tr(paw::paper::cjkFace(),L"Segoe UI"));
        };
        font=make(14,FW_NORMAL);heading=make(15,FW_SEMIBOLD);hint=make(12,FW_NORMAL);
        auto text=[&](const wchar_t* t,int x,int y,int w,HFONT f,int id=-1,DWORD align=SS_LEFT,int height=22){
            HWND h=add(L"STATIC",id,t,x,y,w,height,SS_NOPREFIX|SS_CENTERIMAGE|align);
            SendMessageW(h,WM_SETFONT,WPARAM(f),TRUE);
        };
        auto style=[&](HWND h){SetWindowSubclass(h,control,1,DWORD_PTR(this));};
        auto button=[&](int id,const wchar_t* s,int x,int y,int w,DWORD flags=BS_PUSHBUTTON){
            style(add(L"BUTTON",id,s,x,y,w,32,WS_TABSTOP|flags));
        };
        auto combo=[&](int id,int x,int y,int w){
            HWND h=add(L"COMBOBOX",id,L"",x,y,w,238,WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL);
            SendMessageW(h,CB_SETITEMHEIGHT,WPARAM(-1),px(25));style(h);
        };
        auto edit=[&](int id,int x,int y,int w){
            style(add(L"EDIT",id,L"",x+6,y+5,w-12,20,WS_TABSTOP|ES_CENTER|ES_AUTOHSCROLL));
            SendDlgItemMessageW(dlg,id,EM_SETLIMITTEXT,48,0);
        };
        text(tr(L"倒计时项目",L"Countdowns"),34,24,167,heading);
        text(tr(L"菜单显示",L"In menu"),214,24,86,hint,-1,SS_CENTER);
        text(tr(L"桌面摆牌",L"On desk"),302,24,86,hint,-1,SS_CENTER);
        for(int i=0;i<4;i++){
            auto name=calendar::title(calendar::kinds[i],settings.isEnglish);
            int y=60+i*48;
            add(L"STATIC",Face+i,L"",34,y,42,36,SS_OWNERDRAW);
            text(name.c_str(),88,y-1,126,font,-1,SS_LEFT,19);
            text(L"",88,y+18,126,hint,Rule+i,SS_LEFT,18);
            for(int col=0;col<2;col++)button((col?Desk:Menu)+i,(name+(col?tr(L" · 桌面摆牌",L" on desk"):tr(L" · 菜单显示",L" in menu"))).c_str(),
                    234+88*col,y+2,46,BS_AUTOCHECKBOX);
        }
        text(tr(L"下班时间",L"Work ends"),34,282,98,heading);combo(Clocks,138,278,158);edit(Clock,308,278,84);
        button(Sync,L"",34,324,358,BS_AUTOCHECKBOX);
        text(tr(L"已有提醒不改期。下班按当地时间，其他按北京时间。",L"Local work time. Existing reminders stay unchanged."),34,359,358,hint);
        text(L"",34,416,358,font,Policy);
        button(Adopt,tr(L"采用猫皮肤的牌…",L"Use cat skin boards…"),34,454,172);
        EnableWindow(get(Adopt),std::any_of(source.decorations.begin(),source.decorations.end(),calendar::board));
        button(Follow,tr(L"恢复跟随猫皮肤换牌",L"Follow the cat skin again"),218,454,174);
        text(tr(L"摆放预览 · 当前屏幕",L"Layout on this monitor"),436,31,215,heading);
        combo(Pet,660,26,146);option(Pet,tr(L"猫",L"Cat"));option(Pet,tr(L"狗",L"Dog"));
        for(int i=0;i<2;i++){
            int x=441+i*190;
            add(L"STATIC",Cat+i,L"",x,67,170,151,SS_OWNERDRAW|SS_NOTIFY);
            text(i?tr(L"狗",L"Dog"):tr(L"猫",L"Cat"),x,230,170,font,-1,SS_CENTER);
        }
        text(tr(L"编辑桌牌",L"Board"),436,299,92,heading);combo(Board,539,294,267);
        for(int i=0;i<4;i++){
            const wchar_t* names[]={tr(L"水平",L"Horizontal"),tr(L"垂直",L"Vertical"),tr(L"大小 %",L"Size %"),tr(L"角度 °",L"Angle °")};
            int x=436+i%2*192,y=336+i/2*40;
            text(names[i],x,y+3,90,font);edit(X+i,x+90,y,88);
        }
        button(Auto,tr(L"恢复自动摆放",L"Reset board"),436,418,178);
        button(Fold,L"",628,418,178);
        auto hintBox=add(L"STATIC",Status,L"",436,462,370,35,SS_NOPREFIX);
        SendMessageW(hintBox,WM_SETFONT,WPARAM(hint),TRUE);
        text(tr(L"保存后可直接在桌面拖动桌牌。",L"Save to drag boards directly on the desktop."),24,531,552,hint,Foot);
        button(IDCANCEL,tr(L"取消",L"Cancel"),611,525,100);
        button(IDOK,tr(L"保存",L"Save"),722,525,100,BS_DEFPUSHBUTTON);
        refresh();SetTimer(dlg,1,15000,nullptr);
    }
    void draw(int k,HDC dc,RECT r){
        Gdiplus::Graphics g(dc);
        g.Clear(settings_appearance::gdip(theme.card));
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        float w=float(r.right-r.left),h=float(r.bottom-r.top);
        settings_appearance::rounded(g,1,1,w-2,h-2,10*scale(),theme.field);
        g.TranslateTransform(px(6),px(6));g.ScaleTransform((w-2*px(6))/360.f,(h-2*px(6))/320.f);
        Gdiplus::SolidBrush shade(settings_appearance::gdip(theme.border));
        const auto& view=views[k];
        for(size_t i=target.previewPet?view.bodyBoxes:0;i<view.obstacles.size();i++){
            auto b=view.obstacles[i];g.FillRectangle(&shade,b.x,b.y,b.w,b.h);
        }
        calendar::paint(g,draft,preview[k],settings.isEnglish,tiles);
        if(target.previewPet){
            // Freeze each preview once. Editing a coordinate must not
            // repeatedly decode a custom skin or sample live keyboard state.
            if(!bodies[k]){
                bodies[k]=std::make_shared<Gdiplus::Bitmap>(720,640,PixelFormat32bppPARGB);
                Gdiplus::Graphics layer(bodies[k].get());
                layer.Clear(Gdiplus::Color(0,0,0,0));layer.ScaleTransform(2,2);
                target.previewPet(layer,k!=0);
            }
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
            g.DrawImage(bodies[k].get(),0,0,360,320);
        }
        for(size_t i=0;i<draft.rows.size();i++){
            const auto& p=preview[k].slots[i];bool conflict=preview[k].conflict[i];
            if(!p.state||(!conflict&&int(i)!=item))continue;
            auto b=p.box();
            Gdiplus::Pen mark(Scene::rgb(conflict?0xe77718:0x2878be),2.5f);
            if(conflict)mark.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawRectangle(&mark,b.x-2,b.y-2,b.w+4,b.h+4);
        }
        g.ResetTransform();
        settings_appearance::rounded(g,1,1,w-2,h-2,10*scale(),theme.field,k==form?theme.accent:theme.border,k==form?1.8f*scale():1.f,false);
    }
    void command(int id,int notification){
        if(busy)return;
        if((id==Cat||id==Dog)&&notification==STN_CLICKED){
            if(form!=id-Cat){choose(Pet,id-Cat);command(Pet,CBN_SELCHANGE);}
            return;
        }
        if(id==Clock&&notification==EN_CHANGE){readTime(true);return;}
        if(id==Clock&&notification==EN_KILLFOCUS){
            if(readTime(true)){
                auto minutes=draft.rows[clockIndex].minutes;
                set(Clock,calendar::digits(minutes/60)+L":"+calendar::digits(minutes%60));
            }
            return;
        }
        if(id==IDCANCEL){EndDialog(dlg,IDCANCEL);return;}
        if(id==IDOK){
            if(!readTime())return;
            int v[4];if(draft.selected(item)&&!values(v,true))return;
            // Only commit the final selection. A check/uncheck round trip
            // must not suppress a skin on next launch or after a skin change.
            if(personal||draft.desk)draft.own|=1;
            else draft.own&=~1;
            if((changed||draft.desk!=target.data.desk||draft.menu!=target.data.menu)&&(target.locked||!draft.save())){
                MessageBoxW(dlg,tr(L"无法保存，已保留原来的倒计时。",L"Could not save. Previous boards were kept."),L"Cat",MB_ICONWARNING);return;
            }
            target.folded=hidden;target.data=std::move(draft);target.dirty=true;
            target.images={};target.masked.reset();
            if(target.syncNotes&&checked(Sync))target.syncNotes(target.data.rows[target.data.main()].minutes);
            EndDialog(dlg,IDOK);return;
        }
        if(id>=Menu&&id<Menu+4){draft.menu^=1<<(id-Menu);return;}
        const bool switchBoard=id>=Desk&&id<Desk+4;
        if(draft.selected(item)&&(switchBoard||(notification==CBN_SELCHANGE&&(id==Board||id==Clocks||id==Pet)))){
            int v[4];
            if(!values(v,true)){
                if(switchBoard)check(id,(draft.desk&(1<<(id-Desk)))!=0);
                else if(id==Pet||id==Board)choose(id,id==Pet?form:item);
                else for(int j=0;j<int(SendDlgItemMessageW(dlg,id,CB_GETCOUNT,0,0));++j)
                    if(SendDlgItemMessageW(dlg,id,CB_GETITEMDATA,j,0)==clockIndex)choose(id,j);
                return;
            }
        }
        if(switchBoard){
            draft.desk^=1<<(id-Desk);
            if(checked(id))for(int i=0;i<int(draft.rows.size());i++)if(calendar::index(draft.rows[i].kind)==id-Desk){item=i;choose(Board,i);break;}
            update();return;
        }
        if(id>=X&&id<=Angle&&notification==EN_CHANGE){adjust();return;}
        if(id==Follow){
            // Keep dormant copies and edits. Returning to the skin does not
            // rewrite it, discard the menu choices or sync a pending clock.
            personal=false;draft.desk=0;draft.own=0;
            draft.rows[draft.main()].minutes=target.defaultTime(&source);
            check(Sync,false);hidden.clear();tiles={};changed=true;refresh();return;
        }
        if(id==Adopt){
            if(!readTime())return;
            Data fromSkin;fromSkin.seed(&source,draft.rows[draft.main()].minutes);fromSkin.menu=draft.menu;
            Text msg=tr(L"用猫皮肤的桌牌替换自己的桌牌和摆放位置？",L"Replace your boards and positions with the cat skin boards?");
            for(int i=0;i<int(fromSkin.rows.size());i++)if(fromSkin.selected(i)){
                msg+=L"\n"+fromSkin.label(i,settings.isEnglish);auto& row=fromSkin.rows[i];
                if(row.kind==Kind::Offwork)msg+=L" "+calendar::digits(row.minutes/60)+L":"+calendar::digits(row.minutes%60);
            }
            if(MessageBoxW(dlg,msg.c_str(),tr(L"采用猫皮肤的牌",L"Use skin boards"),MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
            personal=true;draft=std::move(fromSkin);check(Sync,false);hidden.clear();tiles={};changed=true;refresh();return;
        }
        if(id==Fold){
            auto key=views[form].id;if(!hidden.erase(key))hidden.insert(key);
            update(false);return;
        }else if(id==Auto){
            draft.edits[views[form].id][item]=Position{0,0,.88f,0,2};changed=true;
        }else if(notification==CBN_SELCHANGE&&selected(id)>=0){
            if(id==Clocks){
                if(!readTime()){
                    for(int j=0;j<int(SendDlgItemMessageW(dlg,id,CB_GETCOUNT,0,0));j++)
                        if(SendDlgItemMessageW(dlg,id,CB_GETITEMDATA,j,0)==clockIndex)choose(id,j);
                    return;
                }
                clockIndex=int(SendDlgItemMessageW(dlg,id,CB_GETITEMDATA,selected(id),0));displayTime();
            }else if(id==Board)item=selected(id);
            else if(id==Pet)form=selected(id);
            else return;
        }else return;
        update();
    }
    static INT_PTR CALLBACK proc(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
        auto* self=reinterpret_cast<Editor*>(GetWindowLongPtrW(hwnd,DWLP_USER));
        if(msg==WM_INITDIALOG){
            self=reinterpret_cast<Editor*>(l);
            SetWindowLongPtrW(hwnd,DWLP_USER,l);self->dlg=hwnd;self->init();return TRUE;
        }
        if(!self)return FALSE;
        if(msg==WM_ERASEBKGND){self->backdrop(HDC(w));return TRUE;}
        if(msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX||msg==WM_CTLCOLORBTN)
            return self->brush(HDC(w),HWND(l),msg);
        if(msg==WM_SETTINGCHANGE||msg==WM_THEMECHANGED||msg==WM_SYSCOLORCHANGE){
            self->colors();RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);return TRUE;
        }
        if(l&&msg==WM_COMMAND&&(LOWORD(w)==Clocks||LOWORD(w)==Board||LOWORD(w)==Pet))
            InvalidateRect(HWND(l),nullptr,FALSE);
        if(msg==WM_TIMER&&w==1){self->refreshClock();return TRUE;}
        if(msg==WM_DRAWITEM&&w>=Face&&w<Face+4){
            auto* d=reinterpret_cast<DRAWITEMSTRUCT*>(l);
            int i=self->rowFor(int(w)-Face);
            auto& image=self->tiles[i];
            if(!image)image=calendar::render(self->draft.rows[i],self->settings.isEnglish);
            Gdiplus::Graphics g(d->hDC);
            g.Clear(settings_appearance::gdip(self->theme.card));
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
            g.DrawImage(image.get(),0,0,int(d->rcItem.right),int(d->rcItem.bottom));return TRUE;
        }
        if(msg==WM_COMMAND){self->command(LOWORD(w),HIWORD(w));return TRUE;}
        if(msg==WM_DRAWITEM&&(w==Cat||w==Dog)){
            auto* d=reinterpret_cast<DRAWITEMSTRUCT*>(l);self->draw(int(w)-Cat,d->hDC,d->rcItem);return TRUE;
        }
        if(msg==WM_CLOSE){EndDialog(hwnd,IDCANCEL);return TRUE;}
        return FALSE;
    }
};
inline void UserCountdown::settings(HWND owner,const CatSettings& settings,const SkinSpec& cat){
    load();cancel();
    Editor editor(*this,settings,cat,owner);
    struct alignas(DWORD) Template {DLGTEMPLATE form;WORD menu,cls,title;} spec{};
    spec.form.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;
    spec.form.cx=380;spec.form.cy=240;
    auto result=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&spec.form,owner,Editor::proc,LPARAM(&editor));
    if(editor.font)DeleteObject(editor.font);
    if(result==-1)MessageBoxW(owner,settings.isEnglish?L"Could not open countdowns.":L"无法打开倒计时设置。",L"Cat",MB_ICONWARNING);
}
} // namespace catdesk
