#pragma once

#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <memory>
#include <string>
#include "WindowsScreenshotAvoidance.hpp"
#include "PawPanelInk.hpp"

class PeekGreeting {
public:
  PeekGreeting() = default;
  PeekGreeting(const PeekGreeting&) = delete;
  PeekGreeting& operator=(const PeekGreeting&) = delete;
  ~PeekGreeting() { dismiss(); }

  void show(HWND pet, const wchar_t* text, float dpi, double expiresAt, bool excludeFromCapture = false, bool requireAll = false) {
    dismiss();
    RECT cat{}, work{};
    if (!frames(pet, cat, work)) return;

    if(!text||!*text||IsRectEmpty(&work))return;
    const int gap=spacing(work,dpi);
    const int available=work.right-work.left-2*gap;
    const int limitH=work.bottom-work.top-2*gap;
    const int side=std::max(cat.left-work.left,work.right-cat.right)-2*gap;
    // Prefer wrapping beside the pet. On a very narrow desktop the only
    // usable space can be above or below the pet.
    const int limitW=side>=92?std::min(side,available):available;
    if(limitW<20||limitH<18)return;

    using namespace Gdiplus;
    const float padding=std::max(2.f,std::min({12.f*dpi,limitW*.055f,limitH*.08f}));
    const float maxWidth=std::min(std::max(60.f,280.f*dpi),limitW-2*padding-2);
    const float maxHeight=limitH-2*padding-2;
    StringFormat centered;
    centered.SetAlignment(StringAlignmentCenter);
    centered.SetLineAlignment(StringAlignmentCenter);
    centered.SetTrimming(StringTrimmingEllipsisCharacter);
    Bitmap probe(1,1,PixelFormat32bppPARGB);
    Graphics measure(&probe);
    measure.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    RectF bounds{};
    std::unique_ptr<Font> font;
    float size=std::clamp(14.f*dpi,10.f,72.f);
    for(;;){
      font=std::make_unique<Font>(paw::paper::speechFace(),size,FontStyleBold,UnitPixel);
      if(font->GetLastStatus()!=Ok||
         measure.MeasureString(text,-1,font.get(),RectF(0,0,maxWidth,8192),&centered,&bounds)!=Ok||
         bounds.Width<=0||bounds.Height<=0)return;
      if((bounds.Height<=maxHeight&&bounds.Width<=maxWidth+.5f)||size<=10.f)break;
      size=std::max(10.f,size*.86f);
    }
    const int width=std::min(limitW,int(std::ceil(bounds.Width+2*padding+2)));
    const int height=std::min(limitH,int(std::ceil(bounds.Height+2*padding+2)));
    // A truncated task must remain due. Use the actual final box, including
    // integer rounding, to confirm that the complete title and count fit.
    const RectF textBox(padding,padding,width-2*padding,height-2*padding);
    if(requireAll){
      if(bounds.Height>maxHeight+.5f||bounds.Width>maxWidth+.5f)return;
      centered.SetTrimming(StringTrimmingNone);
      RectF actual{};INT fitted=0,rows=0;
      if(measure.MeasureString(text,-1,font.get(),textBox,&centered,&actual,&fitted,&rows)!=Ok||
         fitted!=int(std::wcslen(text))||actual.Height>textBox.Height+.5f||actual.Width>textBox.Width+.5f)return;
    }
    const POINT target = origin(cat, work, width, height, dpi);

    HWND bubble = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW,
      L"STATIC", L"", WS_POPUP, target.x, target.y, width, height, pet, nullptr,
      GetModuleHandleW(nullptr), nullptr);
    if (!bubble) return;

    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HDC memory = screen ? CreateCompatibleDC(screen) : nullptr;
    HBITMAP backing = memory ? CreateDIBSection(memory, &info, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    HGDIOBJ previous = backing && bits ? SelectObject(memory, backing) : nullptr;
    BOOL painted = FALSE;
    if (previous && previous != HGDI_ERROR) {
      bool drawn=false;
      {
        Bitmap surface(width, height, width * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(bits));
        Graphics painter(&surface);
        painter.Clear(Color(0, 0, 0, 0));
        painter.SetSmoothingMode(SmoothingModeAntiAlias);
        painter.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        GraphicsPath shape;
        const float diameter = std::min({36.0f * dpi, static_cast<float>(width), static_cast<float>(height)});
        const float right = width - diameter, bottom = height - diameter;
        shape.AddArc(0.0f, 0.0f, diameter, diameter, 180, 90);
        shape.AddArc(right, 0.0f, diameter, diameter, 270, 90);
        shape.AddArc(right, bottom, diameter, diameter, 0, 90);
        shape.AddArc(0.0f, bottom, diameter, diameter, 90, 90);
        shape.CloseFigure();
        SolidBrush dark(Color(235, 20, 20, 20));
        SolidBrush white(Color(255, 255, 255, 255));
        painter.FillPath(&dark, &shape);
        drawn=painter.DrawString(text,-1,font.get(),textBox,&centered,&white)==Ok;
      }
      POINT src{};
      POINT dest = target;
      SIZE size{width, height};
      BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
      if(drawn)painted = UpdateLayeredWindow(bubble, screen, &dest, &size, memory, &src, 0, &blend, ULW_ALPHA);
      SelectObject(memory, previous);
    }
    if (backing) DeleteObject(backing);
    if (memory) DeleteDC(memory);
    if (screen) ReleaseDC(nullptr, screen);
    if (!painted) {
      DestroyWindow(bubble);
      return;
    }

    window_ = bubble;
    expiresAt_ = expiresAt;
    dpi_ = dpi;
    work_=work;
    text_=text;
    requireAll_=requireAll;
    excluded_=excludeFromCapture;
    const bool applied = windows_screenshot::applyWindowCaptureExclusion(window_, excludeFromCapture);
    ShowWindow(window_, SW_SHOWNOACTIVATE);
    if (!applied) applyCaptureExclusion(excludeFromCapture);
  }

