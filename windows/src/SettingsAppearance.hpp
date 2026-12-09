#pragma once

#include <commctrl.h>
#include <algorithm>
#include <cmath>
#include <string>

namespace settings_appearance {

// Unified Apple-HIG-inspired geometry in 96-DPI design units (DIPs).
// Sized so both Chinese and long English labels fit comfortably with zero clipping
// and Tab 1 fits cleanly even on 1080p screens at 150% DPI scaling.
constexpr int width = 580;
constexpr int appearanceHeight = 458;
constexpr int height = 718;          // Tab 1 (Interaction) height
constexpr int systemHeight = 714;    // Tab 2 (System) height (includes Screenshot Protection card)
constexpr int margin = 20;
constexpr int rowLeft = 36;
constexpr int rowRight = width - rowLeft;   // 544
constexpr int fieldLeft = 208;              // 160 DIP label column + 12 DIP gutter
constexpr int fieldWidth = rowRight - fieldLeft; // 336 DIP control column
constexpr int tabTop = 58;
constexpr int tabHeight = 32;
constexpr int petNameRowY = 549;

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
    // Light mode: warm desk-paper canvas, warm-white cards, deep slate text (14.2:1),
    // muted slate (5.8:1), and CXMT Blue accent (7.1:1 with white).
    // Dark mode: calm charcoal base, elevated card surface, softened off-white text (13.5:1).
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

inline Gdiplus::Color gdip(COLORREF value, BYTE alpha = 255) {
    return Gdiplus::Color(alpha, GetRValue(value), GetGValue(value), GetBValue(value));
}

inline void fill(HDC dc, const RECT& rect, COLORREF color) {
    SetDCBrushColor(dc, color);
    FillRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

inline void rounded(Gdiplus::Graphics& g, float x, float y, float w, float h, float radius,
                    COLORREF fillColor, COLORREF outline = CLR_INVALID, float outlineWidth = 1.0f) {
    if (w <= 0 || h <= 0) return;
    const float d = std::min(radius * 2.0f, std::min(w, h));
    Gdiplus::GraphicsPath path;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
    Gdiplus::SolidBrush body(gdip(fillColor));
    g.FillPath(&body, &path);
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

inline void drawPage(Gdiplus::Graphics& g, bool dark, int page, float k) {
    const Colors theme = colors(dark);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    // Segmented control capsule for Appearance / Interaction / System tabs
    rounded(g, margin * k + 0.5f, tabTop * k + 0.5f, (width - 2 * margin) * k - 1.0f,
            tabHeight * k - 1.0f, 10 * k, theme.group, theme.border, 1.0f);

    const auto card = [&](int top, int bottom) {
        rounded(g, margin * k + 0.5f, top * k + 0.5f, (width - 2 * margin) * k - 1.0f,
                (bottom - top) * k - 1.0f, 12 * k, theme.card, theme.border, 1.0f);
    };
    if (page == 1) {
        card(104, 270);
        card(280, 474);
        card(484, 700);
        for (int y : {148, 188, 230, 320, 360, 396, 436, 543, 600, 640}) {
            separator(g, k, y, theme.border);
        }
    } else if (page == 2) {
        card(104, 234);
        card(246, 564);
        card(574, 694);
        for (int y : {148, 190, 290, 332, 374, 416, 458, 517, 617}) {
            separator(g, k, y, theme.border);
        }
    } else {
        card(104, 242);
        card(254, 438);
        for (int y : {150, 196, 300, 344, 390}) {
            separator(g, k, y, theme.border);
        }
    }
}

enum class Control : UINT_PTR { Switch = 1, Combo, Edit, Trackbar, SliderValue, ValuePill, HoverOnly };

inline bool isControlHovered(HWND hwnd) {
    return GetPropW(hwnd, L"CatCtrlHover") != nullptr;
}

inline void drawTrackbar(HWND hwnd, HDC dc, const RECT& client, float k, const Colors& theme) {
    if (client.right <= 0 || client.bottom <= 0) return;
    RECT channel{}, thumb{};
    SendMessageW(hwnd, TBM_GETCHANNELRECT, 0, reinterpret_cast<LPARAM>(&channel));
    SendMessageW(hwnd, TBM_GETTHUMBRECT, 0, reinterpret_cast<LPARAM>(&thumb));
    const float y = client.bottom / 2.0f;
    const float start = static_cast<float>(channel.left);
    const float end = static_cast<float>(std::max(channel.left, channel.right));
    // Compute thumb center directly from logical range/pos so rapid drag never lags behind TBM_GETTHUMBRECT.
    const LRESULT minPos = SendMessageW(hwnd, TBM_GETRANGEMIN, 0, 0);
    const LRESULT maxPos = SendMessageW(hwnd, TBM_GETRANGEMAX, 0, 0);
    const LRESULT curPos = SendMessageW(hwnd, TBM_GETPOS, 0, 0);
    float x = (thumb.left + thumb.right) / 2.0f;
    if (maxPos > minPos && end > start) {
        const float frac = std::clamp(static_cast<float>(curPos - minPos) / static_cast<float>(maxPos - minPos), 0.0f, 1.0f);
        const float pad = 8.0f * k;
        const float trackStart = start + pad;
        const float trackEnd = std::max(trackStart, end - pad);
        x = trackStart + (trackEnd - trackStart) * frac;
    }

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
        // Soft drop ring + crisp white/card thumb with accent border
        Gdiplus::SolidBrush thumbFill(gdip(theme.card));
        g.FillEllipse(&thumbFill, x - r, y - r, r * 2.0f, r * 2.0f);
        Gdiplus::Pen thumbOutline(gdip(enabled ? (dragging ? theme.accentHover : theme.accent) : theme.border),
                                  (dragging || hovered ? 1.8f : 1.4f) * k);
        g.DrawEllipse(&thumbOutline, x - r, y - r, r * 2.0f, r * 2.0f);
    };

    // Single atomic offscreen blit eliminates drag ghosting on Windows 10/11.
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

inline void drawControl(HWND hwnd, HDC dc, bool dark, float k, Control kind) {
    const auto theme = colors(dark);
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

    if (kind == Control::ValuePill) {
        rounded(g, 0.75f, 0.75f, rc.right - 1.5f, rc.bottom - 1.5f, 8 * k,
                theme.field, theme.border, 1.0f);
        wchar_t caption[128]{};
        GetWindowTextW(hwnd, caption, ARRAYSIZE(caption));
        rc.left += padding;
        rc.right -= padding;
        drawText(dc, font, caption, rc, theme.text, DT_LEFT);
        return;
    }

    if (kind == Control::Switch) {
        const bool on = SendMessageW(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
        const float trackW = 38 * k, trackH = 22 * k;
        const float x = rc.right - trackW - 2 * k;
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
        drawText(dc, font, caption, rc, enabled ? theme.text : theme.muted, DT_LEFT);
        return;
    }

    // Unified ComboBox surface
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
