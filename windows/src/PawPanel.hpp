#pragma once
#include "PawBook.hpp"
#include "PawPanelInk.hpp"
#include <commctrl.h>
#include <windowsx.h>
#include <functional>
#include <cwctype>
#include <ctime>

namespace paw {
class Panel {
		using Text=paper::Text;
		using Rect=paper::Rect;
		using Canvas=paper::Canvas;
		using RGB24=paper::RGB24;
		using Mark=paper::Mark;
		using Theme=paper::Theme;
		static constexpr int width=404;
		enum Page { List,Edit,Health,Appearance };
		enum Cmd { None,Close,NewNote,Water,Stretch,Drink,Quiet,HealthButton,OpenList,CompletedList,Sort,
				Complete,More,Modify,ConfirmErase,Erase,Keep,Undo,Front,ResetPlace,Pin,PutAway,ReturnWall,
				Snooze,Dismiss,Scroll,Save,Field,Never,Half,Hour,Manual,Repeat,Detect,Follow,Second,Reset,Shortcut,NextChoice,Reload,QuietHere,ResumeHere,
				ColorChoice=60,Tilt=70,Style=80,SizeSlider=90,LeftSlider,RightSlider,
				Schedule=100,Weekday=110,Segment=120,StepUp=140,StepDown=150,Option=160 };
		enum Paint { Plain,Chip,Selected,Primary,Danger,Subtle };
		struct Key {
				int id=0;
				Id row=0;
				bool operator==(const Key& b)const{return id==b.id&&row==b.row;}
		};
		struct Hit {Rect r;Key key;};
		struct Choice {Text text;int value;};
		struct Menu {
				int cmd=0;
				Id row=0;
				int selected=-1;
				Rect pos{};
				std::vector<Choice> items;
		};
		HWND win=nullptr,input=nullptr;
		HFONT editFont=nullptr;
		HBRUSH cardBrush=nullptr;
		Book* book=nullptr;
		bool dog=false,english=false,protect=false,selecting=false,suspended=false,composing=false,skip=false;
		bool sharing=false;
		bool toList=false,done=false,priority=true,undo=false,lastQuiet=false,lastReadOnly=false;
		Page page=List;
		Theme c;
		RECT anchor{};
		int height=353,scroll=0,content=0,view=118;
		float scale=1;
		uint64_t revision=0;
		time_t updateAt=0,healthChecked=0,shownQuietEnd=0;
		Text lastHealthHint;
		Id deleting=0,editing=0;
		Menu menu;
		Text error;
		Prefs options;
		Draft draft,initial,saveTarget,saveProposal;
		// In-memory only. At most one unsaved draft per open note plus the
		// quick-entry draft. Never write unsubmitted text to the notes file.
		struct PendingEdit {
				Id id;Draft before,after;int mode;bool calendar;DWORD start=0,end=0;
				std::vector<Draft> options;
				size_t choice=0;
		};
		std::vector<PendingEdit> pending;
		void pruneDrafts(){
				pending.erase(std::remove_if(pending.begin(),pending.end(),[&](const PendingEdit& item){
						auto* n=item.id?book->get(item.id):nullptr;
						return item.id && (!n||n->completed);
				}),pending.end());
		}
		bool hasDraft(Id id)const {
				return std::any_of(pending.begin(),pending.end(),[&](const PendingEdit& d){return id==d.id;});
		}
		void parkDraft(){
				if(page!=Edit||!keepDraft)return;
				keepDraft=false;
				if(!dirty())return;
				PendingEdit d{editing,initial,draft,source,showDate};
				if(source==Detect){d.options=std::move(choices);d.choice=chosen;}
				if(input)SendMessageW(input,EM_GETSEL,WPARAM(&d.start),LPARAM(&d.end));
				pending.push_back(std::move(d));
				pruneDrafts();
		}
		bool keepDraft=false,showDate=false,overdue=false,second=true,tracking=false;
		int source=Detect;
		std::vector<Draft> choices;
		size_t chosen=0;
		std::vector<Note> rows;
		std::vector<Id> queued;
		bool waiting(const Note& n)const {
				return std::find(queued.begin(),queued.end(),n.id)!=queued.end();
		}
		std::vector<int> heights;
		std::vector<Hit> hits;
		Key hot{},pressed{},focus{};
		int dragY=0,dragScroll=0,part=0;
		float dragTrack=114,grip=0;
		int paintedPreset=-1;
		int digits=0,value=0;
		int wheelField=0,wheelUnits=0;
		ULONGLONG lastDigit=0;

