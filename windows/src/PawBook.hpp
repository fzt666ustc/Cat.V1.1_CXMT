#pragma once

// Local, single-threaded reminder model. Only a title entered into the note
// editor is parsed. Activity samples contain time since input, never key data.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#include <algorithm>
#include <cstdint>
#include <ctime>
#include <cmath>
#include <cwchar>
#include <cstring>
#include <string>
#include <vector>

namespace paw {
using Id = uint64_t;
struct Draft {
		std::wstring title;
		time_t date = 0;
		int cadence = 0, color = 0;
};
struct Note: Draft {
		Id id = 0;
		bool pinned = false, stored = false, dismissed = false;
		time_t created = 0, completed = 0, lastShown = 0;
		bool moved = false;
		float x = 0, y = 0;
		int seat = -1;
		uint64_t z = 0;
		// A snooze changes date only. The next repeat keeps the original weekday.
		time_t anchor = 0, occurrence = 0;
};
struct Prefs {
		bool enabled = true, followUp = true;
		int water = 90, stretch = 90, schedule = 0, weekdays = 62;
		int start1 = 510, end1 = 720, start2 = 780, end2 = 1230, offwork = 1050;
		int percent = 100, left = -4, right = 3, style = 0;
};
// Temporary, sub-step positions for the appearance editor. Prefs on disk
// and the wall keep the same integer values and binary format.
struct NotePreview : Prefs {
		float size, tiltL, tiltR;
		unsigned sheets=3; // preview bit mask, left and right
		NotePreview(const Prefs& p):Prefs(p),size(float(p.percent)),tiltL(float(p.left)),tiltR(float(p.right)){}
};
struct Scene {
		bool meeting = false, fullscreen = false, tucked = false, redacted = false;
		bool screenshot = false, locked = false, busy = false, ambientBusy = false, showingCare = false;
};
struct Alert {
		int kind = 0; // 0 none, 1 notes, 2 drink, 3 stretch, 4 both
		std::vector<Id> ids;
};

inline std::tm local(time_t t) {
		std::tm value{};
		if (t >= 0) localtime_s(&value,&t);
		return value;
}
inline int dayKey(const std::tm& t) {
		return (1900+t.tm_year)*10000+(t.tm_mon+1)*100+t.tm_mday;
}
inline int dayKey(time_t t) { return dayKey(local(t)); }

// Dates are local calendar days, not 24-hour offsets. Choose the first
// occurrence in autumn and carry the original minute through a spring gap.
inline time_t at(time_t base,int plusDays,int minutes,int second = 0) {
		if (minutes<0 || minutes>=1440 || plusDays < -100000 || plusDays > 100000 ||
				second<0 || second>59) return 0;
		auto input=local(base);
		input.tm_mday+=plusDays;
		input.tm_hour=minutes/60;
		input.tm_min=minutes%60;
		input.tm_sec=second;
		time_t best=0, later=0;
		for (int dst : {-1,0,1}) {
				auto candidate=input;
				candidate.tm_isdst=dst;
				time_t result=std::mktime(&candidate);
				if (result<=0) continue;
				auto c=local(result);
				int minute=c.tm_hour*60+c.tm_min;
				if (minute==minutes && (!best || result<best)) best=result;
				if (minute>minutes && (!later || result<later)) later=result;
				if (dst==-1 && best && !c.tm_isdst && !local(result-3600).tm_isdst) break;
		}
		return best?best:later;
}

inline std::wstring label(time_t date,bool english=false,time_t now=std::time(nullptr)) {
		if (!date) return english?L"No reminder":L"不提醒";
		auto t=local(date);
		wchar_t time[16]{};
		std::swprintf(time,16,L"%02d:%02d",t.tm_hour,t.tm_min);
		if (dayKey(t)==dayKey(now)) return std::wstring(english?L"Today ":L"今天 ")+time;
		if (dayKey(t)==dayKey(at(now,1,720))) return std::wstring(english?L"Tomorrow ":L"明天 ")+time;
		return std::to_wstring(t.tm_mon+1)+L"/"+std::to_wstring(t.tm_mday)+L" "+time;
}
inline std::wstring shortLabel(const Note& n,bool english=false,time_t now=std::time(nullptr)) {
		if (!n.date) return n.pinned?(english?L"Pinned":L"置顶"):(english?L"Note":L"便签");
		auto s=label(n.date,english,now);
		if (dayKey(n.date)==dayKey(now)) return s.substr(s.size()-5);
		if (english && s.find(L"Tomorrow ")==0) return L"Tmr "+s.substr(9);
		return s;
}

// Count surrogate pairs, flags, emoji modifiers and ZWJ sequences as a
// single character. Reject truncated UTF-16 before serializing a note.
inline int length(const std::wstring& s) {
		int count=0;
		bool joined=false, flag=false;
		for (size_t i=0;i<s.size();++i) {
				unsigned cp=s[i];
				if (cp>=0xd800 && cp<=0xdbff) {
						if (++i==s.size() || s[i]<0xdc00 || s[i]>0xdfff) return -1;
						cp=((cp-0xd800)<<10)+s[i]-0xdc00+0x10000;
				} else if ((cp>=0xdc00 && cp<=0xdfff) || cp==0) return -1;
				if (cp==0x200d) {joined=true; continue;}
				if ((cp>=0xfe00 && cp<=0xfe0f) || (cp>=0x300 && cp<=0x36f) ||
						cp==0x20e3 || (cp>=0x1f3fb && cp<=0x1f3ff)) continue;
				bool regional=cp>=0x1f1e6 && cp<=0x1f1ff;
				if (!joined && !(regional && flag)) ++count;
				flag=regional && !flag;
				joined=false;
		}
		return count;
}

namespace detail {
inline bool isSpace(wchar_t c) {
		return (c>=9 && c<=13) || c==' ' || c==0x3000 || c==0xa0 || (c>=0x2000 && c<=0x200b) ||
						c==0x1680 || c==0x2028 || c==0x2029 || c==0x202f || c==0x205f;
}
inline std::wstring trim(const std::wstring& s) {
		size_t i=0,j=s.size();
		while (i<j && isSpace(s[i])) ++i;
		while (j>i && isSpace(s[j-1])) --j;
		return s.substr(i,j-i);
}
inline bool digit(wchar_t c) {return c>='0' && c<='9';}
inline bool word(wchar_t c) {return (c>='a' && c<='z') || digit(c) || c=='_';}
inline int numeral(wchar_t c) {
		if (digit(c)) return c-'0';
		if (c==L'两') return 2;
		if (c==L'〇') return 0;
		if (!c) return -1;
		static constexpr wchar_t numbers[]=L"零一二三四五六七八九十";
		auto p=std::wcschr(numbers,c);
		if (!p) return -1;
		return static_cast<int>(p-numbers);
}

// A small scanner avoids std::regex and its locale dependencies on LTSC.
// Keep offsets into the original UTF-16 so the thumbnail can omit a leading
// reminder while the editor keeps the entire sentence.
struct Expression {
		std::wstring s;
		size_t start=0,end=0;
		explicit Expression(const std::wstring& text):s(text) {
				for (auto& c:s) {
						if (c>=0xff01 && c<=0xff5e) c-=0xfee0;
						if (c>='A' && c<='Z') c+=32;
						if (isSpace(c)) c=' ';
				}
		}
		wchar_t ch(size_t i) const {return i<s.size()?s[i]:0;}
		size_t spaces(size_t i) const {while (ch(i)==' ') ++i; return i;}
		bool has(std::initializer_list<const wchar_t*> choices) const {
				for (auto v:choices) if (s.find(v)!=s.npos) return true;
				return false;
		}
		bool take(size_t& i,const wchar_t* text,bool boundary=false) const {
				auto n=std::wcslen(text);
				if (i>s.size() || s.compare(i,n,text) || (boundary && word(ch(i+n)))) return false;
				i+=n; return true;
		}
		int number(size_t& i,int limit,bool arabic=false) const {
				int value=0,tens=-1;
				size_t begin=i;
				for (;i<s.size();++i) {
						int d=numeral(s[i]);
						if (d<0 || (arabic && !digit(s[i]))) break;
						if (int(i-begin)>=limit) return -1;
						if (d==10) {
								if (tens>=0 || i-begin>1) return -1;
								tens=i==begin?1:value;
								value=0;
						} else value=value*10+d;
				}
				return i==begin || (tens>=0 && value>9)?-1:tens<0?value:tens*10+value;
		}
		int weekday(size_t* last=nullptr) const {
				static const wchar_t* en[]={L"sunday",L"monday",L"tuesday",L"wednesday",L"thursday",L"friday",L"saturday"};
				for (size_t i=0;i<s.size();++i) {
						size_t p=i;
						if (take(p,L"周") || take(p,L"星期")) {
								int d=ch(p)==L'天'||ch(p)==L'日'?7:numeral(ch(p));
								if (d>=1 && d<=7) {if (last) *last=p+1; return d%7;}
						}
						if (!i || !word(ch(i-1))) for (int d=0;d<7;++d) {
								size_t n=std::wcslen(en[d]);
								if (take(p,en[d],true) || (!s.compare(i,3,en[d],3) && !word(ch(i+3)))) {
										if (last) *last=(p==i?i+3:i+n);
										return d;
								}
						}
				}
				return -1;
		}
		int relative() {
				for (size_t i=0;i<s.size();++i) {
						size_t p=i;
						bool en=(!i || !word(ch(i-1))) && (take(p,L"in ") || take(p,L"after "));
						if (!en && i && (numeral(ch(i-1))>=0 || ch(i-1)=='.')) continue;
						p=spaces(p);
						bool half=en?take(p,L"half",true):take(p,L"半");
						bool one=en && take(p,L"one",true);
						int val=(half||one)?1:number(p,6,en);
						if (val<0) continue;
						p=spaces(p);
						int unit=0,extra=0;
						// A space between the hour and minute must not silently shorten
						// a compound duration to the last (or first) number alone.
						if (en) {
								auto minutes=[&](size_t& q) {
										return take(q,L"minutes",true)||take(q,L"minute",true)||take(q,L"mins",true)||
												take(q,L"min",true)||take(q,L"m",true);
								};
								if (half && (take(p,L"an ",false) || take(p,L"a ",false))) p=spaces(p);
								if (take(p,L"hours",true)||take(p,L"hour",true)||take(p,L"hrs",true)||
										take(p,L"hr",true)||take(p,L"h",true)||(ch(p)==L'h'&&digit(ch(p+1))&&take(p,L"h"))) {
										unit=60;
										if (!half) {
												auto q=spaces(p);
												if (take(q,L"and ",false)) q=spaces(q);
												if (take(q,L"a half",true)||take(q,L"half",true)) {
														extra=30;p=q;
												} else {
														int n=number(q,3,true);
														q=spaces(q);
														if (n>=0 && minutes(q)) {extra=n;p=q;}
												}
										}
								} else if (take(p,L"days",true)||take(p,L"day",true)) unit=1440;
								else if (minutes(p)) unit=1;
						} else {
								if (take(p,L"个")) p=spaces(p);
								bool plusHalf=take(p,L"半");
								if (take(p,L"小时")) {
										unit=60;
										p=spaces(p);
										if (plusHalf || (!half && take(p,L"半"))) extra=30;
										else if (!half && numeral(ch(p))>=0) {
												extra=number(p,3);p=spaces(p);
												if (extra<0 || !take(p,L"分")) continue;
												take(p,L"钟");
										}
								} else if (take(p,L"分钟")||take(p,L"分")) unit=1;
								else if (!half && !plusHalf && take(p,L"刻钟")) unit=15;
								else if (take(p,L"天")) unit=1440;
								p=spaces(p);
								if (!take(p,L"之")) take(p,L"以");
								if (!take(p,L"后")) continue;
						}
						if (unit) {start=i; end=p; return half?unit/2:val*unit+extra;}
				}
				return -1;
		}

