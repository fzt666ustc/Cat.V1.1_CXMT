#pragma once

#include <algorithm>
#include <cstdint>
#include <cwctype>
#include <string>

#ifdef _WIN32
#include <windows.h>
#else
// Minimal fallback definitions so pure logic compiles natively in macOS/Linux unit tests.
using UINT = unsigned int;
using DWORD = std::uint32_t;
#ifndef MOD_ALT
#define MOD_ALT     0x0001
#define MOD_CONTROL 0x0002
#define MOD_SHIFT   0x0004
#define MOD_WIN     0x0008
#endif
#ifndef VK_ESCAPE
#define VK_ESCAPE   0x1B
#define VK_RETURN   0x0D
#define VK_SHIFT    0x10
#define VK_CONTROL  0x11
#define VK_MENU     0x12
#define VK_PAUSE    0x13
#define VK_PRIOR    0x21
#define VK_NEXT     0x22
#define VK_END      0x23
#define VK_HOME     0x24
#define VK_SNAPSHOT 0x2C
#define VK_INSERT   0x2D
#define VK_LWIN     0x5B
#define VK_RWIN     0x5C
#define VK_F1       0x70
#define VK_F12      0x7B
#define VK_F13      0x7C
#define VK_F15      0x7E
#define VK_SCROLL   0x91
#define VK_LSHIFT   0xA0
#define VK_RSHIFT   0xA1
#define VK_LCONTROL 0xA2
#define VK_RCONTROL 0xA3
#define VK_LMENU    0xA4
#define VK_RMENU    0xA5
#define VK_OEM_3    0xC0
#endif
#endif

namespace windows_screenshot {

constexpr DWORD kWdaNone = 0x00000000u;
constexpr DWORD kWdaExcludeFromCapture = 0x00000011u;
constexpr UINT kAllowedMods = MOD_ALT | MOD_CONTROL | MOD_SHIFT | MOD_WIN;
constexpr UINT kRequiredComboMods = MOD_ALT | MOD_CONTROL | MOD_WIN;

inline bool isModifierVirtualKey(UINT vk) {
    switch (vk) {
        case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
        case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
        case VK_MENU: case VK_LMENU: case VK_RMENU:
        case VK_LWIN: case VK_RWIN:
            return true;
        default:
            return false;
    }
}

/// Keys that colleagues commonly bind as a single-key screenshot shortcut (no Ctrl/Alt/Win required).
inline bool isSingleKeyAllowed(UINT vk) {
    if (vk == VK_OEM_3) return true;                     // · / ` directly below Esc
    if (vk == VK_SNAPSHOT) return true;                  // PrintScreen
    if (vk >= VK_F1 && vk <= VK_F15) return true;        // F1–F15
    switch (vk) {
        case VK_PAUSE: case VK_SCROLL: case VK_INSERT:
        case VK_HOME: case VK_END: case VK_PRIOR: case VK_NEXT:
            return true;
        default:
            return false;
    }
}

struct Chord {
    UINT vk = 0;
    UINT mods = 0;

    bool isEmpty() const { return vk == 0; }

    bool isValid() const {
        if (vk == 0 || vk > 254 || vk == VK_ESCAPE || isModifierVirtualKey(vk)) return false;
        if ((mods & ~kAllowedMods) != 0) return false;
        if (isSingleKeyAllowed(vk)) return true;
        return (mods & kRequiredComboMods) != 0;
    }

    bool matches(UINT keyVk, UINT keyMods) const {
        if (!isValid()) return false;
        return keyVk == vk && (keyMods & kAllowedMods) == (mods & kAllowedMods);
    }

