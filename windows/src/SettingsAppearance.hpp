#pragma once

#include <commctrl.h>

namespace settings_appearance {

constexpr int width = 552;
constexpr int height = 783;
constexpr int systemHeight = 572;
constexpr int margin = 22;
constexpr int rowLeft = 40;
constexpr int rowRight = width - rowLeft;
constexpr int fieldLeft = 178;
constexpr int tabTop = 72;
constexpr int tabHeight = 36;
constexpr int petNameRowY = 613;

struct Colors {
    COLORREF canvas;
    COLORREF card;
    COLORREF group;
    COLORREF field;
    COLORREF hover;
    COLORREF border;
    COLORREF text;
    COLORREF muted;
    COLORREF accent;
    COLORREF accentText;
    COLORREF switchOff;
    COLORREF danger;
};

inline Colors colors(bool dark) {
    HIGHCONTRASTW accessibility{};
    accessibility.cbSize = sizeof(accessibility);
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(accessibility), &accessibility, 0) &&
        (accessibility.dwFlags & HCF_HIGHCONTRASTON)) {
        const COLORREF bg = GetSysColor(COLOR_WINDOW);
        const COLORREF text = GetSysColor(COLOR_WINDOWTEXT);
        const COLORREF highlight = GetSysColor(COLOR_HIGHLIGHT);
        return {bg, bg, bg, bg, bg, text, text, text, highlight,
                GetSysColor(COLOR_HIGHLIGHTTEXT), bg, text};
    }
    return dark
        ? Colors{RGB(25, 26, 31), RGB(35, 37, 44), RGB(45, 47, 55),
                 RGB(47, 49, 58), RGB(57, 60, 72), RGB(63, 66, 77),
                 RGB(246, 247, 250), RGB(174, 181, 194), RGB(164, 192, 255),
                 RGB(13, 31, 73), RGB(70, 74, 85), RGB(255, 155, 160)}
        : Colors{RGB(246, 247, 250), RGB(255, 255, 255), RGB(233, 236, 242),
                 RGB(241, 243, 247), RGB(228, 234, 245), RGB(215, 221, 231),
                 RGB(26, 31, 42), RGB(87, 96, 112), RGB(42, 92, 191),
                 RGB(255, 255, 255), RGB(223, 227, 236), RGB(163, 41, 50)};
}

inline Gdiplus::Color gdip(COLORREF value) {
    return Gdiplus::Color(255, GetRValue(value), GetGValue(value), GetBValue(value));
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
    rounded(g, margin * k, tabTop * k, (width - 2 * margin) * k, tabHeight * k, 12 * k, theme.group);

    const auto card = [&](int top, int bottom) {
        rounded(g, margin * k + 0.5f, top * k + 0.5f, (width - 2 * margin) * k - 1,
                (bottom - top) * k - 1, 14 * k, theme.card, theme.border);
    };
    if (page == 1) {
        card(126, 308);
        card(320, 517);
        card(529, 761);
        for (int y : {173, 217, 261, 361, 399, 437, 475, 605, 681})
            separator(g, k, y, theme.border);
    } else if (page == 2) {
        card(126, 264);
        card(276, 548);
        for (int y : {173, 217, 323, 367, 411, 455, 499}) separator(g, k, y, theme.border);
    } else {
        card(126, 264);
        card(276, 460);
        for (int y : {173, 217, 323, 367, 411}) separator(g, k, y, theme.border);
    }
}

enum class Control : UINT_PTR { Switch = 1, Combo, Edit, Trackbar, SliderValue };