		// If the user supplied a calendar date, never silently attach its clock
		// to today. True with a zero result means an impossible calendar date.
		bool calendar(time_t now,int minute,time_t& date,size_t* prefixEnd=nullptr) const {
				for (size_t i=0;i<s.size();++i) {
						if (!digit(ch(i)) || (i && (word(ch(i-1)) || ch(i-1)=='.' || ch(i-1)=='/'))) continue;
						size_t p=i;
						int m=number(p,4,true), y=0;
						if (m<0) continue;
						bool full=p-i==4;
						p=spaces(p);
						wchar_t sep=ch(p);
						if(full) {
								if (sep!=L'年' && sep!='/' && sep!='-' && sep!='.') continue;
								y=m;p=spaces(p+1);
								m=number(p,2,true);p=spaces(p);
								sep=sep==L'年'?L'月':sep;
						} else if (sep!=L'月' && sep!='/') continue;
						if(ch(p)!=sep || m<0) continue;
						if(sep=='/' && !full && i && ch(i-1)!=' ')continue;
						p=spaces(p+1);
						int d=number(p,2,true);
						if(d<0)continue;
						if(sep==L'月') {
								p=spaces(p);
								if(!take(p,L"日")&&!take(p,L"号"))continue;
						} else if(word(ch(p))||ch(p)=='/'||ch(p)=='.')continue;
						size_t first=i;
						size_t before=i;
						while(before&&ch(before-1)==' ')--before;
						if(!full && before>=2 && (s.compare(before-2,2,L"明年")==0 || s.compare(before-2,2,L"今年")==0)){
								first=before-2;full=true;
								y=local(now).tm_year+1900+(ch(first)==L'明');
						}
						if(prefixEnd && first==spaces(0))*prefixEnd=p;
						date=0;
						if(m<1||m>12||d<1||d>31)return true;
						// Undated years use the next occurrence, including Feb 29.
						if(!full)y=local(now).tm_year+1900;
						for (int attempt=0;attempt<(full?1:9);++attempt,++y) {
								if(y<1970 || y>2999)return true;
								if(!full && y*10000+m*100+d<dayKey(now))continue;
								std::tm dt{};dt.tm_year=y-1900;dt.tm_mon=m-1;dt.tm_mday=d;
								dt.tm_hour=12;dt.tm_isdst=-1;
								auto noon=std::mktime(&dt);
								if(noon<=0||dayKey(noon)!=y*10000+m*100+d)continue;
								date=at(noon,0,minute);break;
						}
						return true;
				}
				return false;
		}
		int clock(int offwork) {
				size_t afterWeek=0;
				weekday(&afterWeek);
				for (int mode=0;mode<3;++mode) {
						for (size_t i=0;i<s.size();++i) {
								if (i && i!=afterWeek &&
										((mode==1?numeral(ch(i-1))>=0:digit(ch(i-1))) || ch(i-1)=='.' || ch(i-1)==':')) continue;
								if (afterWeek && i+1==afterWeek) continue;
								size_t p=i;
								int h=number(p,mode==1?3:2,mode!=1), m=0;
								if (h<0) continue;
								p=spaces(p);
								if (!mode) {
										if (!take(p,L":")) continue;
										size_t before=i;
										while(before&&ch(before-1)==' ')--before;
										if ((before>=2 && (s.compare(before-2,2,L"比例")==0 || s.compare(before-2,2,L"比分")==0)) ||
												(before>=5 && s.compare(before-5,5,L"ratio")==0)) continue;
										size_t first=p;
										m=number(p,2,true);
										if (p!=first+2 || ch(p)==':') continue;
								} else if (mode==1) {
										if (take(p,L"点")) {
												// “三点建议” and “两点要求” describe a list, not 03:00.
												if (!digit(ch(i)) && !has({L"上午",L"下午",L"早上",L"晚上",L"凌晨",L"今天",L"明天"})) {
														auto q=spaces(p);
														if(take(q,L"建议")||take(q,L"要求")||take(q,L"意见")||take(q,L"注意事项")||
																take(q,L"说明")||take(q,L"原因")||take(q,L"想法")) continue;
												}
												take(p,L"钟");
										} else if (!take(p,L"时")) continue;
										auto hourEnd=p;
										p=spaces(p);
										if (take(p,L"半")) m=30;
										else if (take(p,L"一刻")) m=15;
										else if (take(p,L"三刻")) m=45;
										else if (numeral(ch(p))>=0) {
												bool spaced=p!=hourEnd;
												m=number(p,3);
												auto q=spaces(p);
												if (take(q,L"分"))p=q;
												else if(spaced){m=0;p=hourEnd;}
										}
								}
								if (h>23 || m<0 || m>59) return -1;
								size_t q=spaces(p);
								if (mode!=1 && (take(q,L"am",true) || take(q,L"pm",true))) {
										if (h<1 || h>12) return -1;
										h=h%12+(ch(q-2)=='p'?12:0);
										p=q;
								} else if (mode==2) continue;
								else if(h<=12) {
										// A later task such as “准备下午的会” cannot turn a morning
										// alarm into 21:00. The nearest preceding period wins.
										size_t best=0;
										for(auto tag:{L"早上",L"今早",L"明早",L"上午",L"凌晨",L"午夜",L"中午",L"下午",L"晚上",L"傍晚",L"今晚",L"明晚"}){
												auto at=i<2?s.npos:s.rfind(tag,i-2);
												if(at!=s.npos)best=std::max(best,at+2);
										}
										auto period=[&](const wchar_t* tag){return best && !s.compare(best-2,2,tag);};
										bool night=period(L"晚上")||period(L"今晚")||period(L"明晚");
										if(h==12 && (period(L"凌晨")||period(L"午夜")||night))h=0;
										else if(h<12 && (night||period(L"下午")||period(L"傍晚")||(h<5&&period(L"中午"))))h+=12;
								}
								start=i; end=p; return h*60+m;
						}
				}
				for (auto token:{L"下班",L"before work ends",L"end of work"}) {
						auto i=s.find(token);
						if (i!=s.npos) {
								start=i; end=i+std::wcslen(token); take(end,L"前");
								return (offwork+1430)%1440;
						}
				}
				return -1;
		}
};
} // detail

inline std::wstring shortTitle(const Note& n) {
		if (!n.date) return n.title;
		detail::Expression s(n.title);
		if (s.relative()<0 && s.clock(1050)<0) return n.title;
		size_t i=0;
		time_t explicitDate=0;
		if(s.start) s.calendar(n.date,0,explicitDate,&i);
		while ((i=s.spaces(i))<s.start) {
				size_t old=i;
				for (auto v:{L"明天",L"后天",L"今天",L"明日",L"每天",L"每日",L"工作日",L"早上",L"明早",L"今早",L"明晚",L"今晚",
										L"上午",L"下午",L"中午",L"傍晚",L"晚上",L"凌晨",L"tomorrow ",L"today ",L"daily ",L"weekdays ",L"every ",L"at "}) {
						if (s.take(i,v)) break;
				}
				if (i==old) {
						if (!s.take(i,L"每个") && !s.take(i,L"每")) s.take(i,L"下");
						if (s.take(i,L"星期") || s.take(i,L"周")) ++i;
						else return n.title;
				}
		}
		if (i!=s.start) return n.title;
		i=s.end;
		while (s.ch(i)==L' '||s.ch(i)==L','||s.ch(i)==L'、') ++i;
		s.take(i,L"提醒我");
		i=s.spaces(i);
		return i<n.title.size()?n.title.substr(i):n.title;
}

namespace detail {
inline bool interval(int n) {return n==0 || n==45 || n==60 || n==90 || n==120 || n==150;}
inline bool valid(const Prefs& p) {
		return interval(p.water) && interval(p.stretch) && p.schedule>=0 && p.schedule<=2 &&
				p.weekdays>=0 && p.weekdays<=127 && (p.schedule!=2 || p.weekdays!=0) &&
				p.start1>=0 && p.start1<p.end1 && p.end1<=1440 && p.offwork>=0 && p.offwork<1440 &&
				((!p.start2 && !p.end2) || (p.end1<=p.start2 && p.start2<p.end2 && p.end2<=1440)) &&
				p.percent>=80 && p.percent<=150 && p.left>=-15 && p.left<=15 &&
				p.right>=-15 && p.right<=15 && p.style>=0 && p.style<=3;
}
inline bool validTime(time_t t) {return t>=0 && t<32503680000LL;} // 1970–2999
inline bool validPoint(float x,float y) {
		return std::isfinite(x) && std::isfinite(y) && std::abs(x)<=10000 && std::abs(y)<=10000;
}
inline bool valid(const Draft& d) {
		if (d.title.size()>2048 || d.title.empty() || d.cadence<0 || d.cadence>3 ||
				(d.cadence && !d.date) || d.color<0 || d.color>3 || !validTime(d.date)) return false;
		int size=length(d.title);
		return size>0 && size<=45 && !trim(d.title).empty();
}
inline bool priority(const Note& a,const Note& b) {
		if (!!a.completed != !!b.completed) return !a.completed;
		if (a.completed) return a.completed!=b.completed?a.completed>b.completed:a.id>b.id;
		if (a.date!=b.date) return a.date && (!b.date || a.date<b.date);
		if (a.pinned!=b.pinned) return a.pinned;
		return a.created!=b.created?a.created<b.created:a.id<b.id;
}
struct State {
		std::vector<Note> notes;
		Prefs prefs;
		Id serial=0;
		uint64_t layer=0;
		int day=0, drinks=0, reminders=0;
		time_t lastCare=0,quietUntil=0;
		bool trayMoved=false;
		float trayX=0,trayY=0;
		Note* find(Id id) {for (auto& n:notes) if (n.id==id) return &n; return nullptr;}
		int openCount() const {return int(std::count_if(notes.begin(),notes.end(),[](const Note& n){return !n.completed;}));}
};

// A versioned, bounded local file with a checksum. Serialize scalar values
// only. No process addresses, compiler padding or editor/draft history.
using Bytes=std::vector<unsigned char>;
constexpr size_t maxBytes=8*1024*1024;
constexpr uint32_t magic=0x57415043, format=1;
inline uint32_t checksum(const Bytes& b) {
		uint32_t value=2166136261u;
		for (size_t i=12;i<b.size();++i) value=(value^b[i])*16777619u;
		return value;
}
struct Stream {
		Bytes& data;
		bool reading=false, ok=true;
		size_t offset=12;
		void raw(void* buf,size_t count) {
				if (!ok || count>maxBytes-offset) {ok=false;return;}
				if (reading) {
						if (offset+count>data.size()) {ok=false;return;}
						std::memcpy(buf,data.data()+offset,count);
				} else {
						data.resize(offset+count);
						std::memcpy(data.data()+offset,buf,count);
				}
				offset+=count;
		}
		template<typename T> void scalar(T& value) { raw(&value,sizeof(value)); }
		void scalar(bool& value) {
				uint8_t flag=value;
				scalar(flag);
				if (flag>1) ok=false;
				value=flag!=0;
		}
		void scalar(std::wstring& title) {
				uint32_t count=uint32_t(title.size());
				scalar(count);
				if (count==0 || count>2048) {ok=false;return;}
				if (reading) title.resize(count);
				raw(title.data(),count*sizeof(wchar_t));
		}
		template<class... T> void fields(T&... args) { (scalar(args),...); }
		bool transfer(State& state) {
				auto& s=state;
				auto& p=s.prefs;
				fields(p.enabled,p.followUp,p.water,p.stretch,p.schedule,p.weekdays,p.start1,p.end1,p.start2,p.end2,p.offwork,p.percent,p.left,p.right,p.style);
				fields(s.serial,s.layer,s.day,s.drinks,s.reminders,s.lastCare,s.quietUntil,s.trayMoved,s.trayX,s.trayY);
				uint32_t count=uint32_t(s.notes.size());
				scalar(count);
				if (!ok || count>maxBytes/80 || !valid(p) || !validTime(s.lastCare) ||
						!validTime(s.quietUntil) || !validPoint(s.trayX,s.trayY) || s.drinks<0 || s.drinks>9999 ||
						s.reminders<0 || s.reminders>6 || s.serial>UINT64_MAX/2 || s.layer>UINT64_MAX/2) return false;
				std::vector<Id> ids;
				if (reading) {
						if (count>(data.size()-offset)/80) return false;
						s.notes.resize(count); ids.reserve(count);
				}
				for (auto& n:s.notes) {
						fields(n.id,n.title,n.date,n.cadence,n.color,n.pinned,n.stored,n.dismissed,n.created,n.completed,n.lastShown,
								n.moved,n.x,n.y,n.seat,n.z,n.anchor,n.occurrence);
						if (!ok || !valid(n) || !n.id || n.id>s.serial || n.z>s.layer || !validPoint(n.x,n.y) ||
								n.seat< -1 || n.seat>=7 || !validTime(n.created) || !validTime(n.completed) ||
								!validTime(n.lastShown) || !validTime(n.anchor) || !validTime(n.occurrence) ||
								(!!n.date!=!!n.anchor) || (!!n.date!=!!n.occurrence)) return false;
						if (reading) ids.push_back(n.id);
				}
				if (reading) {
						std::sort(ids.begin(),ids.end());
						if (std::adjacent_find(ids.begin(),ids.end())!=ids.end()) return false;
				}
				return ok && offset==data.size() && s.openCount()<=50;
		}
};
inline bool encode(State& s,Bytes& data) {
		data.resize(12);
		if (!Stream{data}.transfer(s)) return false;
		uint32_t header[]={magic,format,checksum(data)};
		std::memcpy(data.data(),header,12);
		return true;
}
enum class Read {missing,invalid,newer,good};
inline Read read(const std::wstring& file,Bytes& data,State& s) {
		DWORD attrs=GetFileAttributesW(file.c_str());
		if (attrs==INVALID_FILE_ATTRIBUTES) {
				DWORD e=GetLastError();
				return (e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND)?Read::missing:Read::invalid;
		}
		if (attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) return Read::invalid;
		HANDLE f=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
		if (f==INVALID_HANDLE_VALUE) return Read::invalid;
		LARGE_INTEGER len{};
		bool good=GetFileSizeEx(f,&len) && len.QuadPart>=12 && len.QuadPart<=int64_t(maxBytes);
		DWORD got=0;
		if (good) {
				data.resize(size_t(len.QuadPart));
				good=ReadFile(f,data.data(),DWORD(data.size()),&got,nullptr) && got==data.size();
		}
		CloseHandle(f);
		if (!good) return Read::invalid;
		uint32_t header[3]{};
		std::memcpy(header,data.data(),12);
		if (header[0]!=magic) return Read::invalid;
		if (header[1]!=format) return Read::newer;
		if (header[2]!=checksum(data) || !Stream{data,true}.transfer(s)) return Read::invalid;
		return Read::good;
}
inline bool write(const std::wstring& file,const Bytes& data) {
		auto temp=file+L".tmp-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
		HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
		if (f==INVALID_HANDLE_VALUE) return false;
		DWORD n=0;
		bool ok=WriteFile(f,data.data(),DWORD(data.size()),&n,nullptr) && n==data.size() && FlushFileBuffers(f);
		if (!CloseHandle(f)) ok=false;
		if (ok) ok=MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
		if (!ok) DeleteFileW(temp.c_str());
		return ok;
}
inline bool ensureFolder(const std::wstring& dir) {
		if (dir.empty() || dir.size()>=MAX_PATH-45) return false;
		if (!CreateDirectoryW(dir.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
		auto a=GetFileAttributesW(dir.c_str());
		return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY) && !(a&FILE_ATTRIBUTE_REPARSE_POINT);
}
} // detail

class Book : public detail::State {
		using State = detail::State;
		using Bytes = detail::Bytes;
		enum class Error {none, invalid, full, missing, expired, storage};
		Error error=Error::none;
		struct Undo {Note prior; Id archive=0; time_t when=0;} previous;
		struct Health {
				double sample=-1,input=-1,last=-1,seated=0,water=0,follow=0,expires=0;
				bool stretched=false,first=false;
				int pending=0;
				void resetSeat() {seated=follow=0; stretched=false; pending=0;}
				void suspend() {resetSeat(); input=sample=-1;}
		} health;
		Scene currentScene{};
		std::wstring dir,file;
		bool usePrivate=false;
		time_t nextRefresh=0, lastNow=0;
		double nextOffer=0, coolUntil=0, lastTick=-1;
		bool wasSuppressed=false;
		std::vector<std::pair<Id,time_t>> offered;

