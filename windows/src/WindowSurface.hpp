#pragma once
#include <windows.h>
#include <cmath>

// Win10 cannot supply Win11's DWMWA_WINDOW_CORNER_PREFERENCE. Shape the actual
// HWND (including click boundaries) instead of painting a round tile inside it.
namespace cat_surface {
inline bool highContrast() {
    HIGHCONTRASTW h{sizeof(h)};
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(h),&h,0) && (h.dwFlags&HCF_HIGHCONTRASTON);
}
inline void roundWindow(HWND h,float scale,int radius=13) {
    RECT r{};
    if(!IsWindow(h)||IsIconic(h)||!GetWindowRect(h,&r)||highContrast())return;
    int width=r.right-r.left, height=r.bottom-r.top;
    int d=(int)std::lround(2*radius*scale);
    if(width<=d||height<=d)return;
    HRGN clip=CreateRoundRectRgn(0,0,width+1,height+1,d,d);
    if(!clip)return;
    HRGN old=CreateRectRgn(0,0,0,0);
    bool same=old && GetWindowRgn(h,old)!=ERROR && EqualRgn(old,clip);
    if(old)DeleteObject(old);
    if(same || !SetWindowRgn(h,clip,TRUE)) DeleteObject(clip);
}
class MenuFrame {
    HHOOK hook=nullptr;
    static inline thread_local bool inside=false;
    static inline thread_local float dpi=1;
    static LRESULT CALLBACK afterMessage(int code,WPARAM wp,LPARAM lp) {
        if(code==HC_ACTION&&!inside&&lp) {
            const auto& m=*reinterpret_cast<CWPRETSTRUCT*>(lp);
            if(m.message==WM_WINDOWPOSCHANGED||m.message==WM_SHOWWINDOW||m.message==WM_SIZE||
               m.message==WM_NCPAINT) {
                wchar_t cls[16]{};
                if(GetClassNameW(m.hwnd,cls,16)&&!lstrcmpW(cls,L"#32768")) {
                    inside=true;
                    roundWindow(m.hwnd,dpi,11);
                    inside=false;
                }
            }
        }
        return CallNextHookEx(nullptr,code,wp,lp);
    }
public:
    // Scoped to the calling UI thread and TrackPopupMenu's nested loop.
    explicit MenuFrame(float scale) {
        dpi=scale;
        if(!highContrast())hook=SetWindowsHookExW(WH_CALLWNDPROCRET,afterMessage,nullptr,GetCurrentThreadId());
    }
    ~MenuFrame(){if(hook)UnhookWindowsHookEx(hook);}
};
}