inline void drawTrackbar(HWND hwnd, HDC dc, const RECT& client, float k, const Colors& theme) {
    if (client.right <= 0 || client.bottom <= 0) return;
    RECT channel{}, thumb{};
    SendMessageW(hwnd, TBM_GETCHANNELRECT, 0, reinterpret_cast<LPARAM>(&channel));
    SendMessageW(hwnd, TBM_GETTHUMBRECT, 0, reinterpret_cast<LPARAM>(&thumb));
    const float y = client.bottom / 2.0f;
    const float x = (thumb.left + thumb.right) / 2.0f;
    const float start = static_cast<float>(channel.left);
    const float end = static_cast<float>(std::max(channel.left, channel.right));

    const auto drawFrame = [&](HDC target) {
        fill(target, client, theme.card);
        Gdiplus::Graphics g(target);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        rounded(g, start, y - 2.5f * k, end - start, 5 * k, 2.5f * k, theme.switchOff);
        if (IsWindowEnabled(hwnd))
            rounded(g, start, y - 2.5f * k, std::clamp(x, start, end) - start, 5 * k, 2.5f * k, theme.accent);
        if (GetFocus() == hwnd && IsWindowEnabled(hwnd))
            rounded(g, x - 10 * k, y - 10 * k, 20 * k, 20 * k, 10 * k, theme.card, theme.accent, 1.5f * k);
        rounded(g, x - 7.5f * k, y - 7.5f * k, 15 * k, 15 * k, 7.5f * k, theme.card,
                IsWindowEnabled(hwnd) ? theme.accent : theme.border);
    };

    // Present the card background, track and thumb as one frame during a drag.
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
    const bool enabled = IsWindowEnabled(hwnd);
    const bool focused = GetFocus() == hwnd;
    const int padding = std::lround(12 * k);
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    if (kind == Control::Switch) {
        const bool on = SendMessageW(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
        const float trackW = 38 * k, trackH = 22 * k;
        const float x = rc.right - trackW - 1 * k;
        const float y = (rc.bottom - trackH) / 2;
        if (focused)
            rounded(g, x - 3 * k, y - 3 * k, trackW + 6 * k, trackH + 6 * k, 13 * k,
                    theme.card, theme.accent, 1.5f * k);
        rounded(g, x, y, trackW, trackH, 11 * k, on ? theme.accent : theme.switchOff,
                on ? CLR_INVALID : theme.border);
        const float knob = 16 * k, inset = 3 * k;
        const float knobX = on ? x + trackW - knob - inset : x + inset;
        Gdiplus::SolidBrush knobFill(gdip(on ? theme.accentText : theme.card));
        g.FillEllipse(&knobFill, knobX, y + inset, knob, knob);
        Gdiplus::Pen knobOutline(gdip(on ? theme.accent : theme.border));
        g.DrawEllipse(&knobOutline, knobX, y + inset, knob, knob);
        wchar_t caption[160]{};
        GetWindowTextW(hwnd, caption, ARRAYSIZE(caption));
        rc.right = std::lround(x) - padding;
        drawText(dc, font, caption, rc, enabled ? theme.text : theme.muted, DT_LEFT);
        return;
    }

    const bool open = SendMessageW(hwnd, CB_GETDROPPEDSTATE, 0, 0) != FALSE;
    rounded(g, 0.75f, 0.75f, rc.right - 1.5f, rc.bottom - 1.5f, 8 * k,
            enabled ? theme.field : theme.card, (focused || open) ? theme.accent : theme.border,
            (focused || open) ? 1.5f * k : 1.0f);
    const float centerX = rc.right - 17 * k;
    const float centerY = rc.bottom / 2.0f;
    const float sign = open ? -1.0f : 1.0f;
    Gdiplus::Pen chevron(gdip(enabled ? theme.muted : theme.border), 1.6f * k);
    chevron.SetStartCap(Gdiplus::LineCapRound);
    chevron.SetEndCap(Gdiplus::LineCapRound);
    chevron.SetLineJoin(Gdiplus::LineJoinRound);
    const Gdiplus::PointF tips[] = {
        {centerX - 4 * k, centerY - sign * 2 * k},
        {centerX, centerY + sign * 2 * k},
        {centerX + 4 * k, centerY - sign * 2 * k}
    };
    g.DrawLines(&chevron, tips, ARRAYSIZE(tips));
    rc.left += padding;
    rc.right -= std::lround(33 * k);
    const auto value = comboCaption(hwnd, SendMessageW(hwnd, CB_GETCURSEL, 0, 0));
    drawText(dc, font, value.c_str(), rc, enabled ? theme.text : theme.muted, DT_LEFT);
}

} // namespace settings_appearance