		bool fail(Error value=Error::storage) {error=value;return false;}
		bool working(time_t day) const {
				if (workday) return workday(day);
				int d=local(day).tm_wday;
				return d!=0 && d!=6;
		}
		time_t match(time_t anchor,int cadence,time_t start,bool forward) const {
				auto a=local(anchor);
				for (int i=0;i<31;++i) {
						time_t candidate=at(start,forward?i:-i,60*a.tm_hour+a.tm_min,a.tm_sec);
						if (!candidate) continue;
						auto c=local(candidate);
						if ((cadence==2 && !working(candidate)) || (cadence==3 && c.tm_wday!=a.tm_wday)) continue;
						if (dayKey(a)==dayKey(c)) candidate=anchor;
						if (forward?candidate>=start:candidate<=start) return candidate;
				}
				return 0;
		}
		static void reschedule(Note& n,time_t value) {
				n.date=n.occurrence=value;
				n.lastShown=0;
				n.dismissed=false;
		}
		bool schedule(Note& n,time_t now) const {
				n.anchor=n.date;
				if (!n.cadence) {reschedule(n,n.date);return true;}
				time_t value=n.anchor<=now?match(n.anchor,n.cadence,now,false):0;
				if (value<n.anchor) value=match(n.anchor,n.cadence,n.anchor,true);
				if (!value) return false;
				reschedule(n,value);
				return true;
		}
		static time_t expiry(time_t when) {
				auto t=local(when);
				return at(when,7,60*t.tm_hour+t.tm_min,t.tm_sec);
		}
		static bool eligible(const Note& n,time_t now) {
				if (n.completed) return false;
				if (!n.date) return !n.stored;
				if (n.date<=now) return !n.stored || !n.dismissed;
				return !n.stored && (!n.cadence || n.date-now<=14400 || dayKey(n.date)==dayKey(now));
		}
		static bool ready(const Note& n,time_t now) {
				return !n.completed && !n.dismissed && n.date && n.date<=now &&
						(!n.lastShown || now-n.lastShown>=600);
		}
		static std::vector<size_t> selection(const State& s,time_t now) {
				std::vector<size_t> out;
				out.reserve(7);
				for (bool pinned:{true,false}) {
						for (size_t i=0;i<s.notes.size() && !s.notes[i].completed;++i) {
								auto& n=s.notes[i];
								if (n.pinned==pinned && eligible(n,now)) out.push_back(i);
								if (out.size()==7) return out;
						}
				}
				return out;
		}
		// Reserve every unaffected seat before assigning newly visible notes.
		// This keeps dragging and stacking independent from reminder order.
		static void seat(State& s,time_t now) {
				auto ids=selection(s,now);
				bool taken[7]{};
				for (size_t i:ids) {
						auto& v=s.notes[i].seat;
						if (v>=0 && v<7 && !taken[v]) taken[v]=true;
						else v=-1;
				}
				for (size_t i:ids) if (s.notes[i].seat<0) {
						for (int j=0;j<7;++j) if (!taken[j]) {
								taken[j]=true; s.notes[i].seat=j; break;
						}
				}
		}
		void plan(time_t now) {
				lastNow=now;
				nextRefresh=at(now,1,0);
				if (nextRefresh<=now) nextRefresh=now+3600;
				auto check=[&](time_t t){if (t>now && t<nextRefresh) nextRefresh=t;};
				for (auto& n:notes) {
						if (n.completed) {check(expiry(n.completed));continue;}
						if (!n.date) continue;
						check(n.date);
						if (n.cadence) {
								check(n.date-14400);
								check(match(n.anchor,n.cadence,n.occurrence+1,true));
						}
				}
		}

