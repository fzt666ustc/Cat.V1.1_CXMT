#pragma once
#include "PawInk.hpp"
#include "WindowsScreenshotAvoidance.hpp"
#include <functional>

namespace paw {
// An owned alpha surface keeps the 360 x 320 pet's hit-test, joints and saved
// window position intact. Only painted paper takes input. All centres are
// stored in the pet's upright coordinate system, even on a mirrored skin.
class Wall {
		using P=Gdiplus::PointF;
		using R=Gdiplus::RectF;
		struct Card {
				Id id=0;
				P pt{};
				float angle=0, scale=1;
				int color=0;
				std::wstring title, time;
				bool overdue=false,pinned=false;
				bool contains(P at,int style) const {
						float a=-angle*.017453293f, x=at.X-pt.X, y=at.Y-pt.Y;
						if(std::abs(x)>54*scale||std::abs(y)>54*scale)return false;
						const float cs=cosf(a),sn=sinf(a);
						return ink::onPaper((x*cs-y*sn)/scale,(x*sn+y*cs)/scale,style);
				}
		};
		enum Kind {None,Box,Plus,Paper,Lift,Undo};
		struct Hit {Kind kind=None;Id id=0;};
		Book* b=nullptr;
		HWND h=nullptr,pet=nullptr;
		bool en=false,protect=false,visible=false,dirty=true,masked=false,concealed=false,mousePass=false;
		bool undo=false,feedback=false,drag=false,consumed=false,raiseLeft=false;
		uint64_t rev=~uint64_t{}, minute=0;
		int count=0,style=0;
		int bindRetries=0;
		bool restack=true, mirror=false, checkWorkArea=true;
		float degrees=0;
		double orderCheck=0;
		// Keep the paper in the same topmost band as its owner. If the shell
		// reordered a surface, insert it immediately above Cat, below its panels.
		void ensureOrder(){
				if(!visible||!h||!IsWindowVisible(h)||!IsWindowVisible(pet))return;
				restack=false;
				orderCheck=now()+1;
				const bool top=(GetWindowLongPtrW(pet,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0;
				const bool ownTop=(GetWindowLongPtrW(h,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0;
				const UINT flags=SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER;
				if(ownTop&&!top)SetWindowPos(h,HWND_NOTOPMOST,0,0,0,0,flags);
				HWND above=GetWindow(pet,GW_HWNDPREV);
				if(ownTop==top){
						HWND cursor=above;
						for(int steps=0;cursor&&steps<128;++steps){
								if(cursor==h)return;
								cursor=GetWindow(cursor,GW_HWNDPREV);
						}
						// A very deep background window is not a reason to raise the pet.
						if(cursor)return;
				}
				if(!above||above==h||(!top&&(GetWindowLongPtrW(above,GWL_EXSTYLE)&WS_EX_TOPMOST)))
						above=top?HWND_TOPMOST:HWND_TOP;
				SetWindowPos(h,above,0,0,0,0,flags);
		}
		double nextBind=0;
		double press=0,stampAt=0,liftAt=0,failUntil=0,nextDraw=0;
		P origin{},grip{},pointer{},tray{318,262};
		float sx=1,sy=1;
		Hit down;
		RECT frame{},surface{},work{},noticeRect{};
		// Borrow the current greeting only while the corresponding note is up.
		// The private paper surface is cleared before the pet is shown again.
		ink::SpeechBubble* speech=nullptr;
		P anchor{180,106};
		float headSize=1;
		float noticeScale=1;
		std::vector<Card> cards;
		Card lifted,stamped;
		Alert alert;
		static float ramp(float t,float a,float e){float v=std::clamp((t-a)/(e-a),0.f,1.f);return v*v*(3-2*v);}
		static P mix(P a,P c,float t){return P(a.X+t*(c.X-a.X),a.Y+t*(c.Y-a.Y));}
		static double now(){return double(GetTickCount64())/1000.;}
		P local(POINT q) const {return P((q.x-frame.left)/sx,(q.y-frame.top)/sy);}
		P mousePoint(LPARAM lp)const {
				// Button and move messages carry signed coordinates in the paper window.
				return local({surface.left+static_cast<short>(LOWORD(lp)),surface.top+static_cast<short>(HIWORD(lp))});
		}
		bool overTray(P v) const {return std::abs(v.X-tray.X)<=25&&std::abs(v.Y-tray.Y)<=22;}
		bool overPlus(P v)const {return hypotf(v.X-tray.X-13,v.Y-tray.Y-6)<9.25f;}
		float minx=-156,maxx=516,miny=-176,maxy=432;
		static float fit(float x,float a,float z){return a>z?(a+z)*.5f:std::clamp(x,a,z);}
		void constrain(Card& c)const {
				float a=std::abs(c.angle)*.017453293f, dx=(44*cosf(a)+24*sinf(a))*c.scale+4,dy=(24*cosf(a)+44*sinf(a))*c.scale+8;
				c.pt.X=fit(c.pt.X,minx+dx,maxx-dx);
				c.pt.Y=fit(c.pt.Y,miny+dy,maxy-dy);
		}
		P trayBounds(P p)const {
				const float left=std::max(0.f,minx)+25,right=std::min(360.f,maxx)-25;
				const float top=std::max(0.f,miny)+22,bottom=std::min(320.f,maxy)-22;
				p={fit(p.X,left,right),fit(p.Y,top,bottom)};
				// Cover the bevel and shadow of both keyboard layouts. Project
				// the upright box into the keyboard axes, including rotation.
				const Pt at=CatRenderer::canvasPointToCatSpace({p.X,p.Y},mirror,degrees);
				const Pt dx=CatRenderer::canvasPointToCatSpace({p.X+1,p.Y},mirror,degrees);
				const Pt dy=CatRenderer::canvasPointToCatSpace({p.X,p.Y+1},mirror,degrees);
				const float ax=dx.x-at.x,ay=dy.x-at.x,bx=dx.y-at.y,by=dy.y-at.y;
				float loX=99-25*std::abs(ax)-22*std::abs(ay),hiX=291+25*std::abs(ax)+22*std::abs(ay);
				float loY=235-25*std::abs(bx)-22*std::abs(by),hiY=303+25*std::abs(bx)+22*std::abs(by);
				if(at.x<=loX||at.x>=hiX||at.y<=loY||at.y>=hiY)return p;
				P result=p;float best=1e9f;
				// Intersect each safe half-plane with the visible work area.
				auto side=[&](float x,float y,float distance){
						auto test=[&](float u,float v){
								float sx=fit(p.X+u,left,right),sy=fit(p.Y+v,top,bottom);
								float a=sx-p.X,b=sy-p.Y,c=a*a+b*b;
								if(x*a+y*b>=distance-.01f&&c<best){best=c;result={sx,sy};}
						};
						float k=distance/(x*x+y*y);
						test(x*k,y*k);
						if(std::abs(y)>.0001f)for(float u:{left-p.X,right-p.X})test(u,(distance-x*u)/y);
						if(std::abs(x)>.0001f)for(float v:{top-p.Y,bottom-p.Y})test((distance-y*v)/x,v);
				};
				side(ax,ay,hiX-at.x);side(-ax,-ay,at.x-loX);
				side(bx,by,hiY-at.y);side(-bx,-by,at.y-loY);
				return result;
		}
		// Keep both entry points usable while temporary messages are up. The
		// desktop box and user-placed sheets must not be moved by a reminder.
		P toastPosition()const {
				P p{fit(180,minx+61,maxx-61),fit(24,miny+16,maxy-16)};
				if(std::abs(tray.X-p.X)<88 && std::abs(tray.Y-p.Y)<40)
						p.Y=fit(tray.Y+40,miny+16,maxy-16);
				return p;
		}
		bool rightOccupied() const {
				return std::abs(tray.X-296)<87 && std::abs(tray.Y-144)<63;
		}
		P liftTarget(float y) const {return {raiseLeft?64.f:296.f,y};}
		void layout(){
				cards.clear();
				style=b->prefs.style;count=0;
				for(auto& n:b->notes)if(!n.completed)++count;
				if(masked)count=0;
				tray=trayBounds(b->trayMoved?P(b->trayX,b->trayY):P(318,262));
				if(concealed)return;
				const auto& pref=b->prefs;
				float z=pref.percent*.01f;
				float a=std::max(abs(pref.left),abs(pref.right))*.017453293f;
				float w=(88*cosf(a)+48*sinf(a))*z,ht=(48*cosf(a)+88*sinf(a))*z;
				float step=std::max(74.f,ht+12),x=std::min({60.f,119-w*.5f,168-(w+88*z)*.5f});
				float top=std::max(miny+ht*.5f+9,std::min(42.f,230-ht*.5f-2*step));
				// The top of a monitor can force row one down. Reserve the original
				// tray entrance for row three even then. Use only available bounds and
				// stationery size, never a neighbour's presence, position or z-order.
				const float floor=std::min(230.f,maxy-8.f);
				// At the most crowded corner permit the paper edges to touch. Keep
				// enough distance for the title, including the next card's tape.
				step=std::min(step,std::max(47*z,(floor-ht*.5f-top)*.5f));
				const float gap=w*.5f+44*z+5;
				const float mid=fit(180.f,minx+4+w*.5f+gap,maxx-4-w*.5f-gap);
				const float left=std::min(x,mid-gap), right=std::max(360-x,mid+gap);
				for(auto& n:b->wall()){
						int s=std::clamp(n.seat,0,6);
						Card c;
						c.id=n.id;c.scale=z;c.angle=s==6?0.f:float(s%2?pref.right:pref.left);
						c.pt=n.moved?P(n.x,n.y):s==6?P(mid,std::min(top,60-24*z)):P(s%2?right:left,top+step*(s/2));
						c.color=n.color;c.title=masked?(en?L"Reminder":L"待办事项"):shortTitle(n);
						c.time=masked?L"":shortLabel(n,en);
						c.overdue=!masked&&n.date>0&&n.date<=std::time(nullptr);c.pinned=!masked&&n.pinned;
						constrain(c);
						cards.push_back(c);
				}
		}
		Card* card(Id id){for(auto& c:cards)if(c.id==id)return &c;return nullptr;}
		Hit hit(P q)const {
				if(undo){
						auto toast=toastPosition();
						if(std::abs(q.X-toast.X)<59 && std::abs(q.Y-toast.Y)<14)return {Undo};
				}
				// The tray may be moved anywhere over the wall. Keep its entry point
				// accessible without relocating the papers underneath it.
				if(overTray(q))return {overPlus(q)?Plus:Box};
				if(alert.kind && lifted.contains(q,style))return {Lift,lifted.id};
				for(auto i=cards.rbegin();i!=cards.rend();++i)if(i->contains(q,style))return {Paper,i->id};
				return {};
		}
		void release(){
				down={};drag=false;consumed=false;restack=dirty=true;
				if(GetCapture()==h)ReleaseCapture();
		}
		void saved(bool ok){
				if(!ok){failUntil=now()+4;feedback=true;}
				rev=~uint64_t{};dirty=true;
				if(changed)changed();
		}
		void endLift(){
				if(down.kind==Lift&&!consumed)release();
				const bool had=alert.kind!=0;
				alert={};lifted={};speech=nullptr;noticeRect={};dirty=true;
				if(had&&liftEnded)liftEnded();
		}
		void finishHold(double tick){
				if(consumed||drag||tick-press<.55||(down.kind!=Paper&&down.kind!=Lift))return;
				consumed=true;
				if(masked || (down.kind==Lift && alert.kind==1 && !down.id))return;
				auto c=down.kind==Lift?&lifted:card(down.id);
				if(!c)return;
				stamped=*c;
				bool success=true;
				if(c->id) success=b->complete(c->id);
				else if(alert.kind==2||alert.kind==4)success=b->drank();
				if(success)stampAt=tick;
				if(down.kind==Lift||std::find(alert.ids.begin(),alert.ids.end(),down.id)!=alert.ids.end())endLift();
				saved(success);
		}
		void track(P at){
				pointer=at;
				// Keep small pets easy to click. Two pixels of hand jitter can be
				// more than the canvas-space drag threshold at 45% to 70% scale.
				const float dx=pointer.X-origin.X,dy=pointer.Y-origin.Y;
				if(!drag && (hypotf(dx,dy)<(down.kind==Box?5.f:3.5f) ||
						(std::abs(dx*sx)<2.5f && std::abs(dy*sy)<2.5f)))return;
				if(down.kind!=Paper&&down.kind!=Box){consumed=true;return;}
				drag=true;
				P q(grip.X+pointer.X-origin.X,grip.Y+pointer.Y-origin.Y);
				if(down.kind==Box)tray=trayBounds(q);
				else if(auto* c=card(down.id)){c->pt=q;constrain(*c);}
				dirty=true;
		}
		LRESULT message(UINT m,WPARAM wp,LPARAM lp){
				// An owned popup can be hidden independently of its owner. Invalidate
				// the cached visibility only. The normal update path decides whether
				// showing any note is allowed (sharing, away, edit mode, etc.).
				if ((m==WM_SHOWWINDOW && !wp) || (m==WM_WINDOWPOSCHANGED && lp &&
					(reinterpret_cast<WINDOWPOS*>(lp)->flags & SWP_HIDEWINDOW))) {
						visible=false;dirty=true;rev=~uint64_t{};
						if(pressing())release();
				}
				if(m==WM_WINDOWPOSCHANGED&&lp&&!(reinterpret_cast<WINDOWPOS*>(lp)->flags&SWP_NOZORDER))restack=true;
				if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
				if(m==WM_NCHITTEST)return covers({static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))})?HTCLIENT:HTTRANSPARENT;
				if((!visible||mousePass)&&m>=WM_MOUSEFIRST&&m<=WM_MOUSELAST)return 0;
				if(m==WM_SETCURSOR){SetCursor(LoadCursor(nullptr,IDC_HAND));return TRUE;}
				if(m==WM_ERASEBKGND)return 1;
				if(m==WM_PRINTCLIENT||m==WM_PRINT)return 0;
				if(m==WM_LBUTTONDOWN) {
						pointer=origin=mousePoint(lp);down=hit(origin);
						if(!down.kind)return 0;
						press=now();drag=consumed=false;grip=tray;
						if(down.kind==Paper) {
								if(auto* c=card(down.id)){
										grip=c->pt;
										auto it=cards.begin()+(c-cards.data());std::rotate(it,it+1,cards.end());
								}
						}
						SetCapture(h);restack=dirty=true;return 0;
				}
				if(m==WM_MOUSEMOVE&&down.kind){
						// A non-activating window can miss the button-up outside its
						// client area. Cancel the stale press without completing a note
						// or writing a drop point from an unrelated mouse move.
						if(!(wp&MK_LBUTTON)){release();rev=~uint64_t{};}
						else if(!consumed)track(mousePoint(lp));
						return 0;
				}
				if(m==WM_LBUTTONUP&&down.kind) {
						// Windows can coalesce moves. Apply the release point before
						// deciding between a tap, hold, drag and return to the box.
						if(!consumed)track(mousePoint(lp));
						finishHold(now());
						Hit src=down;
						bool moved=drag,ignore=consumed;
						P dest=pointer,box=tray;
						Card* c=card(src.id);P point=c?c->pt:P{};
						release();
						if(ignore)return 0;
						if(moved){
								if(src.kind==Box)saved(b->tray(box.X,box.Y));
								else if(c)saved(overTray(dest)?b->store(src.id,true):b->move(src.id,point.X,point.Y));
								return 0;
						}
						if(src.kind==Undo){if(feedback){feedback=false;failUntil=0;}else saved(b->undo());return 0;}
						const bool group=src.kind==Lift&&alert.ids.size()>1;
						if(alert.kind==1 && (src.kind==Lift||src.kind==Box||
									(alert.ids.size()==1&&src.id==alert.ids.front()))){
								saved(b->presented(alert.ids));
								endLift();
						}else if(src.kind==Lift){bool care=alert.kind>1;endLift();if(care)return 0;}
						if(open)open(src.kind==Box||(src.kind==Lift&&!src.id)||group,group?0:src.id);
						return 0;
				}
				if(m==WM_CAPTURECHANGED||m==WM_CANCELMODE){
						if(down.kind){down={};drag=consumed=false;rev=~uint64_t{};dirty=true;}
						if(m==WM_CANCELMODE&&GetCapture()==h)ReleaseCapture();
						return 0;
				}
				return DefWindowProcW(h,m,wp,lp);
		}
		static LRESULT CALLBACK proc(HWND win,UINT m,WPARAM wp,LPARAM lp){
				auto self=reinterpret_cast<Wall*>(GetWindowLongPtrW(win,GWLP_USERDATA));
				if(m==WM_NCCREATE){
						self=static_cast<Wall*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
						self->h=win;SetWindowLongPtrW(win,GWLP_USERDATA,(LONG_PTR)self);
				}
				return self?self->message(m,wp,lp):DefWindowProcW(win,m,wp,lp);
		}
		void create(){
				WNDCLASSW wc{};
				wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandle(nullptr);wc.lpszClassName=L"CatPawPaper";
				wc.hCursor=LoadCursor(nullptr,IDC_HAND);RegisterClassW(&wc);
				CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_LAYERED|WS_EX_NOACTIVATE|(GetWindowLongPtrW(pet,GWL_EXSTYLE)&WS_EX_TOPMOST),wc.lpszClassName,L"",WS_POPUP,
						0,0,1,1,pet,nullptr,wc.hInstance,this);
		}
		static void sheet(Gdiplus::Graphics& g,const Card& c,int k,bool en) {
				auto s=g.Save();g.TranslateTransform(c.pt.X,c.pt.Y);g.RotateTransform(c.angle);g.ScaleTransform(c.scale,c.scale);
				ink::paper(g,c.title,c.time.empty()?(en?L"Note":L"便签"):c.time,c.color,k,c.overdue,c.pinned);
				g.Restore(s);
		}
		// Start at the usual speech position. Move out of the way of stickers
		// and the tray, without changing their saved positions or hit regions.
		void placeNotice(){
				surface={frame.left-LONG(std::round(156*sx)),frame.top-LONG(std::round(176*sy)),
						frame.right+LONG(std::round(156*sx)),frame.bottom+LONG(std::round(112*sy))};
				noticeRect={};
				if(!hasSpeech() || masked || concealed || IsRectEmpty(&work))return;
				speech->measureAt(sx,sy);
				const auto& notice=*speech;
				const float aw=float(work.right-work.left)-20,ah=float(work.bottom-work.top)-24;
				noticeScale=std::min({sx,aw/notice.width,ah/(notice.height+5)});
				if(noticeScale<=0)return;
				const LONG w=LONG(ceilf(notice.width*noticeScale)),h=LONG(ceilf((notice.height+5)*noticeScale));
				LONG x=frame.left+LONG(std::round(notice.left(anchor.X,360)*sx));
				x=std::clamp(x,work.left+9,work.right-w-9);
				LONG y=frame.top+LONG(std::round(notice.top(anchor.Y,headSize)*sy));
				LONG bottom=frame.bottom;
				auto avoid=[&](P c,float width,float height){
						const LONG mid=frame.left+LONG(c.X*sx),pad=LONG(ceilf(width*sx));
						if(mid+pad<x||mid-pad>x+w)return;
						y=std::min(y,frame.top+LONG((c.Y-height)*sy)-h-5);
						bottom=std::max(bottom,frame.top+LONG((c.Y+height)*sy));
				};
				for(auto& c:cards)avoid(c.pt,53*c.scale,44*c.scale);
				avoid(tray,25,22);
				if(y<work.top+6 && bottom+h+13<=work.bottom)y=bottom+6;
				y=std::clamp(y,work.top+6,work.bottom-h-6);
				noticeRect={x,y,x+w,y+h};
				RECT box=noticeRect;InflateRect(&box,3,3);
				UnionRect(&surface,&surface,&box);
		}
		void paint(Gdiplus::Graphics& g,double t){
				using namespace ink;
				g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
				g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
				if(hasSpeech()&&!masked&&!concealed&&!IsRectEmpty(&noticeRect)){
						auto s=g.Save();
						g.ResetTransform();
						g.TranslateTransform(float(noticeRect.left-surface.left),float(noticeRect.top-surface.top));
						g.ScaleTransform(noticeScale,noticeScale);
						g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
						g.SetCompositingQuality(Gdiplus::CompositingQualityHighQuality);
						speech->drawGreeting(g,0,0,t-liftAt,reminderSeconds,careActive());
						g.Restore(s);
				}
				const Id moving=drag&&down.kind==Paper?down.id:0;
				for(auto& c:cards)if(c.id!=moving)sheet(g,c,style,en);
				if(alert.kind)sheet(g,lifted,style,en);
				auto st=g.Save();g.TranslateTransform(tray.X,tray.Y);
				ink::tray(g,count,moving&&overTray(pointer));g.Restore(st);
				if(stampAt) {
						float u=float(t-stampAt),k=ramp(u,0,.17f),fall=ramp(u,.84f,1.38f);
						Card copy=stamped;
						copy.pt=mix(mix(stamped.pt,{stamped.pt.X<180?117.f:251.f,178},k),tray,fall);
						copy.scale*=1-.96f*fall;copy.angle*=1-k;
						sheet(g,copy,style,en);
						if(u>.22f){
								auto q=g.Save();g.TranslateTransform(copy.pt.X,copy.pt.Y);g.RotateTransform(-12);float z=copy.scale*(1+.23f*sinf(ramp(u,.22f,.38f)*3.14159f));
								g.ScaleTransform(z,z);Gdiplus::Pen pen(tint(0xaf3f31,228),1.85f);
								g.DrawEllipse(&pen,-15.f,-15.f,30.f,30.f);pawprint(g,0,0,2,tint(0xaf3f31,232));g.Restore(q);
						}
				}
				if(moving)if(auto* c=card(moving))sheet(g,*c,style,en);
				if(down.kind==Paper&&!drag&&!consumed&&!masked) {
						if(auto* c=card(down.id)){
								Gdiplus::Pen pen(tint(0xa4522c),2.6f);
								g.DrawArc(&pen,c->pt.X-12,c->pt.Y-12,24.f,24.f,-90.f,float(std::clamp((t-press)/.55,0.,1.)*360));
						}
				}
				if(undo){
						auto pos=toastPosition();
						R box{pos.X-59,pos.Y-14,118,28};
						rect(g,box,14,tint(0x553a26,248));
						text(g,feedback?(en?L"Save failed":L"保存失败"):(en?L"Done · Undo":L"已完成 · 撤销"),box,12,tint(0xffffff));
				}
		}
		bool render(double tick) {
				placeNotice();
				int width=surface.right-surface.left,height=surface.bottom-surface.top;
				if(width<1||height<1||width>4096||height>4096)return false;
				BITMAPINFO bi{};auto& head=bi.bmiHeader;
				head.biSize=sizeof(head);head.biWidth=width;head.biHeight=-height;
				head.biPlanes=1;head.biBitCount=32;head.biCompression=BI_RGB;
				HDC screen=GetDC(nullptr),dc=CreateCompatibleDC(screen);void* mem=nullptr;
				HBITMAP dib=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&mem,nullptr,0);
				BOOL ok=FALSE;
				if(dib&&mem&&dc) {
						HGDIOBJ before=SelectObject(dc,dib);
						{
								Gdiplus::Bitmap image(width,height,width*4,PixelFormat32bppPARGB,(BYTE*)mem);
								Gdiplus::Graphics g(&image);
								g.Clear(Gdiplus::Color(0,0,0,0));
								g.TranslateTransform(float(frame.left-surface.left),float(frame.top-surface.top));
								g.ScaleTransform(sx,sy);
								paint(g,tick);
						}
						POINT to{surface.left,surface.top},src{};SIZE size{width,height};
						BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
						ok=UpdateLayeredWindow(h,screen,&to,&size,dc,&src,0,&blend,ULW_ALPHA);
						SelectObject(dc,before);
				}
				if(dib)DeleteObject(dib);
				if(dc)DeleteDC(dc);
				ReleaseDC(nullptr,screen);
				return ok;
		}
public:
		std::function<void(bool,Id)> open;
		std::function<void()> changed,liftEnded;
		std::function<void(int)> careDelivered;
		void bind(HWND owner,Book& book){pet=owner;b=&book;}
		static constexpr double reminderSeconds=40.;
		bool personal()const{return alert.kind==1;}
		bool reminding()const{return alert.kind!=0;}
		bool careActive()const{return alert.kind>1 && !stampAt;}
		bool hasSpeech()const{return alert.kind&&speech&&!speech->empty();}
		bool careVisible()const{
				return careActive()&&visible&&IsWindowVisible(h)&&hasSpeech()&&!IsRectEmpty(&noticeRect);
		}
		void followHead(ink::SpeechBubble& current,float x,float y,float headScale){
				speech=&current;anchor={x,y};headSize=headScale;
		}
		void workAreaChanged(){checkWorkArea=true;}
		void ownerPosition(const WINDOWPOS& pos){
				if(!(pos.flags&SWP_NOZORDER))restack=true;
				if(!visible||!h||(pos.flags&SWP_HIDEWINDOW))return;
				// Mouse moves can arrive between two render ticks. Translate the
				// painted surface synchronously, then fit to the monitor next tick.
				if(!(pos.flags&SWP_NOMOVE)&&!IsRectEmpty(&frame)){
						int dx=pos.x-frame.left,dy=pos.y-frame.top;
						if((dx||dy)&&SetWindowPos(h,nullptr,surface.left+dx,surface.top+dy,0,0,
							SWP_NOSIZE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_NOACTIVATE)){
								OffsetRect(&frame,dx,dy);OffsetRect(&surface,dx,dy);
								checkWorkArea=true;
						}
				}
				if(restack)ensureOrder();
		}
		void forwardPress(POINT screen,WPARAM keys){
				if(!covers(screen)||pressing()||!IsWindowVisible(h))return;
				ensureOrder();
				ScreenToClient(h,&screen);
				SendMessageW(h,WM_LBUTTONDOWN,keys,MAKELPARAM(screen.x,screen.y));
		}
		void workspaceChanged(){
				// Keep the same owned surface above all desk objects. Do not
				// raise Cat over another application or alter saved card positions.
				restack=dirty=true;
				if(visible&&!IsWindowVisible(h)){
						visible=false;rev=~uint64_t{};
						if(pressing())release();
				}
		}
		HWND window() const{return h;}
		bool pressing() const{return down.kind!=None;}
		bool covers(POINT screen) const {
				return visible&&!mousePass&&PtInRect(&surface,screen)&&hit(local(screen)).kind!=None;
		}
		bool animating() const{return alert.kind||stampAt>0;}
		int status(Id id) const {
				if(!b)return 0;
				for(const auto& n:b->wall())if(n.id==id)return n.moved?2:1;
				return 0;
		}
		void hide(){
				if(visible&&IsWindow(h))ShowWindow(h,SW_HIDE);
				if(pressing())release();
				endLift();stampAt=0;visible=false;rev=~uint64_t{};
		}
		void dispose(){
				hide();if(IsWindow(h))DestroyWindow(h);h=nullptr;
		}
		void exclude(bool value){
				protect=value;
				bindRetries=h&&!windows_screenshot::applyWindowCaptureExclusion(h,value)?3:0;
				nextBind=now()+.5;
		}
		void interrupt(){
				stampAt=0;endLift();if(pressing())release();
				rev=~uint64_t{};
		}
		void offer(const Alert& a,bool redacted,bool english){
				if(!a.kind)return;
				alert=a;liftAt=now();lifted={};speech=nullptr;noticeRect={};
				// Choose once per presentation. Dragging the box across the cat
				// during a 40 s hold should not make it switch hands mid-gesture.
				raiseLeft=rightOccupied();
				rev=~uint64_t{};
				if(a.kind==1){
						if(!redacted&&!a.ids.empty()){
								if(auto* n=b->get(a.ids.front())) {
										lifted.id=n->id;lifted.color=n->color;lifted.title=shortTitle(*n);lifted.time=shortLabel(*n,english);
								}
						}
						if(!lifted.id) {
								lifted.title=english?L"Check notes":L"查看便签";
								lifted.time=english?L"Due now":L"到点啦";
						}
				} else {
						lifted.color=a.kind==2?1:3;
						lifted.time=english?L"Break":L"休息一下";
						lifted.title=a.kind==2?(english?L"Drink water":L"喝口水吧"):a.kind==3?(english?L"Stretch":L"起来走走"):(english?L"Stretch & sip":L"起来接杯水");
				}
				dirty=true;
		}
		// Drive the existing wrist solver. Paper travels to the paw, even from
		// beyond the original pet canvas. Never stretch a limb to the cursor.
		bool pose(SecretPose& pose,bool flip,float rotation){
				constexpr int id=SecretPose::notePose;
				if(!animating()||!visible){
						if(pose.id==id){pose={};return true;}
						return false;
				}
				const double t=now();
				SecretPose p;p.id=id;p.gain=1;
				const bool stamp=stampAt>0;
				const float a=float(t-(stamp?stampAt:liftAt)),s=(stamp?stamped.pt.X<180:raiseLeft)?-1.f:1.f;
				float reach=stamp?ramp(a,0,.16f)*(1-ramp(a,.48f,.83f)):
						ramp(a,personal()?.40f:.10f,personal()?1.35f:1.06f)*(1-ramp(a,float(reminderSeconds)-1,float(reminderSeconds)));
				float nod=stamp?ramp(a,.16f,.27f)*(1-ramp(a,.3f,.67f)):0;
				float y=stamp?156+22*nod:150+2*sinf(a*2);
				Pt wrist=CatRenderer::canvasPointToCatSpace(Pt{184+s*67,y},flip,rotation);
				if(wrist.x<184){p.pawL=reach;p.targetL={wrist.x,wrist.y};}
				else{p.pawR=reach;p.targetR={wrist.x,wrist.y};}
				p.turn=reach*.5f;p.yaw=s*(flip?-1:1)*.24f;p.pitch=nod*.15f;
				p.gaze=reach;p.gazeX=s*.45f;p.gazeY=.18f;p.tilt=-s*reach*.07f;
				p.closure=nod*.85f;p.tailY=-reach*9;p.smile=true;p.elapsed=a;
				pose=p;return true;
		}
		void update(bool show,bool english,bool redact,bool hiddenText,bool pass,bool excludeShot,bool noToast,bool flip=false,float rotation=0){
				const double tick=now();
				if(!show||!b->prefs.enabled||!IsWindowVisible(pet)){if(visible||animating())hide();return;}
				if(!h)create();
				if(!h)return;
				if(mousePass!=pass){
						mousePass=pass;
						auto styleBits=GetWindowLongPtrW(h,GWL_EXSTYLE);
						SetWindowLongPtrW(h,GWL_EXSTYLE,pass?styleBits|WS_EX_TRANSPARENT:styleBits&~LONG_PTR(WS_EX_TRANSPARENT));
						if(pass&&pressing()){release();rev=~uint64_t{};}
				}
				if(!visible||protect!=excludeShot)exclude(excludeShot);
				else if(bindRetries && tick>=nextBind){
						--bindRetries;nextBind=tick+1;
						if(windows_screenshot::applyWindowCaptureExclusion(h,protect))bindRetries=0;
				}
				RECT wr{};
				if(!GetWindowRect(pet,&wr)||IsRectEmpty(&wr)){hide();return;}
				const bool moved=!EqualRect(&frame,&wr);
				bool resized=wr.right-wr.left!=frame.right-frame.left||wr.bottom-wr.top!=frame.bottom-frame.top;
				if(mirror!=flip||degrees!=rotation){
						mirror=flip;degrees=rotation;rev=~uint64_t{};
				}
				if(moved||!visible||checkWorkArea){
						checkWorkArea=false;
						restack|=moved||!visible;
						if(moved)OffsetRect(&surface,wr.left-frame.left,wr.top-frame.top);
						frame=wr;
						sx=float(wr.right-wr.left)/360;sy=float(wr.bottom-wr.top)/320;
						// An existing reminder may extend outside the regular surface.
						if(alert.kind)dirty=true;
						work={};
						MONITORINFO mi{};mi.cbSize=sizeof(mi);
						if(GetMonitorInfoW(MonitorFromRect(&wr,MONITOR_DEFAULTTONEAREST),&mi)){
								work=mi.rcWork;auto& a=mi.rcWork;
								float l=std::max(-156.f,(a.left-wr.left)/sx),r=std::min(516.f,(a.right-wr.left)/sx);
								float u=std::max(-176.f,(a.top-wr.top)/sy),d=std::min(432.f,(a.bottom-wr.top)/sy);
								if(l!=minx||r!=maxx||u!=miny||d!=maxy)resized=true;
								minx=l;maxx=r;miny=u;maxy=d;
						}
						if(moved&&visible&&!resized&&!SetWindowPos(h,nullptr,surface.left,surface.top,0,0,
							SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOOWNERZORDER|SWP_NOZORDER))dirty=true;
				}
				if(masked!=redact||concealed!=hiddenText||en!=english){
						interrupt();masked=redact;concealed=hiddenText;en=english;
				}
				if(personal() && rev!=b->revision && !b->stillDue(alert.ids))endLift();
				auto m=uint64_t(std::time(nullptr)/60);
				if((rev!=b->revision||m!=minute||resized)&&(!pressing()||consumed)){
						layout();rev=b->revision;minute=m;dirty=true;
				}
				if(pressing() && !consumed && !drag && tick-press>=.55){
						// Do not stamp a task while an up/move message is still queued.
						const int primary=GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON;
						POINT cur{};
						if((GetAsyncKeyState(primary)&0x8000)&&GetCursorPos(&cur)){
								track(local(cur));
								finishHold(tick);
						}
				}
				if(stampAt&&tick-stampAt>=1.38){stampAt=0;dirty=true;}
				if(alert.kind) {
						float u=float(tick-liftAt);
						if(u>=reminderSeconds) {
								if(alert.kind==1)b->presented(alert.ids);
								endLift();
						} else {
								float k=ramp(u,personal()?.4f:0.f,personal()?1.35f:1.06f)*(1-ramp(u,float(reminderSeconds)-1.f,float(reminderSeconds)));
								lifted.pt=mix(tray,liftTarget(144+2*sinf(u*2)),k);
								lifted.scale=.22f+1.06f*k;
								lifted.angle=-4*k;
								constrain(lifted);
						}
				}
				feedback=tick<failUntil;
				bool next=!masked&&!concealed&&!noToast&&!animating()&&(feedback||b->canUndo());
				if(undo!=next){undo=next;dirty=true;}
				if((animating()||(pressing()&&!consumed))&&tick>=nextDraw){dirty=true;nextDraw=tick+.016;}
				if(visible&&(restack||tick>=orderCheck))ensureOrder();
				if(!dirty&&visible)return;
				if(!render(tick)){hide();return;}
				if(!visible){
						ShowWindow(h,SW_SHOWNOACTIVATE);
						if(bindRetries)exclude(protect);
						visible=true;ensureOrder();
				}
				// The first frame of a greeting is transparent. A failed paint or
				// a capture that interrupts its entrance must not consume a break.
				if(careVisible()&&tick-liftAt>=.4&&b->careShown()&&careDelivered)
						careDelivered(alert.kind);
				dirty=false;
		}
};
}