    bool operator==(const Chord& other) const { return vk == other.vk && mods == other.mods; }
    bool operator!=(const Chord& other) const { return !(*this == other); }
};

/// Returns 0 = not built-in capture, 1 = instant full-screen capture (PrtScn), 2 = interactive snip (Win+Shift+S).
inline int builtInWindowsCaptureKind(UINT vk, UINT mods) {
    const UINT m = mods & kAllowedMods;
    if (vk == VK_SNAPSHOT) {
        // Plain PrtScn / Alt+PrtScn / Win+PrtScn (on Win11 PrtScn can also launch Snipping Tool overlay;
        // if an overlay opens, overlay polling automatically keeps the cat hidden until snipping finishes!)
        return 1;
    }
    if (vk == 'S' && (m == (MOD_WIN | MOD_SHIFT))) {
        return 2;
    }
    return 0;
}

inline std::wstring formatChordCaption(Chord chord, bool english) {
    if (!chord.isValid()) {
        return english ? L"Click to record (` / F1 / Alt+A)" : L"点击录制（如 · / F1 / Alt+A）";
    }
    std::wstring out;
    if (chord.mods & MOD_CONTROL) out += L"Ctrl + ";
    if (chord.mods & MOD_ALT) out += L"Alt + ";
    if (chord.mods & MOD_SHIFT) out += L"Shift + ";
    if (chord.mods & MOD_WIN) out += L"Win + ";

    if (chord.vk == VK_OEM_3) return out + (english ? L"`" : L"·");
    if (chord.vk == VK_SNAPSHOT) return out + L"PrtScn";
    if (chord.vk >= VK_F1 && chord.vk <= VK_F15) {
        return out + L"F" + std::to_wstring(chord.vk - VK_F1 + 1);
    }
    if (chord.vk == VK_PAUSE) return out + L"Pause";
    if (chord.vk == VK_SCROLL) return out + L"ScrollLock";
    if (chord.vk == VK_INSERT) return out + L"Insert";
    if (chord.vk == VK_HOME) return out + L"Home";
    if (chord.vk == VK_END) return out + L"End";
    if (chord.vk == VK_PRIOR) return out + L"PageUp";
    if (chord.vk == VK_NEXT) return out + L"PageDown";
    if ((chord.vk >= 'A' && chord.vk <= 'Z') || (chord.vk >= '0' && chord.vk <= '9')) {
        out.push_back(static_cast<wchar_t>(chord.vk));
        return out;
    }
#ifdef _WIN32
    wchar_t keyName[64] = {};
    const UINT scan = MapVirtualKeyW(chord.vk, MAPVK_VK_TO_VSC_EX);
    const LONG bits = static_cast<LONG>(((scan & 0xffu) << 16) | ((scan & 0xff00u) ? (1u << 24) : 0));
    if (GetKeyNameTextW(bits, keyName, ARRAYSIZE(keyName)) > 0) {
        return out + keyName;
    }
#endif
    return out + L"#" + std::to_wstring(chord.vk);
}

/// Scheme 3 avoidance state machine (matches Mac Rev 35 snappy 80ms-220ms restore semantics).
class AvoidanceTracker {
public:
    enum class Action { None, HideNow, RestoreNow };

    static constexpr double kRestoreDelay = 0.08;
    static constexpr double kConfirmKeyDelay = 0.12;
    static constexpr double kInstantFullScreenDelay = 0.18;
    static constexpr double kMouseUpRestoreDelay = 0.22;
    static constexpr double kRightClickCancelDelay = 0.10;
    static constexpr double kMaxHideWithoutOverlay = 6.0;

    bool isAvoiding() const { return avoiding_; }

    bool reset() {
        const bool was = avoiding_;
        avoiding_ = false;
        startedAt_ = 0.0;
        baselineClipSeq_ = 0;
        sawOverlay_ = false;
        sawPointerDown_ = false;
        hasRestoreAt_ = false;
        restoreAt_ = 0.0;
        return was;
    }

    bool triggerFromShortcut(double now, DWORD clipSeq, bool isInstantFullScreen = false) {
        const bool newlyHidden = !avoiding_;
        avoiding_ = true;
        startedAt_ = now;
        baselineClipSeq_ = clipSeq;
        sawOverlay_ = false;
        sawPointerDown_ = false;
        hasRestoreAt_ = isInstantFullScreen;
        restoreAt_ = isInstantFullScreen ? (now + kInstantFullScreenDelay) : 0.0;
        return newlyHidden;
    }

    bool handleEscapeKey(double now) {
        if (!avoiding_) return false;
        scheduleRestore(now + kRestoreDelay);
        return true;
    }

    bool handleConfirmKey(double now) {
        if (!avoiding_) return false;
        scheduleRestore(now + kConfirmKeyDelay);
        return true;
    }

    bool handleMouseButton(int button, bool isDown, double now, bool overlayActive) {
        if (!avoiding_) return false;
        if (button == 0) {
            if (isDown) {
                sawPointerDown_ = true;
                return false;
            }
            if (sawPointerDown_ && !overlayActive) {
                scheduleRestore(now + kMouseUpRestoreDelay);
                return true;
            }
        } else if (button == 1 && !isDown && !overlayActive) {
            scheduleRestore(now + kRightClickCancelDelay);
            return true;
        }
        return false;
    }