		bool commit(State& next,time_t now) {
				if (readOnly || file.empty()) return fail();
				std::sort(next.notes.begin(),next.notes.end(),detail::priority);
				seat(next,now);
				Bytes data;
				if (!detail::encode(next,data)) return fail();
				if (usePrivate && !detail::ensureFolder(dir.substr(0,dir.find_last_of(L'\\')))) return fail();
				if (!detail::ensureFolder(dir)) return fail();
				// Mirror the new state first. If publishing the primary fails, restore
				// the old mirror. Delete and expiry also remove text from the mirror.
				auto backup=file+L".bak";
				if (!detail::write(backup,data)) return fail();
				if (!detail::write(file,data)) {
						Bytes old;
						if (detail::encode(*this,old)) detail::write(backup,old);
						return fail();
				}
				static_cast<State&>(*this)=std::move(next);
				plan(now);
				recovered=false;
				error=Error::none;
				++revision;
				return true;
		}
		template<class F> bool change(Id id,time_t now,F edit,bool raise=false) {
				if (!refresh(now)) return false;
				State copy=*this;
				Note* n=copy.find(id);
				if (!n || n->completed) return fail(Error::missing);
				if (!edit(*n)) return fail(Error::invalid);
				if (raise) n->z=++copy.layer;
				if (!commit(copy,now)) return false;
				cancelUndo(id);
				return true;
		}
		void cancelUndo(Id id) {
				if (id==previous.prior.id || id==previous.archive) previous={};
		}
		bool permitted(time_t date) const {
				const auto& p=prefs;
				auto t=local(date);
				int m=t.tm_hour*60+t.tm_min;
				if (!((m>=p.start1 && m<p.end1) || (m>=p.start2 && m<p.end2))) return false;
				if (p.schedule==1) return working(date);
				if (p.schedule==2) return !!(p.weekdays&(1<<t.tm_wday));
				return true;
		}

public:
		bool (*workday)(time_t)=nullptr;
		bool readOnly=false,recovered=false,fresh=false;
		uint64_t revision=0;
		Id lastId=0;

