#pragma once

#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>

// The corner cat uses a separate no-activate bubble so the transparent area
// around the message never intercepts clicks or resizes the cat's hit target.
class PeekGreeting {
public:
    PeekGreeting() = default;
    PeekGreeting(const PeekGreeting&) = delete;
    PeekGreeting& operator=(const PeekGreeting&) = delete;
    ~PeekGreeting() { dismiss(); }

    void show(HWND pet, const wchar_t* text, float dpi, double expiresAt, bool excludeFromCapture = false) {
        dismiss();
        RECT cat{}, work{};
        if (!frames(pet, cat, work)) return;

        constexpr float textWidth = 280.0f;
        const float padding = 12.0f * dpi;
        const float maxWidth = std::min(textWidth * dpi, work.right - work.left - 2 * padding);
        if (maxWidth < 1.0f) return;

        using namespace Gdiplus;
        Font font(L"Microsoft YaHei UI", 14.0f * dpi, FontStyleBold, UnitPixel);
        StringFormat centered;
        centered.SetAlignment(StringAlignmentCenter);
        centered.SetLineAlignment(StringAlignmentCenter);
        Bitmap probe(1, 1, PixelFormat32bppPARGB);
        Graphics measure(&probe);
        RectF bounds;
        measure.MeasureString(text, -1, &font, RectF(0, 0, maxWidth, 256.0f * dpi), &centered, &bounds);
        const int width = std::max(1, static_cast<int>(std::ceil(bounds.Width + 2 * padding + 2)));
        const int height = std::max(1, static_cast<int>(std::ceil(bounds.Height + 2 * padding + 2)));
        const POINT target = origin(cat, work, width, height, dpi);

        HWND bubble = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW,
            L"STATIC", text, WS_POPUP, target.x, target.y, width, height, pet, nullptr,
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
                painter.DrawString(text, -1, &font,
                    RectF(padding, padding, width - 2 * padding, height - 2 * padding), &centered, &white);
            }
            POINT src{};
            POINT dest = target;
            SIZE size{width, height};
            BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
            painted = UpdateLayeredWindow(bubble, screen, &dest, &size, memory, &src, 0, &blend, ULW_ALPHA);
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
        SetWindowDisplayAffinity(window_, excludeFromCapture ? 0x00000011u : 0x00000000u);
        ShowWindow(window_, SW_SHOWNOACTIVATE);
    }

    HWND hwnd() const { return window_; }

    void applyCaptureExclusion(bool exclude) {
        if (window_ && IsWindow(window_)) {
            SetWindowDisplayAffinity(window_, exclude ? 0x00000011u : 0x00000000u);
        }
    }

    void follow(HWND pet) {
        if (!window_) return;
        RECT cat{}, work{}, bubble{};
        if (!frames(pet, cat, work) || !GetWindowRect(window_, &bubble)) return;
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
    }

private:
    static bool frames(HWND pet, RECT& cat, RECT& work) {
        MONITORINFO display{sizeof(display)};
        if (!GetWindowRect(pet, &cat) || !GetMonitorInfoW(MonitorFromWindow(pet, MONITOR_DEFAULTTONEAREST), &display))
            return false;
        work = display.rcWork;
        return true;
    }

    static POINT origin(const RECT& cat, const RECT& work, int width, int height, float dpi) {
        const LONG gap = std::lround(8.0f * dpi);
        const LONG top = work.top + gap;
        const LONG bottom = std::max(top, work.bottom - gap - height);
        return {std::max(work.left + gap, cat.left - gap - width),
                std::clamp((cat.top + cat.bottom - height) / 2, top, bottom)};
    }

    HWND window_ = nullptr;
    double expiresAt_ = 0.0;
    float dpi_ = 1.0f;
};