		Text tr(const wchar_t* zh,const wchar_t* en)const{return english?en:zh;}
		static Text num(int k){return std::to_wstring(k);}
		static Text two(int k){return (k<10?L"0":L"")+num(k);}
		static Text hm(int min){return two(min/60)+L":"+two(min%60);}
		static tm local(time_t v){tm result{};localtime_s(&result,&v);return result;}
		static int minute(time_t v){auto t=local(v);return t.tm_hour*60+t.tm_min;}
		int px(int v)const{return int(std::lround(scale*v));}
		int xOf(LPARAM l)const{return int(std::floor(GET_X_LPARAM(l)/scale));}
		int yOf(LPARAM l)const{return int(std::floor(GET_Y_LPARAM(l)/scale));}
		// The backing image exists only during a slider gesture. It contains the
		// blank sample board and stationary controls, never a user's note text.
		struct Buffer {
				HDC dc=nullptr;
				HBITMAP bitmap=nullptr;
				HGDIOBJ saved=nullptr;
				unsigned* data=nullptr;
				int w=0,h=0;
				Buffer()=default;
				Buffer(const Buffer&)=delete;
				Buffer& operator=(const Buffer&)=delete;
				void release(){
						if(dc && saved)SelectObject(dc,saved);
						if(bitmap)DeleteObject(bitmap);
						if(dc)DeleteDC(dc);
						dc=nullptr;bitmap=nullptr;saved=nullptr;data=nullptr;
				}
				~Buffer(){release();}
				bool fit(HDC dest,int cols,int rows){
						if(data && w==cols && h==rows)return true;
						release();
						BITMAPINFO info{};
						info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
						info.bmiHeader.biWidth=cols;info.bmiHeader.biHeight=-rows;
						info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
						void* bits=nullptr;
						dc=CreateCompatibleDC(dest);
						bitmap=CreateDIBSection(dest,&info,DIB_RGB_COLORS,&bits,nullptr,0);
						if(dc&&bitmap&&bits)saved=SelectObject(dc,bitmap);
						if(!saved){release();return false;}
						data=static_cast<unsigned*>(bits);w=cols;h=rows;
						return true;
				}
		} slidingBuffer;
		std::vector<unsigned> still;
		void invalidate(){still.clear();if(win)InvalidateRect(win,nullptr,FALSE);}
		void endGesture(){
				pressed={};slidingBuffer.release();
				std::vector<unsigned>().swap(still);
				if(win && GetCapture()==win)ReleaseCapture();
		}
		void theme(){
				c=Theme::current();
				if(cardBrush)DeleteObject(cardBrush);
				cardBrush=CreateSolidBrush(paper::native(c.card));
				invalidate();
		}
		void share(){
				if(!win)return;
				// EXCLUDEFROMCAPTURE on Windows 10 2004+, MONITOR for older systems.
				if(!SetWindowDisplayAffinity(win,protect?0x11u:0u)&&protect)
						SetWindowDisplayAffinity(win,1);
		}
		static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l) {
				auto p=reinterpret_cast<Panel*>(GetWindowLongPtrW(h,GWLP_USERDATA));
				if(m==WM_NCCREATE){
						p=static_cast<Panel*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
						p->win=h;
						SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(p));
				}
				if(!p)return DefWindowProcW(h,m,w,l);
				if(m==WM_NCDESTROY){SetWindowLongPtrW(h,GWLP_USERDATA,0);p->win=p->input=nullptr;
						return DefWindowProcW(h,m,w,l);}
				return p->dispatch(m,w,l);
		}
		static LRESULT CALLBACK editProc(HWND h,UINT m,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data){
				auto p=reinterpret_cast<Panel*>(data);
				if(m==WM_NCDESTROY)RemoveWindowSubclass(h,editProc,id);
				// The EDIT child has its own queue. Delayed keystrokes must not
				// submit a note or alter the draft while its parent is shielded.
				if((m==WM_KEYDOWN||m==WM_CHAR||m==WM_PASTE||m==WM_CUT||m==WM_CLEAR||
					m==WM_UNDO||m==WM_COPY||m==WM_CONTEXTMENU||m==WM_IME_COMPOSITION||
					m==WM_LBUTTONDOWN||m==WM_LBUTTONUP||m==WM_PRINT||m==WM_PRINTCLIENT)&&
				   (p->sharing||p->suspended||p->blockPrivateAction()))return 0;
				if(m==WM_LBUTTONDOWN&&p->menu.cmd)p->dismissMenu();
				if(m==WM_IME_STARTCOMPOSITION)p->composing=true;
				if(m==WM_SETFOCUS&&p->focus.id!=Field){p->focus={Field};p->digits=0;p->invalidate();}
				if(m==WM_IME_ENDCOMPOSITION){
						auto r=DefSubclassProc(h,m,w,l);
						p->composing=false;
						p->readText();
						return r;
				}
				if(!p->composing){
						if(m==WM_KEYDOWN&&(w==VK_RETURN||w==VK_ESCAPE||w==VK_TAB||p->menu.cmd)){
								p->key(w,l);return 0;
						}
						if(m==WM_CHAR&&(w==VK_RETURN||w==VK_ESCAPE||w==VK_TAB))return 0;
						if(m==WM_CHAR&&w==1){SendMessageW(h,EM_SETSEL,0,-1);return 0;}
				}
				return DefSubclassProc(h,m,w,l);
		}
		bool create(){
				if(win)return true;
				WNDCLASSEXW wc{sizeof(wc)};
				wc.hInstance=GetModuleHandleW(nullptr);
				wc.lpszClassName=L"Cat.PawNotes.Panel";
				wc.lpfnWndProc=proc;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
				if(!RegisterClassExW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
				if(!CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,wc.lpszClassName,L"Cat",WS_POPUP|WS_CLIPCHILDREN,
						anchor.left,anchor.top,1,1,nullptr,nullptr,wc.hInstance,this))return false;
				theme();share();
				return true;
		}
		void editControl(){
				if(page!=Edit){
						if(input){skip=true;DestroyWindow(input);input=nullptr;composing=skip=false;}
						return;
				}
				bool first=!input;
				if(first){
						input=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|ES_AUTOHSCROLL|WS_TABSTOP,
								0,0,1,1,win,reinterpret_cast<HMENU>(INT_PTR(20)),GetModuleHandleW(nullptr),nullptr);
						if(!input)return;
						SetWindowSubclass(input,editProc,1,reinterpret_cast<DWORD_PTR>(this));
						SendMessageW(input,EM_SETLIMITTEXT,4096,0);
						skip=true;SetWindowTextW(input,draft.title.c_str());skip=false;
				}
				auto old=editFont;
				editFont=paper::makeFont(px(16),false,false);
				SendMessageW(input,WM_SETFONT,WPARAM(editFont),TRUE);
				if(old)DeleteObject(old);
				SendMessageW(input,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,0);
				SendMessageW(input,EM_SETCUEBANNER,TRUE,LPARAM(english?L"Tomorrow at 9 am, bring an umbrella":L"明早 9 点，带上雨伞"));
				SetWindowPos(input,nullptr,px(30),px(64),px(290),px(24),SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
				if(first)SendMessageW(input,EM_SETSEL,0,-1);
		}
		Text pageTitle()const{
				if(page==Edit&&editing)return tr(L"编辑便签",L"Edit Note");
				if(page==Health)return tr(L"健康提醒",L"Health Reminders");
				if(page==Appearance)return tr(L"便签外观",L"Note Style");
				return tr(L"猫爪便签",L"Paw Notes");
		}
		static unsigned monitorDpi(HMONITOR monitor){
				using Fn=HRESULT(WINAPI*)(HMONITOR,int,UINT*,UINT*);
				unsigned x=96,y=96;
				HMODULE lib=LoadLibraryExW(L"shcore.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
				if(lib){
						auto f=reinterpret_cast<Fn>(GetProcAddress(lib,"GetDpiForMonitor"));
						if(f)f(monitor,0,&x,&y);
						FreeLibrary(lib);
				}
				return std::max(96u,x);
		}
		bool fitting=false;
		void fit(unsigned dpi=0){
				if(!win||fitting)return;
				fitting=true;
				HMONITOR monitor=MonitorFromRect(&anchor,MONITOR_DEFAULTTONEAREST);
				MONITORINFO mi{sizeof(mi)};
				if(!GetMonitorInfoW(monitor,&mi))SystemParametersInfoW(SPI_GETWORKAREA,0,&mi.rcWork,0);
				RECT area=mi.rcWork;InflateRect(&area,-8,-8);
				int base=page==List?235+view+((book->readOnly||undo||!error.empty())?46:0):
						page==Edit?191+(showDate?38:0)+(overdue?42:0):
						page==Health?477+(options.schedule==2?42:0):476;
				height=(menu.cmd==Repeat)?std::max(base,268):base;
				scale=std::min({(dpi?dpi:monitorDpi(monitor))/96.f,
								 (area.right-area.left)/float(width),(area.bottom-area.top)/float(height)});
				scale=std::max(.5f,scale);
				int w=px(width),h=px(height),x=(anchor.left+anchor.right-w)/2,y=(anchor.top+anchor.bottom-h)/2;
				LONG best=LONG_MAX;POINT target{};
				for(POINT pt: {POINT{x,anchor.top-h-6},POINT{anchor.left-w-6,y},POINT{anchor.right+6,y},POINT{x,anchor.bottom+6}}){
						int ax=std::max(area.left,std::min(pt.x,area.right-w));
						int ay=std::max(area.top,std::min(pt.y,area.bottom-h));
						RECT r{ax,ay,ax+w,ay+h},overlap{};
						IntersectRect(&overlap,&r,&anchor);
						LONG cost=(overlap.right-overlap.left)*(overlap.bottom-overlap.top);
						if(cost<best){best=cost;target={ax,ay};}
				}
				SetWindowTextW(win,pageTitle().c_str());
				SetWindowPos(win,HWND_TOPMOST,target.x,target.y,w,h,SWP_NOACTIVATE|SWP_NOOWNERZORDER);
				HRGN contour=CreateRoundRectRgn(0,0,w+1,h+1,px(36),px(36));
				if(contour&&!SetWindowRgn(win,contour,TRUE))DeleteObject(contour);
				editControl();
				invalidate();
				fitting=false;
		}
		void show(Page which,bool back){
				if(sharing||!book||!create())return;
				if(audioBlocked&&audioBlocked()){
					back=false;
					if(which==Edit||which==List){protectAudio();return;}
				}
				if(pressed.id)endGesture();
				if(which!=Edit)parkDraft();
				page=which;toList=back;deleting=0;wheelField=wheelUnits=0;
				menu={};error.clear();focus=pressed=hot={};digits=0;
				saveTarget=saveProposal={};
				hits.clear();suspended=false;
				if(page==List)refresh();else fit();
				if(sharing)return;
				if(!protect||!selecting){
						ShowWindow(win,SW_SHOW);
						if(protect)share();
						SetForegroundWindow(win);
						SetFocus(input?input:win);
						UpdateWindow(win);
				}else suspended=true;
		}
		void beginEdit(Id id,bool back){
				if(sharing||!book)return;
				if(audioBlocked&&audioBlocked()){protectAudio();return;}
				const auto* n=book->get(id);
				if(id&&(!n||n->completed))return;
				parkDraft();
				pruneDrafts();
				draft=initial=n?static_cast<const Draft&>(*n):Draft{};
				showDate=false;source=n?Manual:Detect;choices.clear();chosen=0;
				editing=id;
				bool restored=false;DWORD from=0,to=0;
				for(auto it=pending.begin();it!=pending.end();++it)if(it->id==id){
						// Only reinstate fields that were edited. Completing a cycle
						// or snoozing elsewhere must not restore a stale deadline.
						const auto& old=it->before;const auto& edit=it->after;
						if(edit.title!=old.title){initial.title=old.title;draft.title=edit.title;}
						if(edit.color!=old.color){initial.color=old.color;draft.color=edit.color;}
						if(edit.date!=old.date||edit.cadence!=old.cadence||
						   (initial.date==old.date&&initial.cadence==old.cadence)){
								initial.date=old.date;initial.cadence=old.cadence;
								draft.date=edit.date;draft.cadence=edit.cadence;
								source=it->mode;showDate=it->calendar;
								if(source==Detect&&it->choice<it->options.size()){
										choices=std::move(it->options);chosen=it->choice;
								}
						}
						restored=true;from=it->start;to=it->end;
						pending.erase(it);break;
				}
				overdue=n&&n->date&&n->date<=time(nullptr);
				keepDraft=true;
				if(input){skip=true;DestroyWindow(input);input=nullptr;skip=composing=false;}
				show(Edit,back);
				if(restored&&input)SendMessageW(input,EM_SETSEL,from,to);
		}
		void beginHealth(bool back){
				options=book->prefs;
				second=options.start2!=options.end2;
				if(!second){options.start2=Prefs{}.start2;options.end2=Prefs{}.end2;}
				part=0;
				show(Health,back);
		}
		void cancel(){
				if(menu.cmd){dismissMenu();return;}
				if(page==Edit)keepDraft=false;
				if(toList)show(List,false);else close();
		}
		void refresh(){
				if(page!=List||!book)return;
				pruneDrafts();
				rows=book->list(done,priority);
				const time_t end=book->quietEnd();
				if(end!=shownQuietEnd&&(pressed.id==Quiet||pressed.id==ResumeHere||pressed.id==QuietHere))endGesture();
				shownQuietEnd=end;
				undo=book->canUndo();revision=book->revision;lastQuiet=end!=0;lastReadOnly=book->readOnly;
				auto now=time(nullptr);updateAt=now+60-(now%60);
				content=0;heights.clear();queued=done?std::vector<Id>{}:book->waitingForWall(now);
				for(const auto& n:rows){
						int h=59;
						if(done&&paw::length(n.title)>17)h=107;
						heights.push_back(h);content+=h;
						if(n.date>now)updateAt=std::min(updateAt,n.date);
				}
				view=std::clamp(content,118,236);scroll=std::clamp(scroll,0,content-view>0?content-view:0);
				fit();
		}
		bool record(bool ok){
				if(ok){error.clear();if(changed)changed();}
				else{
						error=book->message(english);
						if(error.empty())error=tr(L"无法保存，请重试。",L"Could not save. Please retry.");
				}
				if(page==List)refresh();else invalidate();
				return ok;
		}
		void readText(){
				if(!input||page!=Edit||skip||composing)return;
				int len=GetWindowTextLengthW(input);
				Text t(size_t(len)+1,L'\0');
				t.resize(size_t(GetWindowTextW(input,t.data(),len+1)));
				draft.title=std::move(t);error.clear();
				detect();
				invalidate();
		}
		void detect(){
				if(source!=Detect)return;
				auto title=cleanTitle();
				bool picked=chosen>0&&chosen<choices.size();
				choices.clear();chosen=0;
				if(paw::length(title)<=45)choices=book->suggestions(title);
				if(picked)for(size_t i=0;i<choices.size();++i){
						if(choices[i].date==draft.date&&choices[i].cadence==draft.cadence){chosen=i;break;}
				}
				draft.date=choices.empty()?0:choices[chosen].date;
				draft.cadence=choices.empty()?0:choices[chosen].cadence;
		}
		Text cleanTitle()const{return normalizedTitle(draft.title);}
		static bool sameDraft(const Draft& a,const Draft& b){
				return a.title==b.title&&a.color==b.color&&a.date==b.date&&a.cadence==b.cadence;
		}
		bool dirty()const{return !sameDraft(draft,initial);}
		bool canReload()const{
			return page==List&&book&&book->readOnly&&!hasAttachedDraft();
		}
		bool blocked(int id)const{
			if(!book||!book->readOnly)return false;
			switch(id){
			case NewNote:return !hasDraft(0);
			case Water:case Stretch:case Drink:case Quiet:case Complete:case More:case ConfirmErase:
			case Erase:case Undo:case Pin:case PutAway:case ReturnWall:case Snooze:case Dismiss:
			case Save:case Front:case ResetPlace:return true;
			default:return false;
			}
		}
		Text warning()const{
				if(book&&book->readOnly)return tr(L"只读，请回纸盒重新读取。",L"Read-only. Reload from Paw Notes.");
				if(page==Edit){
						if(!editing&&std::count_if(book->notes.begin(),book->notes.end(),[](const Note& n){return !n.completed;})>=50)
								return tr(L"已有 50 张待办，先完成或删除一张。",L"50 open notes. Finish or delete one first.");
						const auto title=cleanTitle();bool visible=false;
						int n=paw::length(title,&visible);
						if(n<0)return tr(L"文字不完整，请重新粘贴。",L"Incomplete text. Please paste again.");
						if(!title.empty()&&!visible)return tr(L"请写入可见的文字或表情。",L"Enter visible text or emoji.");
						if(n>45)return tr(L"请缩短到 45 字以内。",L"Keep your note to 45 characters.");
						if(!title.empty()&&!detail::valid(Draft{title}))
							return tr(L"旧版无法读取，请减少组合字符。",L"Shorten combined characters for older versions.");
				}
				if(page==Health){
						if(options.schedule==2&&!options.weekdays)return tr(L"请选择至少一天。",L"Choose at least one day.");
						if(options.start1>=options.end1||(second&&options.start2>=options.end2))
								return tr(L"结束时间须晚于开始时间。",L"End times must follow start times.");
						if(second&&options.end1>options.start2)return tr(L"时段二应在时段一结束后。",L"Start the second range after the first.");
				}
				return {};
		}
		void commit(){
				if(composing||menu.cmd||!warning().empty())return;
				if(page==Edit){
						Draft p=draft;p.title=cleanTitle();
						if(p.title.empty())return;
						auto now=time(nullptr);
						if(editing){
								if(!book->refresh(now)){record(false);return;}
								// A snooze or a new occurrence can arrive while typing.
								if(auto* n=book->get(editing);n&&!n->completed){
										bool conflict=false;
										if(p.title==initial.title)p.title=n->title;
										else if(n->title!=initial.title&&p.title!=n->title)conflict=true;
										if(p.color==initial.color)p.color=n->color;
										else if(n->color!=initial.color&&p.color!=n->color)conflict=true;
										if(p.date==initial.date&&p.cadence==initial.cadence){
												p.date=n->date;p.cadence=n->cadence;
										}else if((n->date!=initial.date||n->cadence!=initial.cadence)&&
										         (p.date!=n->date||p.cadence!=n->cadence))conflict=true;
										// A second Save confirms only the versions shown at the warning.
										if(conflict){
												auto msg=tr(L"便签已更新，再次保存将覆盖冲突项。",L"Note changed. Save again to replace.");
												if(error!=msg||!sameDraft(saveTarget,*n)||!sameDraft(saveProposal,p)){
														saveTarget=*n;saveProposal=p;error=msg;invalidate();return;
												}
										}
								}
						}
						if(record(book->save(editing,p,now))){
								if(!editing)toList=false;
								cancel();
						}
				}else if(page==Health||page==Appearance){
						Prefs p=book->prefs;
						if(page==Health){
								p=options;p.enabled=book->prefs.enabled;
								p.percent=book->prefs.percent;p.style=book->prefs.style;p.left=book->prefs.left;p.right=book->prefs.right;
								if(!second)p.start2=p.end2=0;
						} else {p.percent=options.percent;p.left=options.left;p.right=options.right;p.style=options.style;}
						if(record(book->settings(p)))cancel();
				}
		}
		Text repeatText(int cadence)const{
				switch(cadence){
						case 1:return tr(L"每天",L"Daily");
						case 2:return tr(L"工作日",L"Workdays");
						case 3:return tr(L"每周",L"Weekly");
						default:return tr(L"单次",L"Once");
				}
		}
		Text interval(int n)const {return n?num(n)+tr(L" 分钟",L" min"):tr(L"关",L"Off");}
		Text details(time_t date,int cadence)const{
				return paw::label(date,english)+(cadence?L" · "+repeatText(cadence):Text{});
		}
		void registerHit(Key key,Rect r,Canvas& a){
				if(blocked(key.id))return;
				int y=std::max(a.clipTop,r.y),h=std::min(a.clipBottom,r.y+r.h)-y;
				if(h>0&&(!menu.cmd||key.id>=Option))hits.push_back({{r.x,y,r.w,h},key});
		}
		void button(Canvas& a,int id,Rect r,const Text& label,Paint style=Plain,Id row=0,RGB24 ink=0,
								float size=13,int symbol=-1,bool on=true,UINT align=DT_CENTER){
				Key k{id,row};
				on=on&&!blocked(id);
				bool over=on&&k==hot,down=over&&k==pressed;
				// Both lines are one interactive row with one keyboard stop.
				if(on)registerHit(k,page==List&&id==Modify?Rect{r.x,r.y,r.w,51}:r,a);
				RGB24 fg=ink?ink:c.ink,bg=c.sheet;
				switch(style){
				case Plain:break;
				case Chip:bg=c.soft;break;
				case Selected:fg=ink?ink:c.accent;bg=paper::blend(c.sheet,c.accent,10);break;
				case Primary:bg=c.accent;fg=c.onAccent;break;
				case Danger:fg=c.danger;bg=paper::blend(c.sheet,c.danger,12);break;
				case Subtle:bg=paper::blend(c.pool,c.water,9);fg=c.water;break;
				}
				if(!on){fg=paper::blend(fg,c.sheet,42);bg=paper::blend(bg,c.sheet,42);}
				if(over)bg=paper::blend(bg,fg,down?18:9);
				bool outline=style==Selected||(on&&focus==k);
				if(style!=Plain||over||outline)a.box(r,bg,10,c.accent,outline?1.f:0.f);
				if(symbol>=0){
						a.mark(Mark(symbol),label.empty()?r.x+r.w/2:r.x+r.w-15,r.y+r.h/2,fg,14);
						if(!label.empty())r.w-=23;
				}
				a.label(label,r,fg,size,true,align);
		}
		void colored(Canvas& a,Rect b,int color,bool selected,bool task,int id,Id row=0){
				Key k{id,row};
				if(!task||!selected)registerHit(k,b,a);
				float x=float(b.x+b.w/2),y=float(b.y+b.h/2);
				RGB24 tint=c.tape[std::clamp(color,0,3)];
				RGB24 edge=hot==k||focus==k?c.accent:paper::blend(tint,c.ink,45);
				if(task)tint=paper::blend(c.sheet,tint,selected?70:28);
				if(selected&&!task)edge=0x4d4742;
				a.dot(x-10,y-10,20,20,edge);
				float rr=selected||hot==k?8:9;
				a.dot(x-rr,y-rr,rr*2,rr*2,tint);
				if(selected)a.mark(Mark::check,int(x),int(y),0x362f26);
		}
		void careCard(Canvas& a,bool water){
				int x=water?17:207;
				auto ink=water?c.water:c.stretch;
				a.box({x,56,180,76},water?c.pool:c.leaf,13);
				a.mark(water?Mark::water:Mark::leaf,x+19,77,ink,15);
				a.label(water?tr(L"喝水",L"Water"):tr(L"久坐",L"Stretch"),{x+34,62,58,30},ink,14,true);
				button(a,water?Water:Stretch,{x+89,62,87,31},interval(water?book->prefs.water:book->prefs.stretch),
							 Plain,0,ink,12.5f,int(Mark::down));
				if(water) {
						auto number=num(book->drinks);
						a.label(english?number+L" today":L"今日已喝 "+number+L" 次",{x+14,95,113,28},ink,12.5f);
						button(a,Drink,{x+128,96,41,27},L"+1",Subtle);
				} else {
						a.label(tr(L"停用键鼠 5 分钟重计",L"Resets after 5 min idle"),{x+14,95,159,28},ink,12.5f);
				}
		}
		void drawRow(Canvas& a,const Note& n,int y,int h){
				bool due=n.date&&n.date<=time(nullptr);
				if(n.id==deleting){
						a.label(!done&&n.cadence?tr(L"删除整张周期便签？",L"Delete this recurring note?"):
											tr(L"删除这张便签？",L"Delete this note?"),{23,y+7,198,22},c.ink,13,true);
						a.label(n.title,{23,y+29,198,20},c.detail,12);
						button(a,Keep,{225,y+13,72,32},tr(L"取消",L"Cancel"),Plain,n.id);
						button(a,Erase,{302,y+13,78,32},tr(L"删除",L"Delete"),Danger,n.id);
						return;
				}
				colored(a,{13,y+8,38,42},n.color,done,true,Complete,n.id);
				if(done){
						a.label(n.title,{56,y+7,280,h-32},c.detail,14,false,DT_LEFT,true);
						a.label(paw::label(n.completed,english),{56,y+h-26,288,19},c.detail,12);
						button(a,ConfirmErase,{345,y+11,36,36},L"",Plain,n.id,c.detail,14,int(Mark::trash));
				}else{
						button(a,Modify,{56,y+4,285,30},n.title,Plain,n.id,c.ink,14,-1,true,DT_LEFT);
						button(a,More,{345,y+11,36,36},L"",Plain,n.id,c.detail,14,int(Mark::more));
						Text meta;
						if(hasDraft(n.id))meta+=tr(L"草稿 · ",L"Draft · ");
						if(n.pinned)meta+=tr(L"置顶 · ",L"Pinned · ");
						if(waiting(n))meta+=tr(L"等空位 · ",L"Queued · ");
						else if(n.stored&&(!due||n.dismissed))meta+=tr(L"已收纳 · ",L"In box · ");
						if(due)meta+=tr(L"已到点 · ",L"Due · ");
						meta+=details(n.date,n.cadence);
						a.label(meta,{56,y+31,288,21},due?c.accent:c.detail,12);
				}
		}
		void drawList(Canvas& a){
				button(a,NewNote,{249,12,102,31},hasDraft(0)?tr(L"继续写",L"Resume"):tr(L"＋ 写一张",L"+ New Note"),Primary);
				careCard(a,true);careCard(a,false);
				bool silent=shownQuietEnd!=0;
				const bool local=book->localQuiet()||(!silent&&book->readOnly);
				button(a,local?(silent?ResumeHere:QuietHere):Quiet,{17,140,141,30},silent?tr(L"结束静默",L"End Quiet Time"):
						local?tr(L"本次静默 1 小时",L"Quiet here · 1 h"):tr(L"会议静默 1 小时",L"Quiet for 1 hour"),
							 silent?Selected:Plain,0,c.detail,12.5f,int(silent?Mark::bell:Mark::muted));
				if(silent)a.label((local?tr(L"本次至 ",L"To "):tr(L"至 ",L"Until "))+hm(minute(shownQuietEnd)),{158,140,91,30},c.detail,12,false,DT_CENTER);
				button(a,HealthButton,{250,140,137,30},tr(L"健康设置",L"Health Settings"),Plain,0,c.detail,12.5f,int(Mark::tune));
				a.box({18,178,368,1},c.rule);
				auto count=std::count_if(book->notes.begin(),book->notes.end(),[](const Note& n){return !n.completed;});
				button(a,OpenList,{16,188,84,29},tr(L"待办 ",L"Open ")+num(int(count)),done?Plain:Selected);
				button(a,CompletedList,{104,188,112,29},tr(L"已完成 · 7 天",L"Done · 7 days"),done?Selected:Plain);
				if(!done)button(a,Sort,{281,188,106,29},priority?tr(L"优先顺序",L"Priority"):tr(L"最新创建",L"Newest"),
												 Plain,0,c.detail,12.5f,int(Mark::sort));
				if(rows.empty()){
						a.label(done?tr(L"近 7 天还没有已完成的便签",L"No notes completed in the last 7 days"):
												 tr(L"盒里没有待办",L"No open notes"),{20,254,364,25},c.detail,14,false,DT_CENTER);
						if(!done)button(a,NewNote,{114,284,176,30},tr(L"写下第一张便签",L"Write a Note"),Plain,1,c.accent);
				}else{
						auto state=a.g.Save();
						a.g.SetClip(Gdiplus::Rect(13,222,378,view));
						a.clipTop=222;a.clipBottom=222+view;
						int y=222-scroll;
						for(size_t j=0;j<rows.size()&&y<a.clipBottom;++j){
								int h=heights[j];
								if(y+h>222){
										if(j)a.box({23,y,355,1},c.rule);
										drawRow(a,rows[j],y,h);
								}
								y+=h;
						}
						if(content>view){
								int h=barHeight();
								a.box({384,222+(view-h)*scroll/(content-view),5,h},paper::blend(c.sheet,c.detail,48),2.5f);
								registerHit({Scroll},{381,222,11,view},a);
						}
						a.g.Restore(state);a.clipTop=0;a.clipBottom=1000;
				}
				if(book->readOnly||!error.empty()||undo){
						int y=view+227;
						a.box({17,y,370,39},c.soft,11);
						if(book->readOnly){
							if(canReload()){
								auto hint=error.empty()?tr(L"只读。请确认文件后重读。",L"Read-only. Check files and reload."):error;
								a.label(hint,{27,y,243,39},c.danger,12);
								button(a,Reload,{274,y+4,103,31},tr(L"重新读取",L"Reload"),Chip,0,c.accent,12.5f);
							}else a.label(tr(L"只读。请先复制旧签草稿，再取消编辑。",L"Read-only. Copy pending edits, then cancel editing."),{25,y,354,39},c.danger,12);
						}else if(!error.empty())a.label(error,{28,y,348,39},c.danger,12.5f);
						else{
								a.label(tr(L"已完成一张便签",L"Note completed"),{30,y,230,39},c.ink);
								button(a,Undo,{294,y+4,86,31},tr(L"撤销",L"Undo"),Plain,0,c.accent,13,int(Mark::back));
						}
				}
		}
		void timeBox(Canvas& a,Rect r,int index,int n,bool enabled=true){
				bool calendar=page==Edit;
				int begin=calendar?0:index*2;
				int count=calendar?5:2;
				int active=std::clamp(part-begin,0,count-1);
				auto ink=enabled?c.ink:paper::blend(c.detail,c.card,50);
				a.box(r,c.soft,8,c.rule,1);
				int x=r.x+(calendar?8:7);
				auto dt=local(draft.date);
				int dateValues[5]={dt.tm_year+1900,dt.tm_mon+1,dt.tm_mday,n/60,n%60};
				for(int j=0;j<count;++j){
						int col=calendar?j:j+3;
						int w=col==0?43:calendar?29:31;
						Key k{Segment+begin+j};
						Rect segment{x,r.y+3,w,r.h-6};
						if(enabled)registerHit(k,{x-4,r.y,w+9,r.h},a);
						if(enabled&&(focus==k||hot==k))
								a.box(segment,paper::blend(c.sheet,c.accent,15),5,c.accent,focus==k?1.f:0.f);
						auto disp=col?two(dateValues[col]):num(dateValues[col]);
						if(enabled&&focus==k&&digits)disp=num(value);
						a.label(disp,segment,ink,13,true,DT_CENTER);
						x+=w;
						if(j+1<count){
								int gap=col==2?16:9;
								a.label(col<2?L"/":col==3?L":":L"",{x,r.y,gap,r.h},ink,12,false,DT_CENTER);
								x+=gap;
						}
				}
				for(int i=0;i<2;++i){
						Rect ar{r.x+r.w-26,r.y+i*r.h/2,26,r.h/2};
						Key k{(i?StepDown:StepUp)+begin+active};
						if(enabled)registerHit(k,ar,a);
						a.mark(i?Mark::down:Mark::up,ar.x+13,ar.y+ar.h/2,(enabled&&hot==k)?c.accent:ink,11);
				}
		}
		void drawEdit(Canvas& a){
				for(int i=0;i<4;++i)colored(a,{232+i*29,13,28,28},i,draft.color==i,false,ColorChoice+i);
				Rect field{17,53,370,44};
				registerHit({Field},field,a);
				a.box(field,c.card,10,GetFocus()==input?paper::blend(c.rule,c.accent,40):c.rule,1);
				int len=std::max(0,paw::length(cleanTitle()));
				a.label(num(len)+L"/45",{324,53,51,44},len>45?c.danger:c.detail,12,false,DT_RIGHT);
				button(a,Never,{16,104,70,30},tr(L"不提醒",L"None"),draft.date?Chip:Selected);
				button(a,Half,{90,104,55,30},L"+30m",source==Half?Selected:Chip);
				button(a,Hour,{149,104,46,30},L"+1h",source==Hour?Selected:Chip);
				button(a,Manual,{199,104,100,30},tr(L"日期与时间",L"Date & Time"),draft.date&&(source==Manual||source==Detect)?Selected:Chip);
				button(a,Repeat,{303,104,85,30},draft.cadence?repeatText(draft.cadence):tr(L"重复",L"Repeat"),
							 draft.cadence?Selected:Chip,0,0,12,int(Mark::down));
				if(showDate){
						a.label(tr(L"提醒时间",L"Remind me"),{20,141,100,30},c.ink,13,true);
						timeBox(a,{132,141,252,30},0,minute(draft.date));
				}
				int y=145+(showDate?38:0);
				auto invalid=warning();
				Text feedback=invalid.empty()?error:invalid;
				bool warn=!feedback.empty();
				if(feedback.empty()){
						time_t first=editing&&draft.date==initial.date&&draft.cadence==initial.cadence?
								draft.date:book->firstReminder(draft);
						if(first)feedback=first<=time(nullptr)?tr(L"已到点 · ",L"Due · "):tr(L"提醒 · ",L"Remind · ");
						feedback+=details(first,draft.cadence);
				}
				if(!warn&&source==Detect&&choices.size()>1){
						button(a,NextChoice,{16,y,63,33},num(int(chosen+1))+L"/"+num(int(choices.size()))+L" ›",Chip,0,0,12);
						a.label(details(draft.date,draft.cadence),{85,y,206,34},c.detail,12.f,true);
				}else a.label(feedback,{20,y,268,34},warn?c.danger:c.detail,12.5f,true);
				button(a,Save,{296,y,92,33},editing?tr(L"保存",L"Save"):tr(L"贴上",L"Add"),Primary,0,0,13,int(Mark::enter),
							 !composing&&len>0&&invalid.empty());
				if(overdue){
						bool on=!dirty();
						button(a,Complete,{16,y+42,120,30},tr(L"完成",L"Done"),Chip,editing,0,12.5f,-1,on);
						button(a,Snooze,{142,y+42,120,30},tr(L"10 分钟后提醒",L"Snooze 10 min"),Chip,editing,0,12.5f,-1,on);
						button(a,Dismiss,{268,y+42,120,30},tr(L"贴回墙上",L"Back on Wall"),Chip,editing,0,12.5f,-1,on);
				}
		}
		void check(Canvas& a,int cmd,Rect r,const Text& text,bool value,bool enabled=true){
				Key k{cmd};
				if(enabled)registerHit(k,r,a);
				auto fg=enabled?c.ink:paper::blend(c.detail,c.card,46);
				Rect tick{r.x,r.y+(r.h-16)/2,16,16};
				a.box(tick,value?c.accent:c.card,4,hot==k||focus==k?c.accent:c.rule,1);
				if(value)a.mark(Mark::check,tick.x+8,tick.y+8,c.onAccent,13);
				a.label(text,{r.x+23,r.y,r.w-23,r.h},fg,12.5f);
		}
		Text healthHint(time_t now)const{
				const auto& p=book->prefs;
				if(!p.enabled)return tr(L"请先开启猫爪便签",L"Enable Paw Notes first");
				if(options.stretch!=p.stretch||options.water!=p.water||options.followUp!=p.followUp||
				   options.schedule!=p.schedule||options.weekdays!=p.weekdays||
				   options.start1!=p.start1||options.end1!=p.end1||
				   (second?options.start2:0)!=p.start2||(second?options.end2:0)!=p.end2)
						return tr(L"保存后生效",L"Save to apply changes");
				if(!p.water&&!p.stretch)return tr(L"两项提醒已关闭",L"Both reminders are off");
				if(book->reminders>=6)return tr(L"今日已提醒 6 次，明天继续",L"Daily limit reached");
				if(book->quiet(now))return tr(L"会议静默中，暂不提醒",L"Quiet time is on");
				auto st=book->breakStatus(now);
				if(!st.inHours)return tr(L"当前不在提醒时段",L"Outside reminder hours");
				if(st.scene.meeting)return tr(L"检测到外部声音或会议，暂不提醒",L"Audio or meeting active");
				if(st.scene.redacted)return tr(L"防窥模式中，暂不提醒",L"Privacy mode is on");
				if(st.scene.tucked)return tr(L"桌宠侧趴中，暂不提醒",L"Cat is tucked away");
				if(st.scene.fullscreen||st.scene.screenshot||st.scene.locked)
						return tr(L"全屏或桌宠隐藏中，暂不提醒",L"Full screen or Cat hidden");
				if(st.drink<0&&st.stretch<0)return tr(L"离开键鼠 5 分钟后重计久坐",L"Resets after 5 min away");
				if(!st.drink||!st.stretch)return tr(L"已到提醒时间，请收起窗口",L"Due now · close this panel");
				if(!st.nextInHours)return tr(L"预计到点时不在提醒时段",L"Next due outside reminder hours");
				double seconds=st.stretch<0?st.drink:st.drink<0?st.stretch:std::min(st.drink,st.stretch);
				int left=int(std::ceil(seconds/60));
				Text what=st.drink==st.stretch?tr(L"起身喝水",L"Stretch & sip"):
						  st.drink==seconds?tr(L"喝水",L"Water"):tr(L"起身活动",L"Stretch");
				return english?what+L" in ~"+num(left)+L" min":L"约 "+num(left)+L" 分钟后提醒"+what;
		}
		void drawHealth(Canvas& a){
				a.label(tr(L"今日提醒 ",L"Today ")+num(book->reminders)+L" / 6",{227,10,124,34},c.detail,12.5f,false,DT_RIGHT);
				bool custom=options.schedule==2;
				int dy=custom?42:0;
				a.box({17,55,370,132},c.card,12,c.rule,1);
				for(int i=0;i<2;++i){
						RGB24 ink=i?c.stretch:c.water;
						a.mark(i?Mark::leaf:Mark::water,39,79+i*42,ink);
						a.label(i?tr(L"久坐提醒",L"Stretch"):tr(L"喝水提醒",L"Water"),{55,63+i*42,196,32},ink,14,true);
						button(a,i?Stretch:Water,{264,63+i*42,112,32},interval(i?options.stretch:options.water),Chip,0,ink,13,int(Mark::down));
				}
				a.box({30,145,344,1},c.rule);
				check(a,Follow,{31,152,345,28},tr(L"持续操作时再提醒一次，至少间隔 30 分钟",L"If still active, remind once more after 30 min"),
							options.followUp,options.stretch>0);
				a.label(tr(L"提醒日期和时段",L"Reminder Schedule"),{20,199,320,23},c.ink,14,true);
				Text schedules[]={tr(L"每天",L"Daily"),tr(L"工作日",L"Workdays"),tr(L"自定星期",L"Custom")};
				for(int i=0;i<3;++i)button(a,Schedule+i,{16+i*125,227,122,31},schedules[i],options.schedule==i?Selected:Chip);
				if(custom){
						const wchar_t* days[]={L"Mo",L"Tu",L"We",L"Th",L"Fr",L"Sa",L"Su"};
						for(int i=0;i<7;++i)button(a,Weekday+i,{16+i*54,266,48,31},
								english?Text(days[i]):Text(1,L"一二三四五六日"[i]),options.weekdays&(1<<((i+1)%7))?Selected:Chip);
				}
				a.box({17,270+dy,370,90},c.card,12,c.rule,1);
				a.label(tr(L"时段一",L"First"),{33,281+dy,89,28},c.ink);
				check(a,Second,{31,319+dy,95,28},tr(L"时段二",L"Second"),second);
				for(int i=0;i<4;++i)timeBox(a,{126+(i%2)*139,281+dy+(i/2)*39,106,28},i,minutes(i),i<2||second);
				for(int i=0;i<2;++i)a.line(242.f,295.f+dy+39*i,255.f,295.f+dy+39*i,c.detail);
				a.label(tr(L"下班时间",L"Workday Ends"),{20,375+dy,228,22},c.ink,14,true);
				a.label(tr(L"仅用于便签，提前 10 分钟提醒",L"Notes only · 10 minutes before"),{20,397+dy,240,20},c.detail,12);
				timeBox(a,{265,381+dy,106,28},4,options.offwork);
				auto invalid=warning();
				auto hint=invalid.empty()?error:invalid;
				healthChecked=time(nullptr);
				lastHealthHint=healthHint(healthChecked);
				a.label(hint.empty()?lastHealthHint:hint,
								{19,430+dy,269,34},hint.empty()?c.detail:c.danger,12.5f);
				button(a,Save,{296,430+dy,92,34},tr(L"保存",L"Save"),Primary,0,0,13,-1,invalid.empty());
		}
		int& minutes(int i){
				switch(i){case 0:return options.start1;case 1:return options.end1;case 2:return options.start2;
									case 3:return options.end2;default:return options.offwork;}
		}
		int& slider(int i){return i==SizeSlider?options.percent:(i==LeftSlider?options.left:options.right);}
		static constexpr int angles[4][2]={{-4,3},{0,0},{9,-9},{-9,9}};
		int preset() const {
				for(int i=0;i<4;++i)
						if(options.left==angles[i][0]&&options.right==angles[i][1])return i;
				return -1;
		}
		float trackX(int id){
				const int v=slider(id);
				return 114.f+205.f*(id==SizeSlider?v-80:v+15)/(id==SizeSlider?70.f:30.f);
		}
		void drawSlider(Canvas& a,int id){
				const int y=id==SizeSlider?265:id==LeftSlider?353:390;
				const float x=pressed.id==id?dragTrack:float(trackX(id));
				Key k{id};
				a.box({112,y-2,209,5},c.rule,2.5f);a.box({112,y-2,int(std::lround(x))-110,5},c.accent,2.5f);
				a.dot(x-10.f,y-9.f,20,20,c.rule);
				a.dot(x-10.f,y-10.f,20,20,focus==k||hot==k?c.accent:c.rule);
				a.dot(x-9.f,y-9.f,18,18,c.card);
				a.label(num(slider(id))+(id==SizeSlider?L"%":L"°"),{330,y-15,53,30},c.detail,13,true,DT_RIGHT);
		}
		void drawSamples(Canvas& a,unsigned sheets=3){
				if(!sample)return;
				auto saved=a.g.Save();a.g.TranslateTransform(17.f,54.f);
				NotePreview p(options);
				p.sheets=sheets;
				const float t=(dragTrack-114.f)/205.f;
				const auto precise=[](float v){return std::abs(v-std::round(v))<.0001f?std::round(v):v;};
				if(pressed.id==SizeSlider)p.size=precise(80.f+70.f*t);
				if(pressed.id==LeftSlider)p.tiltL=precise(30.f*t-15.f);
				if(pressed.id==RightSlider)p.tiltR=precise(30.f*t-15.f);
				sample(a.g,p,english);
				a.g.Restore(saved);
		}
		void tiltButton(Canvas& a,int i){
				const auto caption=i==0?tr(L"自然",L"Natural"):i==1?tr(L"水平",L"Level"):
													 i==2?tr(L"内倾",L"Inward"):tr(L"外倾",L"Outward");
				button(a,Tilt+i,{106+71*i,298,69,32},caption,i==preset()?Selected:Chip,0,0,12);
		}
		void drawAppearance(Canvas& a){
				Rect area{17,54,370,144};
				a.box(area,c.soft,13,c.rule,1);
				auto saved=a.g.Save();
				a.g.TranslateTransform(17.f,54.f);
				for(int y=12;y<144;y+=15)for(int x=12;x<365;x+=15)a.dot(float(x),float(y),1.5f,1.5f,paper::blend(c.soft,c.detail,17));
				a.g.Restore(saved);
				if(!sliderId(pressed.id))drawSamples(a);
				// An angle slider moves only one note. Cache its neighbour in the still layer.
				else if(pressed.id!=SizeSlider)drawSamples(a,pressed.id==LeftSlider?2u:1u);
				a.label(tr(L"纸张样式",L"Paper"),{21,210,84,32},c.ink);
				a.label(tr(L"粘贴角度",L"Tilt"),{21,298,84,32},c.ink);
				Text names[]={tr(L"胶带",L"Tape"),tr(L"猫耳",L"Kitty"),tr(L"手账",L"Journal"),tr(L"大字",L"Bold")};
				for(int i=0;i<4;++i){
						button(a,Style+i,{106+71*i,210,69,32},names[i],options.style==i?Selected:Chip,0,0,12);
						tiltButton(a,i);
				}
				a.box({19,288,366,1},c.rule);a.box({19,415,366,1},c.rule);
				Text labels[]={tr(L"便签大小",L"Note size"),tr(L"左侧角度",L"Left note"),tr(L"右侧角度",L"Right note")};
				for(int i=0;i<3;++i){
						int y=i==0?265:(i==1?353:390);
						Key k{SizeSlider+i};
						registerHit(k,{104,y-15,225,30},a);
						a.label(labels[i],{21,y-15,84,30},c.ink);
						if(pressed.id!=k.id)drawSlider(a,k.id);
				}
				button(a,Reset,{17,427,93,33},tr(L"恢复默认",L"Reset"),Chip);
				if(book->readOnly)a.label(tr(L"只读，请回纸盒重读。",L"Read-only. Reload notes."),{112,427,178,33},c.danger,12);
				else if(!error.empty())a.label(error,{112,427,178,33},c.danger,12);
				else if(shortcut)button(a,Shortcut,{138,427,128,33},tr(L"设置快捷键",L"Set Shortcut"),Plain,0,c.detail,12.5f);
				button(a,Save,{294,427,93,33},tr(L"保存",L"Save"),Primary);
		}
		void openMenu(Key k){
				auto at=std::find_if(hits.begin(),hits.end(),[&](const Hit& h){return h.key==k;});
				if(at==hits.end())return;
				Menu pop;
				pop.cmd=k.id;pop.row=k.row;
				int width=131;
				auto add=[&](int id,Text name){pop.items.push_back({name,id});};
				if(k.id==Water||k.id==Stretch){
						const auto& p=page==List?book->prefs:options;
						pop.selected=k.id==Water?p.water:p.stretch;
						for(int m:{0,45,60,90,120,150})add(m,interval(m));
				}else if(k.id==Repeat){
						width=english?185:155;pop.selected=draft.cadence;
						for(int j=0;j<4;++j)add(j,repeatText(j));
						add(Detect,tr(L"从正文识别时间",L"Detect Time in Text"));
				}else if(k.id==Sort){
						add(1,tr(L"优先顺序",L"Priority"));add(0,tr(L"最新创建",L"Newest"));pop.selected=priority;
				}else if(k.id==More){
						auto n=book->get(k.row);
						if(!n)return;
						width=english?240:174;
						add(Modify,tr(L"编辑便签…",L"Edit Note…"));
						int status=wallStatus?wallStatus(k.row):0;
						if(status>0)add(Front,tr(L"移到最上层",L"Bring to Front"));
						if(status>1)add(ResetPlace,tr(L"恢复默认位置",L"Reset Position"));
						if(n->date&&n->date<=time(nullptr)){
								add(Snooze,tr(L"10 分钟后提醒",L"Snooze for 10 Minutes"));
								add(Dismiss,tr(L"贴回墙上",L"Back on Wall"));
								if(!n->stored||!n->dismissed)add(PutAway,tr(L"收纳并静默本次",L"Put Away and Mute This Time"));
						}else if(n->stored)add(ReturnWall,tr(L"贴回墙上",L"Back on Wall"));
						else add(PutAway,tr(L"收纳到盒里",L"Put Away"));
						add(Pin,n->pinned?tr(L"取消置顶",L"Unpin"):tr(L"置顶",L"Pin"));
						add(ConfirmErase,tr(L"删除…",L"Delete…"));
				}
				if(pop.items.empty())return;
				int h=int(pop.items.size())*29+12;
				int x=std::max(8,at->r.x+at->r.w-width),y=at->r.y+at->r.h+3;
				if(k.id==Repeat)y=103;
				else if(y+h+8>height)y=std::max(8,at->r.y-h-3);
				pop.pos={x,y,width,h};
				const bool keyboard=focus==k;
				menu=std::move(pop);focus=pressed=hot={};
				if(keyboard){
						focus={Option};
						for(size_t i=0;i<menu.items.size();++i)
								if(menu.items[i].value==menu.selected)focus={Option+int(i)};
				}
				if(k.id==Repeat){fit();SetFocus(win);}else invalidate();
		}
		void dismissMenu(){
				bool resize=menu.cmd==Repeat;
				const bool keyboard=focus.id>=Option;
				focus=keyboard?Key{menu.cmd,menu.row}:Key{};
				menu={};hot={};
				if(resize)fit();else invalidate();
				if(input&&!keyboard)SetFocus(input);
		}
		void drawMenu(Canvas& a){
				Rect r=menu.pos;
				a.box({r.x-1,r.y+1,r.w+2,r.h+2},paper::blend(c.sheet,c.ink,10),13);
				a.box(r,c.card,12,c.rule,1);
				for(int i=0;i<int(menu.items.size());++i){
						auto& item=menu.items[i];
						Rect b={r.x+5,r.y+6+29*i,r.w-10,28};
						Key k{Option+i};
						registerHit(k,b,a);
						if(hot==k||focus==k)a.box(b,c.soft,7);
						if(menu.selected==item.value)a.mark(Mark::check,b.x+13,b.y+14,c.accent,14);
						a.label(item.text,{b.x+26,b.y,b.w-29,b.h},
									 menu.cmd==More&&item.value==ConfirmErase?c.danger:c.ink,13,true);
				}
		}
		void choose(int i){
				if(i<0||i>=int(menu.items.size()))return;
				int cmd=menu.cmd,v=menu.items[i].value;Id id=menu.row;
				dismissMenu();
				switch(cmd){
						case Water:case Stretch:{
								auto p=page==List?book->prefs:options;
								(cmd==Water?p.water:p.stretch)=v;
								if(page==List)record(book->settings(p));else {options=p;invalidate();}
								break;
						}
						case Sort:priority=v!=0;scroll=0;deleting=0;refresh();break;
						case More:run({v,id});break;
						case Repeat:
								if(v==Detect){source=Detect;showDate=false;detect();}
								else{
										draft.cadence=v;
										if(!draft.date&&v){draft.date=time(nullptr)+1800;showDate=true;part=3;}
										source=draft.date?Manual:Never;
								}
								fit();break;
				}
		}
		void timeEntry(int step,int digit=-1){
				bool calendar=page==Edit;
				if((calendar&&!showDate)||(!calendar&&page!=Health))return;
				if(!calendar&&!second&&part>=4&&part<8)return;
				int col=calendar?part:3+(part&1);
				auto t=local(calendar?draft.date:time(nullptr));
				int n=calendar?minute(draft.date):minutes(part/2);
				int f[]={t.tm_year+1900,t.tm_mon+1,t.tm_mday,n/60,n%60};
				auto monthDays=[&](){
						static const int d[]={31,28,31,30,31,30,31,31,30,31,30,31};
						return d[f[1]-1]+(f[1]==2&&f[0]%4==0&&(f[0]%100!=0||f[0]%400==0));
				};
				int lo[]={1970,1,1,0,0},hi[]={2999,12,monthDays(),23,59};
				int k=f[col]+step;
				if(digit>=0){
						auto now=GetTickCount64();
						if(now-lastDigit>=1500||digits>=(col?2:4)){digits=0;value=0;}
						lastDigit=now;
						value=digits?value*10+digit:digit;
						if(value>hi[col]){digits=0;value=digit;}
						++digits;k=value;
						if(k<lo[col]){invalidate();return;}
				}else{
						digits=0;
						if(k<lo[col])k=col?hi[col]:lo[col];
						if(k>hi[col])k=col?lo[col]:hi[col];
				}
				f[col]=k;
				if(calendar){
						t.tm_year=f[0]-1900;t.tm_mon=f[1]-1;t.tm_mday=std::min(f[2],monthDays());
						t.tm_hour=f[3];t.tm_min=f[4];t.tm_sec=0;t.tm_isdst=-1;
						time_t date=mktime(&t);
						if(date>0){draft.date=date;source=Manual;}
				}else minutes(part/2)=f[3]*60+f[4];
				if(digits>=(col?2:4)){
						digits=0;
						if(part<(calendar?4:9)&&!(page==Health&&part==3&&!second)){
								++part;focus={Segment+part};
						}
				}
				invalidate();
		}
		void resetChangedList(){
				menu={};deleting=0;endGesture();hot=focus={};refresh();
		}
		void run(Key k){
				int n=k.id;Id id=k.row;
				// A second window or a repeat can change the task after
				// mouse-down. Resolve the occurrence before a destructive action.
				if(page==List&&(id||n==Undo||menu.cmd==More)&&!book->readOnly){
						if(!book->refresh()){record(false);return;}
						if(revision!=book->revision){resetChangedList();return;}
				}
				if(blocked(n))return;
				if(menu.cmd){choose(n-Option);return;}
				if(composing)return;
				if(n>=Segment&&n<StepUp){part=n-Segment;digits=0;focus=k;invalidate();return;}
				if(n>=StepUp&&n<Option){
						part=n-(n>=StepDown?StepDown:StepUp);focus={Segment+part};timeEntry(n>=StepDown?-1:1);return;
				}
				if(n>=ColorChoice&&n<ColorChoice+4)draft.color=n-ColorChoice;
				if(n>=Style&&n<Style+4)options.style=n-Style;
				if(n>=Tilt&&n<Tilt+4){options.left=angles[n-Tilt][0];options.right=angles[n-Tilt][1];}
				if(n>=Weekday&&n<Weekday+7)options.weekdays^=1<<((n-Weekday+1)%7);
				if(n>=Schedule&&n<Schedule+3){options.schedule=n-Schedule;fit();}
				if(n==Complete||n==Dismiss||n==Snooze){
						if(page==Edit){
								if(dirty())return;
								if(!book->refresh()){record(false);return;}
								const auto* live=book->get(id);
								if(!live||live->completed||editing!=id||initial.title!=live->title||
								   initial.date!=live->date||initial.cadence!=live->cadence){
										error=tr(L"便签已变更，请重新打开。",L"Note changed. Reopen it first.");
										overdue=false;fit();return;
								}
						}
						bool ok=n==Complete?book->complete(id):n==Dismiss?book->dismiss(id):book->snooze(id);
						if(record(ok)&&page==Edit)cancel();
						return;
				}
				switch(n){
				case Reload:{
					if(!canReload())return;
					if(!book->reload()){
						error=book->message(english);
						refresh();return;
					}
					if(reloaded)reloaded();
					deleting=0;error.clear();focus=pressed=hot={};scroll=0;
					if(changed)changed();
					if(!book->prefs.enabled)close();else refresh();
					return;
				}
				case Close:cancel();return;
				case NewNote:beginEdit(0,true);return;
				case Modify:beginEdit(id,true);return;
				case QuietHere:case ResumeHere:{
					const bool start=n==QuietHere;
					const auto now=time(nullptr);
					if(shownQuietEnd!=book->quietEnd(now)){resetChangedList();return;}
					if(book->silenceHere(start,now)){
						if(changed)changed();
						if(start)close();else refresh();
					}
					return;
				}
				case Quiet:{
					const auto now=time(nullptr);
					if(shownQuietEnd!=book->quietEnd(now)||book->localQuiet(now)){resetChangedList();return;}
					const bool start=shownQuietEnd==0;
					if(record(book->silence(start,now))&&start)close();
					return;
				}
				case Drink:record(book->drank());return;
				case HealthButton:beginHealth(true);return;
				case NextChoice:
						if(source==Detect&&!choices.empty()){
								chosen=(chosen+1)%choices.size();
								draft.date=choices[chosen].date;draft.cadence=choices[chosen].cadence;
								invalidate();
						}
						return;
				case Water:case Stretch:case Sort:case More:case Repeat:openMenu(k);return;
				case OpenList:case CompletedList:done=n==CompletedList;scroll=0;deleting=0;error.clear();refresh();return;
				case ConfirmErase:deleting=id;focus={Keep,id};break;
				case Keep:
						if(deleting)focus={done?ConfirmErase:More,deleting};
						deleting=0;break;
				case Erase:if(deleting==id){deleting=0;record(book->erase(id));}return;
				case Undo:record(book->undo());return;
				case Pin:if(auto item=book->get(id))record(book->pin(id,!item->pinned));return;
				case PutAway:case ReturnWall:record(book->store(id,n==PutAway));return;
				case Front:case ResetPlace:
						if(raise){raise(id,n==ResetPlace);refresh();}
						else record(n==Front?book->front(id):book->reset(id));
						return;
				case Field:if(input)SetFocus(input);return;
				case Save:commit();return;
				case Never:case Half:case Hour:case Manual:
						source=n;error.clear();showDate=n==Manual&&!showDate;
						if(n==Never){draft.date=0;draft.cadence=0;}
						else if(n!=Manual||!draft.date)draft.date=time(nullptr)+(n==Hour?3600:1800);
						part=3;fit();
						if(input)SetFocus(input);
						return;
				case Follow:options.followUp=!options.followUp;break;
				case Second:second=!second;break;
				case Shortcut:if(shortcut){close();shortcut();}return;
				case Reset:{
						Prefs defaults;
						options.percent=defaults.percent;options.style=defaults.style;
						options.left=defaults.left;options.right=defaults.right;
						break;
				}
				}
				invalidate();
		}
		void paint(HDC dc){
				RECT client{};GetClientRect(win,&client);
				if(client.right<1||client.bottom<1)return;
				// While dragging, keep the resolved frame in a separate band. Only
				// the sample board and moving slider have to be redrawn and resolved.
				constexpr int fac=2;
				const bool sliding=page==Appearance && sliderId(pressed.id);
				Buffer once;
				auto& frame=sliding?slidingBuffer:once;
				const int stride=client.right*fac, outY=sliding?client.bottom*fac:0;
				const size_t count=size_t(stride)*client.bottom*fac;
				const bool reuse=sliding && frame.data && frame.w==stride && still.size()==count;
				if(!frame.fit(dc,stride,client.bottom*(sliding?3:2)))return;
				HDC buffer=frame.dc;
				unsigned* pixels=frame.data;
				const int yc=pressed.id==SizeSlider?265:pressed.id==LeftSlider?353:390;
				const int y1=px(52),y2=px(200),y3=px(yc-18),y4=px(yc+18);
				if(reuse){
						GdiFlush();
						auto restore=[&](int top,int bottom){
								size_t pos=size_t(std::min(top,int(client.bottom)))*stride*fac;
								size_t end=size_t(std::min(bottom,int(client.bottom)))*stride*fac;
								std::copy(still.data()+pos,still.data()+end,pixels+pos);
						};
						restore(y1,y2);
						restore(y3,y4);
				}
				else {
						hits.clear();
						Canvas a(buffer,scale*fac,english);
						a.g.Clear(paper::rgb(c.rule));
						a.box({0,0,width,height},c.sheet,18,c.rule,1);
						a.pet(dog);a.label(pageTitle(),{59,8,170,35},c.ink,16.5f,true);
						button(a,Close,{358,10,34,34},L"",Plain,0,c.detail,13,int(Mark::close));
						switch(page){
								case List:drawList(a);break;
								case Edit:drawEdit(a);break;
								case Health:drawHealth(a);break;
								case Appearance:drawAppearance(a);break;
						}
						if(menu.cmd)drawMenu(a);
				}
				// Crossing 0 degrees may select the Level preset for just one
				// frame. Repaint the two affected chips, not the complete panel.
				const bool tiltChanged=reuse && paintedPreset!=preset();
				if(sliding){
						if(!reuse){GdiFlush();still.assign(pixels,pixels+count);}
						Canvas a(buffer,scale*fac,english);
						drawSamples(a,pressed.id==LeftSlider?1u:pressed.id==RightSlider?2u:3u);
						drawSlider(a,pressed.id);
						if(tiltChanged){
								auto size=hits.size();
								for(int i:{paintedPreset,preset()})if(i>=0){
										a.box({105+71*i,296,71,36},c.sheet);
										tiltButton(a,i);
								}
								hits.resize(size);
						}
						paintedPreset=preset();
				}
				GdiFlush();
				auto* output=pixels+size_t(outY)*stride;
				const int from=px(295),to=px(333);
				for(int y=0;y<client.bottom;++y) {
					if(reuse && !(y>=y1&&y<y2) && !(y>=y3&&y<y4) && !(tiltChanged&&y>=from&&y<to))continue;
					for(int x=0;x<client.right;++x) {
						auto* src=pixels+(y*stride+x)*2;
						auto rb=[](unsigned c){return c&0xff00ffu;};
						auto gr=[](unsigned c){return c&0x00ff00u;};
						output[y*stride+x]=rb((rb(src[0])+rb(src[1])+rb(src[stride])+rb(src[stride+1])+0x20002)>>2)|
																gr((gr(src[0])+gr(src[1])+gr(src[stride])+gr(src[stride+1])+0x200)>>2);
				}
				}
				BitBlt(dc,0,0,client.right,client.bottom,buffer,0,outY,SRCCOPY);
		}
		Key hit(int x,int y) const{
				for(auto i=hits.rbegin();i!=hits.rend();++i)if(i->r.contains(x,y))return i->key;
				return {};
		}
		int barHeight()const{return std::max(21,view*view/std::max(view,content));}
		void scrollTo(int pos){
				int next=std::clamp(pos,0,std::max(0,content-view));
				if(scroll!=next){scroll=next;hot={};invalidate();}
		}
		void moveSlider(int id,LPARAM pos){
				// Round once in physical coordinates. Rounding to whole DIPs first
				// moves a setting by one step on fractional desktop scales.
				const float mx=GET_X_LPARAM(pos)/scale;
				float x=std::clamp(mx-grip,114.f,319.f);
				if(std::abs(x-114.f)<.0001f)x=114.f;
				if(std::abs(x-319.f)<.0001f)x=319.f;
				const float ratio=(x-114.f)/205.f;
				const int value=id==SizeSlider?80+int(std::lround(70*ratio)):int(std::lround(30*ratio))-15;
				if(slider(id)==value && x==dragTrack)return;
				dragTrack=x;
				slider(id)=value;
				InvalidateRect(win,nullptr,FALSE);
		}
		void moveCaptured(LPARAM pos){
				if(sliderId(pressed.id))moveSlider(pressed.id,pos);
				else if(pressed.id==Scroll)
						scrollTo(dragScroll+MulDiv(yOf(pos)-dragY,content-view,std::max(1,view-barHeight())));
		}
		static bool sliderId(int id){return id>=SizeSlider&&id<=RightSlider;}
		bool isSegment()const{return focus.id>=Segment&&focus.id<StepUp;}
		// The pointer sees clipped rectangles. Keyboard traversal needs
		// the whole task list, including the tall rows in the archive.
		bool listKey(WPARAM vk){
				if(page!=List||menu.cmd||rows.empty())return false;
				const int count=int(rows.size());
				Key next{};
				if(vk==VK_TAB){
						std::vector<Key> order;
						for(const auto& hit:hits)
								if(!hit.key.row&&hit.key.id!=Scroll&&hit.key.id!=Undo&&hit.key.id!=Reload)order.push_back(hit.key);
						for(const auto& n:rows){
								auto add=[&](int cmd){if(!blocked(cmd))order.push_back({cmd,n.id});};
								if(n.id==deleting){add(Keep);add(Erase);}
								else if(done)add(ConfirmErase);
								else {add(Complete);add(Modify);add(More);}
						}
						for(const auto& hit:hits)if(hit.key.id==Undo||hit.key.id==Reload)order.push_back(hit.key);
						if(order.empty())return true;
						const bool back=GetKeyState(VK_SHIFT)<0;
						auto i=std::find(order.begin(),order.end(),focus);
						if(back)next=i==order.begin()?order.back():*(i-1);
						else next=i==order.end()||i+1==order.end()?order.front():*(i+1);
				}else{
						if(!focus.row)return false;
						int at=0;while(at<count&&rows[at].id!=focus.row)++at;
						if(at==count)return false;
						if(vk==VK_HOME)at=0;
						else if(vk==VK_END)at=count-1;
						else if(vk==VK_UP||vk==VK_DOWN)at=std::clamp(at+(vk==VK_UP?-1:1),0,count-1);
						else if(vk==VK_PRIOR||vk==VK_NEXT){
								int step=vk==VK_PRIOR?-1:1;
								for(int travel=0;travel<view&&at+step>=0&&at+step<count;at+=step)
										travel+=heights[at];
						}else return false;
						int cmd=focus.id==Erase||focus.id==Keep?(done?ConfirmErase:Modify):focus.id;
						if(rows[at].id==deleting)cmd=Keep;
						if(blocked(cmd))return false;
						next={cmd,rows[at].id};
				}
				if(next.row){
						int y=0;
						for(int i=0;i<count;++i){
								if(rows[i].id==next.row){
										scrollTo(std::clamp(scroll,y+heights[i]-view,y));
										break;
								}
								y+=heights[i];
						}
				}
				focus=next;digits=0;SetFocus(win);invalidate();
				return true;
		}
		void key(WPARAM vk,LPARAM flags=0){
				// One physical press for commands. Repeating navigation, numeric
				// entry and slider steps still use the system keyboard rate.
				if((flags&(1L<<30))&&(vk==VK_RETURN||vk==VK_SPACE||vk==VK_ESCAPE))return;
				// Do not commit a slider's draft or change its value with a
				// second input while the pointer owns the preview.
				if(sliderId(pressed.id)||pressed.id==Scroll){
						if(vk==VK_ESCAPE){endGesture();invalidate();}
						return;
				}
				// Hit targets may just have changed after completing or archiving a row.
				UpdateWindow(win);
				if(focus.id&&std::none_of(hits.begin(),hits.end(),[&](const Hit& h){return h.key==focus;}))focus={};
				if(vk==VK_ESCAPE){
						if(!menu.cmd&&page==List&&deleting)run({Keep,deleting});
						else cancel();
						return;
				}
				if(menu.cmd&&(vk==VK_HOME||vk==VK_END)){
						focus={vk==VK_HOME?int(Option):Option+int(menu.items.size())-1};
						invalidate();return;
				}
				if(listKey(vk))return;
				if(vk==VK_TAB||((vk==VK_UP||vk==VK_DOWN)&&menu.cmd)){
						int step=(vk==VK_UP||(vk==VK_TAB&&(GetKeyState(VK_SHIFT)&0x8000)))?-1:1;
						int n=int(hits.size()),i=step>0?-1:0;
						for(int j=0;j<n;++j)if(hits[j].key==focus){i=j;break;}
						for(int j=0;j<n;++j){
								i=(i+step+n)%n;
								auto k=hits[i].key;
								if(k.id==Scroll||(k.id>=StepUp&&k.id<Option))continue;
								focus=k;digits=0;
								if(isSegment())part=k.id-Segment;
								SetFocus(k.id==Field&&input?input:win);
								invalidate();break;
						}
						return;
				}
				if(vk==VK_RETURN||vk==VK_SPACE){
						if(focus.id&&focus.id!=Field&&!sliderId(focus.id)&&!isSegment())run(focus);
						else if(vk==VK_RETURN)commit();
						return;
				}
				if(menu.cmd)return;
				if(isSegment()){
						if(vk>=VK_NUMPAD0&&vk<=VK_NUMPAD9)vk=vk-VK_NUMPAD0+'0';
						if(vk>='0'&&vk<='9'){timeEntry(0,int(vk-'0'));return;}
						if(vk==VK_UP||vk==VK_DOWN){timeEntry(vk==VK_UP?1:-1);return;}
						if(vk==VK_LEFT||vk==VK_RIGHT){
								int next=std::clamp(part+(vk==VK_LEFT?-1:1),0,page==Edit?4:9);
								if(page==Health&&!second&&next>=4&&next<8)next=vk==VK_LEFT?3:8;
								part=next;focus={Segment+part};digits=0;invalidate();return;
						}
				}
				if(sliderId(focus.id)&&(vk==VK_LEFT||vk==VK_RIGHT)){
						int& v=slider(focus.id);
						int step=vk==VK_LEFT?-1:1;
						v=focus.id==SizeSlider?std::clamp(v+step*5,80,150):std::clamp(v+step,-15,15);
						invalidate();
				}
				if(page==List){
						if(vk==VK_UP||vk==VK_DOWN)scrollTo(scroll+(vk==VK_UP?-59:59));
						if(vk==VK_PRIOR||vk==VK_NEXT)scrollTo(scroll+(vk==VK_PRIOR?-view:view));
						if(vk==VK_HOME)scrollTo(0);
						if(vk==VK_END)scrollTo(content);
				}
		}
		// The audio sample can change between press and release, before
		// the next paint. Closing a private page also parks its draft.
		bool blockPrivateAction(){
			if(!audioBlocked||!audioBlocked())return false;
			const bool blocked=page==Edit||page==List;
			protectAudio();
			return blocked;
		}
		LRESULT dispatch(UINT m,WPARAM w,LPARAM l){
				// Esc, mouse-up and WM_CLOSE can arrive after the panel was hidden.
				// They must not reopen the list, commit a change or discard an edit.
				if((m==WM_CLOSE||m==WM_KEYDOWN||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP||
					m==WM_MOUSEWHEEL||m==WM_MOUSEMOVE)&&(sharing||!visible()))return 0;
				if((m==WM_PRINT||m==WM_PRINTCLIENT)&&(sharing||!visible()))return 0;
				if((m==WM_CLOSE||m==WM_KEYDOWN||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP||
					m==WM_MOUSEWHEEL||m==WM_MOUSEMOVE||m==WM_PRINT||m==WM_PRINTCLIENT)&&
					blockPrivateAction())return 0;
				switch(m){
				case WM_ERASEBKGND:return 1;
				case WM_PAINT:{
						PAINTSTRUCT ps{};HDC dc=BeginPaint(win,&ps);
						if(book)paint(dc);
						EndPaint(win,&ps);return 0;
				}
				case WM_PRINT:
						if(protect)return 0;
						break;
				case WM_PRINTCLIENT:
						if(book&&!protect)paint(reinterpret_cast<HDC>(w));return 0;
				case WM_CTLCOLOREDIT:
						if(HWND(l)==input){
								auto dc=HDC(w);
								SetTextColor(dc,paper::native(c.ink));
								SetBkColor(dc,paper::native(c.card));return LRESULT(cardBrush);
						}break;
				case WM_COMMAND:
						if(HWND(l)==input&&HIWORD(w)==EN_CHANGE)readText();
						return 0;
				case WM_THEMECHANGED:case WM_SETTINGCHANGE:theme();return 0;
				case WM_DPICHANGED:
						if(!fitting&&visible())fit(LOWORD(w));
						return 0;
				case WM_DISPLAYCHANGE:
						if(visible())fit();return 0;
				case WM_ACTIVATE:
						// Region capture tools can steal focus with no visible UI or clipboard event.
						// Leave an explicitly shareable panel open so its contents can be selected.
						if(LOWORD(w)==WA_INACTIVE&&protect&&!selecting)SetTimer(win,1,180,nullptr);
						else KillTimer(win,1);
						break;
				case WM_TIMER:
						if(w==1&&!selecting){
								KillTimer(win,1);
								if(protect&&visible()&&GetForegroundWindow()!=win&&!composing)close();
						}
						return 0;
				case WM_CLOSE:cancel();return 0;
				case WM_KEYDOWN:wheelUnits=0;key(w,l);return 0;
				case WM_MOUSELEAVE:
						wheelUnits=0;hot={};tracking=false;invalidate();return 0;
				case WM_MOUSEWHEEL:{
						int delta=GET_WHEEL_DELTA_WPARAM(w);
						if(menu.cmd)return 0;
						if(page==List){
								// A touchpad may split one wheel detent into 120 messages.
								// Keep the fractional travel, but never accumulate overscroll.
								if(pressed.id==Scroll)return 0;
								wheelUnits+=delta*55;
								int travel=MulDiv(wheelUnits,1,WHEEL_DELTA);
								wheelUnits-=travel*WHEEL_DELTA;
								scrollTo(scroll-travel);
								if((scroll==0&&wheelUnits>0)||(scroll>=content-view&&wheelUnits<0))
										wheelUnits=0;
						}
						else if(isSegment()){
								// A focused time field should not change when scrolling elsewhere.
								POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
								ScreenToClient(win,&pt);
								auto over=hit(int(std::floor(pt.x/scale)),int(std::floor(pt.y/scale)));
								if(!(over==focus)||(w&(MK_CONTROL|MK_SHIFT|MK_LBUTTON))){
										wheelUnits=0;return 0;
								}
								if(wheelField!=focus.id){wheelField=focus.id;wheelUnits=0;}
								wheelUnits+=delta;
								while(std::abs(wheelUnits)>=WHEEL_DELTA){
										int direction=wheelUnits>0?1:-1;
										wheelUnits-=direction*WHEEL_DELTA;
										timeEntry(direction);
								}
						}
						return 0;
				}
				case WM_MOUSEMOVE:{
						int x=xOf(l),y=yOf(l);
						if(!tracking){
								TRACKMOUSEEVENT e{sizeof(e),TME_LEAVE,win,0};TrackMouseEvent(&e);tracking=true;
						}
						if(pressed.id&&!(w&MK_LBUTTON)&&!(GetKeyState(VK_LBUTTON)&0x8000)){
								endGesture();invalidate();return 0;
						}
						if(pressed.id==Scroll || sliderId(pressed.id)){
								if(GetCapture()==win && (w&MK_LBUTTON))moveCaptured(l);
								return 0;
						}
						auto k=hit(x,y);
						if(!(hot==k)){hot=k;invalidate();}

						return 0;
				}
				case WM_LBUTTONDOWN:{
						wheelUnits=0;
						UpdateWindow(win);
						auto k=hit(xOf(l),yOf(l));
						if(menu.cmd&&!k.id){dismissMenu();return 0;}
						if(!k.id)return 0;
						focus={};digits=0;
						if(sliderId(k.id)||k.id==Scroll||(k.id>=Segment&&k.id<Option)){
								SetFocus(win);
								if(sliderId(k.id)){
										focus=k;
										const float dx=GET_X_LPARAM(l)/scale-trackX(k.id);
										grip=std::abs(dx)<=10.f?dx:0.f;
										moveSlider(k.id,l);
								}
								if(k.id==Scroll){
										int where=222+(view-barHeight())*scroll/std::max(1,content-view);
										if(yOf(l)<where||yOf(l)>where+barHeight())
												scrollTo(MulDiv(yOf(l)-222-barHeight()/2,content-view,std::max(1,view-barHeight())));
										dragScroll=scroll;dragY=yOf(l);
								}
						}
						hot=pressed=k;
						SetCapture(win);invalidate();
						return 0;
				}
				case WM_CANCELMODE:endGesture();invalidate();return 0;
				case WM_CAPTURECHANGED:
						pressed={};slidingBuffer.release();std::vector<unsigned>().swap(still);
						invalidate();return 0;
				case WM_LBUTTONUP:{
						auto before=pressed;
						if(GetCapture()==win)moveCaptured(l);
						endGesture();
						if(before.id && !sliderId(before.id) && before.id!=Scroll && before==hit(xOf(l),yOf(l)))run(before);
						invalidate();return 0;
				}
				case WM_SETCURSOR:
						if(LOWORD(l)==HTCLIENT&&hot.id){SetCursor(LoadCursorW(nullptr,IDC_HAND));return TRUE;}
						break;
				}
				return DefWindowProcW(win,m,w,l);
		}
public:
		std::function<void()> changed,shortcut,reloaded;
		std::function<bool()> audioBlocked;
		std::function<int(Id)> wallStatus;
		std::function<void(Id,bool)> raise;
		std::function<void(Gdiplus::Graphics&,const NotePreview&,bool)> sample;
		Panel()=default;
		Panel(const Panel&)=delete;
		Panel& operator=(const Panel&)=delete;
		~Panel(){
				if(win)DestroyWindow(win);
				if(editFont)DeleteObject(editFont);
				if(cardBrush)DeleteObject(cardBrush);
		}
		void bind(Book& b){book=&b;}
		void setForm(bool canine){if(dog!=canine){dog=canine;invalidate();}}
		bool hasAttachedDraft()const {
			return (page==Edit&&keepDraft&&editing&&dirty())||
				std::any_of(pending.begin(),pending.end(),[](const PendingEdit& d){return d.id!=0;});
		}
		HWND hwnd() const{return win;}
		bool focusedEditor(HWND h)const{return h&&h==input&&page==Edit&&visible()&&!sharing&&!suspended;}
		bool composingText()const{return composing;}
		bool visible() const{return win&&IsWindowVisible(win);}
		void setSharing(bool active){
				sharing=active;
				if(active)close();
		}
		void protectAudio(){
				toList=false;
				if((visible()||suspended)&&(page==Edit||page==List))close();
		}
		void close(){
				toList=false;
				suspended=false;
				if(!win)return;
				endGesture();
				parkDraft();
				saveTarget=saveProposal={};
				ShowWindow(win,SW_HIDE);
				KillTimer(win,1);
				menu={};pressed=hot=focus={};
				if(input){skip=true;DestroyWindow(input);input=nullptr;composing=skip=false;}
		}
		void sync(bool useEnglish,bool hideDuringScreenshots,bool capturing=false){
				bool relabel=english!=useEnglish;
				english=useEnglish;
				if(protect!=hideDuringScreenshots){protect=hideDuringScreenshots;share();}
				selecting=capturing;
				if(!win||!book)return;
				if(protect&&selecting&&visible()){suspended=true;endGesture();ShowWindow(win,SW_HIDE);KillTimer(win,1);}
				if(!sharing&&suspended&&(!selecting||!protect)){
						suspended=false;
						ShowWindow(win,SW_SHOWNOACTIVATE);
						if(protect)share();
				}
				if(!visible())return;
				if(relabel&&!composing)fit();
				auto now=time(nullptr);
				if(page==Edit&&editing&&!composing&&!pressed.id&&!menu.cmd){
						const auto* n=book->get(editing);
						bool due=n&&!n->completed&&n->date&&n->date<=now;
						if(overdue!=due){overdue=due;fit();}
				}
				if(page==Health&&now!=healthChecked){
						healthChecked=now;
						if(lastHealthHint!=healthHint(now))invalidate();
				}
				if(page==List&&(lastReadOnly!=book->readOnly||
				   (revision!=book->revision&&(deleting||pressed.id||menu.cmd==More)))){
						resetChangedList();return;
				}
				if(page==List&&(revision!=book->revision||undo!=book->canUndo()||lastQuiet!=book->quiet()||now>=updateAt))refresh();
		}
		void quickEntry(RECT at){
				if(book&&book->readOnly&&!hasDraft(0)){
					if(visible())SetForegroundWindow(win);else if(!suspended)drawer(at);
					return;
				}
				if(!visible()){if(!suspended)edit(at);return;}
				if(page==List&&!deleting&&!menu.cmd)beginEdit(0,true);
				else SetForegroundWindow(win);
		}
		void drawer(RECT at){
				anchor=at;done=false;scroll=0;show(List,false);
		}
		void edit(RECT at,Id id=0){
			if(book&&book->readOnly&&!id&&!hasDraft(0)){drawer(at);return;}
			anchor=at;if(book)beginEdit(id,false);
		}
		void health(RECT at){anchor=at;if(book)beginHealth(false);}
		void appearance(RECT at){anchor=at;if(book){options=book->prefs;show(Appearance,false);}}
};
} // namespace paw