		// path is a private directory. The default is separate from skins,
		// downloads, handoff files, the program folder and the skill directory.
		bool load(std::wstring path=L"",int offwork=1050,time_t now=std::time(nullptr)) {
				auto rule=workday;
				*this=Book{};
				workday=rule;
				usePrivate=path.empty();
				if (usePrivate) {
						wchar_t base[MAX_PATH]{};
						if (FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,base)) || !base[0]) {
								readOnly=true; return fail();
						}
						path=std::wstring(base)+L"\\KuroCat\\Notes";
				}
				dir=path; file=dir+L"\\notes.dat";
				if (offwork>=0 && offwork<1440) prefs.offwork=offwork;
				State parsed;
				Bytes bytes;
				auto result=detail::read(file,bytes,parsed);
				if (result!=detail::Read::good) {
						if (result==detail::Read::newer) {readOnly=true;return fail();}
						parsed=State{};
						auto fallback=detail::read(file+L".bak",bytes,parsed);
						if (result==detail::Read::missing && fallback==detail::Read::missing) {
								fresh=true; day=dayKey(now); plan(now); return true;
						}
						if (fallback!=detail::Read::good) {readOnly=true;return fail();}
						recovered=true;
				}
				static_cast<State&>(*this)=std::move(parsed);
				std::sort(notes.begin(),notes.end(),detail::priority);
				return refresh(now);
		}
		std::wstring message(bool english=false) const {
				switch(error) {
				case Error::invalid:return english?L"Use 1–45 characters and a valid reminder.":L"请写 1～45 个字，并检查提醒时间。";
				case Error::full:return english?L"50 open notes. Finish or delete one first.":L"已有 50 条待办，请先完成或删除一条。";
				case Error::missing:return english?L"Reopen the note and try again.":L"便签已变动，请重新打开。";
				case Error::expired:return english?L"Undo is no longer available.":L"已无法撤销这次完成操作。";
				case Error::storage:return english?L"Can’t save. Check the local Notes folder.":L"便签读写失败，请检查本机便签目录。";
				default:return L"";
				}
		}
		const Note* get(Id id) const {
				for (auto& n:notes) if (n.id==id) return &n;
				return nullptr;
		}
		std::vector<Note> list(bool done=false,bool priority=true) const {
				std::vector<Note> out;
				for (auto& n:notes) if (!!n.completed==done) out.push_back(n);
				// Pinning affects list presentation, not the chronology of reminders
				// in storage or the explicit "Newest" sort.
				if (priority && !done) std::stable_partition(out.begin(),out.end(),[](const Note& n){return n.pinned;});
				if (!priority && !done) std::sort(out.begin(),out.end(),[](const Note& a,const Note& b){
						return a.created==b.created?a.id>b.id:a.created>b.created;
				});
				return out;
		}
		std::vector<Id> waitingForWall(time_t now=std::time(nullptr)) const {
				std::vector<Id> ids;
				auto active=selection(*this,now);
				if(active.size()==7) for(size_t i=0;i<notes.size()&&!notes[i].completed;++i) {
						if(eligible(notes[i],now)&&std::find(active.begin(),active.end(),i)==active.end())
								ids.push_back(notes[i].id);
				}
				return ids;
		}
		std::vector<Note> wall(time_t now=std::time(nullptr)) const {
				std::vector<Note> out;
				for (size_t i:selection(*this,now)) out.push_back(notes[i]);
				std::sort(out.begin(),out.end(),[](const Note& a,const Note& b){return a.z<b.z;});
				return out;
		}
		bool canUndo(time_t now=std::time(nullptr)) const {
				return previous.archive && now>=previous.when && now-previous.when<8;
		}
		bool refresh(time_t now=std::time(nullptr)) {
				if (readOnly) return fail();
				if (!canUndo(now)) previous={};
				if (lastNow && now>=lastNow && now<nextRefresh) return true;
				State copy=*this;
				bool changed=false;
				if (copy.day!=dayKey(now)) {
						copy.day=dayKey(now); copy.drinks=copy.reminders=0;
						health.resetSeat();health.water=0;
						changed=true;
				}
				if (copy.quietUntil && (copy.quietUntil-now>3600 || now-copy.quietUntil>=60)) {
						copy.quietUntil=0; changed=true;
				}
				auto& ns=copy.notes;
				ns.erase(std::remove_if(ns.begin(),ns.end(),[&](const Note& n){
						return n.completed && expiry(n.completed)<=now;
				}),ns.end());
				changed|=ns.size()!=notes.size();
				for (auto& n:ns) if (!n.completed && n.date && n.date<=now) {
						if (!n.dismissed && n.stored) {n.stored=false;changed=true;}
						if (n.cadence) {
								time_t latest=match(n.anchor,n.cadence,now,false);
								if (latest>n.occurrence) {
										reschedule(n,latest); n.stored=false; changed=true;
								}
						}
				}
				if (changed) return commit(copy,now);
				seat(*this,now);
				plan(now); ++revision;
				return true;
		}