    Action poll(double now, bool enabled, bool overlayActive, DWORD clipSeq) {
        if (!enabled) {
            return reset() ? Action::RestoreNow : Action::None;
        }

        // Clipboard just received the screenshot -> restore right away!
        if (avoiding_ && clipSeq != baselineClipSeq_) {
            scheduleRestore(now + kRestoreDelay);
            if (hasRestoreAt_ && now >= restoreAt_) {
                reset();
                return Action::RestoreNow;
            }
            return Action::None;
        }

        if (overlayActive) {
            sawOverlay_ = true;
            if (!avoiding_) {
                avoiding_ = true;
                startedAt_ = now;
                baselineClipSeq_ = clipSeq;
                hasRestoreAt_ = false;
                return Action::HideNow;
            }
            if (hasRestoreAt_ && now >= restoreAt_) {
                reset();
                return Action::RestoreNow;
            }
            return Action::None;
        }

        if (!avoiding_) return Action::None;

        if (sawOverlay_ && !hasRestoreAt_) {
            scheduleRestore(now + kRestoreDelay);
        } else if ((now - startedAt_) >= kMaxHideWithoutOverlay) {
            reset();
            return Action::RestoreNow;
        }

        if (hasRestoreAt_ && now >= restoreAt_) {
            reset();
            return Action::RestoreNow;
        }
        return Action::None;
    }

private:
    void scheduleRestore(double target) {
        if (!hasRestoreAt_ || target < restoreAt_) {
            hasRestoreAt_ = true;
            restoreAt_ = target;
        }
    }

    bool avoiding_ = false;
    double startedAt_ = 0.0;
    DWORD baselineClipSeq_ = 0;
    bool sawOverlay_ = false;
    bool sawPointerDown_ = false;
    bool hasRestoreAt_ = false;
    double restoreAt_ = 0.0;
};

#ifdef _WIN32
inline bool applyWindowCaptureExclusion(HWND hwnd, bool exclude) {
    if (!hwnd || !IsWindow(hwnd)) return false;
    const DWORD affinity = exclude ? kWdaExcludeFromCapture : kWdaNone;
    if (SetWindowDisplayAffinity(hwnd, affinity) != FALSE) return true;
    // Older pre-2004 Win10 builds do not know WDA_EXCLUDEFROMCAPTURE (0x11): keep window visible instead of failing hard.
    if (exclude) {
        SetWindowDisplayAffinity(hwnd, kWdaNone);
    }
    return false;
}

inline bool equalsIgnoreCaseW(const wchar_t* a, const wchar_t* b) {
    if (!a || !b) return false;
    while (*a && *b) {
        if (std::towlower(*a) != std::towlower(*b)) return false;
        ++a; ++b;
    }
    return *a == 0 && *b == 0;
}

inline bool containsIgnoreCaseW(const wchar_t* hay, const wchar_t* needle) {
    if (!hay || !needle || !*needle) return false;
    for (const wchar_t* p = hay; *p; ++p) {
        const wchar_t* h = p;
        const wchar_t* n = needle;
        while (*h && *n && std::towlower(*h) == std::towlower(*n)) { ++h; ++n; }
        if (!*n) return true;
    }
    return false;
}

inline bool queryWindowProcessBaseName(DWORD pid, wchar_t* outBuf, DWORD outCap) {
    if (!pid || !outBuf || outCap == 0) return false;
    outBuf[0] = 0;
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc) return false;
    wchar_t full[MAX_PATH] = {};
    DWORD len = ARRAYSIZE(full);
    bool ok = QueryFullProcessImageNameW(proc, 0, full, &len) != FALSE && len > 0;
    CloseHandle(proc);
    if (!ok) return false;
    const wchar_t* slash = full;
    for (const wchar_t* p = full; *p; ++p) {
        if (*p == L'\\' || *p == L'/') slash = p + 1;
    }
    wcsncpy_s(outBuf, outCap, slash, _TRUNCATE);
    return outBuf[0] != 0;
}

