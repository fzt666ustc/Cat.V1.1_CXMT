#pragma once

#include <commctrl.h>
#include <algorithm>
#include <cmath>
#include <string>

namespace settings_appearance {

constexpr int width = 580;
constexpr int appearanceHeight = 522;
constexpr int dogExtra = 56;
constexpr int height = 960;
constexpr int systemHeight = 976;
// The dog has no multi-key, level keyboard or hunting rows.
constexpr int compactDogRows(int y) {
  return y >= 460 ? 126 : y >= 375 ? 84 : y >= 249 ? 42 : 0;
}
constexpr int margin = 20;
constexpr int rowLeft = 36;
constexpr int rowRight = width - rowLeft;   // 544
constexpr int fieldLeft = 208;              // 160 DIP label column + 12 DIP gutter
constexpr int fieldWidth = rowRight - fieldLeft; // 336 DIP control column
constexpr int tabTop = 58;
constexpr int tabHeight = 32;
constexpr int petNameRowY = 738;

struct Colors {
  COLORREF canvas;
  COLORREF card;
  COLORREF group;
  COLORREF field;
  COLORREF hover;
  COLORREF pressed;
  COLORREF border;
  COLORREF text;
  COLORREF muted;
  COLORREF accent;
  COLORREF accentHover;
  COLORREF accentText;
  COLORREF switchOff;
  COLORREF danger;
  COLORREF dangerHover;
};

inline Colors colors(bool dark) {
  HIGHCONTRASTW accessibility{};
  accessibility.cbSize = sizeof(accessibility);
  if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(accessibility), &accessibility, 0) &&
    (accessibility.dwFlags & HCF_HIGHCONTRASTON)) {
    const COLORREF bg = GetSysColor(COLOR_WINDOW);
    const COLORREF text = GetSysColor(COLOR_WINDOWTEXT);
    const COLORREF highlight = GetSysColor(COLOR_HIGHLIGHT);
    const COLORREF highlightText = GetSysColor(COLOR_HIGHLIGHTTEXT);
    return {bg, bg, bg, bg, highlight, highlight, text, text, text,
        highlight, highlight, highlightText, bg, text, highlight};
  }
// muted slate (5.8:1), and CXMT Blue accent (7.1:1 with white).
  return dark
    ? Colors{RGB(27, 28, 32), RGB(36, 38, 44), RGB(45, 48, 56),
        RGB(48, 51, 60), RGB(58, 63, 76), RGB(69, 76, 94), RGB(62, 66, 78),
        RGB(242, 240, 236), RGB(167, 173, 184), RGB(91, 150, 247),
        RGB(115, 166, 250), RGB(15, 27, 51), RGB(74, 78, 91), RGB(248, 132, 132), RGB(74, 42, 46)}
    : Colors{RGB(247, 245, 240), RGB(251, 249, 245), RGB(238, 234, 226),
        RGB(243, 240, 234), RGB(230, 239, 252), RGB(211, 227, 250), RGB(226, 221, 212),
        RGB(35, 39, 47), RGB(94, 100, 112), RGB(29, 86, 184),
        RGB(23, 72, 158), RGB(255, 255, 255), RGB(214, 210, 202), RGB(190, 48, 52), RGB(252, 236, 236)};
}

inline bool darkTheme() {
	HKEY hKey = nullptr;
	if (RegOpenKeyExW(HKEY_CURRENT_USER,
					 L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
					 0, KEY_READ, &hKey) != ERROR_SUCCESS) return false;
	DWORD val = 1, sz = sizeof(val);
	bool dark = (RegQueryValueExW(hKey, L"AppsUseLightTheme", nullptr, nullptr, (LPBYTE)&val, &sz) == ERROR_SUCCESS && val == 0);
	RegCloseKey(hKey);
	return dark;
}