		bool save(Id id,Draft draft,time_t now=std::time(nullptr)) {
				if (!refresh(now)) return false;
				draft.title=detail::trim(draft.title);
				if (!draft.date) draft.cadence=0;
				if (!detail::valid(draft)) return fail(Error::invalid);
				State s=*this;
				Note* n=nullptr;
				if (id) {
						n=s.find(id);
						if (!n || n->completed) return fail(Error::missing);
				} else {
						if (s.openCount()>=50) return fail(Error::full);
						s.notes.emplace_back(); n=&s.notes.back();
						n->id=++s.serial; n->z=++s.layer; n->created=now;
				}
				bool reset=n->date!=draft.date || n->cadence!=draft.cadence;
				static_cast<Draft&>(*n)=draft;
				if (reset && !schedule(*n,now)) return fail(Error::invalid);
				Id saved=n->id;
				if (!commit(s,now)) return false;
				lastId=saved; cancelUndo(id);
				return true;
		}
		bool complete(Id id,time_t now=std::time(nullptr)) {
				if (!refresh(now)) return false;
				State s=*this;
				Note* n=s.find(id);
				if (!n || n->completed) return fail(Error::missing);
				Undo action{*n,id,now};
				if (n->cadence) {
						time_t next=match(n->anchor,n->cadence,std::max(now,n->occurrence)+1,true);
						if (!next) return fail(Error::invalid);
						reschedule(*n,next);
						Note archived=action.prior;
						archived.completed=now; archived.id=action.archive=++s.serial;
						s.notes.push_back(std::move(archived));
				} else n->completed=now;
				if (!commit(s,now)) return false;
				previous=std::move(action);return true;
		}
		bool undo(time_t now=std::time(nullptr)) {
				if (!refresh(now)) return false;
				if (!canUndo(now)) return fail(Error::expired);
				State s=*this;
				auto* n=s.find(previous.prior.id);
				if (!n) return fail(Error::missing);
				if (previous.archive==previous.prior.id && s.openCount()>=50) return fail(Error::full);
				*n=previous.prior;
				if (previous.archive!=previous.prior.id) {
						auto entry=std::find_if(s.notes.begin(),s.notes.end(),[&](const Note& a){return a.id==previous.archive;});
						if (entry==s.notes.end()) return fail(Error::missing);
						s.notes.erase(entry);
				}
				if (!commit(s,now)) return false;
				previous={};return true;
		}
		bool erase(Id id,time_t now=std::time(nullptr)) {
				if (!refresh(now)) return false;
				State s=*this;
				auto entry=std::find_if(s.notes.begin(),s.notes.end(),[&](const Note& n){return n.id==id;});
				if (entry==s.notes.end()) return fail(Error::missing);
				s.notes.erase(entry);
				if (!commit(s,now)) return false;
				cancelUndo(id);return true;
		}
		bool pin(Id id,bool value,time_t now=std::time(nullptr)) {
				return change(id,now,[&](Note& n){n.pinned=value;return true;});
		}
		bool store(Id id,bool value,time_t now=std::time(nullptr)) {
				return change(id,now,[&](Note& n){
						n.stored=value;
						if (value && n.date && n.date<=now) n.dismissed=true;
						return true;
				});
		}
		bool snooze(Id id,time_t now=std::time(nullptr)) {
				return change(id,now,[&](Note& n){
						if (!n.date || n.date>now) return false;
						n.date=now+600; n.stored=n.dismissed=false; n.lastShown=0;return true;
				});
		}
		bool dismiss(Id id,time_t now=std::time(nullptr)) {
				return change(id,now,[](Note& n){n.stored=false;n.dismissed=true;return true;});
		}
		bool front(Id id,time_t now=std::time(nullptr)) {
				return change(id,now,[](Note&){return true;},true);
		}
		bool reset(Id id,time_t now=std::time(nullptr)) {
				return change(id,now,[](Note& n){n.moved=false;return true;},true);
		}
		bool move(Id id,float x,float y,time_t now=std::time(nullptr)) {
				return change(id,now,[&](Note& n){n.x=x;n.y=y;n.moved=true;return detail::validPoint(x,y);},true);
		}
		bool tray(float x,float y,time_t now=std::time(nullptr)) {
				if (!refresh(now) || !detail::validPoint(x,y)) return false;
				State s=*this;
				s.trayX=x;s.trayY=y;s.trayMoved=true;
				return commit(s,now);
		}
		bool resetTray(time_t now=std::time(nullptr)) {
				if (!refresh(now)) return false;
				State s=*this;
				s.trayMoved=false;return commit(s,now);
		}

