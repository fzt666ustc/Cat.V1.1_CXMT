#pragma once
// Keep in sync with DeskHoliday.swift and desk-holiday.js. Only inclusive
// published breaks are authoritative. Estimates never create make-up days.
#include "SangouGreetings.hpp"
#include <algorithm>
#include <cmath>
#ifdef _WIN32
#include <initializer_list>
#include <objidl.h>
#include <gdiplus.h>
#include "CjkFace.hpp"
#include "../../shared/SkinSpec.hpp"
#endif

namespace catdesk {
namespace breaks {
using sangou::greetings::CivilDay;
namespace dates=sangou::greetings::detail;
enum Name { January, Spring, Qingming, May, Dragon, Moon, National, Double };
struct Span { Name name; int start, end; };
struct Info { Name name; int days; bool estimate; };
constexpr Span year2025[]={{January,101,101},{Spring,128,204},{Qingming,404,406},
                           {May,501,505},{Dragon,531,602},{Double,1001,1008}};
inline Info next(CivilDay date) {
  const int year=date.year, md=dates::monthDay(date), now=int(dates::ordinal(date));
  auto day=[&](int value){return int(dates::ordinal(dates::withMonthDay(year,value)));};
  auto onWeekend=[](int d){return d%7>=5;};
  if(year==2025) {
    for(const auto& span:year2025)
      if(md<=span.end)return {span.name,std::max(0,day(span.start)-now),false};
  } else if(dates::hasPublishedSchedule(year)){
    for(const auto& v:dates::vacations)
      if(v.year==year && md<=v.lastMonthDay)
        return {static_cast<Name>(v.festival),std::max(0,day(v.firstMonthDay)-now),false};
  } else {
    // HKO calendar anchors through 2100. For dates beyond the table use
    // the closest Metonic-cycle analogue as an estimate, never a work rule.
    const auto* lunar=dates::lunarDatesForYear(year);
    if(!lunar)lunar=dates::lunarDatesForYear(2082+((year-2082)%19+19)%19);
    static constexpr char april[]="4455445544554445444544454445444544454445444544444444444444444444444444445";
    static_assert(sizeof(april)==74,"Qingming 2028–2100");
    const int q=year>=2028&&year<=2100?day(400+april[year-2028]-'0'):
      int(dates::ordinal({2100,4,5})+std::round((year-2100)*365.2422));
    auto interval=[&](Name name,int start,int length){
      int end=start-1;
      while(onWeekend(start-1))--start;
      while(length>0)if(!onWeekend(++end))--length;
      while(onWeekend(end+1))++end;
      return Span{name,start,end};
    };
    auto mid=interval(Moon,day(lunar[4]),1), national=interval(National,day(1001),3);
    if(mid.start<=national.end+1 && national.start<=mid.end+1)
      mid=national=interval(Double,std::min(day(lunar[4]),day(1001)),4);
    else if(mid.start>national.start)std::swap(mid,national);
    for(const auto& span:{interval(January,day(101),1),interval(Spring,day(lunar[0])-1,4),
                          interval(Qingming,q,1),interval(May,day(501),2),interval(Dragon,day(lunar[2]),1),mid,national}){
      if(now<=span.end)return {span.name,std::max(0,span.start-now),true};
    }
  }
  bool estimated=year+1!=2025 && !dates::hasPublishedSchedule(year+1);
  int start=int(dates::ordinal({year+1,1,1}));
  if(estimated)while(onWeekend(start-1))--start;
  return {January,std::max(0,start-now),estimated};
}
} // namespace breaks

inline bool noteWorkday(sangou::greetings::CivilDay day) {
  using namespace sangou::greetings::detail;
  if(hasPublishedSchedule(day.year))return isWorkday(day);
  if(day.year==2025){
    const int md=monthDay(day);
    for(int makeup:{126,208,427,928,1011})if(md==makeup)return true;
    for(const auto& b:breaks::year2025)if(md>=b.start&&md<=b.end)return false;
  }
  return weekday(day)<5;
}

#ifdef _WIN32
// A small hand-drawn stroke alphabet for the two new cards on machines
// without a Chinese UI font. Coordinates within each 24-unit cell are
// x,y pairs. A negative x lifts the pen.
inline bool cardGlyph(Gdiplus::Graphics& g,Gdiplus::Brush& ink,wchar_t c,float x,float y,float em){
  using namespace Gdiplus;
  const auto save=g.Save();
  g.TranslateTransform(x-em/2,y-em/2);
  g.ScaleTransform(em/24,em/24);
  g.SetSmoothingMode(SmoothingModeAntiAlias);
  Pen stroke(&ink,2.2f); stroke.SetLineJoin(LineJoinRound);
  stroke.SetStartCap(LineCapRound);stroke.SetEndCap(LineCapRound);
  auto draw=[&](std::initializer_list<int> data) {
    GraphicsPath path;
    bool start=true; int u=0,v=0;
    for(auto i=data.begin();i!=data.end();){
      int a=*i++; if(a<0){start=true;path.StartFigure();continue;}
      if(i==data.end())break;
      int b=*i++;
      if(!start)path.AddLine(u,v,a,b);
      u=a;v=b;start=false;
    }
    g.DrawPath(&stroke,&path);
  };
  bool ok=true;
  switch(c){
    case L'时':draw({3,19,3,5,9,5,9,18,3,18,-1,3,11,9,11,-1,11,8,22,8,-1,18,2,18,20,17,21,14,21,-1,12,12,14,16});break;
    case L'分':draw({9,3,6,8,2,12,-1,15,3,18,8,22,12,-1,6,11,18,11,17,20,16,21,13,21,-1,10,11,9,16,7,19,4,21});break;
    case L'天':draw({5,4,19,4,-1,3,11,21,11,-1,12,4,12,10,11,14,8,18,3,21,-1,12,11,15,16,18,19,21,21});break;
    case L'到':draw({2,4,13,4,-1,8,4,3,11,12,10,-1,10,7,13,12,-1,8,11,8,20,-1,3,15,13,15,-1,2,21,14,19,-1,16,5,16,16,-1,21,2,21,20,20,21,17,21});break;
    case L'点':draw({11,2,11,9,-1,11,5,20,5,-1,5,9,19,9,19,15,5,15,5,9,-1,5,18,3,21,-1,9,18,10,21,-1,14,18,16,21,-1,19,18,21,21});break;
    case L'啦':draw({2,17,2,6,6,6,6,16,2,16,-1,8,8,13,8,-1,10,2,10,20,8,21,-1,7,15,13,12,-1,16,3,18,5,-1,14,7,22,7,-1,14,11,16,18,-1,21,10,18,20,-1,13,20,22,20});break;
    case L'元':draw({5,4,19,4,-1,2,10,22,10,-1,9,10,8,16,6,19,3,21,-1,15,10,15,19,16,20,20,20,21,17});break;
    case L'旦':draw({5,3,19,3,19,16,5,16,5,3,-1,5,9,19,9,-1,2,21,22,21});break;
    case L'春':draw({5,4,19,4,-1,4,8,20,8,-1,2,11,22,11,-1,11,2,9,9,6,13,2,16,-1,15,11,18,14,22,16,-1,7,14,17,14,17,22,7,22,7,14,-1,7,18,17,18});break;
    case L'节':draw({2,5,22,5,-1,8,2,8,8,-1,16,2,16,8,-1,4,11,20,11,20,17,19,18,16,18,-1,11,11,11,22});break;
    case L'清':draw({3,3,6,5,-1,2,9,5,11,-1,3,21,6,15,-1,9,4,21,4,-1,10,7,20,7,-1,8,10,22,10,-1,15,2,15,10,-1,10,22,10,13,20,13,20,21,18,22,-1,10,16,20,16,-1,10,19,20,19});break;
    case L'明':draw({3,19,3,4,9,4,9,17,3,17,-1,3,10,9,10,-1,10,21,12,18,13,14,13,3,21,3,21,20,20,21,17,21,-1,13,9,21,9,-1,13,14,21,14});break;
    case L'五':draw({4,4,20,4,-1,11,4,7,20,-1,5,10,18,10,17,20,-1,2,20,22,20});break;
    case L'一':draw({2,12,22,12});break;
    case L'端':draw({5,2,6,5,-1,2,7,9,7,-1,3,10,4,17,-1,8,10,6,18,-1,2,20,9,18,-1,11,3,11,7,21,7,21,3,-1,16,2,16,7,-1,10,10,22,10,-1,16,10,15,14,-1,11,21,11,14,21,14,21,21,-1,14,14,14,20,-1,18,14,18,20});break;
    case L'午':draw({8,2,6,6,3,9,-1,6,6,20,6,-1,2,13,22,13,-1,12,6,12,22});break;
    case L'中':draw({3,16,3,7,21,7,21,16,-1,3,15,21,15,-1,12,2,12,22});break;
    case L'秋':draw({10,3,3,5,-1,2,9,11,9,-1,7,4,7,22,-1,7,10,2,17,-1,7,11,10,14,-1,12,7,13,11,-1,21,6,19,11,-1,16,2,16,10,15,15,13,18,10,21,-1,16,11,18,17,22,21});break;
    case L'国':draw({3,3,21,3,21,21,3,21,3,3,-1,7,7,17,7,-1,12,7,12,17,-1,7,12,17,12,-1,6,17,18,17,-1,16,14,17,15});break;
    case L'庆':draw({11,2,13,4,-1,21,6,5,6,5,14,4,18,2,21,-1,7,12,21,12,-1,14,8,13,13,11,17,7,21,-1,14,13,17,18,22,21});break;
    case L'双':draw({2,5,10,5,9,11,6,17,2,21,-1,3,9,10,18,-1,12,4,21,4,20,10,18,15,15,19,11,21,-1,13,5,14,11,17,17,22,21});break;
    case L'预':draw({2,4,9,4,6,8,-1,4,7,6,10,-1,2,10,10,10,9,14,-1,6,10,6,20,5,21,3,21,-1,11,3,22,3,-1,17,3,16,7,-1,12,16,12,7,21,7,21,16,-1,16,10,16,16,14,19,10,21,-1,18,17,22,21});break;
    case L'计':draw({4,3,7,6,-1,2,10,6,10,6,20,10,17,-1,10,10,22,10,-1,16,2,16,22});break;
    case L'放':draw({5,2,7,5,-1,2,7,11,7,-1,5,7,5,14,4,18,2,21,-1,5,11,10,11,9,20,8,21,6,21,-1,15,2,13,8,11,11,-1,14,7,22,7,-1,20,7,18,14,15,18,11,21,-1,13,9,16,15,19,19,22,21});break;
    case L'假':draw({6,2,4,8,2,11,-1,4,8,4,22,-1,8,22,8,3,13,3,13,8,8,8,-1,8,13,13,13,-1,8,17,13,17,-1,16,3,21,3,21,8,16,8,-1,15,12,21,12,19,17,14,21,-1,15,14,18,18,22,21});break;
    default:ok=false;
  }
  g.Restore(save);return ok;
}

// The image is a transparent overlay over the exported calendar PNG.
// Bottom, margins, binding, clock and scenery stay as drawn in the workshop.
inline Gdiplus::Bitmap* calendarTile(const SkinDecoration& d,std::time_t now) {
  using namespace Gdiplus;
  const bool holiday=d.countdown==DeskCountdown::Holiday;
  std::tm t{};
  std::time_t clock=now+(holiday?28800:0);
  if(holiday ? gmtime_s(&t,&clock)!=0 : localtime_s(&t,&clock)!=0)return nullptr;
  const int left=std::max(0,d.offworkMinutes-(t.tm_hour*60+t.tm_min));
  const int key=holiday?int(clock/86400):left;
  struct Slot { int key=-1; std::unique_ptr<Bitmap> image; };
  static thread_local Slot slots[9];
  // At most eight desk props. Two times separated by full hours can
  // have the same remainder, so find by value instead of hashing minutes.
  static thread_local unsigned next=0;
  if(!holiday)for(unsigned i=0;i<8;i++)
    if(slots[i].key==key&&slots[i].image)return slots[i].image.get();
  Slot& slot=slots[holiday?8:next++%8];
  if(holiday&&slot.key==key&&slot.image)return slot.image.get();
  auto tile=std::make_unique<Bitmap>(272,192,PixelFormat32bppPARGB);
  if(tile->GetLastStatus()!=Ok)return nullptr;
  Graphics g(tile.get());
  g.Clear(Color(0,0,0,0));g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
  g.ScaleTransform(2,2);g.TranslateTransform(-12,-22);
  SolidBrush white(Color(255,255,255,255)), green(Color(255,24,115,99)), jade(Color(255,20,87,73)), purple(Color(255,86,53,104));
  g.FillRectangle(&white,12,58,136,60);
  FontFamily ui(paw::paper::speechFace()), regular(L"Microsoft YaHei"), song(L"SimSun");
  const auto* family=paw::paper::hasSpeechFace()&&ui.IsAvailable()?&ui:regular.IsAvailable()?&regular:song.IsAvailable()?&song:nullptr;
  StringFormat fmt(StringFormat::GenericTypographic());
  fmt.SetAlignment(StringAlignmentCenter);fmt.SetLineAlignment(StringAlignmentCenter);
  fmt.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsNoClip);
  auto run=[&](const std::wstring& value,float x,float y,float size,Brush& ink,float width=128){
    auto* face=family?family:FontFamily::GenericSansSerif();
    auto style=face->IsStyleAvailable(FontStyleBold)?FontStyleBold:FontStyleRegular;
    Font font(face,size,style,UnitPixel);
    RectF box;g.MeasureString(value.c_str(),-1,&font,PointF(0,0),&fmt,&box);
    auto state=g.Save();
    g.TranslateTransform(x,y);g.ScaleTransform(std::min(1.f,width/std::max(box.Width,1.f)),1);
    g.DrawString(value.c_str(),-1,&font,PointF(0,0),&fmt,&ink);
    g.Restore(state);
  };
  auto print=[&](const std::wstring& text,float x,float y,float size,Brush& ink,float width=128){
    if(family){run(text,x,y,size,ink,width);return;}
    auto n=text.find_first_not_of(L"0123456789");
    if(n==std::wstring::npos){run(text,x,y,size,ink,width);return;}
    const float em=std::min(size,width/(text.size()-n+.61f*n));
    const float center=x+n*.305f*em;
    if(n)run(text.substr(0,n),x-(text.size()-n)*em/2,y,em,ink,n*.61f*em);
    for(size_t i=n;i<text.size();i++)
      cardGlyph(g,ink,text[i],center+(i-n-(text.size()-n-1)*.5f)*em,y,em);
  };
  if(holiday){
    const auto info=breaks::next({t.tm_year+1900,t.tm_mon+1,t.tm_mday});
    constexpr const wchar_t* zh[]={L"元旦",L"春节",L"清明",L"五一",L"端午",L"中秋",L"国庆",L"双节"};
    g.FillRectangle(&green,48,24,100,31);
    const std::wstring prefix=info.estimate?L"预计":L"";
    print(prefix+zh[info.name],97,39,info.estimate?22:26,white,94);
    print(info.days?std::to_wstring(info.days)+L"天":L"放假中",80,88,info.days>=100?42:46,jade);
  }else if(left<60){
    print(left?std::to_wstring(left)+L"分":L"到点啦",80,88,43,purple);
  }else{
    const int hours=left/60;
    print(std::to_wstring(hours),hours<10?30:33,88,hours<10?43:36,purple,41);
    print(L"时",hours<10?55:62,93,22,purple,23);
    print(std::to_wstring(100+left%60).substr(1),hours<10?93:98,88,38,purple,46);
    print(L"分",132,93,22,purple,23);
  }
  slot.image=std::move(tile);slot.key=key;
  return slot.image.get();
}
#endif
} // namespace catdesk
