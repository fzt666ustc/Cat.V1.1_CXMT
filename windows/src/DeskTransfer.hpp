#pragma once
#include "DeskBook.hpp"

// Local, strictly declarative .catdesk changes. Never put these in a shared
// .kurocat. Accept no paths, executable text, timestamps of interactions,
// growth counters, or binary art from the browser.
namespace catdesk {
enum class Result { Applied, Invalid, Old, NoRoom, Locked, Storage };
struct Transaction {
  struct Edit {
    int id=0,on=0,glaze=0,scale=0,oneDay=0,reset=0;
  };
  std::string session;
  int seq=0,day=0,show=0,care=0,n=0;
  Edit edits[Count]{};
  bool parse(std::string_view s){
    if(s.size()>1024||s.size()<48||s.substr(0,9)!="CATDESK1|")return false;
    s.remove_prefix(9);
    for(char c:s.substr(0,32))if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
    if(s[32]!='|')return false;
    session=std::string(s.substr(0,32));s.remove_prefix(33);
    auto take=[&](int& v,int hi,char sep){
      int x=0,used=0;
      while(!s.empty()&&s.front()>='0'&&s.front()<='9'){
        if(++used>7)return false;
        x=x*10+s.front()-'0';s.remove_prefix(1);
      }
      if(s.empty()||s.front()!=sep||!used||x>hi)return false;
      s.remove_prefix(1);v=x;return true;
    };
    if(!take(seq,9999,'|')||seq<1||!take(day,4000000,'|')||!day||
       !take(show,2,'|')||!take(care,2,'|')||!take(n,Count,'|'))return false;
    int seen=0;
    for(int j=0;j<n;j++){
      auto& e=edits[j];
      if(!take(e.id,Count-1,',')||(seen&(1<<e.id))||!take(e.on,1,',')||!take(e.glaze,4,',')||
         !take(e.scale,maxPercent(e.id),',')||e.scale<72||!take(e.oneDay,cup(e.id)?1:0,',')||!take(e.reset,1,'|'))return false;
      seen|=1<<e.id;
    }
    return s=="END" && (n||show!=2||care!=2);
  }
  Result apply(Book& original,int today,const Obstacles& props,Reach shape={})const{
    Book b=original;
    b.begin(today);
    if(show!=2)b.enabled=show;
    if(care!=2)b.care=care;
    b.begin(today);
    // Older workspaces can have three hand-dependent items. Only settle
    // the third on a user layout change; do not migrate the saved state
    // just because the app was opened or care was toggled.
    if(n){
      int resting=b.rested();
      if(resting>=0)b.data[resting].on=0;
      Place reserved{};
      int replaced=0,added=0;
      for(int j=0;j<n;j++){
        const auto& e=edits[j];int k=e.id;
        if(b.data[k].on&&!e.on&&nearby(k)){reserved=b.data[k].place;++replaced;}
        if(!b.data[k].on&&e.on&&nearby(k))++added;
        b.data[k].on=0;
      }
      bool placing=false,removed=false;
      for(int j=0;j<n;j++){
        const auto& e=edits[j];int k=e.id;
        auto& p=b.data[k];
        const bool fresh=!p.kept;
        if(fresh){p={};p.kept=1;p.points=plant(k)?4:0;}
        p.glaze=e.glaze;
        p.today=e.oneDay?std::min(day,today):0;
        p.on=e.on&&(!e.oneDay||day==today);
        removed|=original.data[k].on&&!p.on;
        if(fresh){
          bool left=false;
          for(const auto& old:b.data)if(&old!=&p&&old.on&&old.place.side()<0)left=true;
          p.place={left?(plant(k)?285.f:warm(k)?296.f:303.f):82.f,199,1};
        }else if(e.reset){
          p.place={p.place.side()<0?82.f:286.f,199,1};
        }
        const auto& before=original.data[k];
        if(added==1&&replaced==1&&nearby(k)&&p.on&&(!before.on||k==resting))p.place=reserved;
        if(fresh||e.reset||original.percent(k)!=e.scale||!before.on||k==resting){
          b.preferred[k]=0;
          p.place.scale=e.scale/100.f;p.place=p.place.bound(k);
          placing|=p.on!=0;
        }
      }
      int count=0;
      for(auto& p:b.data)count+=p.on;
      if(count>Capacity||b.rested()>=0)return Result::NoRoom;
      if(placing||(removed&&b.hasPreferences())){
        // Refit only the unconstrained layout. Skin-specific obstacles
        // remain temporary; hiding another item can restore a fitted size.
        if(!b.fitSizes())return Result::NoRoom;
        Book shown=b;shown.enabled=1;
        if(placing){
          const Layout view=shown.layout(props,shape);
          if(view.count!=count)return Result::NoRoom;
          // Explicit resizing is atomic. Don't silently replace the user's
          // new size with an auto-fit or shrink another item behind it.
          const Layout prior=original.layout(props,shape);
          bool dogAddition=false,resized=false;
          if(shape.dog)for(int j=0;j<n;j++){
            int id=edits[j].id;
            dogAddition|=b.data[id].on&&!original.data[id].on;
            resized|=original.data[id].kept&&original.percent(id)!=b.percent(id);
          }
          for(int i=0;i<view.count;i++){
            int k=view.items[i].id,was=prior.index(k),want=b.percent(k);
            // On a dog shelf a new object may temporarily use a smaller
            // slot. Keep the requested scale in storage and never reduce
            // an explicit resize of an already displayed item.
            if(dogAddition&&!resized)continue;
            if(was>=0&&want==original.percent(k))
              want=std::min(want,int(std::lround(prior.items[was].p.scale*100)));
            if(std::lround(view.items[i].p.scale*100)<want)return Result::NoRoom;
          }
        }
      }
    }
    b.serial=b.serial>=999999999?1:b.serial+1;
    if(!b.valid())return Result::Invalid;
    original=b;
    return Result::Applied;
  }
};
inline std::string snapshot(const Book& b,const Layout& layout,const std::string& code,int focus,bool locked,bool dark,bool gold,const Obstacles& props={}){
  // Only appearance choices and the rendered size/stage. No user text, user
  // paths, activity log, or precise local dates go into browser history.
  std::string str="#catdesk="+code+"."+std::to_string(focus+1)+"."+std::to_string(b.enabled)+std::to_string(b.care)+
      std::to_string(int(locked))+std::to_string(int(dark))+std::to_string(int(gold));
  for(int k=0;k<Count;k++){
    const auto& it=b.data[k];if(!it.kept)continue;
    int i=layout.index(k);
    auto pos=i<0?it.place:layout.items[i].p;
    str+='.';str+=std::to_string(k);
    for(int v:{k==b.rested()?2:it.on,it.glaze,b.percent(k),int(it.today!=0),it.stage,it.fishAge(k),
               int(i>=0),int(std::lround(pos.x)),int(std::lround(pos.y)),int(std::lround(pos.scale*100)),int(!it.place.same(pos))}){
      str+=',';str+=std::to_string(v);
    }
  }
  // Only the extents of clipped occupied rectangles. No sign text or PNGs.
  for(int i=0;i<props.count;i++){
    Box r=props.list[i];
    auto pixel=[](float f){return std::clamp(std::isfinite(f)?f:0.f,0.f,360.f)*10;};
    if(!(r.w>0&&r.h>0))continue;
    int a=int(pixel(r.x)),c=int(pixel(r.y));
    int d=int(std::ceil(pixel(r.x+r.w))),e=int(std::ceil(pixel(r.y+r.h)));
    if(d>a&&e>c)str+="~"+std::to_string(a)+","+std::to_string(c)+","+std::to_string(d)+","+std::to_string(e);
  }
  return str;
}
} // namespace catdesk