		bool settings(Prefs p,time_t now=std::time(nullptr)) {
				if (!refresh(now)) return false;
				if (!detail::valid(p)) return fail(Error::invalid);
				auto before=prefs;
				State s=*this; s.prefs=p;
				if (!commit(s,now)) return false;
				// An appearance edit must not consume a short, deferred break.
				// Keep the unaffected half of a combined prompt when an interval changes.
				if (before.enabled!=p.enabled) {
						health.suspend();health.water=0;
				} else {
						const bool drink=(health.pending==2 || health.pending==4) && before.water==p.water;
						const bool stand=(health.pending==3 || health.pending==4) && before.stretch==p.stretch &&
								(health.first || p.followUp);
						if (before.stretch!=p.stretch) health.resetSeat();
						if (before.water!=p.water) health.water=0;
						health.pending=stand?(drink?4:3):(drink?2:0);
						if (!stand) health.first=false;
				}
				if (!p.followUp) health.follow=0;
				if (!permitted(now)) {health.pending=0;health.follow=0;}
				return true;
		}
		bool quiet(time_t now=std::time(nullptr)) const {
				return quietUntil>now && quietUntil-now<=3600;
		}
		bool suppressTimed(time_t now=std::time(nullptr)) const {
				return quiet(now) || (quietUntil && quietUntil<=now && quietUntil>now-now%60);
		}
		bool silence(bool on,time_t now=std::time(nullptr)) {
				if (!refresh(now)) return false;
				State s=*this; s.quietUntil=now+(on?3600:0);
				if (!commit(s,now)) return false;
				if (on) {health.pending=0;health.follow=0;}
				return true;
		}
		bool drank(time_t now=std::time(nullptr)) {
				if (!refresh(now)) return false;
				State s=*this;s.drinks=std::min(9999,s.drinks+1);
				if (!commit(s,now)) return false;
				health.water=0;
				if (health.pending==4) health.pending=3;
				else if (health.pending==2) health.pending=0;
				return true;
		}
		Draft parse(const std::wstring& title,time_t now=std::time(nullptr)) const {
				Draft d{title};
				if (title.empty() || title.size()>2048) return d;
				detail::Expression s(title);
				int relative=s.relative();
				if (relative>=0) {
						time_t target=now+time_t(relative)*60;
						if (relative && detail::validTime(target)) d.date=target;
						return d;
				}
				int minute=s.clock(prefs.offwork);
				if (minute<0) return d;
				// If the user leads with a complete day + time, ordinary text
				// afterwards (“交周五的值班表”, “核对每日数据”) is the task.
				// Keep explicit suffixes like “at 9 on Friday” and “每天重复”.
				if(s.end<s.s.size()){
						auto tail=s.spaces(s.end);
						while(s.ch(tail)==','||s.ch(tail)==L'、')tail=s.spaces(tail+1);
						bool qualifier=false;
						for(auto word:{L"每",L"工作日",L"重复",L"daily",L"weekly",L"weekdays",L"every ",L"repeat"})
								if(!s.s.compare(tail,std::wcslen(word),word)){qualifier=true;break;}
						if(!qualifier){
								detail::Expression lead(s.s.substr(0,s.end));
								time_t date=0;
								if(lead.weekday()>=0 || lead.has({L"今早",L"今天",L"今晚",L"明天",L"明早",L"明晚",L"明日",L"后天",
										L"每天",L"每日",L"工作日",L"today",L"tomorrow",L"daily",L"weekdays",L"weekly"}) ||
										lead.calendar(now,minute,date))s.s.resize(s.end);
						}
				}
				int wd=s.weekday();
				if (s.has({L"工作日",L"weekdays",L"every weekday"})) d.cadence=2;
				else if (s.has({L"每天",L"每日",L"daily",L"every day"})) d.cadence=1;
				else if (s.has({L"每周",L"每星期",L"每个星期",L"weekly"}) || (wd>=0 && s.has({L"every "}))) d.cadence=3;
				time_t explicitDate=0;
				if (s.calendar(now,minute,explicitDate)) {
						if (!explicitDate) return Draft{title};
						d.date=d.cadence==2?match(explicitDate,2,explicitDate,true):explicitDate;
						return d;
				}
				int delta=0;
				if (s.has({L"后天",L"day after tomorrow"})) delta=2;
				else if (s.has({L"明天",L"明早",L"明晚",L"明日",L"tomorrow"})) delta=1;
				else if (wd>=0) {
						delta=(wd+6)%7-(local(now).tm_wday+6)%7;
						if (delta<0 || s.has({L"下周",L"下星期"})) delta+=7;
				}
				time_t appointment=at(now,delta,minute), current=now-now%60;
				if (!appointment) return Draft{title};
				if (d.cadence==2) d.date=match(appointment,2,std::max(appointment,current),true);
				else if (appointment<current && !s.has({L"今天",L"今晚",L"今早",L"today"}))
						d.date=at(appointment,wd>=0?7:1,minute);
				else d.date=appointment;
				return d;
		}
		std::vector<Id> due(time_t now=std::time(nullptr)) const {
				std::vector<Id> ids;
				for (auto& n:notes) {
						if (n.completed) break;
						if (ready(n,now)) ids.push_back(n.id);
				}
				return ids;
		}
		// A long presentation must not outlive a snooze, completion or a
		// change of occurrence on a repeating note, even via another entry point.
		bool stillDue(const std::vector<Id>& ids,time_t now=std::time(nullptr)) const {
				for(Id id:ids){
						auto n=get(id);
						if(!n || !ready(*n,now))return false;
						for(auto when:offered)if(when.first==id && when.second!=n->date)return false;
				}
				return !ids.empty();
		}
		bool presented(const std::vector<Id>& ids,time_t now=std::time(nullptr)) {
				if (!refresh(now)) return false;
				State s=*this;bool changed=false;
				for (auto& n:s.notes) if (ready(n,now) && std::find(ids.begin(),ids.end(),n.id)!=ids.end()) {
						auto when=std::find_if(offered.begin(),offered.end(),[&](auto p){return p.first==n.id;});
						if (when!=offered.end() && when->second!=n.date) continue;
						n.stored=false; n.dismissed=n.lastShown!=0; n.lastShown=now;changed=true;
				}
				if (changed && !commit(s,now)) return false;
				offered.clear();nextOffer=lastTick+2;
				return true;
		}
		Alert tick(Scene scene,double t,double idle,time_t now=std::time(nullptr)) {
				if (t<0 || idle<0 || !std::isfinite(t) || !std::isfinite(idle) || !refresh(now)) return {};
				if (t<lastTick) {health.suspend();health.last=-1;nextOffer=coolUntil=0;}
				lastTick=t;
				currentScene=scene;
				if (!prefs.enabled || scene.locked) {health.suspend();return {};}
				bool suppress=scene.screenshot || scene.meeting || scene.fullscreen || quiet(now);
				if (wasSuppressed && !suppress) coolUntil=t+1.5;
				wasSuppressed=suppress;
				suppress=suppress || t<coolUntil;
				bool busy=scene.busy || canUndo(now) || t<nextOffer;
				auto ids=due(now);
				int kind=care(t,idle,now,suppress || scene.redacted || scene.tucked,busy || scene.ambientBusy || !ids.empty(),scene.showingCare);
				if (!busy && !suppress && idle<180 && !ids.empty()) {
						// The pending break would expire under the full personal card.
						// Closing that card early should not instantly summon another.
						health.pending=0;
						offered.clear();
						for (Id id:ids) offered.emplace_back(id,get(id)->date);
						return {1,std::move(ids)};
				}
				return {kind,{}};
		}