/// Lightweight check for active interactive Windows screenshot overlays (Snipping Tool, ScreenClippingHost,
/// WeChat/WeCom/Feishu/DingTalk/QQ/Snipaste/PixPin/ShareX). Ignores normal chat windows & small floating pins.
inline bool isScreenshotOverlayVisible(DWORD selfPid) {
    struct ProbeCtx {
        DWORD selfPid;
        bool found;
    } ctx{ selfPid, false };

    EnumWindows([](HWND hwnd, LPARAM lp) -> BOOL {
        auto* p = reinterpret_cast<ProbeCtx*>(lp);
        if (!IsWindowVisible(hwnd) || IsIconic(hwnd)) return TRUE;

        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == 0 || pid == p->selfPid) return TRUE;

        const LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        if (exStyle & WS_EX_LAYERED) {
            BYTE alpha = 255;
            DWORD flags = 0;
            if (GetLayeredWindowAttributes(hwnd, nullptr, &alpha, &flags) && (flags & LWA_ALPHA) && alpha <= 2) {
                return TRUE;
            }
        }

        RECT rc{};
        if (!GetWindowRect(hwnd, &rc)) return TRUE;
        const int w = rc.right - rc.left;
        const int h = rc.bottom - rc.top;
        if (w < 400 || h < 250) return TRUE;

        HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi{ sizeof(mi) };
        int monW = GetSystemMetrics(SM_CXSCREEN);
        int monH = GetSystemMetrics(SM_CYSCREEN);
        if (mon && GetMonitorInfoW(mon, &mi)) {
            monW = std::max(1, static_cast<int>(mi.rcMonitor.right - mi.rcMonitor.left));
            monH = std::max(1, static_cast<int>(mi.rcMonitor.bottom - mi.rcMonitor.top));
        }

        const bool coversLarge = (w >= monW * 55 / 100 && h >= monH * 55 / 100);
        if (!coversLarge) return TRUE;
        const bool coversNearlyFull = (w >= monW * 80 / 100 && h >= monH * 80 / 100);
        const bool isTopmost = (exStyle & WS_EX_TOPMOST) != 0;

        wchar_t cls[128] = {};
        GetClassNameW(hwnd, cls, ARRAYSIZE(cls));

        // Fast class-name checks for dedicated capture overlays (avoid OpenProcess on unrelated windows).
        if (containsIgnoreCaseW(cls, L"SnapshotWnd") ||
            containsIgnoreCaseW(cls, L"ScreenShot") ||
            containsIgnoreCaseW(cls, L"ScreenClipping")) {
            p->found = true;
            return FALSE;
        }

        // Only inspect process image name for topmost large windows (or Windows CoreWindow snipping host).
        const bool isCoreWindow = equalsIgnoreCaseW(cls, L"Windows.UI.Core.CoreWindow");
        if (!isTopmost && !isCoreWindow) return TRUE;

        wchar_t exe[MAX_PATH] = {};
        if (!queryWindowProcessBaseName(pid, exe, ARRAYSIZE(exe))) return TRUE;

        // Windows 10/11 built-in Win+Shift+S / Snipping Tool overlay
        if (equalsIgnoreCaseW(exe, L"ScreenClippingHost.exe") ||
            equalsIgnoreCaseW(exe, L"SnippingTool.exe")) {
            p->found = true;
            return FALSE;
        }

        // Dedicated screenshot tools (only when full-screen capture overlay is up, not small pinned images)
        if (isTopmost && (equalsIgnoreCaseW(exe, L"Snipaste.exe") ||
                          equalsIgnoreCaseW(exe, L"PixPin.exe") ||
                          equalsIgnoreCaseW(exe, L"ShareX.exe") ||
                          equalsIgnoreCaseW(exe, L"FSCapture.exe") ||
                          equalsIgnoreCaseW(exe, L"FastStoneCapture.exe"))) {
            p->found = true;
            return FALSE;
        }

        // Enterprise/chat tools: require topmost AND nearly full-screen so normal chat windows never false-trigger!
        if (isTopmost && coversNearlyFull &&
            (equalsIgnoreCaseW(exe, L"WeChat.exe") ||
             equalsIgnoreCaseW(exe, L"Weixin.exe") ||
             equalsIgnoreCaseW(exe, L"WXWork.exe") ||
             equalsIgnoreCaseW(exe, L"Feishu.exe") ||
             equalsIgnoreCaseW(exe, L"Lark.exe") ||
             equalsIgnoreCaseW(exe, L"DingTalk.exe") ||
             equalsIgnoreCaseW(exe, L"QQ.exe") ||
             equalsIgnoreCaseW(exe, L"CIMI.exe"))) {
            p->found = true;
            return FALSE;
        }

        return TRUE;
    }, reinterpret_cast<LPARAM>(&ctx));

    return ctx.found;
}
#endif

} // namespace windows_screenshot