inline void titleBar(HWND hwnd, bool dark) {
	HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
	if (!dwm) return;
	using Fn = HRESULT (WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
	auto fn = (Fn)GetProcAddress(dwm, "DwmSetWindowAttribute");
	if (fn) {
		BOOL v = dark ? TRUE : FALSE;
		if (FAILED(fn(hwnd, 20, &v, sizeof(v)))) fn(hwnd, 19, &v, sizeof(v));
		const DWORD round = 2;
		const auto theme = settings_appearance::colors(dark);
		fn(hwnd, 33, &round, sizeof(round)); // Rounded caption on Windows 11
		fn(hwnd, 35, &theme.canvas, sizeof(theme.canvas));
		fn(hwnd, 36, &theme.text, sizeof(theme.text));
	}
	FreeLibrary(dwm);
}

inline Gdiplus::Color gdip(COLORREF value, BYTE alpha = 255) {
  return Gdiplus::Color(alpha, GetRValue(value), GetGValue(value), GetBValue(value));
}

inline void fill(HDC dc, const RECT& rect, COLORREF color) {
  SetDCBrushColor(dc, color);
  FillRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

inline void rounded(Gdiplus::Graphics& g, float x, float y, float w, float h, float radius,
          COLORREF fillColor, COLORREF outline = CLR_INVALID, float outlineWidth = 1.0f, bool paintBody = true) {
  if (w <= 0 || h <= 0) return;
  const float d = std::min(radius * 2.0f, std::min(w, h));
  Gdiplus::GraphicsPath path;
  path.AddArc(x, y, d, d, 180.0f, 90.0f);
  path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
  path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
  path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
  path.CloseFigure();
  Gdiplus::SolidBrush body(gdip(fillColor));
  if (paintBody) g.FillPath(&body, &path);
  if (outline != CLR_INVALID) {
    Gdiplus::Pen stroke(gdip(outline), outlineWidth);
    g.DrawPath(&stroke, &path);
  }
}

inline void drawText(HDC dc, HFONT font, const wchar_t* caption, RECT rect,
          COLORREF color, UINT alignment) {
  const auto oldFont = font ? SelectObject(dc, font) : nullptr;
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, color);
  DrawTextW(dc, caption, -1, &rect,
       alignment | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
  if (oldFont) SelectObject(dc, oldFont);
}

inline std::wstring comboCaption(HWND control, LRESULT index) {
  if (index == CB_ERR) return {};
  const LRESULT size = SendMessageW(control, CB_GETLBTEXTLEN, index, 0);
  if (size == CB_ERR || size == 0) return {};
  std::wstring value(static_cast<size_t>(size) + 1, L'\0');
  SendMessageW(control, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(value.data()));
  value.resize(static_cast<size_t>(size));
  return value;
}

inline void separator(Gdiplus::Graphics& g, float scale, int y, COLORREF color) {
  Gdiplus::Pen line(gdip(color), 1.0f);
  const float top = std::round(y * scale) + 0.5f;
  g.DrawLine(&line, rowLeft * scale, top, rowRight * scale, top);
}

inline void drawPage(Gdiplus::Graphics& g, const Colors& theme, int page, float k, bool dog=false) {
  g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

  const auto card = [&](int top, int bottom) {
    rounded(g, margin * k + 0.5f, top * k + 0.5f, (width - 2 * margin) * k - 1.0f,
        (bottom - top) * k - 1.0f, 12 * k, theme.card, theme.border, 1.0f);
  };
  const auto lines = [&](std::initializer_list<int> ys,int shift=0) {
    for(int y:ys)separator(g,k,y-shift,theme.border);
  };
  if (page == 1) {
    card(104,190); lines({147});
    const int d=dog?compactDogRows(460):0;
    card(200,454-d);
    if(dog)lines({243,285});
    else lines({243,285,327,369,411});
    card(464-d,624-d); lines({506,562},d);
    card(634-d,940-d); lines({729,837,896},d);
  } else if (page == 2) {
    card(104,218); lines({147});
    card(228,298);
    card(308,642); lines({376,418,460,502,544,600});
    card(652,724);
    card(734,956); lines({776,818});
  } else {
    card(104,150);
    card(160,304); lines({208,256});
    card(314,502); lines({356,398,440});
    if(dog)card(512,558);
  }

}

// Page controls stay direct children so dialog navigation, accessibility and
// command IDs are unchanged. Every intermediate position must be safe too:
// SetWindowRgn sends window-position messages immediately, before a deferred
// move commits. Expanding a region there can paint the row at its OLD y.
struct PageControl {
  HWND h;
  int x, y;
  int designY=0;
  int width = 0, height = 0;
  int start = -1, end = -1;
  int nextStart = 0, nextEnd = 0;

  bool clip(int first, int last) {
    if (first >= last) first = last = 0;
    if (first == start && last == end) return true;
    const bool full = first == 0 && last == height;
    HRGN region = full ? nullptr : CreateRectRgn(0, first, width, last);
    if (!full && !region) return false;  // nullptr would REMOVE clipping.
    if (!SetWindowRgn(h, region, FALSE)) {
      if (region) DeleteObject(region);
      return false;
    }
    start = first;
    end = last;
    return true;
  }

  void prepare(int offset, int top, int bottom, bool refresh) {
    if (refresh || !height) {
      RECT box{};
      if (GetWindowRect(h, &box)) {
        if(width!=box.right-box.left||height!=box.bottom-box.top)start=end=-1;
        width = box.right - box.left;
        height = box.bottom - box.top;
      }
    }
    const int dest = y - offset;
    nextStart = std::clamp(top - dest, 0, height);
    nextEnd = std::clamp(bottom - dest, 0, height);
    // Restrict to the intersection until the move has committed. A fully
    // clipped control also sits outside the client, without losing WS_TABSTOP.
    if (!clip(std::max(start, nextStart), end < 0 ? nextEnd : std::min(end, nextEnd)))
      nextStart = nextEnd = 0;
  }

  int left() const { return nextStart < nextEnd ? x : -width - 1; }
  void finish() { clip(nextStart, nextEnd); }
};

enum class Control : UINT_PTR { Switch = 1, Combo, Edit, Trackbar, SliderValue, HoverOnly, ModPill, Segments };

inline bool isControlHovered(HWND hwnd) {
  return GetPropW(hwnd, L"CatCtrlHover") != nullptr;
}

// Native trackbar ranges and keyboard behavior, but a single geometry for
// pointer capture and paint. System thumb bounds vary with the active theme.
struct TrackAxis {
  float start, end, thumb;
  int low, high;
  TrackAxis(HWND h, const RECT& rc, float k) {
    start = std::min(12.f*k, rc.right*.5f);
    end = std::max(start, rc.right-start);
    low = static_cast<int>(SendMessageW(h, TBM_GETRANGEMIN, 0, 0));
    high = static_cast<int>(SendMessageW(h, TBM_GETRANGEMAX, 0, 0));
    const int value = static_cast<int>(SendMessageW(h, TBM_GETPOS, 0, 0));
    thumb = start+(end-start)*std::clamp(float(value-low)/std::max(1,high-low),0.f,1.f);
  }
  int valueAt(float x) const {
    const float fraction = std::clamp((x-start)/std::max(1.f,end-start),0.f,1.f);
    return low+int(std::lround(fraction*(high-low)));
  }
};

inline void drawTrackbar(HWND hwnd, HDC dc, const RECT& client, float k, const Colors& theme) {
  if (client.right <= 0 || client.bottom <= 0) return;
  const TrackAxis axis(hwnd,client,k);
  const float start=axis.start,end=axis.end,x=axis.thumb,y=client.bottom*.5f;

  const bool enabled = IsWindowEnabled(hwnd) != FALSE;
  const bool focused = GetFocus() == hwnd;
  const bool hovered = isControlHovered(hwnd);
  const bool dragging = GetCapture() == hwnd;

  const auto drawFrame = [&](HDC target) {
    fill(target, client, theme.card);
    Gdiplus::Graphics g(target);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    const float trackH = 4.5f * k;
    rounded(g, start, y - trackH * 0.5f, end - start, trackH, trackH * 0.5f, theme.switchOff);
    if (enabled) {
      rounded(g, start, y - trackH * 0.5f, std::clamp(x, start, end) - start,
          trackH, trackH * 0.5f, dragging ? theme.accentHover : theme.accent);
    }
    if ((focused || dragging) && enabled) {
      rounded(g, x - 10.5f * k, y - 10.5f * k, 21.0f * k, 21.0f * k, 10.5f * k,
          theme.hover, theme.accent, 1.4f * k);
    }
    const float r = (dragging ? 7.8f : hovered ? 7.6f : 7.2f) * k;
    Gdiplus::SolidBrush thumbFill(gdip(theme.card));
    g.FillEllipse(&thumbFill, x - r, y - r, r * 2.0f, r * 2.0f);
    Gdiplus::Pen thumbOutline(gdip(enabled ? (dragging ? theme.accentHover : theme.accent) : theme.border),
                 (dragging || hovered ? 1.8f : 1.4f) * k);
    g.DrawEllipse(&thumbOutline, x - r, y - r, r * 2.0f, r * 2.0f);
  };

  const HDC buffer = CreateCompatibleDC(dc);
  const HBITMAP bitmap = buffer ? CreateCompatibleBitmap(dc, client.right, client.bottom) : nullptr;
  if (bitmap) {
    const HGDIOBJ previous = SelectObject(buffer, bitmap);
    drawFrame(buffer);
    BitBlt(dc, 0, 0, client.right, client.bottom, buffer, 0, 0, SRCCOPY);
    SelectObject(buffer, previous);
    DeleteObject(bitmap);
  } else {
    drawFrame(dc);
  }
  if (buffer) DeleteDC(buffer);
}

inline void drawControl(HWND hwnd, HDC dc, const Colors& theme, float k, Control kind) {
  RECT rc{};
  GetClientRect(hwnd, &rc);
  if (kind == Control::Trackbar) {
    drawTrackbar(hwnd, dc, rc, k, theme);
    return;
  }
  fill(dc, rc, theme.card);
  const auto font = reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
  if (kind == Control::SliderValue) {
    wchar_t value[32]{};
    GetWindowTextW(hwnd, value, ARRAYSIZE(value));
    drawText(dc, font, value, rc, theme.muted, DT_RIGHT);
    return;
  }
  const bool enabled = IsWindowEnabled(hwnd) != FALSE;
  const bool focused = GetFocus() == hwnd;
  const bool hovered = isControlHovered(hwnd);
  const int padding = std::lround(11 * k);
  Gdiplus::Graphics g(dc);
  g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

  if (kind == Control::Segments) {
    // The underlying list keeps its keyboard and accessibility behavior.
    const int count=int(SendMessageW(hwnd,CB_GETCOUNT,0,0));
    const int selected=int(SendMessageW(hwnd,CB_GETCURSEL,0,0));
    rounded(g,.75f,.75f,rc.right-1.5f,rc.bottom-1.5f,8*k,theme.group,
      focused?theme.accent:theme.border,focused?1.5f*k:1.f);
    POINT mouse{};
    const bool over=hovered&&GetCursorPos(&mouse)&&ScreenToClient(hwnd,&mouse);
    for(int i=0;i<count;++i){
      RECT part{rc.right*i/count,0,rc.right*(i+1)/count,rc.bottom};
      const bool on=i==selected,hot=over&&PtInRect(&part,mouse);
      if(on||hot)rounded(g,part.left+2*k,2*k,part.right-part.left-4*k,part.bottom-4*k,
          6*k,on?theme.accent:theme.hover);
      const auto value=comboCaption(hwnd,i);
      drawText(dc,font,value.c_str(),part,on?theme.accentText:theme.text,DT_CENTER);
    }
    return;
  }

  if (kind == Control::ModPill) {
    const bool on = SendMessageW(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const COLORREF bg = !enabled ? theme.canvas
      : on ? (hovered ? theme.accentHover : theme.accent)
      : (hovered ? theme.hover : theme.field);
    const COLORREF fg = !enabled ? theme.muted : (on ? theme.accentText : theme.text);
    const COLORREF borderCol = (focused || hovered || on) && enabled ? theme.accent : theme.border;
    rounded(g, 0.75f, 0.75f, rc.right - 1.5f, rc.bottom - 1.5f, 7 * k,
        bg, borderCol, focused ? 1.5f * k : 1.0f);
    wchar_t caption[32]{};
    GetWindowTextW(hwnd, caption, ARRAYSIZE(caption));
    drawText(dc, font, caption, rc, fg, DT_CENTER);
    return;
  }

  if (kind == Control::Switch) {
    const bool on = SendMessageW(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const float trackW = 38 * k, trackH = 22 * k;
    const float x = rc.right - trackW - 4 * k;
    const float y = (rc.bottom - trackH) / 2.0f;
    if (focused) {
      rounded(g, x - 3 * k, y - 3 * k, trackW + 6 * k, trackH + 6 * k, 13 * k,
          theme.card, theme.accent, 1.5f * k);
    }
    const COLORREF trackFill = on
      ? (hovered && enabled ? theme.accentHover : theme.accent)
      : (hovered && enabled ? theme.hover : theme.switchOff);
    rounded(g, x, y, trackW, trackH, 11 * k, trackFill,
        on ? CLR_INVALID : (hovered && enabled ? theme.accent : theme.border), 1.0f);
    const float knob = 16 * k, inset = 3 * k;
    const float knobX = on ? x + trackW - knob - inset : x + inset;
    Gdiplus::SolidBrush knobFill(gdip(on ? theme.accentText : theme.card));
    g.FillEllipse(&knobFill, knobX, y + inset, knob, knob);
    Gdiplus::Pen knobOutline(gdip(on ? theme.accent : theme.border), 1.0f);
    g.DrawEllipse(&knobOutline, knobX, y + inset, knob, knob);
    wchar_t caption[160]{};
    GetWindowTextW(hwnd, caption, ARRAYSIZE(caption));
    rc.right = std::lround(x) - padding;
    if (rc.right>padding) drawText(dc, font, caption, rc, enabled ? theme.text : theme.muted, DT_LEFT);
    return;
  }

  const bool open = SendMessageW(hwnd, CB_GETDROPPEDSTATE, 0, 0) != FALSE;
  const COLORREF bg = !enabled ? theme.card : open ? theme.card : hovered ? theme.hover : theme.field;
  const COLORREF borderCol = (focused || open) ? theme.accent : (hovered && enabled) ? theme.accent : theme.border;
  rounded(g, 0.75f, 0.75f, rc.right - 1.5f, rc.bottom - 1.5f, 8 * k,
      bg, borderCol, (focused || open) ? 1.5f * k : 1.0f);
  const float centerX = rc.right - 16 * k;
  const float centerY = rc.bottom / 2.0f;
  const float sign = open ? -1.0f : 1.0f;
  Gdiplus::Pen chevron(gdip(enabled ? ((focused || open || hovered) ? theme.accent : theme.muted) : theme.border), 1.6f * k);
  chevron.SetStartCap(Gdiplus::LineCapRound);
  chevron.SetEndCap(Gdiplus::LineCapRound);
  chevron.SetLineJoin(Gdiplus::LineJoinRound);
  const Gdiplus::PointF tips[] = {
    {centerX - 3.8f * k, centerY - sign * 2.0f * k},
    {centerX, centerY + sign * 2.0f * k},
    {centerX + 3.8f * k, centerY - sign * 2.0f * k}
  };
  g.DrawLines(&chevron, tips, ARRAYSIZE(tips));
  rc.left += padding;
  rc.right -= std::lround(30 * k);
  const auto value = comboCaption(hwnd, SendMessageW(hwnd, CB_GETCURSEL, 0, 0));
  drawText(dc, font, value.c_str(), rc, enabled ? theme.text : theme.muted, DT_LEFT);
}

} // namespace settings_appearance