		// For the health page only. Both timers share a minimum delivery gap.
		struct BreakStatus {
				Scene scene;
				bool inHours, nextInHours;
				double drink, stretch; // seconds until eligible, -1 if not armed
		};
		BreakStatus breakStatus(time_t now=std::time(nullptr))const {
				const auto& h=health;
				double gap=h.last>=0 ? 1800-(lastTick-h.last) :
						(lastCare ? 1800-std::difftime(now,lastCare) : 0);
				auto wait=[gap](double s){return std::max({s,gap,0.});};
				double drink=prefs.water?wait(prefs.water*60-h.water):-1;
				double stretch=-1;
				if (prefs.stretch && !h.stretched) stretch=wait(prefs.stretch*60-h.seated);
				else if (h.follow) stretch=wait(h.follow-h.seated);
				if (h.pending==2 || h.pending==4) drink=0;
				if (h.pending==3 || h.pending==4) stretch=0;
				const double left=stretch<0?drink:drink<0?stretch:std::min(drink,stretch);
				return {currentScene,permitted(now),left<=0||permitted(now+time_t(std::ceil(left))),drink,stretch};
		}

		// A proposal is not a delivery. The window must first publish the card
		// and its speech bubble. Until then a transient failure may retry for 30 s.
		bool careShown(time_t now=std::time(nullptr)) {
				auto& h=health;
				if (!h.pending) return false;
				if (h.pending==2 || h.pending==4) h.water=0;
				h.pending=0;
				h.last=lastTick;
				if (h.first) {
						h.stretched=true;
						if (prefs.followUp) h.follow=h.seated+900;
				}
				State s=*this;s.lastCare=now;++s.reminders;
				if (!commit(s,now)) {
						// We did show it. Also enforce the limit in memory on I/O failure.
						lastCare=now;++reminders;
				}
				return true;
		}

private:
		// Keep presentation gates separate from the five-minute inactivity rule.
		int care(double t,double idle,time_t now,bool skip,bool busy,bool showing) {
				auto& h=health;
				if (!prefs.water && !prefs.stretch) {h.suspend();return 0;}
				// Process privacy and away transitions even between ordinary samples.
				if (!skip && idle<180 && h.sample>=0 && t-h.sample<0.39) return 0;
				double prev=h.sample<0?t:h.sample;
				h.sample=t;
				double pulse=t-idle;
				bool resumed=h.input<0 || pulse-h.input>=300;
				h.input=pulse;
				if (idle>=300 || resumed) {
						h.resetSeat();
						if (h.water>=prefs.water*60) h.water=0;
						if (idle>=300) return 0;
				}
				double elapsed=std::max(0.,t-(resumed?std::max(prev,pulse):prev));
				if (prefs.stretch) h.seated+=elapsed;
				if (prefs.water) h.water+=elapsed;
				// The schedule gates new offers. An entrance begun just before
				// closing time still needs its first readable frame acknowledged.
				// A privacy interruption still cancels that pending delivery.
				if (showing && h.pending && !skip && reminders<6) return 0;
				bool allowed=!skip && permitted(now) && reminders<6;
				if (!allowed || t>h.expires) h.pending=0;
				// Reading for 3–5 minutes: do not interrupt, but do not discard a
				// newly due break until the user actually reaches the away threshold.
				if (allowed && idle>=180) return 0;
				bool first=prefs.stretch && !h.stretched && h.seated>=prefs.stretch*60;
				bool water=prefs.water && h.water>=prefs.water*60;
				bool spaced=h.last>=0?t-h.last>=1800:(!lastCare || now-lastCare>=1800);
				bool follow=h.follow && h.seated>=h.follow && spaced;
				if (first || water || follow) {
						if (!spaced) return 0;
						// A skipped/expired first attempt starts a fresh interval. It must
						// not exhaust the entire sitting session or earn a follow-up.
						if (first) h.seated=0;
						if (follow) h.follow=0;
						if (water) h.water=0;
						if (!allowed) return 0;
						bool wantsWater=water || h.pending==2 || h.pending==4;
						bool wantsStretch=first || follow || h.pending==3 || h.pending==4;
						h.first=first || (h.pending && h.first);
						h.pending=wantsStretch?(wantsWater?4:3):2;
						h.expires=t+30;
				}
				return busy?0:h.pending;
		}
};

} // namespace paw
