#pragma once
#include "DeskGraphics.hpp"
#include "DeskTransfer.hpp"
#include "SangouGreetings.hpp"
#include "../../shared/SkinSpec.hpp"
#include <shlobj.h>
#include <ctime>

namespace catdesk {
constexpr wchar_t key[]=L"Software\\Cat.V1_CXMT";
struct Record {
  uint32_t version=0x314b5344,hash=0;
  Book book{};
  static constexpr DWORD core=offsetof(Book,preferred);
  static constexpr DWORD bytes=sizeof(uint32_t)*2+core;
  uint32_t checksum(size_t length=core)const{
    uint32_t h=2166136261u;
    const auto* raw=reinterpret_cast<const uint8_t*>(&book);
    for(size_t j=0;j<length;j++)h=(h^raw[j])*16777619u;
    return h;
  }
  bool valid()const{return version==0x314b5344&&hash==checksum()&&book.valid();}
  // Preserve the original DeskV1 core for older builds. Version 1 stores
  // fitted size hints. Version 2 also carries exact shelf coordinates when
  // an enlarged bowl or tighter layout needs the new bounds. A missing or
  // stale companion must not cost anyone their plants, fish or progress.
  struct Sizes {uint32_t source,combined;std::array<uint8_t,Count> values;uint8_t version=1;};
  struct Positions {Sizes sizes;std::array<Place,Count> actual;};
  static LSTATUS read(const wchar_t* slot,Record& r){
    DWORD sz=bytes;
    r.book.preferred.fill(0);
    auto status=RegGetValueW(HKEY_CURRENT_USER,key,slot,RRF_RT_REG_BINARY,nullptr,&r,&sz);
    if(status!=ERROR_SUCCESS)return status;
    if(sz!=bytes||r.version!=0x314b5344||r.hash!=r.checksum()||!r.book.valid(true))return ERROR_INVALID_DATA;
    Positions hint{};sz=sizeof(hint);
    const auto label=std::wstring(slot)+L"Sizes";
    if(RegGetValueW(HKEY_CURRENT_USER,key,label.c_str(),RRF_RT_REG_BINARY,nullptr,&hint,&sz)==ERROR_SUCCESS
        &&hint.sizes.source==r.hash){
      const bool coords=sz==sizeof(hint)&&hint.sizes.version==2;
      if(coords||(sz==sizeof(Sizes)&&hint.sizes.version==1)){
        Record trial=r;trial.book.preferred=hint.sizes.values;
        if(coords)for(int k=0;k<Count;k++)trial.book.data[k].place=hint.actual[k];
        if(trial.checksum(core+Count)==hint.sizes.combined&&trial.book.valid()){
          trial.hash=trial.checksum();r=trial;
        }
      }
    }
    // Legacy ledges were one unit shallower. Refit that edge on load only.
    if(!r.book.valid()){
      if(!r.book.fitSizes()||!r.book.valid())return ERROR_INVALID_DATA;
      r.hash=r.checksum();
    }
    return ERROR_SUCCESS;
  }
  bool save(const wchar_t* slot){
    hash=checksum();
    if(!valid())return false;
    Record coreRecord=*this;
    const bool extended=!book.valid(true);
    Positions hint{{hash,checksum(core+Count),book.preferred},{}};
    if(extended){
      // Only the backwards-compatible projection uses these compact slots.
      // On 11401+ the companion restores each actual position and size.
      constexpr Place fallback[]={{82,199,1},{285,199,1},{82,66,.72f}};
      int n=0;
      for(int k=0;k<Count;k++){
        auto& p=coreRecord.book.data[k];
        hint.actual[k]=p.place;
        p.place=p.on?fallback[n++]:p.place.bound();
      }
      if(!coreRecord.book.valid(true))return false;
      hint.sizes.source=coreRecord.hash=coreRecord.checksum();
      hint.sizes.version=2;
    }
    const auto label=std::wstring(slot)+L"Sizes";
    Positions prior{};DWORD sz=sizeof(prior);
    const auto status=RegGetValueW(HKEY_CURRENT_USER,key,label.c_str(),RRF_RT_REG_BINARY,nullptr,&prior,&sz);
    if(status!=ERROR_SUCCESS&&status!=ERROR_FILE_NOT_FOUND)return false;
    const bool had=status==ERROR_SUCCESS;
    const bool update=extended||book.hasPreferences()||(had&&prior.sizes.source==hash);
    if(update&&RegSetKeyValueW(HKEY_CURRENT_USER,key,label.c_str(),REG_BINARY,&hint,extended?sizeof(hint):sizeof(Sizes))!=ERROR_SUCCESS)return false;
    if(RegSetKeyValueW(HKEY_CURRENT_USER,key,slot,REG_BINARY,&coreRecord,bytes)==ERROR_SUCCESS)return true;
    if(update&&had)RegSetKeyValueW(HKEY_CURRENT_USER,key,label.c_str(),REG_BINARY,&prior,sz);
    return false;
  }
};
static_assert(offsetof(Record,book)==sizeof(uint32_t)*2,"DeskV1 record prefix");
struct Calendar {
  int day=0;
  std::int64_t stamp=0;
  bool dark=false,payday=false;
  static Calendar current(){
    SYSTEMTIME t{};GetLocalTime(&t);
    using namespace sangou::greetings;
    CivilDay date{t.wYear,t.wMonth,t.wDay};
    return {int(detail::ordinal(date)-detail::ordinal({1970,1,1})),std::time(nullptr),t.wHour<6||t.wHour>=18,
            daysUntilPayday(date)==0};
  }
};

// A browser opened by this process can deliver a user-requested download to
// this one random file name only. Never enumerate a folder, register a URL
// protocol, access the clipboard, listen on a port or delete a user's file.
struct Delivery {
  std::string code;
  std::wstring folder,path;
  double until=0,check=0;
  // The file we await is not necessarily the last one applied. A manual
  // retry is allowed after an incomplete save or an obstructed placement.
  int next=1,retries=0,applied=0,scan=0;
  static std::string randomId(){
    GUID id{};if(FAILED(CoCreateGuid(&id)))return {};
    std::string out;out.reserve(32);
    const auto* bytes=reinterpret_cast<const uint8_t*>(&id);
    constexpr char hex[]="0123456789abcdef";
    for(size_t i=0;i<sizeof(id);i++){out+=hex[bytes[i]>>4];out+=hex[bytes[i]&15];}
    return out;
  }
  void expect(int i){
    next=i;retries=scan=0;
    path=folder.empty()?std::wstring():folder+L"\\CatDesk-"+std::wstring(code.begin(),code.end())+L"-"+std::to_wstring(next)+L".catdesk";
  }
  void start(double now){
    code=randomId();folder.clear();path.clear();next=1;applied=0;
    if(code.empty())return;
    PWSTR location=nullptr;
    if(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Downloads,KF_FLAG_DONT_VERIFY,nullptr,&location))&&location){
      // Only use a normal, fixed, local Downloads folder. Network redirects
      // and alternate save locations use explicit drop / Import instead.
      std::wstring dir=location;
      if(dir.size()>=3&&dir[1]==':'&&dir[2]=='\\'&&GetDriveTypeW(dir.substr(0,3).c_str())==DRIVE_FIXED){
        bool safe=true;
        for(size_t at=3;at<dir.size();){
          auto j=dir.find(L'\\',at);DWORD flags=GetFileAttributesW(dir.substr(0,j).c_str());
          if(flags==INVALID_FILE_ATTRIBUTES||!(flags&FILE_ATTRIBUTE_DIRECTORY)||
             flags&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE)){safe=false;break;}
          if(j==std::wstring::npos)break;
          at=j+1;
        }
        if(safe)folder=dir;
      }
    }
    CoTaskMemFree(location);
    until=now+3600;check=now;expect(1);
  }
  bool ready(double now){
    if(path.empty()||now<check)return false;
    if(now>=until||next>9999){path.clear();return false;}
    check=now+.9;
    // The user can cancel Save or choose a different location. Check only
    // exact, nonce-bound names, never enumerate the Downloads directory.
    // Newer files contain cumulative edits. Prefer the latest finished
    // change so rapid place/store operations don't replay an older state.
    // Rotate a second small window to recover from cancelled Save dialogs.
    auto present=[&](int i){
      auto candidate=i==next?path:folder+L"\\CatDesk-"+std::wstring(code.begin(),code.end())+L"-"+std::to_wstring(i)+L".catdesk";
      auto a=GetFileAttributesW(candidate.c_str());
      return a!=INVALID_FILE_ATTRIBUTES&&!(a&(FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
    };
    int ahead=next+6+scan;
    scan=(scan+3)%60;
    for(int i=std::min(9999,ahead+2);i>=ahead;--i)
      if(present(i)){expect(i);return true;}
    for(int i=std::min(9999,next+5);i>=next;--i)
      if(present(i)){if(i!=next)expect(i);return true;}
    return false;
  }
};

struct Runtime : Scene {
  Delivery delivery{};
  Obstacles obstacles{};
  Reach reach{};
  bool hasCard=false;
  std::time_t cardMinute=-1;
  std::string skin;
  // A user can alternate between several workshop tabs and manual drops.
  // Remember only successful edits in this process. No paths or content.
  struct Applied {std::string code;int seq=0;};
  std::array<Applied,16> recent{};
  void remember(const Transaction& t){
    size_t i=0;
    while(i+1<recent.size()&&!recent[i].code.empty()&&recent[i].code!=t.session)++i;
    for(;i>0;--i)recent[i]=std::move(recent[i-1]);
    recent[0]={t.session,t.seq};
  }
  int today=0;
  bool reducedMotion=false;
  bool ready=false,locked=false,pending=false,redraw=false,needsLayout=true;
  double lastStep=-1,lastSave=0,fraction=0,lastMotion=-1,lastTrim=0;
  int drag=-1,parked=-1;
  uint8_t savedPreference=0;
  Pos start{};
  Place saved{},visible{};
  bool shifted=false;

  void readMotion(){
    BOOL active=TRUE;
    const bool reduced=SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&active,0)&&!active;
    // WM_SETTINGCHANGE is also sent for unrelated changes. Never restart a
    // running clock on every notification from a remote session.
    if(reduced==reducedMotion)return;
    reducedMotion=reduced;
    redraw=true;
  }
  void load(){
    if(ready)return;
    ready=true;readMotion();
    Record r;
    auto result=Record::read(L"DeskV1",r);
    if(result==ERROR_SUCCESS)book=r.book;
    else if(result!=ERROR_FILE_NOT_FOUND&&result!=ERROR_PATH_NOT_FOUND){
      // Do not overwrite damaged data or a newer format.
      if(Record::read(L"DeskV1Previous",r)==ERROR_SUCCESS)book=r.book;
      locked=true;
    }
    if(!locked)book.visibleItemsOnly();
  }
  bool persist(const Book& b){
    if(locked||!b.valid())return false;
    Record old,r;
    if(Record::read(L"DeskV1",old)==ERROR_SUCCESS)old.save(L"DeskV1Previous");
    r.book=b;
    if(!r.save(L"DeskV1"))return false;
    pending=false;return true;
  }
  void flush(){if(pending)persist(book);}
  void pause(){director.pause();lastStep=lastMotion=-1;fraction=0;flush();}
  void stop(){pause();plates.trim(true);}
  void arrange(){
    layout=book.layout(obstacles,reach);
    moving=false;
    for(int j=0;j<layout.count;j++)moving|=!plant(layout.items[j].id);
    if(!moving)lastMotion=-1;
    needsLayout=false;redraw=true;
  }
  void useSkin(const SkinSpec& cat){
    if(!needsLayout&&skin==cat.id)return;
    if(drag>=0)finishDrag(false);
    // Re-evaluate sizes on the first skin and on every skin replacement.
    // Never do this during a drag: it could move the object under the pointer.
    if(!locked&&book.hasPreferences()&&book.rested()<0)book.fitSizes();
    skin=cat.id;director.pause();obstacles={};
    const auto& a=cat.shape;
    reach={a.armSpacing,a.bodyWidth,a.armLength,a.armRootY,a.headScale};
    hasCard=false;
    for(const auto& d:cat.decorations)hasCard|=d.countdown!=DeskCountdown::Off;
    for(const auto& d:cat.decorations)if(d.anchor==SkinAnchorPoint::Desk)
      obstacles.add(184+d.offsetX,226+d.offsetY,d.pixelWidth*.5f*d.scale,d.pixelHeight*.5f*d.scale,d.rotation);
    arrange();
  }
  void step(double now,const SkinSpec& cat,bool animate){
    load();useSkin(cat);
    if(hasCard){
      const auto minute=std::time(nullptr)/60;
      if(cardMinute!=minute){cardMinute=minute;redraw=true;}
    }
    if(!book.any())return;
    if(now-lastTrim>=15){plates.trim();lastTrim=now;}
    // Virtual desktops can disable Windows UI effects without reporting
    // a remote session. Limit ambient motion to 10 Hz there, keeping fish,
    // drinks and the cat's tracking gaze on the same visible-time clock.
    if(!animate||!moving){
      lastMotion=-1;
    }else if(lastMotion<0||now<lastMotion){
      lastMotion=now;
      redraw=true;
    }else{
      const double elapsed=now-lastMotion;
      if(elapsed>0&&(!reducedMotion||elapsed>=.1-1e-6)){
        // Slow visible frames still advance. Never replay a long stall.
        time+=std::min(elapsed,.5);
        lastMotion=now;
        redraw=true;
      }
    }
    double dt=now-lastStep;
    if(lastStep>=0&&dt>=0&&dt<1)return;
    if(lastStep<0)dt=0;
    lastStep=now;
    auto cal=Calendar::current();today=cal.day;
    if(night!=cal.dark||gold!=cal.payday){night=cal.dark;gold=cal.payday;redraw=true;}
    if(locked||drag>=0)return;
    // Also expire a one-day cup after sleep or a hidden session. Never credit
    // elapsed wall time during a suspended renderer.
    if(book.begin(cal.day)){
      director.pause();fraction=0;pending=true;arrange();flush();return;
    }
    if(!book.enabled||book.day!=cal.day||dt<=0||dt>6)return;
    fraction+=dt;int n=int(fraction);fraction-=n;
    bool milestone=false;
    for(int k=0;k<Count;k++){
      auto& it=book.data[k];
      if(!it.kept)continue;
      int stage=it.stage;bool full=it.fishAge(k)==180;
      if(it.spend(k,n)){
        pending=true;
        if(stage!=it.stage||full!=(it.fishAge(k)==180)){redraw=true;milestone=true;}
      }
    }
    if(pending&&(milestone||now-lastSave>=180)){lastSave=now;flush();}
  }
  void stroke(){
    if(locked||!book.any())return;
    auto c=Calendar::current();
    if(book.pet(c.stamp,c.day)){pending=true;redraw=true;flush();}
  }
  std::wstring open(double now,int focus){
    load();auto c=Calendar::current();
    if(book.any()&&!locked&&book.begin(c.day)){pending=true;arrange();flush();}
    delivery.start(now);
    std::string hash=snapshot(book,layout,delivery.path.empty()?std::string(32,'0'):delivery.code,focus,locked,c.dark,c.payday,obstacles);
    return std::wstring(hash.begin(),hash.end());
  }
  Result receive(const std::wstring& path,bool automatic){
    load();
    if(locked)return Result::Locked;
    auto input=readLocal(path,1024,automatic);Transaction t;
    if(!t.parse(input))return Result::Invalid;
    const bool current=t.session==delivery.code;
    if(automatic&&(!current||t.seq!=delivery.next))return Result::Invalid;
    if(current&&t.seq<=delivery.applied)return Result::Old;
    for(const auto& edit:recent)
      if(edit.code==t.session&&t.seq<=edit.seq)return Result::Old;
    Book proposal=book;
    auto result=t.apply(proposal,Calendar::current().day,obstacles,reach);
    if(result!=Result::Applied)return result;
    proposal.visibleItemsOnly();
    if(!persist(proposal))return Result::Storage;
    if(current){delivery.applied=t.seq;delivery.expect(std::max(delivery.next,t.seq+1));}
    remember(t);
    director.pause();drag=-1;
    lastStep=-1;fraction=0;
    book=proposal;arrange();return Result::Applied;
  }
  Result poll(double now){
    if(drag>=0||!delivery.ready(now))return Result::Old;
    auto r=receive(delivery.path,true);
    if(r!=Result::Applied){
      // A browser may still be finishing the destination file. Issues like
      // a full desk or an incomplete save must not disconnect the next edit.
      // Keep the same slot until the final bytes arrive or a newer
      // save supersedes it. Announce a persistent failure just once.
      if(r==Result::Invalid)return ++delivery.retries==12?r:Result::Old;
      delivery.expect(delivery.next+1);
    }
    return r;
  }
  bool grab(int k,Pos at){
    int j=layout.index(k);
    if(j<0||locked)return false;
    saved=book.data[k].place;savedPreference=book.preferred[k];
    visible=layout.items[j].p;parked=book.rested();
    start=at;drag=k;shifted=false;director.pause();redraw=true;
    return true;
  }
  void move(Pos at){
    if(drag<0)return;
    float dx=at.x-start.x,dy=at.y-start.y;
    if(!shifted&&std::hypot(dx,dy)<=3)return;
    shifted=true;
    Place p=Place{visible.x+dx,visible.y+dy,visible.scale}.bound(drag);
    if(book.move(drag,p,layout,obstacles,reach))arrange();
  }
  bool finishDrag(bool commit){
    if(drag<0)return true;
    bool ok=true;
    if(shifted&&(!commit||!(ok=persist(book)))){
      book.data[drag].place=saved;book.preferred[drag]=savedPreference;
      if(parked>=0)book.data[parked].on=1;
    }
    drag=parked=-1;shifted=false;arrange();
    return ok;
  }
};
} // namespace catdesk