  HWND hwnd() const { return window_; }
  bool visible() const {return window_ && IsWindowVisible(window_) && !IsIconic(window_);}

  void applyCaptureExclusion(bool exclude) {
    excluded_=exclude;
    if (window_ && IsWindow(window_)) {
      windows_screenshot::applyWindowCaptureExclusion(window_, exclude);
    }
  }

  void follow(HWND pet,float newDpi=0) {
    if (!window_) return;
    RECT cat{}, work{}, bubble{};
    if (!frames(pet, cat, work) || IsRectEmpty(&work) || !GetWindowRect(window_, &bubble)) {
      dismiss();
      return;
    }
    if(newDpi<=0)newDpi=dpi_;
    if(!EqualRect(&work_,&work)||std::abs(newDpi-dpi_)>.01f){
      // Reflow at the destination without restarting its reminder timer.
      auto text=text_;
      show(pet,text.c_str(),newDpi,expiresAt_,excluded_,requireAll_);
      return;
    }
    const POINT target = origin(cat, work, bubble.right - bubble.left, bubble.bottom - bubble.top, dpi_);
    SetWindowPos(window_, nullptr, target.x, target.y, 0, 0,
      SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER);
  }

  void expire(double now) {
    if (window_ && now >= expiresAt_) dismiss();
  }

  void dismiss() {
    if (window_) DestroyWindow(window_);
    window_ = nullptr;
    text_.clear();
  }

private:
  static bool frames(HWND pet, RECT& cat, RECT& work) {
    MONITORINFO display{sizeof(display)};
    if (!GetWindowRect(pet, &cat) || !GetMonitorInfoW(MonitorFromWindow(pet, MONITOR_DEFAULTTONEAREST), &display))
      return false;
    work = display.rcWork;
    return true;
  }

  static int spacing(const RECT& work,float dpi){
    return std::max(0,int(std::min({std::lround(8.f*dpi),(work.right-work.left)/30,(work.bottom-work.top)/12})));
  }
  static POINT origin(const RECT& cat,const RECT& work,int width,int height,float dpi){
    const LONG gap=spacing(work,dpi);
    const LONG left=work.left+gap,top=work.top+gap;
    const LONG right=std::max(left,work.right-gap-width),bottom=std::max(top,work.bottom-gap-height);
    LONG x=cat.left-work.left>work.right-cat.right ? cat.left-gap-width : cat.right+gap;
    LONG y=(cat.top+cat.bottom-height)/2;
    if(x<left||x>right){
      if(cat.top-height-gap>=top)y=cat.top-height-gap;
      else if(cat.bottom+gap<=bottom)y=cat.bottom+gap;
    }
    return {std::clamp(x,left,right),std::clamp(y,top,bottom)};
  }

  RECT work_{};
  std::wstring text_;
  bool excluded_=false,requireAll_=false;
  HWND window_ = nullptr;
  double expiresAt_ = 0.0;
  float dpi_ = 1.0f;
};
