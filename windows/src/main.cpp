#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef WINVER
#define WINVER 0x0601
#endif
#define NOMINMAX
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
// MSVC's GDI+ headers call unqualified min()/max() inside inline helpers; NOMINMAX
// removes the macros, so the std overloads must be visible before <gdiplus.h>.
#include <algorithm>
using std::min;
using std::max;
#include <objidl.h>
#include <gdiplus.h>
#include <wtsapi32.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#if defined(__MINGW32__) && !defined(__IAudioMeterInformation_INTERFACE_DEFINED__)
// Some MinGW SDKs only forward-declare this Windows SDK COM interface.
MIDL_INTERFACE("C02216F6-8C67-4B5B-9D00-D008E73E0064")
IAudioMeterInformation : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE GetPeakValue(float* peak) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMeteringChannelCount(UINT* count) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetChannelsPeakValues(UINT count, float* peaks) = 0;
    virtual HRESULT STDMETHODCALLTYPE QueryHardwareSupport(DWORD* flags) = 0;
};
#endif
#include <string>
#include <vector>
#include <unordered_set>
#include <cmath>
#include <cstdlib>
#include <cwchar>
#include <cwctype>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include "KeyMap.hpp"
#include "InputEngine.hpp"
#include "CatPhysics.hpp"
#include "CatRenderer.hpp"
#include "SkinLibrary.hpp"
#include "SangouGreetings.hpp"
#include "CimiWakeName.hpp"
#include "MeetingVisibility.hpp"
#include "SettingsAppearance.hpp"
#include "CatPopupMenu.hpp"
#include <limits>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "wtsapi32.lib")

namespace {

constexpr const wchar_t* APP_VERSION = L"1.5.4";
constexpr const wchar_t* TRAY_OWNER_CLASS = L"SangouCIMITrayOwner-";
constexpr const wchar_t* OVERLAY_CLASS = L"SangouCIMIOverlayWindowClass";
constexpr double FRAME_INTERVAL = 1.0 / 60.0;
constexpr UINT WM_TRAYICON = WM_APP + 1;
constexpr UINT WM_WAKE_EXISTING = WM_APP + 2;
constexpr UINT WM_REQUEST_QUIT = WM_APP + 5;
constexpr UINT_PTR TIMER_RENDER = 1;
constexpr int HOTKEY_CLICKTHROUGH_ID = 101;
constexpr int HOTKEY_PEEK_ID = 102;
constexpr int HOTKEY_PEEK_NEXT_ID = 103;
UINT g_msgTaskbarCreated = 0;

enum MenuCmd : UINT {
    CMD_TOGGLE_VISIBLE = 1001,
    CMD_TOGGLE_CLICKTHROUGH,
    CMD_TOGGLE_TOPMOST,
    CMD_TOGGLE_AUTOHIDE_FS,
    CMD_TOGGLE_AUTOSTART,
    CMD_TOGGLE_BADGES,
    CMD_TOGGLE_KEY_LEGENDS,
    CMD_TOGGLE_FOOT,
    CMD_TOGGLE_TAIL,
    CMD_TOGGLE_MARQUEE,
    CMD_TOGGLE_LEVEL_KEYBOARD,
    CMD_TOGGLE_PET,
    CMD_OBS_OFF,
    CMD_OBS_TRANSPARENT,
    CMD_OBS_GREENSCREEN,
    CMD_TOGGLE_OBS_HIDE,
    CMD_TOGGLE_EDIT,
    CMD_LANG_ZH,
    CMD_LANG_EN,
    CMD_COAT_BLACK,
    CMD_COAT_SIAMESE,
    CMD_COAT_SHORTHAIR,
    CMD_COAT_ORANGE_WHITE,
    CMD_KB_MILK,
    CMD_KB_HACKER,
    CMD_KB_RETRO,
    CMD_EYE_LIME,
    CMD_EYE_BLUE,
    CMD_EYE_AMBER,
    CMD_EYE_CYAN,
    CMD_EYE_SOFT_AMBER,
    CMD_EYE_REFERENCE_HAZEL,
    CMD_SCALE_65,
    CMD_SCALE_85,
    CMD_SCALE_100,
    CMD_SCALE_125,
    CMD_SCALE_150,
    CMD_DEMO_BURST,
    CMD_RESET_POS,
    CMD_CHECK_UPDATE,
    CMD_OPEN_UPDATE,
    CMD_RELAUNCH_ADMIN,
    CMD_TOGGLE_RUN_AS_ADMIN,
    CMD_QUIT,
    CMD_RESTART,
    CMD_PRIVACY_OFF,
    CMD_PRIVACY_LOW,
    CMD_PRIVACY_HIGH,
    CMD_EYE_OLIVE_GOLD,
    CMD_TABLET_AUTO,
    CMD_TABLET_ON,
    CMD_TABLET_OFF,
    CMD_IMPORT_SKIN,
    CMD_OPEN_WORKSHOP,
    CMD_OPEN_WEBSITE,
    CMD_OPEN_SKINS_DIR,
    CMD_IMPORT_KB,
    CMD_OPEN_KB_PLAZA,
    CMD_OPEN_KB_DIR,
    CMD_OPEN_SETTINGS,
    CMD_BATCH_DELETE_SKINS,
    CMD_SKIN_SELECT_BASE = 4000,  // + index into AppState::skins.skins
    CMD_KB_SELECT_BASE = 6000,    // + index into AppState::kbLibrary.skins
    CMD_KB_DELETE_BASE = 7000,
    CMD_SKIN_RANGE = 900
};

struct BuiltInCoatOption {
    const wchar_t* chineseName;
    const wchar_t* englishName;
    EyeColorTheme menuIris;
    EyeColorTheme settingsIris;
};

// Order follows CatCoatTheme's first four entries and CMD_COAT_BLACK through CMD_COAT_ORANGE_WHITE.
constexpr BuiltInCoatOption builtInCoatOptions[] = {
    {L"经典小黑猫 (原版)", L"Classic Black Cat", EyeColorTheme::NeonChartreuse, EyeColorTheme::NeonChartreuse},
    {L"挖煤暹罗猫", L"Siamese Cat", EyeColorTheme::SiameseBlue, EyeColorTheme::SiameseBlue},
    {L"美短（银虎斑加白）", L"Silver Tabby Shorthair", EyeColorTheme::ReferenceHazel, EyeColorTheme::SoftAmber},
    {L"橘白猫", L"Orange & White Cat", EyeColorTheme::WarmAmber, EyeColorTheme::ReferenceHazel},
};
constexpr int builtInCoatCount = static_cast<int>(ARRAYSIZE(builtInCoatOptions));
static_assert(builtInCoatCount == CMD_COAT_ORANGE_WHITE - CMD_COAT_BLACK + 1);
static_assert(builtInCoatCount == static_cast<int>(CatCoatTheme::OrangeWhite) + 1);

void selectBuiltInCoat(CatSettings& settings, int index, EyeColorTheme iris) {
    settings.overrideSkinIris = false;
    settings.customSkin.clear();
    settings.coatTheme = static_cast<CatCoatTheme>(index);
    settings.eyeTheme = iris;
}

constexpr const wchar_t* DRESSING_ROOM_CLASS = L"KuroCatDressingRoomClass";
constexpr const wchar_t* SETTINGS_WINDOW_CLASS = L"KuroCatSettingsWindowClass";
constexpr int IDC_DRESSING_CHOOSE = 11;

struct RenderedPoseSnapshot {
    int w = 0, h = 0;
    std::string skinId;
    std::string kbSkinId;
    int coatTheme = 0;
    int eyeTheme = 0;
    int tabletMode = 0;
    bool flipHorizontal = false;
    int rotationDeg10 = 0;
    bool isEditMode = false;
    bool showKeyOverlay = false;
    bool hasFloatingBadges = false;
    bool isEnglish = false;
    bool isMusicPlaying = false;
    bool foregroundBlocksKeys = false;
    bool leftMouseDown = false;
    bool rightMouseDown = false;
    size_t activeKeyCount = 0;
    uint64_t activeKeyHash = 0;
    int totalKeystrokesToday = 0;
    int totalPetSessions = 0;
    int headX10 = 0, headY10 = 0;
    int leftPawY10 = 0, rightPawY10 = 0, thirdPawY10 = 0;
    int breath100 = 0, blink100 = 0, sleep100 = 0;
    int tail10 = 0, purr100 = 0, happy100 = 0;
    int sparkleCount = 0, zzzCount = 0, noteCount = 0;
    int music100 = 0, musicPhase20 = 0, marquee20 = 0;
    KeyboardMarqueeMode marqueeMode = KeyboardMarqueeMode::Sweep;

    bool operator==(const RenderedPoseSnapshot& o) const {
        return w == o.w && h == o.h &&
               skinId == o.skinId && kbSkinId == o.kbSkinId &&
               coatTheme == o.coatTheme && eyeTheme == o.eyeTheme &&
               tabletMode == o.tabletMode &&
               flipHorizontal == o.flipHorizontal && rotationDeg10 == o.rotationDeg10 &&
               isEditMode == o.isEditMode && showKeyOverlay == o.showKeyOverlay &&
               hasFloatingBadges == o.hasFloatingBadges && isEnglish == o.isEnglish &&
               isMusicPlaying == o.isMusicPlaying && foregroundBlocksKeys == o.foregroundBlocksKeys &&
               leftMouseDown == o.leftMouseDown && rightMouseDown == o.rightMouseDown &&
               activeKeyCount == o.activeKeyCount && activeKeyHash == o.activeKeyHash &&
               totalKeystrokesToday == o.totalKeystrokesToday && totalPetSessions == o.totalPetSessions &&
               headX10 == o.headX10 && headY10 == o.headY10 &&
               leftPawY10 == o.leftPawY10 && rightPawY10 == o.rightPawY10 && thirdPawY10 == o.thirdPawY10 &&
               breath100 == o.breath100 && blink100 == o.blink100 && sleep100 == o.sleep100 &&
               tail10 == o.tail10 && purr100 == o.purr100 && happy100 == o.happy100 &&
               sparkleCount == o.sparkleCount && zzzCount == o.zzzCount && noteCount == o.noteCount &&
               music100 == o.music100 && musicPhase20 == o.musicPhase20 &&
               marquee20 == o.marquee20 && marqueeMode == o.marqueeMode;
    }
};

enum class ToastKind { OpeningGreeting, ScheduledGreeting, HourlyReport };

struct AppState {
    HWND hwnd = nullptr;
    HWND menuOwnerHwnd = nullptr; // Non-NOACTIVATE helper window so TrackPopupMenu from tray NEVER fails!
    HICON trayIcon = nullptr;
    NOTIFYICONDATAW nid = {};

    CatSettings settings;
    InputEngine input;
    CatPhysics physics;
    SkinLibrary skins;
    KeyboardSkinLibrary kbLibrary;
    HWND dressingRoom = nullptr;    // 「换装间」 import window (nullptr when closed)
    std::wstring dressingStatusText;  // status line of 换装间; kind 0 neutral, 1 success, 2 error
    int dressingStatusKind = 0;
    float dressingScale = 1.0f;       // DPI scale of the 换装间 layout (design units are 96-dpi pixels)
    HWND settingsWnd = nullptr;     // unified native Settings window (nullptr when closed)
    HFONT settingsFont = nullptr;
    HFONT settingsBoldFont = nullptr;
    HFONT settingsTitleFont = nullptr;
    HFONT settingsSubFont = nullptr;
    HBRUSH settingsBgBrush = nullptr;
    bool settingsDark = false;
    bool settingsUpdating = false;
    int settingsTab = 0;            // 0 = Appearance, 1 = Interaction, 2 = System
    float settingsScale = 1.0f;
    std::vector<HWND> settingsTabCtrls[3];

    bool isVisible = true;
    bool isTucked = false;
    MeetingVisibility meetingVisibility;
    bool peekDragging = false;
    bool peekPlaced = false;
    bool peekPositionChosen = false;
    int peekDragOffsetY = 0;
    int peekOffsetFromBottom = 0;
    HMONITOR peekMonitor = nullptr;
    InputEngine quietInput;
    HANDLE hostProcess = nullptr;
    bool restartRequested = false;
    std::wstring launchArguments;
    DWORD startupNotifyPid = 0;
    std::wstring greeting;
    std::wstring lastGreeting;
    double toastStartedAt = -10.0;
    uint64_t lastAnnouncedDayHour = 0;
    std::array<std::optional<DWORD>, 2> lastScheduledGreetingDay;
    std::wstring pendingHourlyGreeting;
    ToastKind toastKind = ToastKind::OpeningGreeting;
    bool pendingOpeningToast = false;
    bool inputWarningShown = false;
    bool audioWarningShown = false;
    std::atomic<bool> audioAccessDenied{false};
    int peekHotkeyId = 0;
    UINT peekHotkeyModifiers = 0;
    UINT peekHotkeyKey = 0;
    bool recordingPeekHotkey = false;
    bool hiddenByFullscreen = false;
    bool isDragging = false;
    int dragMouseButton = 0; // 1 = primary (WM_LBUTTONDOWN), 2 = secondary (WM_RBUTTONDOWN when SM_SWAPBUTTON)
    int activeResizeCorner = -1; // -1 = none, 0=TL, 1=TR, 2=BL, 3=BR
    POINT resizeAnchorScreenPt = {};
    bool isRotating = false;
    bool rotateMoved = false;
    float rotateStartAngle = 0.0f;
    float rotateStartDeg = 0.0f;
    bool rButtonDown = false;
    POINT rButtonDownCursor = {};
    bool pendingMenuAfterAlt = false;
    double pendingMenuAltUpTime = 0.0;
    POINT pendingMenuPt = {};
    bool inContextMenu = false;
    POINT dragStartCursor = {};
    POINT dragStartWinOrigin = {};
    POINT lastDragCursor = {};
    float dragScruffDeltaX = 0.0f;
    float dragScruffDeltaY = 0.0f;
    bool hasLastHover = false;
    Pt lastHoverCanvas = {};
    std::string statsDay;
    int lastSavedPetSessions = 0;

    // Reusable 32-bit premultiplied DIB backing buffer
    HDC memDC = nullptr;
    HBITMAP dibBmp = nullptr;
    HBITMAP oldBmp = nullptr;
    void* dibBits = nullptr;
    int bufW = 0;
    int bufH = 0;

    double lastTickTime = 0.0;
    bool demoActive = false;
    double demoStartTime = 0.0;
    int demoStepIdx = 0;

    // Robustness against games, Win+L, sleep and display changes
    double nextFrameTime = 0.0;
    double lastRenderTime = 0.0;
    double nextHousekeepingTime = 0.0;
    double pendingTopmostTime = 0.0;
    int ulwFailures = 0;
    bool isElevated = false;
    bool foregroundBlocksKeys = false;   // foreground app runs as admin -> Windows (UIPI) hides its keys from us
    double lastBlockedForegroundTime = 0.0;
    double blockedForegroundSince = 0.0;
    bool warnedElevatedForeground = false;
    HWINEVENTHOOK foregroundHook = nullptr;

    // Idle/dirty rendering & background WASAPI polling
    bool forceRedraw = true;
    RenderedPoseSnapshot lastRenderedPose;
    std::atomic<bool> audioPollingEnabled{false};
    std::atomic<bool> audioSustainedPlaying{false};
    std::atomic<bool> audioMeetingOvertime{false};
    std::atomic<bool> audioThreadStop{false};
    std::mutex audioThreadMu;
    std::condition_variable audioThreadCv;
    std::thread audioThread;
    bool sessionNotifyRegistered = false;

    void destroyBuffer() {
        if (memDC && oldBmp) SelectObject(memDC, oldBmp);
        if (dibBmp) DeleteObject(dibBmp);
        if (memDC) DeleteDC(memDC);
        memDC = nullptr; dibBmp = nullptr; oldBmp = nullptr; dibBits = nullptr;
        bufW = 0; bufH = 0;
    }

    void ensureBuffer(int w, int h) {
        if (w == bufW && h == bufH && memDC && dibBits) return;
        destroyBuffer();

        HDC screenDC = GetDC(nullptr);
        memDC = CreateCompatibleDC(screenDC);
        ReleaseDC(nullptr, screenDC);

        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h; // top-down 32bpp DIB
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        dibBmp = CreateDIBSection(memDC, &bmi, DIB_RGB_COLORS, &dibBits, nullptr, 0);
        if (dibBmp) {
            oldBmp = (HBITMAP)SelectObject(memDC, dibBmp);
            bufW = w;
            bufH = h;
        }
    }
};

AppState* g_app = nullptr;

HICON createCatTrayIcon();

void showTrayBalloon(AppState& app, const wchar_t* title, const wchar_t* body) {
    NOTIFYICONDATAW b = app.nid;
    b.uFlags = NIF_INFO;
    b.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
    wcsncpy_s(b.szInfoTitle, title, _TRUNCATE);
    wcsncpy_s(b.szInfo, body, _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &b);
}

bool isForegroundFullscreen(HWND selfHwnd) {
    HWND fg = GetForegroundWindow();
    if (!fg || fg == selfHwnd || fg == GetDesktopWindow() || fg == GetShellWindow()) return false;
    wchar_t cls[64] = {};
    GetClassNameW(fg, cls, 63);
    if (wcscmp(cls, L"WorkerW") == 0 || wcscmp(cls, L"Progman") == 0 ||
        wcscmp(cls, L"Shell_TrayWnd") == 0 || wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0) return false;
    RECT wr = {};
    if (!GetWindowRect(fg, &wr)) return false;
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST), &mi)) return false;
    return wr.left <= mi.rcMonitor.left + 2 && wr.top <= mi.rcMonitor.top + 2 &&
           wr.right >= mi.rcMonitor.right - 2 && wr.bottom >= mi.rcMonitor.bottom - 2;
}

bool hasVisibleWindowAbove(HWND hwnd) {
    if (!hwnd) return false;
    HWND prev = GetWindow(hwnd, GW_HWNDPREV);
    int steps = 0;
    while (prev && steps++ < 16) {
        if (IsWindowVisible(prev)) {
            RECT r = {};
            if (GetWindowRect(prev, &r) && (r.right - r.left) > 4 && (r.bottom - r.top) > 4) {
                return true;
            }
        }
        prev = GetWindow(prev, GW_HWNDPREV);
    }
    return false;
}

void enableBestDpiAwareness() {
    // 1. Windows 10 1703+: Per-Monitor V2 DPI Awareness (dynamically loaded so Win7/8 won't fail to launch)
    if (HMODULE hUser32 = GetModuleHandleW(L"user32.dll")) {
        using SetDpiCtxFn = BOOL(WINAPI*)(HANDLE);
        auto fn = reinterpret_cast<SetDpiCtxFn>(GetProcAddress(hUser32, "SetProcessDpiAwarenessContext"));
        if (fn && fn(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)))) {
            return;
        }
    }
    // 2. Windows 8.1+: Per-Monitor DPI Awareness via shcore.dll
    if (HMODULE hShcore = LoadLibraryW(L"shcore.dll")) {
        using SetDpiAwareFn = HRESULT(WINAPI*)(int);
        auto fn = reinterpret_cast<SetDpiAwareFn>(GetProcAddress(hShcore, "SetProcessDpiAwareness"));
        bool ok = (fn && SUCCEEDED(fn(2)));
        FreeLibrary(hShcore);
        if (ok) return;
    }
    // 3. Windows Vista / 7: System DPI Awareness
    if (HMODULE hUser32 = GetModuleHandleW(L"user32.dll")) {
        using SetSysDpiFn = BOOL(WINAPI*)();
        auto fn = reinterpret_cast<SetSysDpiFn>(GetProcAddress(hUser32, "SetProcessDPIAware"));
        if (fn) fn();
    }
}

bool launchProcessArgs(const std::wstring& exePath, const std::wstring& args, HANDLE* process = nullptr) {
    std::wstring cmdLine = L"\"" + exePath + L"\"";
    if (!args.empty()) {
        cmdLine += L" ";
        cmdLine += args;
    }
    std::vector<wchar_t> cmdBuf(cmdLine.begin(), cmdLine.end());
    cmdBuf.push_back(L'\0');
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    BOOL ok = CreateProcessW(
        exePath.c_str(),
        cmdBuf.data(),
        nullptr, nullptr, FALSE,
        0, nullptr, nullptr,
        &si, &pi
    );
    if (ok) {
        CloseHandle(pi.hThread);
        if (process) *process = pi.hProcess;
        else CloseHandle(pi.hProcess);
        return true;
    }
    return false;
}

std::wstring startupEventName(DWORD launcherId) {
    return L"Local\\Cat.V1_CXMT.Start." + std::to_wstring(launcherId);
}

void signalCatReady(DWORD launcherId) {
    if (!launcherId) return;
    HANDLE ready = OpenEventW(EVENT_MODIFY_STATE, FALSE, startupEventName(launcherId).c_str());
    if (ready) {
        SetEvent(ready);
        CloseHandle(ready);
    }
}

int startCatForSkill() {
    DWORD session = 0;
    USEROBJECTFLAGS stationFlags{};
    if (!ProcessIdToSessionId(GetCurrentProcessId(), &session) || session == 0
        || !GetUserObjectInformationW(GetProcessWindowStation(), UOI_FLAGS, &stationFlags, sizeof(stationFlags), nullptr)
        || !(stationFlags.dwFlags & WSF_VISIBLE)) return 2;

    wchar_t path[32768] = {};
    DWORD length = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path)) return 6;
    const DWORD launcherId = GetCurrentProcessId();
    HANDLE ready = CreateEventW(nullptr, TRUE, FALSE, startupEventName(launcherId).c_str());
    if (!ready) return 6;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(ready);
        return 6;
    }

    HANDLE process = nullptr;
    if (!launchProcessArgs(path, L"--skill --ready-for " + std::to_wstring(launcherId), &process)) {
        const DWORD error = GetLastError();
        CloseHandle(ready);
        return error == ERROR_ACCESS_DENIED || error == ERROR_ELEVATION_REQUIRED
            || error == ERROR_ACCESS_DISABLED_BY_POLICY || error == ERROR_INVALID_IMAGE_HASH ? 5 : 6;
    }
    const HANDLE events[] = { ready, process };
    const DWORD status = WaitForMultipleObjects(ARRAYSIZE(events), events, FALSE, 10000);
    DWORD exitCode = 6;
    if (status == WAIT_OBJECT_0) exitCode = 0;
    if (status == WAIT_OBJECT_0 + 1) {
        DWORD failure = 0;
        if (GetExitCodeProcess(process, &failure) && failure != 0) exitCode = failure;
    }
    CloseHandle(process);
    CloseHandle(ready);
    return static_cast<int>(exitCode);
}

void fillTrayTipText(wchar_t* buffer, size_t capacity) {
    wcsncpy_s(buffer, capacity, L"Cat-CXMT", _TRUNCATE);
}

void registerTrayIcon(AppState& app) {
    if (!app.trayIcon) app.trayIcon = createCatTrayIcon();
    app.nid = {};
    app.nid.cbSize = sizeof(app.nid);
    app.nid.hWnd = app.menuOwnerHwnd ? app.menuOwnerHwnd : app.hwnd;
    app.nid.uID = 1;
    app.nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    app.nid.uCallbackMessage = WM_TRAYICON;
    app.nid.hIcon = app.trayIcon;
    fillTrayTipText(app.nid.szTip, sizeof(app.nid.szTip) / sizeof(app.nid.szTip[0]));
    if (!Shell_NotifyIconW(NIM_ADD, &app.nid)) {
        Shell_NotifyIconW(NIM_MODIFY, &app.nid);
    }
}

void updateTrayTip(AppState& app) {
    if (!app.nid.hWnd || !IsWindow(app.nid.hWnd)) return;
    NOTIFYICONDATAW tipNid = app.nid;
    tipNid.uFlags = NIF_TIP;
    fillTrayTipText(tipNid.szTip, sizeof(tipNid.szTip) / sizeof(tipNid.szTip[0]));
    if (!Shell_NotifyIconW(NIM_MODIFY, &tipNid)) {
        registerTrayIcon(app);
    } else {
        wcscpy_s(app.nid.szTip, tipNid.szTip);
    }
}

void ensureTrayIcon(AppState& app) {
    if (!app.nid.hWnd || !IsWindow(app.nid.hWnd)) {
        registerTrayIcon(app);
        return;
    }
    NOTIFYICONDATAW mod = app.nid;
    mod.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    fillTrayTipText(mod.szTip, sizeof(mod.szTip) / sizeof(mod.szTip[0]));
    if (!Shell_NotifyIconW(NIM_MODIFY, &mod)) {
        registerTrayIcon(app);
    } else {
        wcscpy_s(app.nid.szTip, mod.szTip);
    }
}

HICON createCatTrayIcon() {
    using namespace Gdiplus;
    constexpr int sz = 32;
    Bitmap bmp(sz, sz, PixelFormat32bppPARGB);
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.Clear(Color(0, 0, 0, 0));

    SolidBrush black(Color(255, 22, 22, 26));
    PointF lEar[3] = { {4, 15}, {6, 3}, {14, 11} };
    PointF rEar[3] = { {28, 15}, {26, 3}, {18, 11} };
    g.FillPolygon(&black, lEar, 3);
    g.FillPolygon(&black, rEar, 3);
    g.FillEllipse(&black, 4.0f, 8.0f, 24.0f, 21.0f);

    SolidBrush lime(Color(255, 201, 242, 64));
    g.FillEllipse(&lime, 8.5f, 14.5f, 6.0f, 5.2f);
    g.FillEllipse(&lime, 17.5f, 14.5f, 6.0f, 5.2f);
    g.FillEllipse(&black, 10.7f, 15.2f, 1.8f, 3.8f);
    g.FillEllipse(&black, 19.7f, 15.2f, 1.8f, 3.8f);

    HICON hIcon = nullptr;
    bmp.GetHICON(&hIcon);
    return hIcon;
}

void computeDefaultOrigin(int w, int h, int& outX, int& outY) {
    RECT work = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    outX = work.right - w - 24;
    outY = work.bottom - h - 12;
}

float monitorDpiScale(HMONITOR mon);

struct LaunchRequest {
    bool valid = false;
    DWORD hostPid = 0;
    HANDLE hostProcess = nullptr;
    std::wstring arguments;
    int failureCode = 2;
    bool isLauncher = false;
    DWORD startupNotifyPid = 0;
};

HANDLE openCimiHost(DWORD pid) {
    DWORD callerSession = 0;
    DWORD hostSession = 0;
    if (pid <= 4 || pid == GetCurrentProcessId()
        || !ProcessIdToSessionId(GetCurrentProcessId(), &callerSession) || callerSession == 0
        || !ProcessIdToSessionId(pid, &hostSession) || callerSession != hostSession) return nullptr;
    HANDLE process = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (process && WaitForSingleObject(process, 0) != WAIT_TIMEOUT) {
        CloseHandle(process);
        return nullptr;
    }
    return process;
}

LaunchRequest discoverCimiHost() {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return {};
    std::vector<PROCESSENTRY32W> entries;
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) {
        do { entries.push_back(entry); } while (Process32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);

    DWORD current = GetCurrentProcessId();
    FILETIME childStart{}, exit{}, kernel{}, user{};
    if (!GetProcessTimes(GetCurrentProcess(), &childStart, &exit, &kernel, &user)) return {};
    for (int depth = 0; depth < 32; ++depth) {
        const auto child = std::find_if(entries.begin(), entries.end(),
            [current](const PROCESSENTRY32W& candidate) { return candidate.th32ProcessID == current; });
        if (child == entries.end()) break;
        const DWORD parentPid = child->th32ParentProcessID;
        HANDLE parent = openCimiHost(parentPid);
        if (!parent) break;
        FILETIME parentStart{};
        const bool valid = GetProcessTimes(parent, &parentStart, &exit, &kernel, &user)
            && CompareFileTime(&parentStart, &childStart) <= 0;
        wchar_t path[MAX_PATH] = {};
        DWORD length = ARRAYSIZE(path);
        if (valid && QueryFullProcessImageNameW(parent, 0, path, &length)) {
            const wchar_t* separator = wcsrchr(path, L'\\');
            if (separator && _wcsicmp(separator + 1, L"CIMI.exe") == 0) {
                return {true, parentPid, parent, L"--host-pid " + std::to_wstring(parentPid)};
            }
        }
        CloseHandle(parent);
        if (!valid || parentPid == current) break;
        current = parentPid;
        childStart = parentStart;
    }
    return {};
}

DWORD parseProcessId(std::wstring_view text) {
    if (text.empty() || text.size() > 10) return 0;
    uint64_t pid = 0;
    for (wchar_t digit : text) {
        if (digit < L'0' || digit > L'9') return 0;
        pid = pid * 10 + (digit - L'0');
    }
    return pid <= (std::numeric_limits<DWORD>::max)() ? static_cast<DWORD>(pid) : 0;
}

LaunchRequest parseLaunchArguments() {
    int count = 0;
    wchar_t** args = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!args) return {};
    LaunchRequest result;
    bool hasWakeMessage = false;
    if (count >= 4 && wcscmp(args[count - 2], L"--wake-hex") == 0) {
        hasWakeMessage = true;
        const auto message = cimi::decodeWakeMessage(args[count - 1]);
        if (!cimi::matchesWakeName(message, CatSettings::loadPetName(), CatSettings::defaultPetName)) {
            LocalFree(args);
            result.failureCode = 4;
            return result;
        }
        count -= 2;
    }

    if (count == 2 && wcscmp(args[1], L"--launch") == 0) {
        result.valid = result.isLauncher = hasWakeMessage;
    } else if (!hasWakeMessage && count == 2 && wcscmp(args[1], L"--preview") == 0) {
        result.valid = true;
        result.arguments = L"--preview";
    } else if (!hasWakeMessage && (count == 2 || count == 4) && wcscmp(args[1], L"--skill") == 0) {
        if (count == 4 && wcscmp(args[2], L"--ready-for") == 0) {
            result.startupNotifyPid = parseProcessId(args[3]);
        }
        result.valid = count == 2 || result.startupNotifyPid != 0;
        result.arguments = L"--skill";
    } else if (count == 2 && wcscmp(args[1], L"--cimi") == 0) {
        result = discoverCimiHost();
    } else if (count == 3 && wcscmp(args[1], L"--host-pid") == 0) {
        result.hostPid = parseProcessId(args[2]);
        result.hostProcess = openCimiHost(result.hostPid);
        result.valid = result.hostProcess != nullptr;
        result.arguments = L"--host-pid " + std::to_wstring(result.hostPid);
    }
    LocalFree(args);
    return result;
}

void positionPeek(AppState& app, const int* requestedY = nullptr) {
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    if (!app.peekMonitor || !GetMonitorInfoW(app.peekMonitor, &mi)) {
        app.peekMonitor = MonitorFromWindow(app.hwnd, MONITOR_DEFAULTTONEAREST);
        if (!GetMonitorInfoW(app.peekMonitor, &mi)) return;
    }
    const float factor = app.settings.scale * 0.94f / 0.92f;
    const int w = std::max(1, (int)std::lround(130.0f * factor));
    const int h = std::max(1, (int)std::lround(139.0f * factor));
    const int bottom = requestedY || app.peekPositionChosen ? mi.rcMonitor.bottom : mi.rcWork.bottom - 4;
    const int minY = mi.rcWork.top;
    const int maxY = std::max(minY, bottom - h);
    const int preferred = requestedY ? *requestedY
        : app.peekPositionChosen ? mi.rcMonitor.bottom - h - app.peekOffsetFromBottom : maxY;
    const int y = std::clamp(preferred, minY, maxY);
    if (requestedY) {
        app.peekPositionChosen = true;
        app.peekOffsetFromBottom = mi.rcMonitor.bottom - y - h;
    }
    SetWindowPos(app.hwnd, app.settings.alwaysOnTop && !app.inContextMenu ? HWND_TOPMOST : HWND_NOTOPMOST,
                 mi.rcMonitor.right - w, y, w, h, SWP_NOACTIVATE);
    app.forceRedraw = true;
}

void applyWindowScaleAndPosition(AppState& app, bool anchorBottomCenter, bool persist = true) {
    if (app.isTucked) {
        positionPeek(app);
        if (persist) app.settings.saveToRegistry();
        return;
    }
    int newW = (int)std::round(CatPhysics::CanvasWidth * app.settings.scale);
    int newH = (int)std::round(CatPhysics::CanvasHeight * app.settings.scale);

    int x = app.settings.posX;
    int y = app.settings.posY;
    if (anchorBottomCenter && app.hwnd) {
        RECT r = {};
        GetWindowRect(app.hwnd, &r);
        int oldMidX = (r.left + r.right) / 2;
        int oldBotY = r.bottom;
        x = oldMidX - newW / 2;
        y = oldBotY - newH;
    } else if (x == -99999 || y == -99999) {
        computeDefaultOrigin(newW, newH, x, y);
    }

    // Clamp onto virtual desktop so saved off-monitor coords never get lost
    int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (x + newW < vx + 40 || x > vx + vw - 40 || y + newH < vy + 40 || y > vy + vh - 40) {
        computeDefaultOrigin(newW, newH, x, y);
    }

    HWND insertAfter = app.settings.alwaysOnTop && !app.inContextMenu ? HWND_TOPMOST : HWND_NOTOPMOST;
    SetWindowPos(app.hwnd, insertAfter, x, y, newW, newH, SWP_NOACTIVATE);
    if (persist) {
        app.settings.posX = x;
        app.settings.posY = y;
        app.settings.saveToRegistry();
    }
}

bool shouldCatBeTopmost(const AppState& app) {
    if (!app.settings.alwaysOnTop) return false;
    if (app.dressingRoom && IsWindowVisible(app.dressingRoom) && !IsIconic(app.dressingRoom)) return false;
    return true;
}

/// Puts the cat back on top of other topmost windows (borderless/fullscreen games that make
/// themselves topmost after launching used to bury the cat, which looked like it "vanished").
void assertTopmost(AppState& app) {
    if (!app.hwnd || !app.isVisible || app.hiddenByFullscreen || app.inContextMenu) return;
    if (!shouldCatBeTopmost(app)) return;
    SetWindowPos(app.hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_NOSENDCHANGING);
}

void setPetVisible(AppState& app, bool visible, bool showHintBalloon = false) {
    app.isVisible = visible;
    app.hiddenByFullscreen = false;
    if (app.hwnd && IsWindow(app.hwnd)) {
        ShowWindow(app.hwnd, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
        if (visible) {
            double now = nowSeconds();
            app.lastTickTime = now;
            app.lastRenderTime = now;
            app.nextFrameTime = now;
            app.forceRedraw = true;
            assertTopmost(app);
        }
    }
    ensureTrayIcon(app);
    if (!visible && showHintBalloon) {
        bool en = app.settings.isEnglish;
        showTrayBalloon(app,
            en ? L"Cat-CXMT is hidden in the system tray" : L"Cat-CXMT \u5DF2\u9690\u85CF\u5230\u7CFB\u7EDF\u6258\u76D8",
            en ? L"Click the Cat-CXMT tray icon (check ^ hidden icons) to show the pet again."
               : L"\u70B9\u51FB\u53F3\u4E0B\u89D2\u6258\u76D8\uFF08\u6216 ^ \u6298\u53E0\u533A\u57DF\uFF09\u4E2D\u7684\u5C0F\u732B\u56FE\u6807\u5373\u53EF\u91CD\u65B0\u663E\u793A\u684C\u5BA0\u3002");
    }
}

void setPeek(AppState& app, bool tucked) {
    if (!app.hwnd || app.isTucked == tucked) return;
    if (GetCapture() == app.hwnd) ReleaseCapture();
    app.peekDragging = app.isDragging = app.isRotating = app.rButtonDown = false;
    app.activeResizeCorner = -1;
    app.dragMouseButton = 0;
    app.hasLastHover = false;
    app.settings.isEditMode = false;
    app.physics.setDragging(false);
    app.input.resetAllState();
    app.quietInput.resetAllState();
    app.isTucked = tucked;
    if (app.isTucked) {
        app.peekMonitor = MonitorFromWindow(app.hwnd, MONITOR_DEFAULTTONEAREST);
        app.physics.prepareForPeek();
        positionPeek(app);
    } else {
        applyWindowScaleAndPosition(app, false, false);
    }
    app.forceRedraw = true;
    app.nextFrameTime = 0.0;
}

void togglePeek(AppState& app) {
    app.meetingVisibility.manualChange();
    setPeek(app, !app.isTucked);
}

/// Full self-repair after Win+L unlock, sleep/resume, display-mode changes (games switching
/// resolution) or a rendering stall: clears stuck keys, re-registers Raw Input, rebuilds the
/// layered-window buffer, restarts the frame timer and re-places the window on a visible monitor
/// WITHOUT overwriting the user's saved position.
void recoverAfterSystemEvent(AppState& app) {
    if (!app.hwnd) return;
    double now = nowSeconds();
    app.input.resetAllState();
    app.input.registerRawInput(app.hwnd);
    app.input.lastMouseMoveTime = now; // wake the cat up so it visibly greets the user again
    app.destroyBuffer();
    app.ulwFailures = 0;
    app.isDragging = app.peekDragging = false;
    app.dragMouseButton = 0;
    app.rButtonDown = false;
    app.lastTickTime = now;
    app.nextFrameTime = 0.0;
    app.lastRenderTime = now;
    KillTimer(app.hwnd, TIMER_RENDER);
    SetTimer(app.hwnd, TIMER_RENDER, 16, nullptr);
    if (app.isVisible && !app.hiddenByFullscreen) ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);
    applyWindowScaleAndPosition(app, false, false);
    app.pendingTopmostTime = now + 1.5; // some games re-assert topmost shortly after a mode switch
}

// Check playback peak metadata without opening a capture or loopback stream.
static bool isSystemAudioPlaying(bool& accessDenied) {
    IMMDeviceEnumerator* enumerator = nullptr;
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                  __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator));
    if (FAILED(hr)) {
        accessDenied = hr == E_ACCESSDENIED;
        return false;
    }

    IMMDeviceCollection* devices = nullptr;
    hr = enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &devices);
    enumerator->Release();
    if (FAILED(hr)) {
        accessDenied = hr == E_ACCESSDENIED;
        return false;
    }

    UINT count = 0;
    devices->GetCount(&count);
    bool playing = false;
    bool foundReadableMeter = false;
    for (UINT i = 0; i < count && !playing; ++i) {
        IMMDevice* device = nullptr;
        if (FAILED(devices->Item(i, &device))) continue;
        IAudioEndpointVolume* volume = nullptr;
        BOOL muted = FALSE;
        float level = 1.0f;
        if (SUCCEEDED(device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_INPROC_SERVER, nullptr,
                                       reinterpret_cast<void**>(&volume)))) {
            volume->GetMute(&muted);
            volume->GetMasterVolumeLevelScalar(&level);
            volume->Release();
        }
        if (!muted && level > 0.001f) {
            IAudioMeterInformation* meter = nullptr;
            static constexpr GUID meterId = {0xc02216f6, 0x8c67, 0x4b5b, {0x9d, 0x00, 0xd0, 0x08, 0xe7, 0x3e, 0x00, 0x64}};
            hr = device->Activate(meterId, CLSCTX_INPROC_SERVER, nullptr,
                                  reinterpret_cast<void**>(&meter));
            if (SUCCEEDED(hr)) {
                float peak = 0.0f;
                hr = meter->GetPeakValue(&peak);
                meter->Release();
                foundReadableMeter |= SUCCEEDED(hr);
                playing = SUCCEEDED(hr) && peak > 0.005f;
            }
            accessDenied |= hr == E_ACCESSDENIED;
        }
        device->Release();
    }
    devices->Release();
    accessDenied = accessDenied && !foundReadableMeter;
    return playing;
}

/// Twice per second: watchdog, fullscreen auto-hide, and topmost re-assert.
void housekeeping(AppState& app) {
    double now = nowSeconds();
    if (now < app.nextHousekeepingTime) return;
    app.nextHousekeepingTime = now + 0.5;
    if (!app.hwnd) return;

    // Read background WASAPI polling result without blocking the UI thread
    bool prevMusic = app.physics.isMusicPlaying;
    const bool prevOvertime = app.physics.isMeetingOvertime;
    app.audioPollingEnabled.store(app.settings.autoHeadphonesOnMusic, std::memory_order_relaxed);
    app.physics.isMusicPlaying = app.settings.autoHeadphonesOnMusic
        ? app.audioSustainedPlaying.load(std::memory_order_relaxed)
        : false;
    app.physics.isMeetingOvertime = app.physics.isMusicPlaying && app.audioMeetingOvertime.load(std::memory_order_relaxed);
    if (app.physics.isMusicPlaying != prevMusic || app.physics.isMeetingOvertime != prevOvertime) {
        app.forceRedraw = true;
        app.nextFrameTime = std::min(app.nextFrameTime, now);
    }

    if (!app.input.isRawInputRegistered && !app.inputWarningShown) {
        app.inputWarningShown = true;
        showTrayBalloon(app, app.settings.isEnglish ? L"Cat input setup" : L"二狗暂时无法感应键盘",
            app.settings.isEnglish
                ? L"Use desktop CIMI in your signed-in Windows session. If company policy blocks Cat.exe, ask IT to approve it."
                : L"请在已登录的 Windows 桌面运行 CIMI。若公司策略拦截 Cat.exe，请联系 IT 放行。");
    }
    if (app.settings.autoHeadphonesOnMusic && app.audioAccessDenied.load(std::memory_order_relaxed)
        && !app.audioWarningShown) {
        app.audioWarningShown = true;
        showTrayBalloon(app, app.settings.isEnglish ? L"Cat audio setup" : L"二狗暂时无法检测播放声音",
            app.settings.isEnglish
                ? L"Select a playback device in Settings > System > Sound. If access is managed, ask IT to check playback access."
                : L"请在「设置 → 系统 → 声音」选择播放设备。若公司策略限制访问，请联系 IT 检查。");
    }

    bool fullscreenFg = isForegroundFullscreen(app.hwnd);

    // Fullscreen auto-hide (PPT slideshow, fullscreen video, games)
    if (app.isVisible && app.settings.autoHideFullscreen) {
        if (fullscreenFg) {
            if (!app.hiddenByFullscreen) {
                app.hiddenByFullscreen = true;
                ShowWindow(app.hwnd, SW_HIDE);
            }
        } else if (app.hiddenByFullscreen) {
            app.hiddenByFullscreen = false;
            ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);
            app.lastTickTime = now;
            app.lastRenderTime = now;
            assertTopmost(app);
        }
    } else if (app.hiddenByFullscreen) {
        app.hiddenByFullscreen = false;
        if (app.isVisible) {
            ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);
            app.lastTickTime = now;
            app.lastRenderTime = now;
            assertTopmost(app);
        }
    }

    const bool effectivelyVisible = app.isVisible && !app.hiddenByFullscreen;
    const bool canTuck = app.isVisible && !app.isTucked && !app.inContextMenu &&
                         !app.isDragging && !app.isRotating && !app.settings.isEditMode;
    const auto meetingChange = app.meetingVisibility.update(
        now, app.settings.autoTuckInMeeting, app.physics.isMusicPlaying, canTuck);
    if (meetingChange != MeetingVisibility::Change::None) {
        setPeek(app, meetingChange == MeetingVisibility::Change::Tuck);
    }

    // Rendering stalled for >2s while visible (e.g. the layered window lost its surface): self-heal.
    if (effectivelyVisible && app.lastRenderTime > 0.0 && now - app.lastRenderTime > 2.0) {
        recoverAfterSystemEvent(app);
        return;
    }
    if (effectivelyVisible && !IsWindowVisible(app.hwnd)) ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);

    if (effectivelyVisible && app.settings.alwaysOnTop) {
        if (app.pendingTopmostTime > 0.0 && now >= app.pendingTopmostTime) {
            app.pendingTopmostTime = 0.0;
            assertTopmost(app);
        } else if (fullscreenFg || hasVisibleWindowAbove(app.hwnd)) {
            assertTopmost(app);
        }
    }

}

void quitApp(AppState& app) {
    // Destroying the overlay runs the normal WM_DESTROY cleanup (tray icon, hotkey...) and quits.
    if (app.hwnd && IsWindow(app.hwnd)) DestroyWindow(app.hwnd);
    else PostQuitMessage(0);
}

void setClickThrough(HWND hwnd, bool transparent) {
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    bool isTrans = (ex & WS_EX_TRANSPARENT) != 0;
    if (isTrans != transparent) {
        if (transparent) ex |= WS_EX_TRANSPARENT;
        else ex &= ~WS_EX_TRANSPARENT;
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
    }
}

// MARK: - Skins (built-in coats + imported .kurocat files)

const SkinSpec& activeSkin(const AppState& app) {
    if (!app.settings.customSkin.empty())
        if (const SkinSpec* s = app.skins.find(app.settings.customSkin)) return *s;
    return builtInSkin(app.settings.coatTheme);
}

const KeyboardSkinSpec& builtInKeyboardSkin(KeyboardTheme theme) {
    static const KeyboardSkinSpec themes[3] = {
        KeyboardSkinSpec::builtInTheme(0),
        KeyboardSkinSpec::builtInTheme(1),
        KeyboardSkinSpec::builtInTheme(2)
    };
    int i = std::clamp((int)theme, 0, 2);
    return themes[i];
}

const KeyboardSkinSpec& activeKeyboardSkin(const AppState& app) {
    if (!app.settings.customKeyboard.empty())
        if (const KeyboardSkinSpec* k = app.kbLibrary.find(app.settings.customKeyboard)) return *k;
    return builtInKeyboardSkin(app.settings.keyboardTheme);
}



void setDressingStatus(AppState& app, const std::wstring& text, int kind) {
    app.dressingStatusText = text;
    app.dressingStatusKind = kind;
    if (app.dressingRoom) InvalidateRect(app.dressingRoom, nullptr, FALSE);
}

void refreshSettingsWindow(AppState& app);

void refreshDressingRoom(AppState& app) {
    if (app.dressingRoom) InvalidateRect(app.dressingRoom, nullptr, FALSE);
    refreshSettingsWindow(app);
}

// Imports one file; on success switches to it. Errors are shown in Chinese.
bool importSkinFile(AppState& app, const std::wstring& path) {
    std::string id, error;
    std::wstring base = path.substr(path.find_last_of(L"\\/") == std::wstring::npos ? 0 : path.find_last_of(L"\\/") + 1);
    if (!app.skins.importFile(path, id, error)) {
        // With 换装间 open the red status line explains it in place; a dialog is only for drops onto the cat.
        if (app.dressingRoom) {
            setDressingStatus(app, L"没能导入「" + base + L"」：" + utf8ToWide(error), 2);
        } else {
            std::wstring msg = L"「" + base + L"」：" + utf8ToWide(error);
            MessageBoxW(app.menuOwnerHwnd, msg.c_str(), L"无法导入这个皮肤", MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND);
        }
        return false;
    }
    app.settings.overrideSkinIris = false;
    app.settings.customSkin = id;
    app.settings.saveToRegistry();
    const SkinSpec* s = app.skins.find(id);
    std::wstring msg = L"✓ 已换上「" + (s ? utf8ToWide(s->name) : std::wstring(L"新皮肤")) + L"」";
    if (s && !s->author.empty()) msg += L"（作者：" + utf8ToWide(s->author) + L"）";
    if (s) {
        int dup = 0;
        for (const auto& item : app.skins.skins) if (item.name == s->name) ++dup;
        if (dup > 1) msg += L" · 存在同名皮肤，已附加短编号区分";
    }
    setDressingStatus(app, msg, 1);
    if (!app.dressingRoom) showTrayBalloon(app, L"KuroCat 换装间", msg.c_str());
    return true;
}

bool importKeyboardSkinFile(AppState& app, const std::wstring& path) {
    std::string id, error;
    size_t slash = path.find_last_of(L"\\/");
    std::wstring base = path.substr(slash == std::wstring::npos ? 0 : slash + 1);
    if (!app.kbLibrary.importFile(path, id, error)) {
        if (app.dressingRoom) {
            setDressingStatus(app, L"没能导入键盘皮肤「" + base + L"」：" + utf8ToWide(error), 2);
        } else {
            std::wstring msg = L"「" + base + L"」：" + utf8ToWide(error);
            MessageBoxW(app.menuOwnerHwnd, msg.c_str(),
                        app.settings.isEnglish ? L"Failed to Import Keyboard Skin" : L"无法导入这个键盘皮肤",
                        MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND);
        }
        return false;
    }
    app.settings.customKeyboard = id;
    app.settings.saveToRegistry();
    const KeyboardSkinSpec* kb = app.kbLibrary.find(id);
    std::wstring msg = L"✓ 已换上键盘皮肤「" + (kb ? utf8ToWide(kb->name) : std::wstring(L"新键盘")) + L"」";
    if (kb && !kb->author.empty()) msg += L"（作者：" + utf8ToWide(kb->author) + L"）";
    setDressingStatus(app, msg, 1);
    if (!app.dressingRoom) showTrayBalloon(app, L"KuroCat 键盘皮肤", msg.c_str());
    return true;
}

bool hasExtensionIgnoreCase(const std::wstring& path, const wchar_t* targetExt) {
    size_t slash = path.find_last_of(L"\\/");
    size_t dot = path.find_last_of(L'.');
    if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash)) return false;
    return _wcsicmp(path.c_str() + dot + 1, targetExt) == 0;
}

void importDroppedFiles(AppState& app, HDROP drop) {
    UINT count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
    std::vector<std::wstring> files;
    for (UINT i = 0; i < count && i < 16; ++i) {
        UINT len = DragQueryFileW(drop, i, nullptr, 0);
        std::wstring f(len + 1, L'\0');
        DragQueryFileW(drop, i, &f[0], len + 1);
        f.resize(len);
        files.push_back(f);
    }
    DragFinish(drop);
    for (const auto& f : files) {
        if (KeyboardSkinLibrary::looksLikeKeyboardFile(f)) {
            importKeyboardSkinFile(app, f);
        } else if (hasExtensionIgnoreCase(f, L"kurocat")) {
            importSkinFile(app, f);
        }
    }
}

void chooseSkinFile(AppState& app) {
    // comdlg32 is loaded on demand so the build keeps its existing link libraries.
    typedef BOOL (WINAPI *GetOpenFileNameFn)(LPOPENFILENAMEW);
    HMODULE dlg = LoadLibraryW(L"comdlg32.dll");
    auto getOpen = dlg ? (GetOpenFileNameFn)(void*)GetProcAddress(dlg, "GetOpenFileNameW") : nullptr;
    if (!getOpen) {
        if (dlg) FreeLibrary(dlg);
        MessageBoxW(app.dressingRoom, L"无法打开文件选择框，请直接把 .kurocat 文件拖进来。", L"KuroCat 换装间", MB_OK | MB_ICONWARNING);
        return;
    }
    wchar_t file[MAX_PATH * 4] = {0};
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = app.dressingRoom;
    ofn.lpstrFilter = L"KuroCat 皮肤 (*.kurocat)\0*.kurocat\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = (DWORD)(sizeof(file) / sizeof(file[0]));
    ofn.lpstrTitle = L"选择 .kurocat 皮肤文件";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER;
    BOOL ok = getOpen(&ofn);
    FreeLibrary(dlg);
    if (ok) {
        if (KeyboardSkinLibrary::looksLikeKeyboardFile(file)) importKeyboardSkinFile(app, file);
        else importSkinFile(app, file);
    }
}

void chooseKeyboardSkinFile(AppState& app) {
    typedef BOOL (WINAPI *GetOpenFileNameFn)(LPOPENFILENAMEW);
    HMODULE dlg = LoadLibraryW(L"comdlg32.dll");
    auto getOpen = dlg ? (GetOpenFileNameFn)(void*)GetProcAddress(dlg, "GetOpenFileNameW") : nullptr;
    if (!getOpen) {
        if (dlg) FreeLibrary(dlg);
        MessageBoxW(app.menuOwnerHwnd,
                    app.settings.isEnglish ? L"Unable to open file dialog. Please drag a .kurokb or .json file onto the cat."
                                           : L"无法打开文件选择框，请直接把 .kurokb / .json 文件拖到小猫身上。",
                    L"KuroCat", MB_OK | MB_ICONWARNING | MB_TOPMOST);
        return;
    }
    wchar_t file[MAX_PATH * 4] = {0};
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = app.menuOwnerHwnd;
    ofn.lpstrFilter = L"KuroCat \u952E\u76D8\u76AE\u80A4 (*.kurokb;*.json)\0*.kurokb;*.json\0\u6240\u6709\u6587\u4EF6 (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = (DWORD)(sizeof(file) / sizeof(file[0]));
    ofn.lpstrTitle = app.settings.isEnglish ? L"Choose Keyboard Skin (.kurokb / .json)" : L"\u9009\u62E9\u952E\u76D8\u76AE\u80A4\u6587\u4EF6 (.kurokb / .json)";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER;
    BOOL ok = getOpen(&ofn);
    FreeLibrary(dlg);
    if (ok) importKeyboardSkinFile(app, file);
}

// MARK: 「换装间」 window — GDI+ painted: live preview of the worn skin, dashed drop zone, pill button.
// Layout in 96-dpi design units, scaled by AppState::dressingScale.
namespace dressing {
constexpr float W = 444, H = 472;
const Gdiplus::RectF previewRect(22, 22, 150, 134);
const Gdiplus::RectF dropRect(22, 172, 400, 150);
const Gdiplus::RectF buttonRect(147, 338, 150, 40);

Gdiplus::FontFamily* family() {
    static Gdiplus::FontFamily* fam = nullptr;
    if (!fam) {
        for (const wchar_t* name : {L"Microsoft YaHei UI", L"Microsoft YaHei", L"Segoe UI"}) {
            auto* f = new Gdiplus::FontFamily(name);
            if (f->GetLastStatus() == Gdiplus::Ok) { fam = f; break; }
            delete f;
        }
        if (!fam) fam = Gdiplus::FontFamily::GenericSansSerif()->Clone();
    }
    return fam;
}
void roundRect(Gdiplus::GraphicsPath& p, const Gdiplus::RectF& r, float rad) {
    float d = rad * 2;
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
    p.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
    p.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
    p.CloseFigure();
}
void text(Gdiplus::Graphics& g, const std::wstring& s, float size, int style, Gdiplus::Color c, const Gdiplus::RectF& box,
          Gdiplus::StringAlignment align = Gdiplus::StringAlignmentNear, bool ellipsis = false) {
    Gdiplus::Font font(family(), size, style, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush brush(c);
    Gdiplus::StringFormat fmt;
    fmt.SetAlignment(align);
    if (ellipsis) { fmt.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter); fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap); }
    g.DrawString(s.c_str(), (INT)s.size(), &font, box, &fmt, &brush);
}
void paw(Gdiplus::Graphics& g, float cx, float cy, Gdiplus::Color c) {
    Gdiplus::SolidBrush b(c);
    g.FillEllipse(&b, cx - 9.5f, cy + 6 - 7.8f, 19.0f, 15.6f);
    const float toes[4][2] = {{-10.5f, -5.5f}, {-3.8f, -11.5f}, {3.8f, -11.5f}, {10.5f, -5.5f}};
    for (const auto& t : toes) g.FillEllipse(&b, cx + t[0] - 3.7f, cy + t[1] - 4.4f, 7.4f, 8.8f);
}

void paint(AppState& app, HWND hwnd, HDC hdc) {
    using namespace Gdiplus;
    RECT rc; GetClientRect(hwnd, &rc);
    int cw = std::max(1, (int)rc.right), ch = std::max(1, (int)rc.bottom);
    Bitmap back(cw, ch, PixelFormat32bppPARGB);
    Graphics g(&back);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.Clear(Color(255, 251, 247, 240));
    g.ScaleTransform(app.dressingScale, app.dressingScale);

    // Live preview of the skin being worn
    GraphicsPath card; roundRect(card, previewRect, 18);
    SolidBrush cardBrush(Color(255, 243, 233, 220));
    g.FillPath(&cardBrush, &card);
    {
        GraphicsState st = g.Save();
        g.SetClip(&card, CombineModeIntersect);
        g.TranslateTransform(previewRect.X, previewRect.Y);
        g.ScaleTransform(previewRect.Width / 290.0f, previewRect.Height / 260.0f);
        g.TranslateTransform(-40.0f, -36.0f);
        static CatPhysics pose;   // a calm sitting pose
        pose.time = 0.7f;
        CatSettings settings = app.settings;
        settings.showKeyLegends = false;
        settings.isEditMode = false;
        settings.flipHorizontal = false;
        settings.rotationDeg = 0.0f;
        CatRenderer::draw(g, pose, settings, activeSkin(app), activeKeyboardSkin(app));
        g.Restore(st);
        g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    }

    const SkinSpec& skin = activeSkin(app);
    const Color ink(255, 59, 47, 42), brown(255, 90, 74, 64), muted(255, 168, 153, 141), orange(255, 232, 150, 78);
    text(g, L"换装间", 21, FontStyleBold, ink, RectF(190, 22, 240, 30));
    text(g, L"正在穿", 11.5f, FontStyleRegular, muted, RectF(191, 58, 230, 18));
    text(g, utf8ToWide(skin.name), 15, FontStyleBold, brown, RectF(190, 74, 236, 22), StringAlignmentNear, true);
    if (!skin.author.empty()) text(g, L"作者 " + utf8ToWide(skin.author), 11.5f, FontStyleRegular, muted, RectF(191, 97, 232, 18), StringAlignmentNear, true);
    text(g, L"导入皮肤工坊做好的 .kurocat 文件，\n小猫会立刻换上新毛色。", 11.5f, FontStyleRegular, muted, RectF(191, 120, 236, 40));

    // Drop zone
    GraphicsPath zone; roundRect(zone, dropRect, 16);
    SolidBrush zoneBrush(Color(255, 255, 253, 249));
    g.FillPath(&zoneBrush, &zone);
    Pen dash(Color(255, 227, 195, 160), 2.0f);
    REAL pattern[2] = {3.5f, 2.5f};
    dash.SetDashPattern(pattern, 2);
    g.DrawPath(&dash, &zone);
    float cx = dropRect.X + dropRect.Width / 2, cy = dropRect.Y + dropRect.Height / 2;
    paw(g, cx, cy - 26, Color(230, 232, 150, 78));
    text(g, L"把 .kurocat 皮肤拖到这里", 15, FontStyleBold, brown, RectF(dropRect.X, cy + 2, dropRect.Width, 24), StringAlignmentCenter);
    text(g, L"也可以直接拖到桌面上的小猫身上 · 点这里选择文件", 11.5f, FontStyleRegular, Color(255, 160, 143, 130),
         RectF(dropRect.X, cy + 28, dropRect.Width, 20), StringAlignmentCenter);

    // Status + footer
    Color statusColor = app.dressingStatusKind == 1 ? Color(255, 62, 142, 90)
                      : app.dressingStatusKind == 2 ? Color(255, 194, 73, 59) : Color(255, 138, 123, 112);
    text(g, app.dressingStatusText, 12.5f, app.dressingStatusKind ? FontStyleBold : FontStyleRegular, statusColor,
         RectF(22, 390, 400, 42), StringAlignmentCenter);
    text(g, (std::wstring(L"皮肤独立保存在 ") + SkinLibrary::dir() + L"（软件更新会自动保留）  ·  右键小猫 → 猫咪皮肤 可切换或备份").c_str(),
         10.0f, FontStyleRegular, Color(255, 179, 166, 155), RectF(18, 434, 408, 34), StringAlignmentCenter);
    (void)orange;

    Graphics screen(hdc);
    screen.DrawImage(&back, 0, 0, cw, ch);
}

void paintButton(AppState& app, const DRAWITEMSTRUCT* di) {
    using namespace Gdiplus;
    int w = di->rcItem.right - di->rcItem.left, h = di->rcItem.bottom - di->rcItem.top;
    Bitmap back(std::max(1, w), std::max(1, h), PixelFormat32bppPARGB);
    Graphics g(&back);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.Clear(Color(255, 251, 247, 240));
    float k = app.dressingScale;
    bool pressed = (di->itemState & ODS_SELECTED) != 0;
    GraphicsPath pill; roundRect(pill, RectF(1, 1, w - 2.0f, h - 2.0f), (h - 2.0f) / 2);
    SolidBrush fill(pressed ? Color(255, 215, 132, 62) : Color(255, 232, 150, 78));
    g.FillPath(&fill, &pill);
    Font font(family(), 14.5f * k, FontStyleBold, UnitPixel);
    SolidBrush white(Color(255, 255, 255, 255));
    StringFormat fmt; fmt.SetAlignment(StringAlignmentCenter); fmt.SetLineAlignment(StringAlignmentCenter);
    g.DrawString(L"选择文件…", -1, &font, RectF(0, 0, (REAL)w, (REAL)h), &fmt, &white);
    if (di->itemState & ODS_FOCUS) {
        Pen ring(Color(120, 232, 150, 78), 2.0f);
        g.DrawPath(&ring, &pill);
    }
    Graphics screen(di->hDC);
    screen.DrawImage(&back, di->rcItem.left, di->rcItem.top, w, h);
}

bool inDrop(AppState& app, LPARAM lParam) {
    float x = (short)LOWORD(lParam) / app.dressingScale, y = (short)HIWORD(lParam) / app.dressingScale;
    return x >= dropRect.X && x <= dropRect.X + dropRect.Width && y >= dropRect.Y && y <= dropRect.Y + dropRect.Height;
}
} // namespace dressing

LRESULT CALLBACK dressingRoomProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppState* app = g_app;
    switch (msg) {
        case WM_DROPFILES:
            if (app) importDroppedFiles(*app, (HDROP)wParam);
            else DragFinish((HDROP)wParam);
            return 0;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_DRESSING_CHOOSE && app) chooseSkinFile(*app);
            return 0;
        case WM_DRAWITEM:
            if (app && wParam == IDC_DRESSING_CHOOSE) { dressing::paintButton(*app, (const DRAWITEMSTRUCT*)lParam); return TRUE; }
            break;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (app) dressing::paint(*app, hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_SETCURSOR:
            if (app && LOWORD(lParam) == HTCLIENT) {
                POINT pt; GetCursorPos(&pt); ScreenToClient(hwnd, &pt);
                if (dressing::inDrop(*app, MAKELPARAM(pt.x, pt.y))) { SetCursor(LoadCursorW(nullptr, IDC_HAND)); return TRUE; }
            }
            break;
        case WM_LBUTTONUP:
            if (app && dressing::inDrop(*app, lParam)) chooseSkinFile(*app);
            return 0;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            if (app && app->dressingRoom == hwnd) app->dressingRoom = nullptr;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void showDressingRoom(AppState& app) {
    if (app.dressingRoom) { refreshDressingRoom(app); ShowWindow(app.dressingRoom, SW_SHOWNORMAL); SetForegroundWindow(app.dressingRoom); return; }
    HINSTANCE inst = GetModuleHandleW(nullptr);
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = dressingRoomProc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;   // fully painted in WM_PAINT
        wc.lpszClassName = DRESSING_ROOM_CLASS;
        registered = RegisterClassExW(&wc) != 0;
    }
    HDC screen = GetDC(nullptr);
    float dpiScale = GetDeviceCaps(screen, LOGPIXELSY) / 96.0f;
    ReleaseDC(nullptr, screen);
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, exStyle = WS_EX_TOPMOST | WS_EX_ACCEPTFILES;
    RECT frameRc = { 0, 0, 0, 0 };
    AdjustWindowRectEx(&frameRc, style, FALSE, exStyle);
    int frameW = frameRc.right - frameRc.left, frameH = frameRc.bottom - frameRc.top;
    RECT work = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int maxClientW = std::max(280, (int)(work.right - work.left) - frameW - 24);
    int maxClientH = std::max(240, (int)(work.bottom - work.top) - frameH - 24);
    float k = std::min({ dpiScale, (float)maxClientW / dressing::W, (float)maxClientH / dressing::H });
    if (k < 0.65f) k = 0.65f;
    app.dressingScale = k;
    auto px = [&](float v) { return (int)std::lround(v * k); };
    RECT rc = {0, 0, px(dressing::W), px(dressing::H)};
    AdjustWindowRectEx(&rc, style, FALSE, exStyle);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    int posX = std::max((int)work.left, (int)(work.left + work.right - w) / 2);
    int posY = std::max((int)work.top, (int)(work.top + work.bottom - h) / 2);
    HWND win = CreateWindowExW(exStyle, DRESSING_ROOM_CLASS, L"换装间", style,
        posX, posY, w, h, nullptr, nullptr, inst, nullptr);
    if (!win) return;
    app.dressingRoom = win;
    DragAcceptFiles(win, TRUE);
    const Gdiplus::RectF& b = dressing::buttonRect;
    CreateWindowExW(0, L"BUTTON", L"选择文件…", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                    px(b.X), px(b.Y), px(b.Width), px(b.Height), win, (HMENU)(INT_PTR)IDC_DRESSING_CHOOSE, inst, nullptr);
    setDressingStatus(app, L"支持拖入多个文件；坏掉的文件会告诉你哪里不对。", 0);
    ShowWindow(win, SW_SHOWNORMAL);
    SetForegroundWindow(win);
}

void refreshSettingsWindow(AppState& app);

struct RenameDialogState {
    std::wstring value;
    bool accepted = false;
    bool done = false;
    HWND editHwnd = nullptr;
};

static LRESULT CALLBACK RenameSkinDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = (RenameDialogState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_NCCREATE: {
            auto* cs = (CREATESTRUCTW*)lParam;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
            return TRUE;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDOK && st) {
                wchar_t buf[128] = {};
                GetWindowTextW(st->editHwnd, buf, 127);
                st->value = buf;
                st->accepted = true;
                st->done = true;
                DestroyWindow(hwnd);
                return 0;
            }
            if (id == IDCANCEL && st) {
                st->accepted = false;
                st->done = true;
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            if (st) { st->accepted = false; st->done = true; }
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool promptRenameSkin(AppState& app, const std::string& id) {
    const SkinSpec* s = app.skins.find(id);
    if (!s) return false;
    static bool reg = false;
    const wchar_t* clsName = L"KuroCatRenameSkinDlg";
    HINSTANCE inst = GetModuleHandleW(nullptr);
    if (!reg) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = RenameSkinDlgProc;
        wc.hInstance = inst;
        wc.lpszClassName = clsName;
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        RegisterClassW(&wc);
        reg = true;
    }
    bool en = app.settings.isEnglish;
    RenameDialogState st;
    st.value = utf8ToWide(s->name);

    // Layout is authored in 96-dpi design units and scaled by the system DPI. A fixed 360x150 window
    // left less client height than the caption + button row need at 125/150/200 % scaling, so the
    // Save/Cancel row was clipped by the bottom edge (app.manifest is PerMonitorV2).
    HDC screenDc = GetDC(nullptr);
    float scale = GetDeviceCaps(screenDc, LOGPIXELSY) / 96.0f;
    ReleaseDC(nullptr, screenDc);
    auto px = [scale](int v) { return (int)std::lround(v * scale); };
    const int clientW = px(360), clientH = px(124);   // label + edit + button row + bottom margin
    const DWORD dlgStyle = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    const DWORD dlgExStyle = WS_EX_TOPMOST | WS_EX_DLGMODALFRAME;
    RECT frame = {0, 0, clientW, clientH};
    AdjustWindowRectEx(&frame, dlgStyle, FALSE, dlgExStyle);   // rough size; corrected below
    int w = frame.right - frame.left, h = frame.bottom - frame.top;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    HWND dlg = CreateWindowExW(
        dlgExStyle,
        clsName,
        en ? L"Rename Skin" : L"重命名皮肤",
        dlgStyle,
        sx, sy, w, h,
        app.settingsWnd ? app.settingsWnd : app.menuOwnerHwnd,
        nullptr, inst, &st
    );
    if (!dlg) return false;
    {
        // AdjustWindowRectEx ignores the monitor DPI, so the caption + frame can be taller than it
        // assumed and eat the client area. Measure what we actually got and grow to fit.
        RECT cr = {}, wr = {};
        GetClientRect(dlg, &cr);
        GetWindowRect(dlg, &wr);
        int addW = std::max(0, clientW - (int)cr.right), addH = std::max(0, clientH - (int)cr.bottom);
        int ww = (wr.right - wr.left) + addW, wh = (wr.bottom - wr.top) + addH;
        SetWindowPos(dlg, nullptr, (GetSystemMetrics(SM_CXSCREEN) - ww) / 2, (GetSystemMetrics(SM_CYSCREEN) - wh) / 2,
                     ww, wh, SWP_NOZORDER | SWP_NOACTIVATE);
        ShowWindow(dlg, SW_SHOWNORMAL);
    }

    HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    HWND lbl = CreateWindowExW(0, L"STATIC",
        en ? L"Enter a new skin name (max 40 chars):" : L"请输入新的皮肤名称（最多 40 字）：",
        WS_CHILD | WS_VISIBLE, px(18), px(16), px(316), px(20), dlg, nullptr, inst, nullptr);
    st.editHwnd = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", st.value.c_str(),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, px(18), px(42), px(316), px(26), dlg, (HMENU)1001, inst, nullptr);
    HWND okBtn = CreateWindowExW(0, L"BUTTON", en ? L"Save" : L"保存",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, px(174), px(80), px(76), px(26), dlg, (HMENU)IDOK, inst, nullptr);
    HWND cancelBtn = CreateWindowExW(0, L"BUTTON", en ? L"Cancel" : L"取消",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, px(258), px(80), px(76), px(26), dlg, (HMENU)IDCANCEL, inst, nullptr);
    for (HWND c : {lbl, st.editHwnd, okBtn, cancelBtn}) SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    SendMessageW(st.editHwnd, EM_SETLIMITTEXT, 40, 0);
    SendMessageW(st.editHwnd, EM_SETSEL, 0, -1);
    SetForegroundWindow(dlg);
    SetFocus(st.editHwnd);

    MSG m;
    while (!st.done && GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_RETURN) {
            PostMessageW(dlg, WM_COMMAND, IDOK, 0);
            continue;
        }
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) {
            PostMessageW(dlg, WM_COMMAND, IDCANCEL, 0);
            continue;
        }
        if (!IsDialogMessageW(dlg, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    if (!st.accepted) return false;

    std::string newNameUtf8 = wideToUtf8(st.value);
    std::string newId, err;
    if (!app.skins.rename(id, newNameUtf8, newId, err)) {
        MessageBoxW(app.menuOwnerHwnd, utf8ToWide(err).c_str(),
                    en ? L"Rename Failed" : L"重命名失败", MB_OK | MB_ICONWARNING | MB_TOPMOST);
        return false;
    }
    if (app.settings.customSkin == id) {
        app.settings.customSkin = newId;
        app.settings.saveToRegistry();
    }
    refreshDressingRoom(app);
    refreshSettingsWindow(app);
    return true;
}

struct BatchDeleteSkinDlgState {
    HWND listHwnd = nullptr;
    HWND countLbl = nullptr;
    HWND delBtn = nullptr;
    std::vector<std::string> ids;
    std::vector<std::string> selectedIds;
    bool en = false;
    bool accepted = false;
    bool done = false;
};

static void updateBatchDeleteUiCount(BatchDeleteSkinDlgState& st) {
    if (!st.listHwnd) return;
    int selCount = (int)SendMessageW(st.listHwnd, LB_GETSELCOUNT, 0, 0);
    if (selCount < 0) selCount = 0;
    if (st.countLbl) {
        wchar_t buf[64] = {};
        if (st.en) swprintf_s(buf, L"Selected: %d / %zu", selCount, st.ids.size());
        else swprintf_s(buf, L"\u5DF2\u9009\uFF1A%d / %zu \u6B3E", selCount, st.ids.size());
        SetWindowTextW(st.countLbl, buf);
    }
    if (st.delBtn) {
        wchar_t buf[64] = {};
        if (st.en) swprintf_s(buf, L"Delete (%d)", selCount);
        else swprintf_s(buf, L"\u5220\u9664\u6240\u9009 (%d)", selCount);
        SetWindowTextW(st.delBtn, buf);
        EnableWindow(st.delBtn, selCount > 0 ? TRUE : FALSE);
    }
}

static LRESULT CALLBACK BatchDeleteSkinDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = (BatchDeleteSkinDlgState*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_NCCREATE: {
            auto* cs = (CREATESTRUCTW*)lParam;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
            return TRUE;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);
            if (!st) break;
            if (id == 1001 && code == LBN_SELCHANGE) {
                updateBatchDeleteUiCount(*st);
                return 0;
            }
            if (id == 1002) { // Select All
                SendMessageW(st->listHwnd, LB_SETSEL, TRUE, -1);
                updateBatchDeleteUiCount(*st);
                return 0;
            }
            if (id == 1003) { // Clear
                SendMessageW(st->listHwnd, LB_SETSEL, FALSE, -1);
                updateBatchDeleteUiCount(*st);
                return 0;
            }
            if (id == IDOK) {
                int selCount = (int)SendMessageW(st->listHwnd, LB_GETSELCOUNT, 0, 0);
                if (selCount <= 0) return 0;
                std::vector<int> indices((size_t)selCount);
                SendMessageW(st->listHwnd, LB_GETSELITEMS, (WPARAM)selCount, (LPARAM)indices.data());
                st->selectedIds.clear();
                for (int idx : indices) {
                    if (idx >= 0 && (size_t)idx < st->ids.size()) st->selectedIds.push_back(st->ids[(size_t)idx]);
                }
                st->accepted = !st->selectedIds.empty();
                st->done = true;
                DestroyWindow(hwnd);
                return 0;
            }
            if (id == IDCANCEL) {
                st->accepted = false;
                st->done = true;
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            if (st) { st->accepted = false; st->done = true; }
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void confirmBatchDeleteSkins(AppState& app) {
    bool en = app.settings.isEnglish;
    if (app.skins.skins.empty()) {
        MessageBoxW(app.settingsWnd ? app.settingsWnd : app.menuOwnerHwnd,
                    en ? L"No imported custom skins yet." : L"\u6682\u65E0\u5DF2\u5BFC\u5165\u7684\u81EA\u5B9A\u4E49\u76AE\u80A4\u3002",
                    L"KuroCat", MB_OK | MB_ICONINFORMATION | MB_TOPMOST);
        return;
    }

    static bool reg = false;
    const wchar_t* clsName = L"KuroCatBatchDeleteSkinDlg";
    HINSTANCE inst = GetModuleHandleW(nullptr);
    if (!reg) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = BatchDeleteSkinDlgProc;
        wc.hInstance = inst;
        wc.lpszClassName = clsName;
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        RegisterClassW(&wc);
        reg = true;
    }

    BatchDeleteSkinDlgState st;
    st.en = en;
    int w = 420, h = 420;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    HWND dlg = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_DLGMODALFRAME,
        clsName,
        en ? L"Batch Delete Imported Skins" : L"\u6279\u91CF\u5220\u9664\u5DF2\u5BFC\u5165\u76AE\u80A4",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        sx, sy, w, h,
        app.settingsWnd ? app.settingsWnd : app.menuOwnerHwnd,
        nullptr, inst, &st
    );
    if (!dlg) return;

    HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    HWND tipLbl = CreateWindowExW(0, L"STATIC",
        en ? L"Click items to toggle selection (built-in cats stay safe):" : L"\u70B9\u51FB\u5217\u8868\u591A\u9009\u8981\u5220\u9664\u7684\u76AE\u80A4\uFF08\u5185\u7F6E\u732B\u54AA\u4E0D\u53D7\u5F71\u54CD\uFF09\uFF1A",
        WS_CHILD | WS_VISIBLE, 16, 14, 376, 20, dlg, nullptr, inst, nullptr);
    HWND selAllBtn = CreateWindowExW(0, L"BUTTON", en ? L"Select All" : L"\u5168\u9009",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 16, 38, 72, 24, dlg, (HMENU)1002, inst, nullptr);
    HWND selNoneBtn = CreateWindowExW(0, L"BUTTON", en ? L"Clear" : L"\u6E05\u7A7A",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 94, 38, 72, 24, dlg, (HMENU)1003, inst, nullptr);
    st.countLbl = CreateWindowExW(0, L"STATIC", L"",
        WS_CHILD | WS_VISIBLE | SS_RIGHT, 220, 42, 172, 18, dlg, nullptr, inst, nullptr);

    st.listHwnd = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP | LBS_MULTIPLESEL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
        16, 68, 376, 260, dlg, (HMENU)1001, inst, nullptr);

    for (const auto& sk : app.skins.skins) {
        st.ids.push_back(sk.id);
        std::string line = app.skins.displayName(sk);
        if (sk.id == app.settings.customSkin) line += en ? " [Active]" : " [\u6B63\u5728\u7A7F]";
        if (!sk.author.empty()) line += " - " + sk.author;
        SendMessageW(st.listHwnd, LB_ADDSTRING, 0, (LPARAM)utf8ToWide(line).c_str());
    }

    HWND cancelBtn = CreateWindowExW(0, L"BUTTON", en ? L"Cancel" : L"\u53D6\u6D88",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 16, 340, 88, 28, dlg, (HMENU)IDCANCEL, inst, nullptr);
    st.delBtn = CreateWindowExW(0, L"BUTTON", en ? L"Delete (0)" : L"\u5220\u9664\u6240\u9009 (0)",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 252, 340, 140, 28, dlg, (HMENU)IDOK, inst, nullptr);

    for (HWND c : {tipLbl, selAllBtn, selNoneBtn, st.countLbl, st.listHwnd, cancelBtn, st.delBtn}) {
        SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    }
    updateBatchDeleteUiCount(st);
    SetForegroundWindow(dlg);
    SetFocus(st.listHwnd);

    MSG m;
    while (!st.done && GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) {
            PostMessageW(dlg, WM_COMMAND, IDCANCEL, 0);
            continue;
        }
        if (!IsDialogMessageW(dlg, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    if (!st.accepted || st.selectedIds.empty()) return;

    std::wstring msgText = en
        ? (L"Delete " + std::to_wstring(st.selectedIds.size()) + L" selected .kurocat skin file(s)?")
        : (L"\u786E\u8BA4\u6279\u91CF\u5220\u9664\u8FD9 " + std::to_wstring(st.selectedIds.size()) + L" \u6B3E\u76AE\u80A4\uFF1F\n\n\u4F1A\u4ECE\u76AE\u80A4\u6587\u4EF6\u5939\u91CC\u5220\u9664\u5BF9\u5E94\u6587\u4EF6\uFF0C\u5220\u9664\u540E\u9700\u8981\u91CD\u65B0\u5BFC\u5165\u3002");
    if (MessageBoxW(app.settingsWnd ? app.settingsWnd : app.menuOwnerHwnd, msgText.c_str(), L"KuroCat",
                    MB_YESNO | MB_ICONQUESTION | MB_TOPMOST | MB_SETFOREGROUND | MB_DEFBUTTON2) != IDYES) {
        return;
    }

    std::vector<std::string> failed;
    std::vector<std::string> removed = app.skins.removeMany(st.selectedIds, &failed);
    if (std::find(removed.begin(), removed.end(), app.settings.customSkin) != removed.end()) {
        app.settings.customSkin.clear();
        app.settings.saveToRegistry();
    }
    if (!failed.empty()) {
        std::wstring warn = en
            ? (L"Deleted " + std::to_wstring(removed.size()) + L", failed " + std::to_wstring(failed.size()) + L".")
            : (L"\u5DF2\u5220\u9664 " + std::to_wstring(removed.size()) + L" \u6B3E\uFF0C\u6709 " + std::to_wstring(failed.size()) + L" \u6B3E\u65E0\u6CD5\u5220\u9664\u3002");
        MessageBoxW(app.settingsWnd ? app.settingsWnd : app.menuOwnerHwnd, warn.c_str(), L"KuroCat", MB_OK | MB_ICONWARNING | MB_TOPMOST);
    }
    refreshDressingRoom(app);
    refreshSettingsWindow(app);
}

void confirmDeleteKeyboardSkin(AppState& app, const std::string& id) {
    const KeyboardSkinSpec* kb = app.kbLibrary.find(id);
    if (!kb) return;
    std::wstring q = L"\u5220\u9664\u952E\u76D8\u76AE\u80A4\u300C" + utf8ToWide(kb->name) + L"\u300D\uFF1F\n\n\u4F1A\u4ECE\u952E\u76D8\u76AE\u80A4\u6587\u4EF6\u5939\u91CC\u5220\u9664\u8FD9\u4E2A\u6587\u4EF6\uFF0C\u5220\u9664\u540E\u9700\u8981\u91CD\u65B0\u5BFC\u5165\u3002";
    if (MessageBoxW(app.menuOwnerHwnd, q.c_str(), L"KuroCat", MB_YESNO | MB_ICONQUESTION | MB_TOPMOST | MB_SETFOREGROUND | MB_DEFBUTTON2) != IDYES) return;
    std::string removing = id;
    if (!app.kbLibrary.remove(removing)) {
        MessageBoxW(app.menuOwnerHwnd, (L"\u65E0\u6CD5\u5220\u9664 " + KeyboardSkinLibrary::directory() + L"\\" + utf8ToWide(removing) + L".kurokb").c_str(),
                    L"\u5220\u9664\u5931\u8D25", MB_OK | MB_ICONWARNING | MB_TOPMOST);
        return;
    }
    if (app.settings.customKeyboard == removing) { app.settings.customKeyboard.clear(); app.settings.saveToRegistry(); }
    refreshDressingRoom(app);
}

namespace settings_ui {
enum CtrlId : int {
    ID_COAT_COMBO = 2001,
    ID_BTN_DRESSING,
    ID_BTN_RENAME_SKIN,
    ID_BTN_BATCH_DEL_SKIN,
    ID_EYE_COMBO,
    ID_KB_COMBO,
    ID_BTN_IMPORT_KB,
    ID_SCALE_SCROLL,
    ID_SCALE_VAL,
    ID_ROT_SCROLL,
    ID_ROT_VAL,
    ID_BTN_ROT_ZERO,
    ID_CHK_FLIP,
    ID_CHK_OUTLINE,
    ID_BTN_RESET_POS,
    ID_CHK_DRAG_ANIM,
    ID_CHK_ANGER,
    ID_CHK_PET,
    ID_CHK_BADGES,
    ID_CHK_LEGENDS,
    ID_CHK_MARQUEE,
    ID_MARQUEE_MODE,
    ID_CHK_LEVEL_KEYBOARD,
    ID_TYPING_LIMB_COMBO,
    ID_TABLET_COMBO,
    ID_CHK_TOPMOST,
    ID_CHK_AUTOHIDE_FS,
    ID_CHK_AUTO_HEADPHONES,
    ID_CHK_CLICKTHROUGH,
    ID_CHK_AUTOSTART,
    ID_CHK_RUN_ADMIN,
    ID_BTN_RELAUNCH_ADMIN,
    ID_OBS_COMBO,
    ID_CHK_OBS_HIDE,
    ID_LANG_COMBO,
    ID_BTN_SKINS_DIR,
    ID_BTN_KB_DIR,
    ID_BTN_EDIT_MODE,
    ID_SKINS_DIR_PATH,
    ID_BTN_CHOOSE_SKINS_DIR,
    ID_BTN_OPEN_SKINS_DIR,
    ID_BTN_RESET_SKINS_DIR,
    ID_TAB_0,
    ID_TAB_1,
    ID_TAB_2,
    ID_HEADER_SUB,
    ID_PRIVACY_COMBO,
    ID_PEEK_SHORTCUT,
    ID_PEEK_SHORTCUT_NOTE,
    ID_PEEK_SHORTCUT_RESET,
    ID_CHK_GREETING,
    ID_CHK_HOURLY,
    ID_PET_NAME,
    ID_PET_NAME_NOTE,
    ID_PRIVACY_NOTE,
    ID_SAVE_PET_NAME,
    ID_CHK_MEETING_TUCK
};

std::wstring peekShortcutCaption(const AppState& app) {
    const UINT modifiers = app.settings.hideHotkeyModifiers;
    const UINT key = app.settings.hideHotkeyVirtualKey;
    std::wstring title;
    if (modifiers & MOD_CONTROL) title += L"Ctrl + ";
    if (modifiers & MOD_ALT) title += L"Alt + ";
    if (modifiers & MOD_SHIFT) title += L"Shift + ";
    if (modifiers & MOD_WIN) title += L"Win + ";
    wchar_t keyName[64] = {};
    const UINT scan = MapVirtualKeyW(key, MAPVK_VK_TO_VSC_EX);
    const LONG bits = static_cast<LONG>(((scan & 0xff) << 16) | ((scan & 0xff00) ? (1u << 24) : 0));
    if (GetKeyNameTextW(bits, keyName, ARRAYSIZE(keyName)) > 0) return title + keyName;
    if (key == VK_OEM_3) return title + wchar_t(96);
    return title + std::to_wstring(key);
}

void syncPeekShortcutControls(const AppState& app, const wchar_t* feedback = nullptr) {
    if (!app.settingsWnd) return;
    const bool english = app.settings.isEnglish;
    const std::wstring caption = app.recordingPeekHotkey
        ? (english ? L"Press a shortcut…" : L"按下新的快捷键…")
        : peekShortcutCaption(app);
    SetDlgItemTextW(app.settingsWnd, ID_PEEK_SHORTCUT, caption.c_str());

    if (!feedback) {
        if (app.recordingPeekHotkey) {
            feedback = english ? L"Use Ctrl or Alt with a key. Esc cancels recording."
                : L"按 Ctrl 或 Alt 加一个键，按 Esc 取消。";
        } else if (!app.peekHotkeyId) {
            feedback = english ? L"This shortcut is unavailable. Choose another combination."
                : L"当前快捷键无法注册，请换一个组合。";
        } else {
            feedback = english ? L"Click the shortcut to record a new one."
                : L"点击快捷键可重新录制。";
        }
    }
    SetDlgItemTextW(app.settingsWnd, ID_PEEK_SHORTCUT_NOTE, feedback);
}

bool replacePeekHotkey(AppState& app, UINT modifiers, UINT key) {
    if (!app.menuOwnerHwnd) return false;
    if (app.peekHotkeyId && app.peekHotkeyModifiers == modifiers && app.peekHotkeyKey == key) {
        syncPeekShortcutControls(app);
        return true;
    }

    const int nextId = app.peekHotkeyId == HOTKEY_PEEK_ID ? HOTKEY_PEEK_NEXT_ID : HOTKEY_PEEK_ID;
    if (!RegisterHotKey(app.menuOwnerHwnd, nextId, modifiers | MOD_NOREPEAT, key)) {
        syncPeekShortcutControls(app, app.settings.isEnglish
            ? L"That combination is in use or reserved. Try another."
            : L"该组合已被占用或保留，请换一个。");
        return false;
    }

    if (app.peekHotkeyId) UnregisterHotKey(app.menuOwnerHwnd, app.peekHotkeyId);
    app.peekHotkeyId = nextId;
    app.peekHotkeyModifiers = modifiers;
    app.peekHotkeyKey = key;
    app.settings.hideHotkeyModifiers = modifiers;
    app.settings.hideHotkeyVirtualKey = key;
    app.settings.saveToRegistry();
    syncPeekShortcutControls(app);
    return true;
}

void cancelPeekShortcutRecording(AppState& app) {
    if (!app.recordingPeekHotkey) return;
    app.recordingPeekHotkey = false;
    syncPeekShortcutControls(app);
}

bool recordPeekHotkeyMessage(AppState& app, const MSG& message) {
    if (!app.recordingPeekHotkey || (message.message != WM_KEYDOWN && message.message != WM_SYSKEYDOWN)) return false;
    if (!app.settingsWnd || (message.hwnd != app.settingsWnd && !IsChild(app.settingsWnd, message.hwnd))) return false;
    if (message.lParam & (1LL << 30)) return true;
    UINT key = static_cast<UINT>(message.wParam);
    if (key == VK_PROCESSKEY || key == VK_PACKET) {
        UINT scan = (static_cast<UINT>(message.lParam) >> 16) & 0xff;
        if (message.lParam & (1LL << 24)) scan |= 0xe000;
        key = MapVirtualKeyExW(scan, MAPVK_VSC_TO_VK_EX, GetKeyboardLayout(0));
    }
    UINT modifiers = 0;
    if (GetKeyState(VK_CONTROL) < 0) modifiers |= MOD_CONTROL;
    if (GetKeyState(VK_MENU) < 0 || (message.message == WM_SYSKEYDOWN && (message.lParam & (1LL << 29)))) modifiers |= MOD_ALT;
    if (GetKeyState(VK_SHIFT) < 0) modifiers |= MOD_SHIFT;
    if (GetKeyState(VK_LWIN) < 0 || GetKeyState(VK_RWIN) < 0) modifiers |= MOD_WIN;
    if (key == VK_ESCAPE) {
        cancelPeekShortcutRecording(app);
        return true;
    }
    switch (key) {
        case 0:
        case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
        case VK_MENU: case VK_LMENU: case VK_RMENU:
        case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT:
        case VK_LWIN: case VK_RWIN:
            return true;
    }
    if (!(modifiers & (MOD_CONTROL | MOD_ALT | MOD_WIN))) {
        syncPeekShortcutControls(app, app.settings.isEnglish
            ? L"Add Ctrl or Alt to the key you want to record."
            : L"请在选定的按键前加 Ctrl 或 Alt。");
        return true;
    }
    app.recordingPeekHotkey = false;
    replacePeekHotkey(app, modifiers, key);
    return true;
}

void selectPrivacy(AppState& app, KeyboardPrivacy mode) {
    if (mode == app.settings.keyboardPrivacy) return;
    app.settings.keyboardPrivacy = mode;
    app.physics.clearKeyPresentation();
    app.settings.saveToRegistry();
    if (app.settingsWnd) SendMessageW(GetDlgItem(app.settingsWnd, ID_PRIVACY_COMBO), CB_SETCURSEL, static_cast<WPARAM>(mode), 0);
    app.forceRedraw = true;
    app.nextFrameTime = nowSeconds();
}

constexpr double toastDuration(ToastKind kind) {
    return kind == ToastKind::HourlyReport ? 5.0 : 12.0;
}

void startGreeting(AppState& app, std::wstring text, ToastKind kind) {
    if (text.empty()) return;
    app.greeting = std::move(text);
    app.toastKind = kind;
    app.toastStartedAt = nowSeconds();
    app.forceRedraw = true;
    app.nextFrameTime = app.toastStartedAt;
}

constexpr wchar_t greetingRegistryPath[] = L"Software\\Cat.V1_CXMT";

void loadLastGreeting(AppState& app) {
    if (!app.lastGreeting.empty()) return;
    wchar_t previous[512] = {};
    DWORD size = sizeof(previous);
    if (RegGetValueW(HKEY_CURRENT_USER, greetingRegistryPath, L"LastGreeting", RRF_RT_REG_SZ,
                     nullptr, previous, &size) == ERROR_SUCCESS) app.lastGreeting = previous;
}

void rememberGreeting(AppState& app, const std::wstring& line) {
    app.lastGreeting = line;
    RegSetKeyValueW(HKEY_CURRENT_USER, greetingRegistryPath, L"LastGreeting", REG_SZ,
                    line.c_str(), static_cast<DWORD>((line.size() + 1) * sizeof(wchar_t)));
}

std::size_t scheduledGreetingIndex(sangou::greetings::GreetingPeriod period) {
    return period == sangou::greetings::GreetingPeriod::lunch ? 0 : 1;
}

constexpr const wchar_t* scheduledGreetingValues[]{L"LastLunchGreetingDay", L"LastEveningGreetingDay"};

DWORD greetingDayStamp(const SYSTEMTIME& time) {
    return time.wYear * 10000u + time.wMonth * 100u + time.wDay;
}

bool scheduledGreetingIsDue(AppState& app, sangou::greetings::GreetingPeriod period, DWORD today) {
    const auto index = scheduledGreetingIndex(period);
    auto& lastDay = app.lastScheduledGreetingDay[index];
    if (!lastDay) {
        DWORD previous = 0;
        DWORD size = sizeof(previous);
        RegGetValueW(HKEY_CURRENT_USER, greetingRegistryPath, scheduledGreetingValues[index],
                    RRF_RT_REG_DWORD, nullptr, &previous, &size);
        lastDay = previous;
    }
    return *lastDay != today;
}

std::wstring takeScheduledGreeting(AppState& app, const SYSTEMTIME& time,
                                   sangou::greetings::GreetingPeriod period) {
    const DWORD today = greetingDayStamp(time);
    if (!scheduledGreetingIsDue(app, period, today)) return {};
    loadLastGreeting(app);
    auto line = sangou::greetings::scheduledGreeting({time.wYear, time.wMonth, time.wDay}, period,
                                                     app.settings.isEnglish, app.lastGreeting, app.settings.petName);
    const auto index = scheduledGreetingIndex(period);
    app.lastScheduledGreetingDay[index] = today;
    RegSetKeyValueW(HKEY_CURRENT_USER, greetingRegistryPath, scheduledGreetingValues[index], REG_DWORD,
                    &today, sizeof(today));
    return line;
}

void showOpeningGreeting(AppState& app) {
    if (!app.settings.dailyGreetingEnabled) return;
    if (!app.greeting.empty() && app.toastKind != ToastKind::OpeningGreeting) {
        app.pendingOpeningToast = true;
        return;
    }
    using namespace sangou::greetings;
    SYSTEMTIME time{};
    GetLocalTime(&time);
    const CivilDay date{time.wYear, time.wMonth, time.wDay};
    loadLastGreeting(app);
    std::wstring line;
    if (const auto period = scheduledPeriod(time.wHour, time.wMinute); period && usesWeeklyOpeningGreeting(date)) {
        // Let an opening at the scheduled time serve as both greetings on ordinary days.
        line = takeScheduledGreeting(app, time, *period);
    }
    if (line.empty()) line = openingGreeting(date, app.settings.isEnglish, app.lastGreeting, app.settings.petName);
    if (line.empty()) return;
    rememberGreeting(app, line);
    startGreeting(app, std::move(line), ToastKind::OpeningGreeting);
}

std::wstring hourlyCaption(const SYSTEMTIME& time, bool english) {
    const int hour = time.wHour % 12 == 0 ? 12 : time.wHour % 12;
    if (english) return std::to_wstring(hour) + (time.wHour < 12 ? L":00 AM" : L":00 PM");
    const wchar_t* period = time.wHour < 6 ? L"凌晨" : time.wHour < 12 ? L"上午"
        : time.wHour == 12 ? L"中午" : time.wHour < 18 ? L"下午" : L"晚上";
    return std::wstring(period) + std::to_wstring(hour) + L" 点整";
}

bool updateGreeting(AppState& app, double now) {
    SYSTEMTIME time{};
    GetLocalTime(&time);
    const auto period = app.settings.dailyGreetingEnabled
        ? sangou::greetings::scheduledPeriod(time.wHour, time.wMinute) : std::nullopt;
    const uint64_t hour = (((static_cast<uint64_t>(time.wYear) * 13 + time.wMonth) * 32 + time.wDay) * 24) + time.wHour;
    if (app.settings.hourlyAnnouncement && !app.isTucked && time.wMinute == 0 &&
        time.wSecond < 5 && hour != app.lastAnnouncedDayHour) {
        app.lastAnnouncedDayHour = hour;
        app.pendingHourlyGreeting = hourlyCaption(time, app.settings.isEnglish);
    }
    if (!app.greeting.empty() && now - app.toastStartedAt < toastDuration(app.toastKind)) return !app.isTucked;
    const bool wasVisible = !app.greeting.empty() && !app.isTucked;
    app.greeting.clear();
    if (app.pendingOpeningToast && !app.isTucked) {
        app.pendingOpeningToast = false;
        showOpeningGreeting(app);
    }
    if (app.greeting.empty() && period) {
        auto line = takeScheduledGreeting(app, time, *period);
        if (!line.empty()) {
            rememberGreeting(app, line);
            if (app.isTucked) showTrayBalloon(app, L"Cat-CXMT", line.c_str());
            else startGreeting(app, std::move(line), ToastKind::ScheduledGreeting);
        }
    }
    if (app.greeting.empty() && !app.pendingHourlyGreeting.empty() && !app.isTucked) {
        if (app.settings.hourlyAnnouncement)
            startGreeting(app, std::move(app.pendingHourlyGreeting), ToastKind::HourlyReport);
        app.pendingHourlyGreeting.clear();
    }
    return wasVisible || !app.greeting.empty();
}

void drawGreeting(Gdiplus::Graphics& g, const AppState& app, double now) {
    using namespace Gdiplus;
    if (app.greeting.empty()) return;
    const auto age = now - app.toastStartedAt;
    const float alpha = static_cast<float>(
        std::clamp(std::min(age / 0.4, (toastDuration(app.toastKind) - age) / 0.4), 0.0, 1.0));
    if (alpha < 0.01f) return;
    Font font(L"Microsoft YaHei UI", 15, FontStyleBold, UnitPixel);
    StringFormat format;
    format.SetAlignment(StringAlignmentCenter);
    format.SetLineAlignment(StringAlignmentCenter);
    const bool showClock = app.toastKind != ToastKind::OpeningGreeting;
    constexpr float clockSize = 12.0f;
    constexpr float clockGap = 8.0f;
    const float iconSpace = showClock ? clockSize + clockGap : 0.0f;
    RectF measured;
    g.MeasureString(app.greeting.c_str(), -1, &font, RectF(0, 0, 294.0f - iconSpace, 70), &format, &measured);
    const float width = std::clamp(measured.Width + iconSpace + 28.0f, 95.0f, 330.0f);
    const float height = std::clamp(measured.Height + 14.0f, 32.0f, 74.0f);
    const float x = (CatPhysics::CanvasWidth - width) / 2.0f;
    const float y = 16.0f + (1.0f - alpha) * 5.0f;
    GraphicsPath pill;
    constexpr float corner = 24.0f;
    pill.AddArc(x, y, corner, corner, 180, 90);
    pill.AddArc(x + width - corner, y, corner, corner, 270, 90);
    pill.AddArc(x + width - corner, y + height - corner, corner, corner, 0, 90);
    pill.AddArc(x, y + height - corner, corner, corner, 90, 90);
    pill.CloseFigure();
    SolidBrush backdrop(Color(static_cast<BYTE>(230 * alpha), 24, 24, 26));
    SolidBrush foreground(Color(static_cast<BYTE>(255 * alpha), 255, 255, 255));
    const auto state = g.Save();
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.FillPath(&backdrop, &pill);
    if (showClock) {
        const float iconX = x + (width - measured.Width - iconSpace) / 2.0f;
        const float middleY = y + height / 2.0f;
        const float iconY = middleY - clockSize / 2.0f;
        const float middleX = iconX + clockSize / 2.0f;
        Pen clock(Color(static_cast<BYTE>(255 * alpha), 255, 255, 255), 1.35f);
        clock.SetStartCap(LineCapRound);
        clock.SetEndCap(LineCapRound);
        g.DrawEllipse(&clock, iconX, iconY, clockSize, clockSize);
        g.DrawLine(&clock, middleX, middleY - 3.0f, middleX, middleY);
        g.DrawLine(&clock, middleX, middleY, middleX + 2.5f, middleY + 1.5f);
        g.DrawLine(&clock, iconX + 0.1f, iconY + 0.5f, iconX + 2.0f, iconY - 1.0f);
        g.DrawLine(&clock, iconX + 10.0f, iconY - 1.0f, iconX + 11.9f, iconY + 0.5f);
    }
    g.DrawString(app.greeting.c_str(), -1, &font, RectF(x + 10 + iconSpace, y + 3, width - 20 - iconSpace, height - 6),
                 &format, &foreground);
    g.Restore(state);
}

bool isWindowsDarkMode() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
                      L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                      0, KEY_READ, &hKey) != ERROR_SUCCESS) return false;
    DWORD val = 1, sz = sizeof(val);
    bool dark = (RegQueryValueExW(hKey, L"AppsUseLightTheme", nullptr, nullptr, (LPBYTE)&val, &sz) == ERROR_SUCCESS && val == 0);
    RegCloseKey(hKey);
    return dark;
}

void applyDwmDarkTitleBar(HWND hwnd, bool dark) {
    HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    if (!dwm) return;
    using Fn = HRESULT (WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
    auto fn = (Fn)GetProcAddress(dwm, "DwmSetWindowAttribute");
    if (fn) {
        BOOL v = dark ? TRUE : FALSE;
        // 20 = DWMWA_USE_IMMERSIVE_DARK_MODE (Win10 2004+ / Win11); 19 = older Win10 1903/1909
        if (FAILED(fn(hwnd, 20, &v, sizeof(v)))) fn(hwnd, 19, &v, sizeof(v));
        const DWORD round = 2;
        const auto theme = settings_appearance::colors(dark);
        fn(hwnd, 33, &round, sizeof(round)); // Rounded caption on Windows 11
        fn(hwnd, 35, &theme.canvas, sizeof(theme.canvas));
        fn(hwnd, 36, &theme.text, sizeof(theme.text));
    }
    FreeLibrary(dwm);
}

void rebuildCombosAndSync(AppState& app) {
    HWND hwnd = app.settingsWnd;
    if (!hwnd) return;
    app.settingsUpdating = true;
    bool en = app.settings.isEnglish;
    auto tr = [&](const wchar_t* zh, const wchar_t* eng) -> const wchar_t* { return en ? eng : zh; };

    // Coat / Skin combo (built-in + imported)
    HWND coatCb = GetDlgItem(hwnd, ID_COAT_COMBO);
    if (coatCb) {
        SendMessageW(coatCb, CB_RESETCONTENT, 0, 0);
        for (const auto& coat : builtInCoatOptions) {
            SendMessageW(coatCb, CB_ADDSTRING, 0, (LPARAM)tr(coat.chineseName, coat.englishName));
        }
        int sel = (int)app.settings.coatTheme;
        for (size_t i = 0; i < app.skins.skins.size(); ++i) {
            SendMessageW(coatCb, CB_ADDSTRING, 0, (LPARAM)utf8ToWide(app.skins.displayName(app.skins.skins[i])).c_str());
            if (!app.settings.customSkin.empty() && app.skins.skins[i].id == app.settings.customSkin) {
                sel = builtInCoatCount + static_cast<int>(i);
            }
        }
        SendMessageW(coatCb, CB_SETCURSEL, (WPARAM)sel, 0);
        bool hasCustom = !app.settings.customSkin.empty() && app.skins.find(app.settings.customSkin) != nullptr;
        if (HWND hRen = GetDlgItem(hwnd, ID_BTN_RENAME_SKIN)) {
            EnableWindow(hRen, hasCustom ? TRUE : FALSE);
            InvalidateRect(hRen, nullptr, TRUE);
        }
        if (HWND hBatch = GetDlgItem(hwnd, ID_BTN_BATCH_DEL_SKIN)) {
            size_t cnt = app.skins.skins.size();
            std::wstring bt = cnt > 0
                ? (en ? (L"Batch Delete (" + std::to_wstring(cnt) + L")")
                      : (L"\u6279\u91CF\u5220\u9664\u76AE\u80A4 (" + std::to_wstring(cnt) + L")"))
                : std::wstring(tr(L"\u6279\u91CF\u5220\u9664\u76AE\u80A4", L"Batch Delete"));
            SetWindowTextW(hBatch, bt.c_str());
            EnableWindow(hBatch, cnt > 0 ? TRUE : FALSE);
            InvalidateRect(hBatch, nullptr, TRUE);
        }
        if (HWND hSub = GetDlgItem(hwnd, ID_HEADER_SUB)) {
            std::wstring activeName = utf8ToWide(activeSkin(app).name);
            size_t cnt = app.skins.skins.size();
            std::wstring sub = cnt > 0
                ? (en ? (L"Active: " + activeName + L" \u00B7 " + std::to_wstring(cnt) + L" imported")
                      : (L"\u5F53\u524D\u76AE\u80A4\uFF1A" + activeName + L" \u00B7 \u5DF2\u5BFC\u5165 " + std::to_wstring(cnt) + L" \u6B3E"))
                : (en ? (L"Active: " + activeName)
                      : (L"\u5F53\u524D\u76AE\u80A4\uFF1A" + activeName));
            SetWindowTextW(hSub, sub.c_str());
        }
    }

    // Eye combo
    HWND eyeCb = GetDlgItem(hwnd, ID_EYE_COMBO);
    if (eyeCb) {
        SendMessageW(eyeCb, CB_RESETCONTENT, 0, 0);
        const wchar_t* eyes[7] = {
            tr(L"\u8367\u5149\u9EC4\u7EFF", L"Neon Chartreuse"),
            tr(L"\u66B9\u7F57\u5B9D\u77F3\u84DD", L"Siamese Ice Blue"),
            tr(L"\u7425\u73C0\u91D1\u77B3", L"Warm Amber"),
            tr(L"\u51B0\u6676\u6D45\u84DD", L"Ice Cyan"),
            tr(L"\u67D4\u548C\u7425\u73C0", L"Soft Amber"),
            tr(L"\u6DE1\u91D1\u9752\u7EFF", L"Golden Hazel"),
            tr(L"\u6A44\u6984\u91D1", L"Olive Gold")
        };
        for (int i = 0; i < 7; ++i) SendMessageW(eyeCb, CB_ADDSTRING, 0, (LPARAM)eyes[i]);
        SendMessageW(eyeCb, CB_SETCURSEL, (WPARAM)(int)app.settings.eyeTheme, 0);
    }

    // Keyboard combo (3 built-in + imported)
    app.kbLibrary.reload();
    HWND kbCb = GetDlgItem(hwnd, ID_KB_COMBO);
    if (kbCb) {
        SendMessageW(kbCb, CB_RESETCONTENT, 0, 0);
        const wchar_t* kbs[3] = {
            tr(L"\u7ECF\u5178\u5976\u767D\u6696\u9EC4", L"Classic Milk White"),
            tr(L"\u6697\u591C\u6781\u5BA2\u9ED1", L"Midnight Hacker Black"),
            tr(L"\u590D\u53E4\u5976\u6CB9\u7070", L"Retro Cream Gray")
        };
        for (int i = 0; i < 3; ++i) SendMessageW(kbCb, CB_ADDSTRING, 0, (LPARAM)kbs[i]);
        int sel = (int)app.settings.keyboardTheme;
        for (size_t i = 0; i < app.kbLibrary.skins.size(); ++i) {
            SendMessageW(kbCb, CB_ADDSTRING, 0, (LPARAM)utf8ToWide(app.kbLibrary.skins[i].name).c_str());
            if (!app.settings.customKeyboard.empty() && app.kbLibrary.skins[i].id == app.settings.customKeyboard) {
                sel = 3 + (int)i;
            }
        }
        SendMessageW(kbCb, CB_SETCURSEL, (WPARAM)sel, 0);
    }

    // Scale and rotation sliders
    int scalePct = std::clamp((int)std::lround(app.settings.scale * 100.0f), 45, 250);
    SendMessageW(GetDlgItem(hwnd, ID_SCALE_SCROLL), TBM_SETPOS, TRUE, std::min(scalePct, 200));
    wchar_t sBuf[32] = {};
    swprintf_s(sBuf, L"%d%%", scalePct);
    SetWindowTextW(GetDlgItem(hwnd, ID_SCALE_VAL), sBuf);

    int rotDeg = std::clamp((int)std::lround(app.settings.rotationDeg), -180, 180);
    SendMessageW(GetDlgItem(hwnd, ID_ROT_SCROLL), TBM_SETPOS, TRUE, rotDeg);
    wchar_t rBuf[32] = {};
    swprintf_s(rBuf, L"%d\u00B0", rotDeg);
    SetWindowTextW(GetDlgItem(hwnd, ID_ROT_VAL), rBuf);

    auto setChk = [&](int id, bool v) {
        SendMessageW(GetDlgItem(hwnd, id), BM_SETCHECK, v ? BST_CHECKED : BST_UNCHECKED, 0);
    };
    setChk(ID_CHK_FLIP, app.settings.flipHorizontal);
    setChk(ID_CHK_OUTLINE, app.settings.whiteOutline);
    setChk(ID_CHK_DRAG_ANIM, app.settings.enableDragAnimation);
    setChk(ID_CHK_ANGER, app.settings.enableAnger);
    setChk(ID_CHK_PET, app.settings.petInteraction);
    setChk(ID_CHK_BADGES, app.settings.showKeyBadges);
    setChk(ID_CHK_LEGENDS, app.settings.showKeyLegends);
    setChk(ID_CHK_MARQUEE, app.settings.keyboardMarquee);
    HWND marqueeMode = GetDlgItem(hwnd, ID_MARQUEE_MODE);
    SendMessageW(marqueeMode, CB_SETCURSEL, (static_cast<WPARAM>(app.settings.marqueeMode) + 1) % 4, 0);
    EnableWindow(marqueeMode, app.settings.keyboardMarquee);
    setChk(ID_CHK_LEVEL_KEYBOARD, app.settings.levelKeyboard);
    setChk(ID_CHK_TOPMOST, app.settings.alwaysOnTop);
    setChk(ID_CHK_AUTOHIDE_FS, app.settings.autoHideFullscreen);
    setChk(ID_CHK_AUTO_HEADPHONES, app.settings.autoHeadphonesOnMusic);
    setChk(ID_CHK_MEETING_TUCK, app.settings.autoTuckInMeeting);
    setChk(ID_CHK_CLICKTHROUGH, app.settings.fullClickThrough);
    setChk(ID_CHK_GREETING, app.settings.dailyGreetingEnabled);
    setChk(ID_CHK_HOURLY, app.settings.hourlyAnnouncement);
    SendMessageW(GetDlgItem(hwnd, ID_PRIVACY_COMBO), CB_SETCURSEL, (WPARAM)app.settings.keyboardPrivacy, 0);
    syncPeekShortcutControls(app);

    int limbIdx = app.settings.footEasterEgg
        ? (app.settings.tailEasterEgg ? 0 : 1)
        : (app.settings.tailEasterEgg ? 2 : 3);
    SendMessageW(GetDlgItem(hwnd, ID_TYPING_LIMB_COMBO), CB_SETCURSEL, (WPARAM)limbIdx, 0);
    SendMessageW(GetDlgItem(hwnd, ID_LANG_COMBO), CB_SETCURSEL, (WPARAM)(app.settings.isEnglish ? 1 : 0), 0);

    if (HWND hDir = GetDlgItem(hwnd, ID_SKINS_DIR_PATH)) {
        SetWindowTextW(hDir, SkinLibrary::dir().c_str());
    }
    if (HWND hResetDir = GetDlgItem(hwnd, ID_BTN_RESET_SKINS_DIR)) {
        EnableWindow(hResetDir, SkinLibrary::isUsingCustomDir() ? TRUE : FALSE);
        InvalidateRect(hResetDir, nullptr, TRUE);
    }

    app.settingsUpdating = false;
}

bool pickFolderDialog(HWND owner, const wchar_t* title, const std::wstring& initialDir, std::wstring& outPath) {
    outPath.clear();
    using CoInitExFn = HRESULT (WINAPI*)(LPVOID, DWORD);
    using CoCreateInstFn = HRESULT (WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*);
    using CoTaskMemFreeFn = void (WINAPI*)(LPVOID);
    using CoUninitFn = void (WINAPI*)();
    if (HMODULE ole = LoadLibraryW(L"ole32.dll")) {
        auto pCoInit = (CoInitExFn)(void*)GetProcAddress(ole, "CoInitializeEx");
        auto pCoCreate = (CoCreateInstFn)(void*)GetProcAddress(ole, "CoCreateInstance");
        auto pCoFree = (CoTaskMemFreeFn)(void*)GetProcAddress(ole, "CoTaskMemFree");
        auto pCoUninit = (CoUninitFn)(void*)GetProcAddress(ole, "CoUninitialize");
        if (pCoInit && pCoCreate && pCoFree && pCoUninit) {
            static const GUID kCLSID_FileOpenDialog = {0xDC1C5A9C, 0xE88A, 0x4DDE, {0xA5, 0xA1, 0x60, 0xF8, 0x2A, 0x20, 0xAE, 0xF7}};
            static const GUID kIID_IFileDialog      = {0x42F85136, 0xDB7E, 0x439C, {0x85, 0xF1, 0xE4, 0x07, 0x5D, 0x13, 0x5F, 0xC8}};
            static const GUID kIID_IShellItem       = {0x43826D1E, 0xE718, 0x42EE, {0xBC, 0x55, 0xA1, 0xE2, 0x61, 0xC3, 0x7B, 0xFE}};
            HRESULT hrInit = pCoInit(nullptr, 0x2 | 0x4);
            bool needUninit = SUCCEEDED(hrInit);
            if (SUCCEEDED(hrInit) || hrInit == RPC_E_CHANGED_MODE) {
                IFileDialog* pfd = nullptr;
                if (SUCCEEDED(pCoCreate(kCLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, kIID_IFileDialog, (void**)&pfd)) && pfd) {
                    DWORD opts = 0;
                    if (SUCCEEDED(pfd->GetOptions(&opts))) {
                        pfd->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
                    }
                    if (title) pfd->SetTitle(title);
                    if (!initialDir.empty()) {
                        using SHCreateItemFn = HRESULT (WINAPI*)(PCWSTR, IBindCtx*, REFIID, void**);
                        if (HMODULE sh32 = GetModuleHandleW(L"shell32.dll")) {
                            auto pCreateItem = (SHCreateItemFn)(void*)GetProcAddress(sh32, "SHCreateItemFromParsingName");
                            IShellItem* initItem = nullptr;
                            if (pCreateItem && SUCCEEDED(pCreateItem(initialDir.c_str(), nullptr, kIID_IShellItem, (void**)&initItem)) && initItem) {
                                pfd->SetFolder(initItem);
                                initItem->Release();
                            }
                        }
                    }
                    bool picked = false;
                    if (SUCCEEDED(pfd->Show(owner))) {
                        IShellItem* item = nullptr;
                        if (SUCCEEDED(pfd->GetResult(&item)) && item) {
                            PWSTR psz = nullptr;
                            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &psz)) && psz) {
                                outPath = psz;
                                pCoFree(psz);
                                picked = !outPath.empty();
                            }
                            item->Release();
                        }
                    }
                    pfd->Release();
                    if (needUninit) pCoUninit();
                    FreeLibrary(ole);
                    return picked;
                }
                if (needUninit) pCoUninit();
            }
        }
        FreeLibrary(ole);
    }
    BROWSEINFOW bi = {};
    bi.hwndOwner = owner;
    bi.lpszTitle = title;
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return false;
    wchar_t buf[MAX_PATH] = {0};
    bool ok = SHGetPathFromIDListW(pidl, buf) != FALSE && buf[0] != L'\0';
    if (ok) outPath = buf;
    if (HMODULE ole = LoadLibraryW(L"ole32.dll")) {
        auto pCoFree = (CoTaskMemFreeFn)(void*)GetProcAddress(ole, "CoTaskMemFree");
        if (pCoFree) pCoFree(pidl);
        FreeLibrary(ole);
    }
    return ok;
}
} // namespace settings_ui

void showSettingsWindow(AppState& app);

void refreshSettingsWindow(AppState& app) {
    if (app.settingsWnd && IsWindow(app.settingsWnd)) {
        settings_ui::rebuildCombosAndSync(app);
    }
}

void applySkinsDirectory(AppState& app, const std::wstring& dirW) {
    std::wstring cleaned = SkinLibrary::trimmedDir(dirW);
    SkinLibrary::customDir() = cleaned;
    app.settings.customSkinsDir = wideToUtf8(cleaned);
    app.settings.saveToRegistry();
    app.skins.reload();
    refreshDressingRoom(app);
    refreshSettingsWindow(app);
}

void switchSettingsTab(AppState& app, int tab) {
    app.settingsTab = std::clamp(tab, 0, 2);
    for (int t = 0; t < 3; ++t) {
        int cmd = (t == app.settingsTab) ? SW_SHOW : SW_HIDE;
        for (HWND c : app.settingsTabCtrls[t]) {
            if (c && IsWindow(c)) ShowWindow(c, cmd);
        }
    }
    if (app.settingsWnd && IsWindow(app.settingsWnd)) {
        for (int id : { settings_ui::ID_TAB_0, settings_ui::ID_TAB_1, settings_ui::ID_TAB_2 }) {
            if (HWND tb = GetDlgItem(app.settingsWnd, id)) InvalidateRect(tb, nullptr, TRUE);
        }
        RECT client{}, bounds{};
        GetClientRect(app.settingsWnd, &client);
        GetWindowRect(app.settingsWnd, &bounds);
        const int pageHeight = app.settingsTab == 1 ? settings_appearance::height
            : app.settingsTab == 2 ? settings_appearance::systemHeight : 484;
        const int desiredClient = std::lround(pageHeight * app.settingsScale);
        const int desiredHeight = bounds.bottom - bounds.top + desiredClient - (client.bottom - client.top);
        if (desiredHeight != bounds.bottom - bounds.top) {
            MONITORINFO monitorInfo{};
            monitorInfo.cbSize = sizeof(monitorInfo);
            int y = bounds.top;
            if (GetMonitorInfoW(MonitorFromWindow(app.settingsWnd, MONITOR_DEFAULTTONEAREST), &monitorInfo)) {
                y = std::clamp(y, static_cast<int>(monitorInfo.rcWork.top),
                               static_cast<int>(std::max(monitorInfo.rcWork.top, monitorInfo.rcWork.bottom - desiredHeight)));
            }
            SetWindowPos(app.settingsWnd, nullptr, bounds.left, y, bounds.right - bounds.left, desiredHeight,
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        InvalidateRect(app.settingsWnd, nullptr, TRUE);
    }
}

LRESULT CALLBACK settingsControlPaintProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                         UINT_PTR id, DWORD_PTR context) {
    const auto* app = reinterpret_cast<const AppState*>(context);
    const auto kind = static_cast<settings_appearance::Control>(id);
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, settingsControlPaintProc, id);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (kind != settings_appearance::Control::Edit) {
        if (msg == WM_ERASEBKGND) return TRUE;
        if (msg == WM_PAINT || msg == WM_PRINTCLIENT) {
            PAINTSTRUCT paint{};
            HDC dc = msg == WM_PAINT ? BeginPaint(hwnd, &paint) : reinterpret_cast<HDC>(wp);
            if (dc) settings_appearance::drawControl(hwnd, dc, app->settingsDark, app->settingsScale, kind);
            if (msg == WM_PAINT) EndPaint(hwnd, &paint);
            return 0;
        }
    }
    const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
    if (kind == settings_appearance::Control::Trackbar &&
        (msg == TBM_SETPOS || msg == TBM_SETRANGEMIN || msg == TBM_SETRANGEMAX))
        InvalidateRect(hwnd, nullptr, FALSE);
    switch (msg) {
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
            if (kind == settings_appearance::Control::Edit) {
                HWND parent = GetParent(hwnd);
                RECT rect{};
                GetWindowRect(hwnd, &rect);
                MapWindowPoints(nullptr, parent, reinterpret_cast<POINT*>(&rect), 2);
                const int pad = static_cast<int>(std::ceil(6 * app->settingsScale));
                InflateRect(&rect, pad, pad);
                InvalidateRect(parent, &rect, FALSE);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
            break;
        case WM_ENABLE:
        case WM_SETTEXT:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_KEYDOWN:
        case WM_KEYUP:
        case BM_SETCHECK:
        case CB_SETCURSEL:
        case CB_SHOWDROPDOWN:
        case CB_RESETCONTENT:
            InvalidateRect(hwnd, nullptr, FALSE);
            break;
    }
    return result;
}

LRESULT CALLBACK settingsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppState* app = g_app;
    switch (msg) {
        case WM_ERASEBKGND:
            if (app && app->settingsBgBrush) {
                RECT rc = {};
                GetClientRect(hwnd, &rc);
                FillRect((HDC)wParam, &rc, app->settingsBgBrush);
                return TRUE;
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd, &ps);
            if (app) {
                using namespace settings_appearance;
                Gdiplus::Graphics g(hdc);
                const float k = app->settingsScale;
                drawPage(g, app->settingsDark, app->settingsTab, k);
                if (app->settingsTab == 1) {
                    const auto theme = colors(app->settingsDark);
                    const bool editing = GetFocus() == GetDlgItem(hwnd, settings_ui::ID_PET_NAME);
                    rounded(g, fieldLeft * k + 0.5f, 404 * k + 0.5f, 242 * k - 1, 30 * k - 1, 8 * k,
                            theme.field, editing ? theme.accent : theme.border, editing ? 1.5f * k : 1.0f);
                }
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
            if (app) {
                using namespace settings_ui;
                const auto theme = settings_appearance::colors(app->settingsDark);
                const HDC dc = reinterpret_cast<HDC>(wParam);
                const HWND ctl = reinterpret_cast<HWND>(lParam);
                const int cid = ctl ? GetDlgCtrlID(ctl) : 0;
                const bool muted = cid == ID_HEADER_SUB || cid == ID_PET_NAME_NOTE || cid == ID_PEEK_SHORTCUT_NOTE
                    || cid == ID_PRIVACY_NOTE || cid == ID_SCALE_VAL || cid == ID_ROT_VAL;
                RECT rc{};
                if (ctl) GetWindowRect(ctl, &rc);
                MapWindowPoints(nullptr, hwnd, reinterpret_cast<POINT*>(&rc), 2);
                const bool field = msg == WM_CTLCOLOREDIT;
                const bool header = msg != WM_CTLCOLORLISTBOX && rc.top < settings_appearance::tabTop * app->settingsScale;
                const COLORREF background = field ? theme.field : header ? theme.canvas : theme.card;
                SetBkMode(dc, field ? OPAQUE : TRANSPARENT);
                SetBkColor(dc, background);
                SetTextColor(dc, muted ? theme.muted : theme.text);
                SetDCBrushColor(dc, background);
                return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
            }
            break;
        case WM_MEASUREITEM:
            if (auto* item = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam); item && app && item->CtlType == ODT_COMBOBOX) {
                item->itemHeight = static_cast<UINT>(std::lround(24 * app->settingsScale));
                return TRUE;
            }
            break;
        case WM_HSCROLL: {
            if (!app || app->settingsUpdating || !lParam) return 0;
            const HWND slider = reinterpret_cast<HWND>(lParam);
            const int id = GetDlgCtrlID(slider);
            if (id != settings_ui::ID_SCALE_SCROLL && id != settings_ui::ID_ROT_SCROLL) return 0;
            // The native update region only covers the native knob, not our larger one.
            InvalidateRect(slider, nullptr, FALSE);
            int pos = static_cast<int>(SendMessageW(slider, TBM_GETPOS, 0, 0));
            if (id == settings_ui::ID_SCALE_SCROLL) {
                app->settings.scale = static_cast<float>(pos) / 100.0f;
                applyWindowScaleAndPosition(*app, true, true);
                wchar_t buf[32]{};
                swprintf_s(buf, L"%d%%", pos);
                SetWindowTextW(GetDlgItem(hwnd, settings_ui::ID_SCALE_VAL), buf);
            } else {
                // Keep the existing easy snap to level and quarter turns.
                if (std::abs(pos) <= 3) pos = 0;
                else if (std::abs(pos - 90) <= 3) pos = 90;
                else if (std::abs(pos + 90) <= 3) pos = -90;
                if (LOWORD(wParam) != TB_THUMBTRACK) SendMessageW(slider, TBM_SETPOS, TRUE, pos);
                app->settings.rotationDeg = static_cast<float>(pos);
                app->settings.saveToRegistry();
                wchar_t buf[32]{};
                swprintf_s(buf, L"%d°", pos);
                SetWindowTextW(GetDlgItem(hwnd, settings_ui::ID_ROT_VAL), buf);
            }
            return 0;
        }
        case WM_DRAWITEM: {
            const auto* item = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
            if (!item || !app) break;
            using namespace settings_appearance;
            using namespace settings_ui;
            const auto theme = colors(app->settingsDark);
            const float k = app->settingsScale;
            RECT r = item->rcItem;
            const bool focused = (item->itemState & ODS_FOCUS) != 0;
            const bool selected = (item->itemState & ODS_SELECTED) != 0;
            if (item->CtlType == ODT_COMBOBOX) {
                const bool selectionField = (item->itemState & ODS_COMBOBOXEDIT) != 0;
                const bool highlight = selected && !selectionField;
                fill(item->hDC, r, selectionField ? theme.field : theme.card);
                if (highlight) {
                    Gdiplus::Graphics g(item->hDC);
                    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                    rounded(g, r.left + 3 * k, r.top + 1 * k, r.right - r.left - 6 * k,
                            r.bottom - r.top - 2 * k, 6 * k, theme.accent);
                }
                const auto text = comboCaption(item->hwndItem, static_cast<LRESULT>(static_cast<int>(item->itemID)));
                r.left += std::lround(12 * k);
                r.right -= std::lround(7 * k);
                drawText(item->hDC, app->settingsFont, text.c_str(), r, highlight ? theme.accentText : theme.text, DT_LEFT);
                return TRUE;
            }
            if (item->CtlType != ODT_BUTTON) break;

            const auto id = static_cast<int>(item->CtlID);
            const bool tab = id >= ID_TAB_0 && id <= ID_TAB_2;
            const bool currentTab = tab && id - ID_TAB_0 == app->settingsTab;
            const bool primary = id == ID_SAVE_PET_NAME;
            const bool disabled = (item->itemState & ODS_DISABLED) != 0;
            fill(item->hDC, r, tab ? theme.group : theme.card);

            const COLORREF bg = disabled ? theme.canvas : primary ? theme.accent
                : selected ? theme.hover : currentTab ? theme.card : theme.field;
            const COLORREF fg = disabled || (tab && !currentTab) ? theme.muted
                : primary ? theme.accentText : theme.text;
            const COLORREF outline = focused && !disabled ? theme.accent : theme.border;
            if (!tab || currentTab || focused || selected) {
                Gdiplus::Graphics g(item->hDC);
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                rounded(g, r.left + 0.75f, r.top + 0.75f, r.right - r.left - 1.5f,
                        r.bottom - r.top - 1.5f, 8 * k, bg, outline, focused ? 1.5f * k : 1.0f);
            }
            wchar_t caption[160]{};
            GetWindowTextW(item->hwndItem, caption, ARRAYSIZE(caption));
            r.left += std::lround(5 * k);
            r.right -= std::lround(5 * k);
            drawText(item->hDC, primary || currentTab ? app->settingsBoldFont : app->settingsFont,
                     caption, r, fg, DT_CENTER);
            return TRUE;
        }
        case WM_COMMAND: {
            if (!app || app->settingsUpdating) return 0;
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);
            using namespace settings_ui;
            if (code == CBN_SELCHANGE) {
                int sel = (int)SendMessageW((HWND)lParam, CB_GETCURSEL, 0, 0);
                if (sel < 0) return 0;
                if (id == ID_COAT_COMBO) {
                    if (sel < builtInCoatCount) {
                        selectBuiltInCoat(app->settings, sel, builtInCoatOptions[sel].settingsIris);
                    } else if (static_cast<size_t>(sel - builtInCoatCount) < app->skins.skins.size()) {
                        app->settings.overrideSkinIris = false;
                        app->settings.customSkin = app->skins.skins[sel - builtInCoatCount].id;
                    }
                    app->settings.saveToRegistry();
                    refreshDressingRoom(*app);
                    refreshSettingsWindow(*app);
                } else if (id == ID_EYE_COMBO && sel <= (int)EyeColorTheme::OliveGold) {
                    app->settings.overrideSkinIris = true;
                    app->settings.eyeTheme = (EyeColorTheme)sel;
                    app->settings.saveToRegistry();
                } else if (id == ID_KB_COMBO) {
                    if (sel < 3) {
                        app->settings.customKeyboard.clear();
                        app->settings.keyboardTheme = (KeyboardTheme)sel;
                    } else if ((size_t)(sel - 3) < app->kbLibrary.skins.size()) {
                        app->settings.customKeyboard = app->kbLibrary.skins[sel - 3].id;
                    }
                    app->settings.saveToRegistry();
                } else if (id == ID_TYPING_LIMB_COMBO && sel <= 3) {
                    app->settings.footEasterEgg = (sel == 0 || sel == 1);
                    app->settings.tailEasterEgg = (sel == 0 || sel == 2);
                    app->settings.saveToRegistry();
                } else if (id == ID_MARQUEE_MODE && sel <= 3) {
                    app->settings.marqueeMode = static_cast<KeyboardMarqueeMode>((sel + 3) % 4);
                    app->settings.saveToRegistry();
                    app->forceRedraw = true;
                } else if (id == ID_PRIVACY_COMBO && sel <= 2) {
                    settings_ui::selectPrivacy(*app, static_cast<KeyboardPrivacy>(sel));
                } else if (id == ID_LANG_COMBO) {
                    bool newEn = (sel == 1);
                    if (newEn != app->settings.isEnglish) {
                        app->settings.isEnglish = newEn;
                        app->settings.saveToRegistry();
                        updateTrayTip(*app);
                        DestroyWindow(hwnd);
                        showSettingsWindow(*app);
                    }
                }
                return 0;
            }
            if (code == BN_CLICKED) {
                auto isChk = [&](int cid) { return SendMessageW(GetDlgItem(hwnd, cid), BM_GETCHECK, 0, 0) == BST_CHECKED; };
                switch (id) {
                    case ID_TAB_0:
                    case ID_TAB_1:
                    case ID_TAB_2:
                        settings_ui::cancelPeekShortcutRecording(*app);
                        switchSettingsTab(*app, id - ID_TAB_0);
                        break;
                    case ID_BTN_DRESSING: showDressingRoom(*app); break;
                    case ID_BTN_RENAME_SKIN:
                        if (!app->settings.customSkin.empty()) promptRenameSkin(*app, app->settings.customSkin);
                        break;
                    case ID_BTN_BATCH_DEL_SKIN:
                        confirmBatchDeleteSkins(*app);
                        break;
                    case ID_BTN_IMPORT_KB: chooseKeyboardSkinFile(*app); break;
                    case ID_BTN_ROT_ZERO:
                        app->settings.rotationDeg = 0.0f;
                        app->settings.saveToRegistry();
                        refreshSettingsWindow(*app);
                        break;
                    case ID_BTN_RESET_POS:
                        app->settings.scale = 0.70f;
                        app->settings.rotationDeg = 0.0f;
                        app->settings.flipHorizontal = false;
                        app->settings.posX = -99999;
                        app->settings.posY = -99999;
                        applyWindowScaleAndPosition(*app, false, true);
                        refreshSettingsWindow(*app);
                        break;
                    case ID_BTN_EDIT_MODE:
                        app->settings.isEditMode = !app->settings.isEditMode;
                        break;
                    case ID_CHK_FLIP:
                        app->settings.flipHorizontal = isChk(id);
                        app->settings.saveToRegistry();
                        break;
                    case ID_CHK_OUTLINE:
                        app->settings.whiteOutline = isChk(id);
                        app->settings.saveToRegistry();
                        break;
                    case ID_CHK_DRAG_ANIM:
                        app->settings.enableDragAnimation = isChk(id);
                        app->settings.saveToRegistry();
                        break;
                    case ID_CHK_ANGER:
                        app->settings.enableAnger = isChk(id);
                        app->settings.saveToRegistry();
                        break;
                    case ID_CHK_PET:
                        app->settings.petInteraction = isChk(id);
                        app->settings.saveToRegistry();
                        break;
                    case ID_CHK_BADGES:
                        app->settings.showKeyBadges = isChk(id);
                        app->settings.saveToRegistry();
                        break;
                    case ID_CHK_LEGENDS:
                        app->settings.showKeyLegends = isChk(id);
                        app->settings.saveToRegistry();
                        break;
                    case ID_CHK_MARQUEE:
                        app->settings.keyboardMarquee = isChk(id);
                        EnableWindow(GetDlgItem(hwnd, ID_MARQUEE_MODE), app->settings.keyboardMarquee);
                        app->forceRedraw = true;
                        app->settings.saveToRegistry();
                        break;
                    case ID_CHK_LEVEL_KEYBOARD:
                        app->settings.levelKeyboard = isChk(id);
                        KeyboardLayout::levelKeyboard() = app->settings.levelKeyboard;
                        app->settings.saveToRegistry();
                        break;
                    case ID_CHK_TOPMOST:
                        app->settings.alwaysOnTop = isChk(id);
                        applyWindowScaleAndPosition(*app, false, true);
                        break;
                    case ID_CHK_AUTOHIDE_FS:
                        app->settings.autoHideFullscreen = isChk(id);
                        app->settings.saveToRegistry();
                        if (!app->settings.autoHideFullscreen && app->hiddenByFullscreen) {
                            app->hiddenByFullscreen = false;
                            if (app->isVisible) { ShowWindow(app->hwnd, SW_SHOWNOACTIVATE); assertTopmost(*app); }
                        }
                        app->nextHousekeepingTime = 0.0;
                        break;
                    case ID_CHK_AUTO_HEADPHONES:
                        app->settings.autoHeadphonesOnMusic = isChk(id);
                        if (!app->settings.autoHeadphonesOnMusic) app->physics.isMusicPlaying = false;
                        app->settings.saveToRegistry();
                        app->nextHousekeepingTime = 0.0;
                        break;
                    case ID_CHK_MEETING_TUCK:
                        app->settings.autoTuckInMeeting = isChk(id);
                        app->settings.saveToRegistry();
                        app->nextHousekeepingTime = 0.0;
                        break;
                    case ID_CHK_CLICKTHROUGH:
                        app->settings.fullClickThrough = isChk(id);
                        app->settings.saveToRegistry();
                        if (app->settings.fullClickThrough) {
                            showTrayBalloon(*app,
                                L"Cat-CXMT \u5DF2\u5F00\u542F\u5B8C\u5168\u9F20\u6807\u7A7F\u900F",
                                L"\u53D6\u6D88\u65B9\u5F0F\uFF1A\u6309 Ctrl+Alt+Shift+P\uFF0C\u6216\u6309\u4F4F Alt \u952E\u53F3\u952E\u5C0F\u732B\uFF0C\u6216\u70B9\u53F3\u4E0B\u89D2\u6258\u76D8\u56FE\u6807");
                        }
                        break;
                    case ID_CHK_GREETING:
                        app->settings.dailyGreetingEnabled = isChk(id);
                        app->settings.saveToRegistry();
                        break;
                    case ID_CHK_HOURLY:
                        app->settings.hourlyAnnouncement = isChk(id);
                        app->settings.saveToRegistry();
                        break;
                    case ID_SAVE_PET_NAME: {
                        wchar_t name[CatSettings::maxPetNameLength + 1]{};
                        GetDlgItemTextW(hwnd, ID_PET_NAME, name, ARRAYSIZE(name));
                        if (app->settings.setPetName(name)) {
                            SetDlgItemTextW(hwnd, ID_PET_NAME, app->settings.petName.c_str());
                            const auto sync = cimi::syncInstalledSkillName(app->settings.petName, CatSettings::defaultPetName);
                            if (sync == cimi::SkillSync::failed) {
                                MessageBoxW(hwnd,
                                    app->settings.isEnglish
                                        ? L"The name was saved, but the installed CIMI skill description could not be updated. You can still say 二狗."
                                        : L"名字已保存，CIMI 的技能描述暂时未能更新。仍可用「二狗」唤醒。",
                                    L"Cat", MB_OK | MB_ICONINFORMATION);
                            }
                        } else {
                            MessageBoxW(hwnd, app->settings.isEnglish ? L"Could not save the pet name." : L"桌宠名字保存失败。",
                                        L"Cat", MB_OK | MB_ICONWARNING);
                        }
                        break;
                    }
                    case ID_PEEK_SHORTCUT:
                        app->recordingPeekHotkey = !app->recordingPeekHotkey;
                        if (app->recordingPeekHotkey) SetFocus(GetDlgItem(hwnd, ID_PEEK_SHORTCUT));
                        settings_ui::syncPeekShortcutControls(*app);
                        break;
                    case ID_PEEK_SHORTCUT_RESET:
                        app->recordingPeekHotkey = false;
                        settings_ui::replacePeekHotkey(*app, MOD_CONTROL, VK_OEM_3);
                        break;
                }
            }
            return 0;
        }
        case WM_ACTIVATE:
            if (app && LOWORD(wParam) == WA_INACTIVE) settings_ui::cancelPeekShortcutRecording(*app);
            break;
        case WM_SYSCOMMAND:
            if (app && app->recordingPeekHotkey && (wParam & 0xfff0) == SC_KEYMENU) return 0;
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            if (app && app->settingsWnd == hwnd) {
                app->settingsWnd = nullptr;
                app->recordingPeekHotkey = false;
                for (int t = 0; t < 3; ++t) app->settingsTabCtrls[t].clear();
                if (app->settingsFont) { DeleteObject(app->settingsFont); app->settingsFont = nullptr; }
                if (app->settingsBoldFont) { DeleteObject(app->settingsBoldFont); app->settingsBoldFont = nullptr; }
                if (app->settingsTitleFont) { DeleteObject(app->settingsTitleFont); app->settingsTitleFont = nullptr; }
                if (app->settingsSubFont) { DeleteObject(app->settingsSubFont); app->settingsSubFont = nullptr; }
                if (app->settingsBgBrush) { DeleteObject(app->settingsBgBrush); app->settingsBgBrush = nullptr; }
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void showSettingsWindow(AppState& app) {
    if (app.settingsWnd && IsWindow(app.settingsWnd)) {
        refreshSettingsWindow(app);
        ShowWindow(app.settingsWnd, SW_SHOWNORMAL);
        SetForegroundWindow(app.settingsWnd);
        return;
    }
    HINSTANCE inst = GetModuleHandleW(nullptr);
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = settingsWndProc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = SETTINGS_WINDOW_CLASS;
        registered = RegisterClassExW(&wc) != 0;
    }

    using namespace settings_appearance;
    using namespace settings_ui;
    const INITCOMMONCONTROLSEX common{sizeof(INITCOMMONCONTROLSEX), ICC_BAR_CLASSES};
    InitCommonControlsEx(&common);

    const HMONITOR monitor = MonitorFromWindow(app.hwnd, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO monitorInfo{};
    monitorInfo.cbSize = sizeof(monitorInfo);
    RECT work{};
    if (GetMonitorInfoW(monitor, &monitorInfo)) work = monitorInfo.rcWork;
    else SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);

    const float dpiScale = monitorDpiScale(monitor);
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
    RECT frame{};
    AdjustWindowRectEx(&frame, style, FALSE, 0);
    const int frameW = frame.right - frame.left;
    const int frameH = frame.bottom - frame.top;
    const int workW = work.right - work.left;
    const int workH = work.bottom - work.top;
    const float k = std::max(0.55f, std::min({ dpiScale, (workW - frameW - 24.0f) / width,
                                                                  (workH - frameH - 24.0f) / height }));
    app.settingsScale = k;
    const auto px = [k](int value) { return static_cast<int>(std::lround(value * k)); };

    app.settingsDark = isWindowsDarkMode();
    app.settingsBgBrush = CreateSolidBrush(colors(app.settingsDark).canvas);
    const auto font = [&](int size, int weight) {
        return CreateFontW(-px(size), 0, 0, 0, weight, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    };
    app.settingsFont = font(14, FW_NORMAL);
    app.settingsBoldFont = font(14, FW_SEMIBOLD);
    app.settingsTitleFont = font(18, FW_SEMIBOLD);
    app.settingsSubFont = font(12, FW_NORMAL);

    const auto tr = [&](const wchar_t* zh, const wchar_t* en) { return app.settings.isEnglish ? en : zh; };
    const int winW = px(width) + frameW;
    const int winH = px(height) + frameH;
    HWND win = CreateWindowExW(WS_EX_CONTROLPARENT, SETTINGS_WINDOW_CLASS,
        tr(L"Cat 设置", L"Cat Settings"), style, work.left + (workW - winW) / 2,
        work.top + (workH - winH) / 2, winW, winH, nullptr, nullptr, inst, nullptr);
    if (!win) {
        for (auto* handle : { &app.settingsFont, &app.settingsBoldFont, &app.settingsTitleFont, &app.settingsSubFont }) {
            if (*handle) DeleteObject(*handle);
            *handle = nullptr;
        }
        if (app.settingsBgBrush) DeleteObject(app.settingsBgBrush);
        app.settingsBgBrush = nullptr;
        return;
    }

    app.settingsWnd = win;
    for (auto& controls : app.settingsTabCtrls) controls.clear();
    applyDwmDarkTitleBar(win, app.settingsDark);

    const auto add = [&](int page, const wchar_t* cls, const wchar_t* caption, DWORD controlStyle,
                         int x, int y, int w, int h, int id = 0, HFONT controlFont = nullptr) {
        HWND control = CreateWindowExW(0, cls, caption, WS_CHILD | WS_VISIBLE | controlStyle,
            px(x), px(y), px(w), px(h), win, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), inst, nullptr);
        if (control) {
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(controlFont ? controlFont : app.settingsFont), TRUE);
            if (page >= 0) app.settingsTabCtrls[page].push_back(control);
        }
        return control;
    };
    const auto label = [&](int page, const wchar_t* caption, int y) {
        add(page, L"STATIC", caption, SS_LEFT | SS_NOPREFIX, rowLeft, y + 6, fieldLeft - rowLeft - 12, 23);
    };
    const auto note = [&](int page, const wchar_t* caption, int y, int id) {
        add(page, L"STATIC", caption, SS_LEFT | SS_NOPREFIX, rowLeft, y, rowRight - rowLeft, 30, id, app.settingsSubFont);
    };
    const auto button = [&](int page, const wchar_t* caption, int x, int y, int w, int id) {
        return add(page, L"BUTTON", caption, BS_OWNERDRAW | WS_TABSTOP, x, y, w, 30, id);
    };
    const auto skinControl = [&](HWND control, Control type) {
        if (control) SetWindowSubclass(control, settingsControlPaintProc, static_cast<UINT_PTR>(type),
                                       reinterpret_cast<DWORD_PTR>(&app));
    };
    const auto combo = [&](int page, int y, int w, int id, std::initializer_list<const wchar_t*> options = {}) {
        const auto control = add(page, L"COMBOBOX", L"", CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS |
            WS_VSCROLL | WS_TABSTOP, fieldLeft, y, w, 218, id);
        if (control) {
            skinControl(control, Control::Combo);
            SendMessageW(control, CB_SETITEMHEIGHT, 0, px(26));
            SendMessageW(control, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), px(26));
            for (const wchar_t* caption : options) SendMessageW(control, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(caption));
        }
        return control;
    };
    const auto toggle = [&](int page, const wchar_t* caption, int y, int id) {
        const auto control = add(page, L"BUTTON", caption, BS_AUTOCHECKBOX | WS_TABSTOP,
                                 rowLeft, y, rowRight - rowLeft, 31, id);
        skinControl(control, Control::Switch);
    };
    const auto slider = [&](const wchar_t* caption, int y, int id, int valId, int buttonId,
                            int lower, int upper, const wchar_t* buttonText) {
        label(0, caption, y);
        const HWND track = add(0, TRACKBAR_CLASSW, L"", TBS_NOTICKS | WS_TABSTOP,
                               fieldLeft, y, 194, 30, id);
        skinControl(track, Control::Trackbar);
        SendMessageW(track, TBM_SETRANGEMIN, FALSE, lower);
        SendMessageW(track, TBM_SETRANGEMAX, TRUE, upper);
        SendMessageW(track, TBM_SETLINESIZE, 0, id == ID_SCALE_SCROLL ? 2 : 1);
        SendMessageW(track, TBM_SETPAGESIZE, 0, id == ID_SCALE_SCROLL ? 10 : 15);
        const HWND value = add(0, L"STATIC", L"", SS_RIGHT | SS_NOPREFIX, 378, y + 4, 42, 23, valId);
        skinControl(value, Control::SliderValue);
        button(0, buttonText, 427, y, rowRight - 427, buttonId);
    };

    add(-1, L"STATIC", tr(L"Cat 设置", L"Cat Settings"), SS_LEFT, margin, 20, width - 2 * margin, 25, 0, app.settingsTitleFont);
    add(-1, L"STATIC", L"", SS_LEFT | SS_ENDELLIPSIS | SS_NOPREFIX, margin, 47, width - 2 * margin, 18,
        ID_HEADER_SUB, app.settingsSubFont);

    const int tabWidth = (width - 2 * margin - 8) / 3;
    const wchar_t* tabs[] = { tr(L"外观", L"Appearance"), tr(L"互动", L"Interaction"), tr(L"系统", L"System") };
    for (int tab = 0; tab < 3; ++tab)
        button(-1, tabs[tab], margin + 4 + tab * tabWidth, tabTop + 3, tabWidth, ID_TAB_0 + tab);

    const int fieldW = rowRight - fieldLeft;
    label(0, tr(L"猫咪皮肤", L"Cat Skin"), 135);
    combo(0, 135, rowRight - fieldLeft - 74, ID_COAT_COMBO);
    button(0, tr(L"改名", L"Rename"), rowRight - 66, 135, 66, ID_BTN_RENAME_SKIN);
    label(0, tr(L"键盘配色", L"Keyboard"), 179);
    combo(0, 179, fieldW, ID_KB_COMBO);
    label(0, tr(L"瞳色", L"Eye Color"), 223);
    combo(0, 223, 242, ID_EYE_COMBO);
    button(0, tr(L"框选调整", L"Edit Box"), 427, 223, rowRight - 427, ID_BTN_EDIT_MODE);
    toggle(0, tr(L"白色外描边（贴纸风）", L"White Sticker Outline"), 284, ID_CHK_OUTLINE);
    toggle(0, tr(L"水平镜像翻转", L"Flip Horizontal"), 328, ID_CHK_FLIP);
    slider(tr(L"旋转角度", L"Rotation"), 372, ID_ROT_SCROLL, ID_ROT_VAL, ID_BTN_ROT_ZERO, -180, 180,
           tr(L"回正 0°", L"Reset 0°"));
    slider(tr(L"桌宠大小", L"Scale"), 416, ID_SCALE_SCROLL, ID_SCALE_VAL, ID_BTN_RESET_POS, 45, 200,
           tr(L"重置位置", L"Reset"));

    label(1, tr(L"多键打字方式", L"Multi-Key Typing"), 135);
    combo(1, 135, fieldW, ID_TYPING_LIMB_COMBO, {
        tr(L"后脚 + 尾巴（3 键后脚 / 4 键尾巴）", L"Hind Foot + Tail (3-Key / 4-Key)"),
        tr(L"仅后脚打字", L"3rd Hind Foot Only"), tr(L"仅尾巴打字", L"Tail Typing Only"), tr(L"仅两只前爪打字", L"Two Front Paws Only")
    });
    toggle(1, tr(L"键盘跑马灯流光", L"Keyboard RGB Marquee"), 179, ID_CHK_MARQUEE);
    label(1, tr(L"跑马灯模式", L"Marquee Mode"), 223);
    combo(1, 223, fieldW, ID_MARQUEE_MODE, {
        tr(L"循环播放全部（自动轮换）", L"Cycle All (Auto-Rotate)"), tr(L"单向扫描（左 → 右，原版）", L"Single Sweep (Left → Right)"),
        tr(L"循环环绕（无缝衔接）", L"Loop Wrap (Seamless)"), tr(L"涟漪扩散（中心向两侧）", L"Ripple (Centre → Edges)")
    });
    toggle(1, tr(L"键盘水平摆放", L"Level Keyboard"), 267, ID_CHK_LEVEL_KEYBOARD);

    label(1, tr(L"隐藏模式快捷键", L"Hide Mode Shortcut"), 328);
    button(1, L"", fieldLeft, 328, 242, ID_PEEK_SHORTCUT);
    button(1, tr(L"恢复默认", L"Reset"), 427, 328, rowRight - 427, ID_PEEK_SHORTCUT_RESET);
    note(1, L"", 363, ID_PEEK_SHORTCUT_NOTE);

    label(1, tr(L"桌宠名字", L"Pet Name"), 404);
    HWND nameEdit = add(1, L"EDIT", app.settings.petName.c_str(), WS_TABSTOP | ES_AUTOHSCROLL,
                        fieldLeft + 9, 410, 224, 19, ID_PET_NAME);
    SendMessageW(nameEdit, EM_SETLIMITTEXT, CatSettings::maxPetNameLength, 0);
    skinControl(nameEdit, Control::Edit);
    button(1, tr(L"保存", L"Save"), 427, 404, rowRight - 427, ID_SAVE_PET_NAME);
    note(1, tr(L"在 Cimi 呼叫主人自定义的名字，Cat也会出现！",
               L"Say your pet’s custom name in CIMI to wake Cat."), 439, ID_PET_NAME_NOTE);

    label(1, tr(L"防窥模式", L"Privacy Mode"), 480);
    combo(1, 480, fieldW, ID_PRIVACY_COMBO, {tr(L"关闭：正常显示按键", L"Off: Show actual keys"),
        tr(L"低：隐藏按键字符", L"Low: Hide key labels"), tr(L"高：显示模拟按键", L"High: Simulate keys")});
    note(1, tr(L"Cat 在本机运行，无需联网，也不会保存你的输入内容哦～",
               L"Cat works offline on this device and never saves what you type."), 515, ID_PRIVACY_NOTE);

    toggle(2, tr(L"全屏应用上方置顶显示", L"Always On Top"), 135, ID_CHK_TOPMOST);
    toggle(2, tr(L"全屏应用时自动隐藏", L"Auto-Hide in Fullscreen"), 179, ID_CHK_AUTOHIDE_FS);
    toggle(2, tr(L"完全鼠标穿透（按住 Alt 拖动）", L"Full Click-Through (Alt)"), 223, ID_CHK_CLICKTHROUGH);
    toggle(2, tr(L"会议自动戴耳机", L"Meeting Headphones"), 284, ID_CHK_AUTO_HEADPHONES);
    toggle(2, tr(L"会议自动隐藏桌宠", L"Auto-Hide Pet During Meetings"), 328, ID_CHK_MEETING_TUCK);
    toggle(2, tr(L"整点猫头报时", L"Hourly Announcement"), 372, ID_CHK_HOURLY);
    toggle(2, tr(L"祝福语猫头播报", L"Cat Greetings"), 416, ID_CHK_GREETING);
    label(2, tr(L"语言 / Language", L"Language"), 460);
    combo(2, 460, fieldW, ID_LANG_COMBO, {L"简体中文", L"English"});

    settings_ui::rebuildCombosAndSync(app);
    switchSettingsTab(app, app.settingsTab);
    ShowWindow(win, SW_SHOWNORMAL);
    SetForegroundWindow(win);
}

float monitorDpiScale(HMONITOR mon) {
    if (mon) {
        if (HMODULE shcore = LoadLibraryW(L"shcore.dll")) {
            using GetDpiForMonFn = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
            auto fn = (GetDpiForMonFn)(void*)GetProcAddress(shcore, "GetDpiForMonitor");
            UINT dx = 96, dy = 96;
            bool ok = (fn && SUCCEEDED(fn(mon, 0 /* MDT_EFFECTIVE_DPI */, &dx, &dy)) && dy > 0);
            FreeLibrary(shcore);
            if (ok) return (float)dy / 96.0f;
        }
    }
    HDC screen = GetDC(nullptr);
    float s = screen ? (GetDeviceCaps(screen, LOGPIXELSY) / 96.0f) : 1.0f;
    if (screen) ReleaseDC(nullptr, screen);
    return s > 0.0f ? s : 1.0f;
}

void showContextMenu(AppState& app, POINT screenPt) {
    if (app.inContextMenu) return;
    HMENU menu = CreatePopupMenu();
    if (!menu) return;
    bool en = app.settings.isEnglish;
    auto tr = [&](const wchar_t* zh, const wchar_t* eng) -> const wchar_t* { return en ? eng : zh; };

    enum : UINT { statusBonus = 1, statusPayday, statusStats };
    const auto today = sangou::greetings::todayInChina();
    const auto bonus = sangou::greetings::bonusCaption(today, en);
    const auto payday = sangou::greetings::paydayCaption(today, en);
    AppendMenuW(menu, MF_STRING | MF_GRAYED, statusBonus, bonus.c_str());
    AppendMenuW(menu, MF_STRING | MF_GRAYED, statusPayday, payday.c_str());
    std::wstring stats = en
        ? (L"Today " + std::to_wstring(app.input.totalKeystrokesToday)
            + L"  \u00B7  KPM " + std::to_wstring(app.input.currentKPM())
            + L"  \u00B7  Pets " + std::to_wstring(app.physics.totalPetSessions))
        : (L"\u4ECA\u65E5\u51FB\u952E " + std::to_wstring(app.input.totalKeystrokesToday)
            + L"  \u00B7  KPM " + std::to_wstring(app.input.currentKPM())
            + L"  \u00B7  \u6478\u732B " + std::to_wstring(app.physics.totalPetSessions) + L" \u6B21");
    AppendMenuW(menu, MF_STRING | MF_GRAYED, statusStats, stats.c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

    // Essential quick actions
    AppendMenuW(menu, MF_STRING, CMD_TOGGLE_VISIBLE,
        app.isTucked ? tr(L"显示桌宠", L"Show Pet") : tr(L"隐藏桌宠", L"Hide Pet"));

    // Quick Cat Skin switcher
    HMENU coatMenu = CreatePopupMenu();
    bool customActive = app.skins.find(app.settings.customSkin) != nullptr;
    for (int index = 0; index < builtInCoatCount; ++index) {
        const auto& coat = builtInCoatOptions[index];
        const UINT checked = !customActive && static_cast<int>(app.settings.coatTheme) == index ? MF_CHECKED : 0;
        AppendMenuW(coatMenu, MF_STRING | checked, CMD_COAT_BLACK + index, tr(coat.chineseName, coat.englishName));
    }
    size_t listed = std::min<size_t>(app.skins.skins.size(), CMD_SKIN_RANGE);
    if (listed) AppendMenuW(coatMenu, MF_SEPARATOR, 0, nullptr);
    for (size_t i = 0; i < listed; ++i) {
        const SkinSpec& s = app.skins.skins[i];
        AppendMenuW(coatMenu, MF_STRING | (app.settings.customSkin == s.id ? MF_CHECKED : 0),
                    CMD_SKIN_SELECT_BASE + (UINT)i, utf8ToWide(app.skins.displayName(s)).c_str());
    }
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)coatMenu, tr(L"猫咪皮肤", L"Cat Skin"));

    HMENU privacy = CreatePopupMenu();
    const auto checkPrivacy = [&](KeyboardPrivacy mode) { return app.settings.keyboardPrivacy == mode ? MF_CHECKED : 0; };
    AppendMenuW(privacy, MF_STRING | checkPrivacy(KeyboardPrivacy::Off), CMD_PRIVACY_OFF, tr(L"关", L"Off"));
    AppendMenuW(privacy, MF_STRING | checkPrivacy(KeyboardPrivacy::Low), CMD_PRIVACY_LOW, tr(L"低", L"Low"));
    AppendMenuW(privacy, MF_STRING | checkPrivacy(KeyboardPrivacy::High), CMD_PRIVACY_HIGH, tr(L"高", L"High"));
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)privacy, tr(L"防窥模式", L"Privacy Mode"));

    // Unified Settings window
    AppendMenuW(menu, MF_STRING, CMD_OPEN_SETTINGS, tr(L"设置…", L"Settings…"));

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CMD_RESTART, tr(L"重启Cat", L"Restart Cat"));
    AppendMenuW(menu, MF_STRING, CMD_QUIT, tr(L"退出Cat", L"Quit Cat"));

    HWND menuOwner = app.menuOwnerHwnd ? app.menuOwnerHwnd : app.hwnd;
    app.inContextMenu = true;
    const bool petWasTopmost = menuOwner != app.hwnd && app.hwnd &&
        (GetWindowLongPtrW(app.hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
    if (petWasTopmost) {
        SetWindowPos(app.hwnd, HWND_NOTOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
    }
    if (app.menuOwnerHwnd) {
        SetWindowPos(menuOwner, HWND_TOPMOST, screenPt.x, screenPt.y, 1, 1, SWP_NOACTIVATE);
        ShowWindow(menuOwner, SW_SHOWNA);
    }
    HWND fg = GetForegroundWindow();
    DWORD curTid = GetCurrentThreadId();
    DWORD fgTid = (fg && fg != menuOwner) ? GetWindowThreadProcessId(fg, nullptr) : 0;
    bool attached = (fgTid && fgTid != curTid) ? (AttachThreadInput(curTid, fgTid, TRUE) != FALSE) : false;
    AllowSetForegroundWindow(ASFW_ANY);
    BringWindowToTop(menuOwner);
    SetForegroundWindow(menuOwner);
    if (attached) AttachThreadInput(curTid, fgTid, FALSE);
    const HMONITOR monitor = MonitorFromPoint(screenPt, MONITOR_DEFAULTTONEAREST);
    MONITORINFO monitorInfo{};
    monitorInfo.cbSize = sizeof(monitorInfo);
    if (!GetMonitorInfoW(monitor, &monitorInfo)) {
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &monitorInfo.rcWork, 0);
    }
    const RECT work = monitorInfo.rcWork;
    const float dpi = monitorDpiScale(monitor);
    CatPopupMenu style(dpi, settings_ui::isWindowsDarkMode(), en, work.right - work.left);
    style.style(menu, [&](HMENU surface, const MENUITEMINFOW& item) {
        using Icon = CatPopupMenu::Icon;
        if (surface != menu) return Icon::None;
        if (item.hSubMenu == coatMenu) return Icon::Skin;
        if (item.hSubMenu == privacy) return Icon::Privacy;
        switch (item.wID) {
            case statusBonus: return Icon::Bonus;
            case statusPayday: return Icon::Payday;
            case statusStats: return Icon::Stats;
            case CMD_TOGGLE_VISIBLE: return Icon::Visibility;
            case CMD_OPEN_SETTINGS: return Icon::Settings;
            case CMD_RESTART: return Icon::Restart;
            case CMD_QUIT: return Icon::Quit;
            default: return Icon::None;
        }
    });
    UINT flags = TPM_RETURNCMD | TPM_RIGHTBUTTON |
        (GetSystemMetrics(SM_MENUDROPALIGNMENT) ? TPM_RIGHTALIGN : TPM_LEFTALIGN);
    TPMPARAMS placement{};
    placement.cbSize = sizeof(placement);
    TPMPARAMS* exclusion = nullptr;
    RECT pet{};
    if (app.isVisible && !app.hiddenByFullscreen && GetWindowRect(app.hwnd, &pet) &&
        PtInRect(&pet, screenPt)) {
        const LONG gap = std::lround(6 * dpi);
        InflateRect(&pet, gap, gap);
        if (IntersectRect(&placement.rcExclude, &pet, &work)) {
            exclusion = &placement;
            const RECT occupied = placement.rcExclude;
            const int cascadeWidth = style.cascadeWidth();
            const bool fitsLeft = cascadeWidth > 0 && occupied.left - work.left >= cascadeWidth;
            const bool fitsRight = cascadeWidth > 0 && work.right - occupied.right >= cascadeWidth;
            if (fitsLeft || fitsRight) {
                const bool openLeft = fitsLeft && (!fitsRight || screenPt.x - occupied.left < occupied.right - screenPt.x);
                flags &= ~TPM_RIGHTALIGN;
                flags |= openLeft ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
                screenPt.x = openLeft ? occupied.left : occupied.right;
            } else {
                flags |= TPM_VERTICAL;
            }
        }
    }
    const UINT cmd = TrackPopupMenuEx(menu, flags, screenPt.x, screenPt.y, menuOwner, exclusion);
    PostMessageW(menuOwner, WM_NULL, 0, 0);
    if (app.menuOwnerHwnd) {
        ShowWindow(menuOwner, SW_HIDE);
    }
    app.inContextMenu = false;
    DestroyMenu(menu);
    if (petWasTopmost) assertTopmost(app);

    switch (cmd) {
        case CMD_TOGGLE_VISIBLE:
            togglePeek(app);
            break;
        case CMD_PRIVACY_OFF:
        case CMD_PRIVACY_LOW:
        case CMD_PRIVACY_HIGH:
            settings_ui::selectPrivacy(app, cmd == CMD_PRIVACY_OFF ? KeyboardPrivacy::Off
                : cmd == CMD_PRIVACY_LOW ? KeyboardPrivacy::Low : KeyboardPrivacy::High);
            break;
        case CMD_COAT_BLACK:
        case CMD_COAT_SIAMESE:
        case CMD_COAT_SHORTHAIR:
        case CMD_COAT_ORANGE_WHITE: {
            const int index = static_cast<int>(cmd - CMD_COAT_BLACK);
            selectBuiltInCoat(app.settings, index, builtInCoatOptions[index].menuIris);
            app.settings.saveToRegistry();
            refreshSettingsWindow(app);
            break;
        }
        case CMD_RESTART:
            app.restartRequested = true;
            quitApp(app);
            break;
        case CMD_OPEN_SETTINGS:
            showSettingsWindow(app);
            break;
        case CMD_QUIT:
            quitApp(app);
            break;
        default:
            if (cmd >= CMD_SKIN_SELECT_BASE && cmd < CMD_SKIN_SELECT_BASE + CMD_SKIN_RANGE && cmd - CMD_SKIN_SELECT_BASE < app.skins.skins.size()) {
                app.settings.overrideSkinIris = false;
                app.settings.customSkin = app.skins.skins[cmd - CMD_SKIN_SELECT_BASE].id;
                app.settings.saveToRegistry();
            } else if (cmd >= CMD_KB_SELECT_BASE && cmd < CMD_KB_SELECT_BASE + CMD_SKIN_RANGE && cmd - CMD_KB_SELECT_BASE < app.kbLibrary.skins.size()) {
                app.settings.customKeyboard = app.kbLibrary.skins[cmd - CMD_KB_SELECT_BASE].id;
                app.settings.saveToRegistry();
            } else if (cmd >= CMD_KB_DELETE_BASE && cmd < CMD_KB_DELETE_BASE + CMD_SKIN_RANGE && cmd - CMD_KB_DELETE_BASE < app.kbLibrary.skins.size()) {
                confirmDeleteKeyboardSkin(app, app.kbLibrary.skins[cmd - CMD_KB_DELETE_BASE].id);
            }
            break;
    }
    refreshDressingRoom(app);   // keep the 换装间 preview in sync with menu skin switches

}

bool physicsLooksSane(const CatPhysics& p) {
    const float vals[] = {
        p.leftPaw.x.value, p.leftPaw.y.value, p.rightPaw.x.value, p.rightPaw.y.value,
        p.hindFoot.x.value, p.hindFoot.y.value, p.bodyShiftX.value, p.bodyTilt.value,
        p.bodySquash.value, p.headTilt.value, p.headYaw.value, p.headPitch.value,
        p.headOffsetY.value, p.eyeGaze.x.value, p.eyeGaze.y.value, p.pupilScale.value,
        p.huntIntensity.value, p.scruffDrag.value, p.scruffSwing.value, p.scruffSwingY.value, p.scruffTailSwing.value,
        p.douniLeftRaise.value, p.douniRightRaise.value,
        p.douniLeftKeyTarget.x.value, p.douniLeftKeyTarget.y.value,
        p.douniRightKeyTarget.x.value, p.douniRightKeyTarget.y.value,
        p.douniMouseBlend.value, p.douniLoafBlend.value,
        p.kbImpactY.value, p.kbImpactTilt.value,
        p.mouseOffset.x.value, p.mouseOffset.y.value, p.time
    };
    for (float v : vals) {
        if (!std::isfinite(v) || std::fabs(v) > 1.0e6f) return false;
    }
    return true;
}

void tickAndRender(AppState& app) {
    if (!app.isVisible || app.hiddenByFullscreen || !app.hwnd) return;

    double now = nowSeconds();
    app.lastRenderTime = now;
    float dt = (float)(now - app.lastTickTime);
    app.lastTickTime = now;
    if (dt <= 0.0f || dt > 0.2f) dt = 1.0f / 60.0f;

    // Optional menu demo typing burst
    if (app.demoActive && !app.isTucked) {
        static const PhysicalKey demoKeys[] = {
            PhysicalKey::W, PhysicalKey::A, PhysicalKey::S, PhysicalKey::D,
            PhysicalKey::F, PhysicalKey::J, PhysicalKey::O, PhysicalKey::E,
            PhysicalKey::Space, PhysicalKey::LeftShift
        };
        int targetIdx = (int)((now - app.demoStartTime) / 0.13);
        while (app.demoStepIdx <= targetIdx && app.demoStepIdx < 10) {
            app.physics.triggerKeyDown(demoKeys[app.demoStepIdx], app.settings, activeSkin(app).typingStyle == SkinTypingStyle::Douni, &app.input.activeKeys);
            app.demoStepIdx++;
        }
        if (app.demoStepIdx >= 10) app.demoActive = false;
    }

    RECT wr = {};
    GetWindowRect(app.hwnd, &wr);
    int w = std::max(1, (int)(wr.right - wr.left));
    int h = std::max(1, (int)(wr.bottom - wr.top));

    const SkinSpec& curSkin = activeSkin(app);
    bool isClassicBuiltIn = (curSkin.id == "builtin:0" || curSkin.id == "builtin:1" || curSkin.id == "builtin:2" || curSkin.id == "builtin:3");
    Pt peekPointer{};
    if (app.isTucked) {
        POINT cursor = {};
        GetCursorPos(&cursor);
        const Pt viewPoint{ (float)(cursor.x - wr.left) * 130.0f / w, (float)(cursor.y - wr.top) * 139.0f / h };
        peekPointer = CatRenderer::peekCanvasPoint(viewPoint);
    }
    app.physics.step(dt, wr, app.isTucked ? app.quietInput : app.input, app.settings,
                     curSkin.typingStyle == SkinTypingStyle::Douni,
                     curSkin.renderStyle == SkinRenderStyle::Douni,
                     isClassicBuiltIn,
                     curSkin.renderStyle == SkinRenderStyle::Beagle, app.isTucked, app.isTucked ? &peekPointer : nullptr);
    if (!physicsLooksSane(app.physics)) {
        // A single non-finite value would otherwise make every later frame draw nothing (the cat
        // "vanishes" until restart). Rebuild the pose but keep the session statistics.
        int pets = app.physics.totalPetSessions;
        app.physics = CatPhysics();
        app.physics.totalPetSessions = pets;
    }

    // Smart Click-Through + Petting Detection
    if (app.isDragging) {
        POINT cur = {};
        GetCursorPos(&cur);
        float t = std::clamp(app.physics.scruffDrag.value, 0.0f, 1.0f);
        float ease = t * t * (3.0f - 2.0f * t);
        int nx = app.dragStartWinOrigin.x + (cur.x - app.dragStartCursor.x) + (int)std::lround(app.dragScruffDeltaX * ease);
        int ny = app.dragStartWinOrigin.y + (cur.y - app.dragStartCursor.y) + (int)std::lround(app.dragScruffDeltaY * ease);
        if (nx != wr.left || ny != wr.top) {
            SetWindowPos(app.hwnd, nullptr, nx, ny, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            GetWindowRect(app.hwnd, &wr);
        }
    }
    if (!app.isDragging && !app.peekDragging && app.activeResizeCorner < 0 && !app.isRotating) {
        POINT cur = {};
        GetCursorPos(&cur);
        if (PtInRect(&wr, cur)) {
            Pt rawCp = {
                (float)(cur.x - wr.left) / (float)w * CatPhysics::CanvasWidth,
                (float)(cur.y - wr.top)  / (float)h * CatPhysics::CanvasHeight
            };
            if (app.settings.isEditMode) {
                setClickThrough(app.hwnd, false);
                app.hasLastHover = false;
            } else {
                const Pt viewPoint{ (float)(cur.x - wr.left) * 130.0f / w, (float)(cur.y - wr.top) * 139.0f / h };
                Pt cp = app.isTucked ? CatRenderer::peekCanvasPoint(viewPoint)
                    : CatRenderer::canvasPointToCatSpace(rawCp, app.settings.flipHorizontal, app.settings.rotationDeg);
                CatHitZone zone = app.isTucked ? CatRenderer::peekHitTest(viewPoint, app.physics, curSkin)
                    : CatRenderer::hitTest(cp, app.physics, curSkin);
                app.physics.updateTailHover(app.isTucked ? nullptr : &cp);
                if (zone == CatHitZone::Head) {
                    bool skipPetForHunt = ((curSkin.renderStyle == SkinRenderStyle::Douni || curSkin.renderStyle == SkinRenderStyle::Beagle) && app.physics.huntIntensity.value > 0.20f);
                    if (!skipPetForHunt && app.hasLastHover) {
                        float d = std::hypot(cp.x - app.lastHoverCanvas.x, cp.y - app.lastHoverCanvas.y);
                        if (d > 1.2f && d < 80.0f) {
                            app.physics.registerPetStroke(cp, d, true, app.settings);
                            if (app.physics.totalPetSessions != app.lastSavedPetSessions) {
                                app.lastSavedPetSessions = app.physics.totalPetSessions;
                                CatSettings::saveStatsToRegistry(app.statsDay, app.input.totalKeystrokesToday, app.physics.totalPetSessions);
                            }
                        }
                    }
                    app.lastHoverCanvas = cp;
                    app.hasLastHover = true;
                } else {
                    app.hasLastHover = false;
                }
                // Holding Alt temporarily unlocks click-through so user can ALWAYS right-click or drag the cat!
                // In Green Screen mode (non-layered window), keep WS_EX_TRANSPARENT off unless fullClickThrough is active,
                // so window capture tools never skip or misread the solid green-screen window.
                bool altHeld = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
                bool holdClickable = app.rButtonDown || app.pendingMenuAfterAlt;
                bool clickThrough = !holdClickable && ((app.settings.fullClickThrough && !altHeld)
                                  || zone == CatHitZone::None);
                setClickThrough(app.hwnd, clickThrough);
            }
        } else {
            app.hasLastHover = false;
            app.physics.updateTailHover(nullptr);
            bool altHeld = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
            bool holdClickable = app.rButtonDown || app.pendingMenuAfterAlt;
            bool clickThrough = !holdClickable && true;
            setClickThrough(app.hwnd, clickThrough);
        }
    }

    if (app.pendingMenuAfterAlt) {
        if ((GetAsyncKeyState(VK_MENU) & 0x8000) == 0) {
            if (app.pendingMenuAltUpTime <= 0.0) {
                app.pendingMenuAltUpTime = now;
            }
            if (now - app.pendingMenuAltUpTime >= 0.05) {
                app.pendingMenuAfterAlt = false;
                app.pendingMenuAltUpTime = 0.0;
                POINT pt = app.pendingMenuPt;
                showContextMenu(app, pt);
            }
        } else {
            app.pendingMenuAltUpTime = 0.0;
        }
    }

    if (settings_ui::updateGreeting(app, now)) app.forceRedraw = true;
    RenderedPoseSnapshot curPose;
    curPose.w = w;
    curPose.h = h;
    curPose.skinId = curSkin.id;
    curPose.kbSkinId = activeKeyboardSkin(app).id;
    curPose.coatTheme = (int)app.settings.coatTheme;
    curPose.eyeTheme = (int)app.settings.eyeTheme;
    curPose.tabletMode = app.settings.tabletMode;
    curPose.flipHorizontal = app.settings.flipHorizontal;
    curPose.rotationDeg10 = (int)std::lround(app.settings.rotationDeg * 10.0f);
    curPose.isEditMode = app.settings.isEditMode;
    curPose.showKeyOverlay = app.settings.showKeyBadges;
    curPose.hasFloatingBadges = !app.isTucked && !app.physics.floatingKeycaps.empty();
    curPose.isEnglish = app.settings.isEnglish;
    curPose.isMusicPlaying = app.physics.isMusicPlaying;
    curPose.foregroundBlocksKeys = app.foregroundBlocksKeys;
    curPose.leftMouseDown = app.input.leftMouseDown;
    curPose.rightMouseDown = app.input.rightMouseDown;
    curPose.activeKeyCount = app.input.activeKeys.size();
    uint64_t kh = 14695981039346656037ULL;
    for (PhysicalKey k : app.input.activeKeys) {
        kh ^= (uint64_t)k;
        kh *= 1099511628211ULL;
    }
    curPose.activeKeyHash = kh;
    curPose.totalKeystrokesToday = app.input.totalKeystrokesToday;
    curPose.totalPetSessions = app.physics.totalPetSessions;
    curPose.headX10 = (int)std::lround(app.physics.bodyShiftX.value * 10.0f + app.physics.headYaw.value * 20.0f);
    curPose.headY10 = (int)std::lround(app.physics.headOffsetY.value * 10.0f + app.physics.headPitch.value * 20.0f);
    curPose.leftPawY10 = (int)std::lround(app.physics.leftPaw.y.value * 10.0f);
    curPose.rightPawY10 = (int)std::lround(app.physics.rightPaw.y.value * 10.0f);
    curPose.thirdPawY10 = (int)std::lround(app.physics.hindFoot.y.value * 10.0f);
    curPose.breath100 = (int)std::lround(app.physics.breathingOffset() * 100.0f);
    curPose.blink100 = (int)std::lround(app.physics.blinkProgress() * 100.0f);
    curPose.sleep100 = (int)std::lround(app.physics.sleepiness * 100.0f);
    curPose.tail10 = (int)std::lround(app.physics.tailTip.x.value * 10.0f + app.physics.tailPhase * 10.0f);
    curPose.purr100 = (int)std::lround(app.physics.petHeadIntensity * 100.0f);
    curPose.happy100 = (int)std::lround(app.physics.petBodyIntensity * 100.0f);
    curPose.sparkleCount = (int)app.physics.sparkles.size();
    curPose.music100 = (int)std::lround(app.physics.musicIntensity * 100.0f);
    curPose.musicPhase20 = (app.physics.musicIntensity > 0.01f) ? (int)std::lround(app.physics.musicPhase * 20.0f) : 0;
    curPose.marquee20 = app.settings.keyboardMarquee ? (int)std::lround(app.physics.marqueePhase * 20.0f) : 0;
    if (app.settings.keyboardMarquee) curPose.marqueeMode = app.physics.effectiveMarqueeMode;

    if (!app.forceRedraw && !curPose.hasFloatingBadges && curPose == app.lastRenderedPose) {
        return;
    }
    app.lastRenderedPose = curPose;
    app.forceRedraw = false;

    // Render 32-bit Premultiplied ARGB frame directly into DIB and present via UpdateLayeredWindow
    app.ensureBuffer(w, h);
    if (!app.memDC || !app.dibBits) return;

    Gdiplus::Bitmap bmp(w, h, w * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(app.dibBits));
    Gdiplus::Graphics g(&bmp);
    g.Clear(Gdiplus::Color(0, 0, 0, 0));
    if (app.isTucked) {
        g.ScaleTransform((float)w / 130.0f, (float)h / 139.0f);
        CatRenderer::drawPeek(g, app.physics, app.settings, curSkin, activeKeyboardSkin(app));
    } else {
        g.ScaleTransform((float)w / CatPhysics::CanvasWidth, (float)h / CatPhysics::CanvasHeight);
        CatRenderer::draw(g, app.physics, app.settings, curSkin, activeKeyboardSkin(app));
        settings_ui::drawGreeting(g, app, now);
    }

    POINT ptDst = { wr.left, wr.top };
    SIZE szWnd = { w, h };
    POINT ptSrc = { 0, 0 };
    BLENDFUNCTION blend = {};
    blend.BlendOp = AC_SRC_OVER;
    blend.SourceConstantAlpha = 255;
    blend.AlphaFormat = AC_SRC_ALPHA;
    HDC screenDC = GetDC(nullptr);
    const BOOL presented = UpdateLayeredWindow(app.hwnd, screenDC, &ptDst, &szWnd, app.memDC, &ptSrc, 0, &blend, ULW_ALPHA);
    ReleaseDC(nullptr, screenDC);
    if (presented) {
        app.ulwFailures = 0;
        if (app.startupNotifyPid) {
            signalCatReady(app.startupNotifyPid);
            app.startupNotifyPid = 0;
        }
    } else if (++app.ulwFailures > 30) {
        app.ulwFailures = 0;
        app.destroyBuffer();
    }
}

double desiredFrameInterval(const AppState& app, double now) {
    if (!app.isVisible || app.hiddenByFullscreen) return 0.25; // 4 Hz when hidden
    if (app.isTucked) return (app.peekDragging || app.physics.petHeadIntensity > 0.05f) ? FRAME_INTERVAL : 1.0 / 15.0;
    bool active = !app.greeting.empty() || !app.input.activeKeys.empty() ||
                  app.input.leftMouseDown || app.input.rightMouseDown || app.input.otherMouseDown ||
                  app.demoActive || app.isDragging || app.activeResizeCorner >= 0 ||
                  app.isRotating || app.pendingMenuAfterAlt ||
                  (now - app.input.lastKeyActivityTime < 1.5) ||
                  (now - app.input.lastMouseMoveTime < 1.5) ||
                  (now - app.input.lastMouseClickTime < 1.5) ||
                  app.physics.petHeadIntensity > 0.05f ||
                  app.physics.petBodyIntensity > 0.05f;
    if (active) return FRAME_INTERVAL; // 60 Hz when active
    if (app.physics.musicIntensity > 0.01f || app.physics.isMusicPlaying) return 0.05; // 20 Hz for smooth headphones & rhythm
    if (app.physics.sleepiness > 0.5f) return 0.10; // 10 Hz when sleeping
    return 0.05; // 20 Hz when idle awake
}

/// Renders at most once per desiredFrameInterval; called from both the main loop and WM_TIMER (the latter
/// keeps the cat alive while a menu / message box runs its own modal loop).
void renderIfDue(AppState& app) {
    if (app.hostProcess && WaitForSingleObject(app.hostProcess, 0) != WAIT_TIMEOUT) {
        quitApp(app);
        return;
    }
    double now = nowSeconds();
    if (now < app.nextFrameTime) return;
    double interval = desiredFrameInterval(app, now);
    app.nextFrameTime = (now - app.nextFrameTime < interval) ? app.nextFrameTime + interval
                                                             : now + interval;
    tickAndRender(app);
}

LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    AppState* app = g_app;
    switch (msg) {
        case WM_MEASUREITEM:
            if (CatPopupMenu::measure(reinterpret_cast<MEASUREITEMSTRUCT*>(lParam))) return TRUE;
            break;

        case WM_DRAWITEM:
            if (CatPopupMenu::draw(reinterpret_cast<const DRAWITEMSTRUCT*>(lParam))) return TRUE;
            break;

        case WM_INPUT:
            if (app) {
                app->input.handleRawInput(lParam);
                if (!app->isTucked) app->nextFrameTime = std::min(app->nextFrameTime, nowSeconds());
            }
            if (GET_RAWINPUT_CODE_WPARAM(wParam) == RIM_INPUT) return DefWindowProcW(hwnd, msg, wParam, lParam);
            return 0;

        case WM_TIMER:
            if (wParam == TIMER_RENDER && app) renderIfDue(*app);
            return 0;

        case WM_WTSSESSION_CHANGE:
            if (app && hwnd == app->hwnd) {
                switch (wParam) {
                    case WTS_SESSION_LOCK:
                    case WTS_CONSOLE_DISCONNECT:
                    case WTS_REMOTE_DISCONNECT:
                        // Win+L: the key-ups for Win and L go to the secure desktop, never to us.
                        app->input.resetAllState();
                        break;
                    case WTS_SESSION_UNLOCK:
                    case WTS_SESSION_LOGON:
                    case WTS_CONSOLE_CONNECT:
                    case WTS_REMOTE_CONNECT:
                        recoverAfterSystemEvent(*app);
                        break;
                    default:
                        break;
                }
            }
            return 0;

        case WM_POWERBROADCAST:
            if (app && hwnd == app->hwnd &&
                (wParam == PBT_APMRESUMEAUTOMATIC || wParam == PBT_APMRESUMESUSPEND)) {
                app->meetingVisibility.resume(nowSeconds());
                recoverAfterSystemEvent(*app);
            }
            return TRUE;

        case WM_DISPLAYCHANGE:
            // Fullscreen games often switch resolution; the cat could end up off-screen or with a
            // stale surface. Re-place it (without touching the saved position) and rebuild the buffer.
            if (app && hwnd == app->hwnd) recoverAfterSystemEvent(*app);
            return 0;

        case WM_REQUEST_QUIT:
            if (app) quitApp(*app);
            return 0;

        case WM_SETCURSOR:
            if (LOWORD(lParam) == HTCLIENT) {
                if (app && hwnd == app->hwnd && app->settings.isEditMode) {
                    RECT wr = {};
                    GetWindowRect(hwnd, &wr);
                    int w = std::max(1, (int)(wr.right - wr.left));
                    int h = std::max(1, (int)(wr.bottom - wr.top));
                    POINT cur = {};
                    GetCursorPos(&cur);
                    Pt rawCp = {
                        (float)(cur.x - wr.left) / (float)w * CatPhysics::CanvasWidth,
                        (float)(cur.y - wr.top)  / (float)h * CatPhysics::CanvasHeight
                    };
                    int hit = CatRenderer::hitTestEditOverlay(rawCp);
                    if (hit == 0 || hit == 3) { SetCursor(LoadCursorW(nullptr, IDC_SIZENWSE)); return TRUE; }
                    if (hit == 1 || hit == 2) { SetCursor(LoadCursorW(nullptr, IDC_SIZENESW)); return TRUE; }
                    if (hit == 20) { SetCursor(LoadCursorW(nullptr, IDC_HAND)); return TRUE; }
                    if (hit == 12) { SetCursor(LoadCursorW(nullptr, IDC_SIZEALL)); return TRUE; }
                    SetCursor(LoadCursorW(nullptr, IDC_ARROW));
                    return TRUE;
                }
                SetCursor(LoadCursorW(nullptr, IDC_HAND));
                return TRUE;
            }
            break;

        case WM_LBUTTONDBLCLK:
            if (app && hwnd == app->hwnd) {
                if (app->isTucked) return 0;
                if (app->settings.isEditMode) {
                    RECT wr = {};
                    GetWindowRect(hwnd, &wr);
                    int w = std::max(1, (int)(wr.right - wr.left));
                    int h = std::max(1, (int)(wr.bottom - wr.top));
                    POINT cur = {};
                    GetCursorPos(&cur);
                    Pt rawCp = {
                        (float)(cur.x - wr.left) / (float)w * CatPhysics::CanvasWidth,
                        (float)(cur.y - wr.top)  / (float)h * CatPhysics::CanvasHeight
                    };
                    if (CatRenderer::hitTestEditOverlay(rawCp) == 20) {
                        app->settings.rotationDeg = 0.0f;
                        app->settings.saveToRegistry();
                        refreshSettingsWindow(*app);
                        return 0;
                    }
                }
                app->settings.isEditMode = !app->settings.isEditMode;
            }
            return 0;

        case WM_LBUTTONDOWN: {
            bool altHeld = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
            if (app && hwnd == app->hwnd && (app->settings.isEditMode || !app->settings.fullClickThrough || altHeld)) {
                RECT wr = {};
                GetWindowRect(hwnd, &wr);
                int w = std::max(1, (int)(wr.right - wr.left));
                int h = std::max(1, (int)(wr.bottom - wr.top));
                POINT cur = {};
                GetCursorPos(&cur);
                if (app->isTucked) {
                    app->peekDragging = true;
                    app->peekDragOffsetY = cur.y - wr.top;
                    SetCapture(hwnd);
                    return 0;
                }
                if (app->settings.isEditMode) {
                    Pt rawCp = {
                        (float)(cur.x - wr.left) / (float)w * CatPhysics::CanvasWidth,
                        (float)(cur.y - wr.top)  / (float)h * CatPhysics::CanvasHeight
                    };
                    int hit = CatRenderer::hitTestEditOverlay(rawCp);
                    if (hit == 20) {
                        app->isRotating = true;
                        app->rotateMoved = false;
                        float cx = (float)wr.left + (float)w * 0.5f;
                        float cy = (float)wr.top + (float)h * 0.5f;
                        app->rotateStartAngle = std::atan2((float)cur.y - cy, (float)cur.x - cx);
                        app->rotateStartDeg = app->settings.rotationDeg;
                        SetCapture(hwnd);
                        return 0;
                    }
                    if (hit >= 0 && hit <= 3) {
                        app->activeResizeCorner = hit;
                        // Windows screen Y is top-down: anchor opposite corner
                        if (hit == 0) app->resizeAnchorScreenPt = { wr.right, wr.bottom };
                        else if (hit == 1) app->resizeAnchorScreenPt = { wr.left, wr.bottom };
                        else if (hit == 2) app->resizeAnchorScreenPt = { wr.right, wr.top };
                        else app->resizeAnchorScreenPt = { wr.left, wr.top };
                        SetCapture(hwnd);
                        return 0;
                    }
                    if (hit < 0) {
                        app->settings.isEditMode = false;
                        return 0;
                    }
                }
                app->isDragging = true;
                app->dragMouseButton = 1;
                app->dragStartCursor = cur;
                app->lastDragCursor = cur;
                app->dragStartWinOrigin = { wr.left, wr.top };
                if (app->settings.enableDragAnimation) {
                    Pt pinch = CatRenderer::scruffPinchCanvasPoint(activeSkin(*app), app->settings.flipHorizontal, app->settings.rotationDeg);
                    float sc = (float)std::max(1L, wr.right - wr.left) / CatPhysics::CanvasWidth;
                    app->dragScruffDeltaX = (float)cur.x - pinch.x * sc - (float)wr.left;
                    app->dragScruffDeltaY = (float)cur.y - pinch.y * sc - (float)wr.top;
                } else {
                    app->dragScruffDeltaX = 0.0f;
                    app->dragScruffDeltaY = 0.0f;
                }
                app->physics.setDragging(app->settings.enableDragAnimation, 0.0f);
                SetCapture(hwnd);
            }
            return 0;
        }

        case WM_MOUSEMOVE:
            if (app && app->peekDragging && hwnd == app->hwnd) {
                POINT cur = {};
                GetCursorPos(&cur);
                const int top = cur.y - app->peekDragOffsetY;
                positionPeek(*app, &top);
                return 0;
            }
            if (app && app->isRotating) {
                RECT wr = {};
                GetWindowRect(hwnd, &wr);
                int w = std::max(1, (int)(wr.right - wr.left));
                int h = std::max(1, (int)(wr.bottom - wr.top));
                POINT cur = {};
                GetCursorPos(&cur);
                float cx = (float)wr.left + (float)w * 0.5f;
                float cy = (float)wr.top + (float)h * 0.5f;
                float angle = std::atan2((float)cur.y - cy, (float)cur.x - cx);
                float deltaDeg = (angle - app->rotateStartAngle) * (180.0f / 3.14159265f);
                while (deltaDeg > 180.0f) deltaDeg -= 360.0f;
                while (deltaDeg < -180.0f) deltaDeg += 360.0f;
                if (std::fabs(deltaDeg) > 1.5f) app->rotateMoved = true;
                if (app->rotateMoved) {
                    float deg = app->rotateStartDeg + deltaDeg;
                    while (deg > 180.0f) deg -= 360.0f;
                    while (deg <= -180.0f) deg += 360.0f;
                    // Soft-snap to cardinal angles within +/-5 deg
                    const float snaps[5] = { 0.0f, 90.0f, -90.0f, 180.0f, -180.0f };
                    for (float s : snaps) {
                        if (std::fabs(deg - s) <= 5.0f) { deg = (s == -180.0f ? 180.0f : s); break; }
                    }
                    app->settings.rotationDeg = deg;
                }
                return 0;
            }
            if (app && app->activeResizeCorner >= 0) {
                POINT cur = {};
                GetCursorPos(&cur);
                float dx = std::fabs((float)(cur.x - app->resizeAnchorScreenPt.x));
                float dy = std::fabs((float)(cur.y - app->resizeAnchorScreenPt.y));
                float newScale = std::clamp(std::max(dx / CatPhysics::CanvasWidth, dy / CatPhysics::CanvasHeight), 0.45f, 2.50f);
                int nw = (int)std::round(CatPhysics::CanvasWidth * newScale);
                int nh = (int)std::round(CatPhysics::CanvasHeight * newScale);
                int nx = (app->activeResizeCorner == 0 || app->activeResizeCorner == 2)
                    ? (app->resizeAnchorScreenPt.x - nw) : app->resizeAnchorScreenPt.x;
                int ny = (app->activeResizeCorner == 0 || app->activeResizeCorner == 1)
                    ? (app->resizeAnchorScreenPt.y - nh) : app->resizeAnchorScreenPt.y;
                app->settings.scale = newScale;
                SetWindowPos(hwnd, nullptr, nx, ny, nw, nh, SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            // When Windows mouse buttons are swapped (SM_SWAPBUTTON), also allow dragging via the
            // secondary button (physical left) once moved past the drag threshold, while preserving
            // normal click-to-open-menu when released without dragging.
            if (app && hwnd == app->hwnd && app->rButtonDown && !app->isTucked && !app->isDragging && GetSystemMetrics(SM_SWAPBUTTON) != 0) {
                POINT cur = {};
                GetCursorPos(&cur);
                int threshX = std::max(5, GetSystemMetrics(SM_CXDRAG));
                int threshY = std::max(5, GetSystemMetrics(SM_CYDRAG));
                if (std::abs(cur.x - app->rButtonDownCursor.x) >= threshX ||
                    std::abs(cur.y - app->rButtonDownCursor.y) >= threshY) {
                    RECT wr = {};
                    GetWindowRect(hwnd, &wr);
                    app->rButtonDown = false;
                    app->isDragging = true;
                    app->dragMouseButton = 2;
                    app->dragStartCursor = app->rButtonDownCursor;
                    app->lastDragCursor = cur;
                    app->dragStartWinOrigin = { wr.left, wr.top };
                    if (app->settings.enableDragAnimation) {
                        Pt pinch = CatRenderer::scruffPinchCanvasPoint(activeSkin(*app), app->settings.flipHorizontal, app->settings.rotationDeg);
                        float sc = (float)std::max(1L, wr.right - wr.left) / CatPhysics::CanvasWidth;
                        app->dragScruffDeltaX = (float)app->rButtonDownCursor.x - pinch.x * sc - (float)wr.left;
                        app->dragScruffDeltaY = (float)app->rButtonDownCursor.y - pinch.y * sc - (float)wr.top;
                    } else {
                        app->dragScruffDeltaX = 0.0f;
                        app->dragScruffDeltaY = 0.0f;
                    }
                    app->physics.setDragging(app->settings.enableDragAnimation, 0.0f);
                }
            }
            if (app && app->isDragging) {
                bool activeBtnDown = (app->dragMouseButton == 2)
                    ? ((wParam & MK_RBUTTON) != 0)
                    : ((wParam & MK_LBUTTON) != 0);
                if (!activeBtnDown) {
                    app->isDragging = false;
                    app->dragMouseButton = 0;
                    app->dragScruffDeltaX = 0.0f;
                    app->dragScruffDeltaY = 0.0f;
                    app->physics.setDragging(false);
                    if (GetCapture() == hwnd) ReleaseCapture();
                    RECT wr = {};
                    GetWindowRect(hwnd, &wr);
                    app->settings.posX = wr.left;
                    app->settings.posY = wr.top;
                    app->settings.saveToRegistry();
                    refreshSettingsWindow(*app);
                    return 0;
                }
                POINT cur = {};
                GetCursorPos(&cur);
                float t = std::clamp(app->physics.scruffDrag.value, 0.0f, 1.0f);
                float ease = t * t * (3.0f - 2.0f * t);
                int nx = app->dragStartWinOrigin.x + (cur.x - app->dragStartCursor.x) + (int)std::lround(app->dragScruffDeltaX * ease);
                int ny = app->dragStartWinOrigin.y + (cur.y - app->dragStartCursor.y) + (int)std::lround(app->dragScruffDeltaY * ease);
                float stepDx = (float)(cur.x - app->lastDragCursor.x);
                float stepDy = (float)(cur.y - app->lastDragCursor.y);
                app->lastDragCursor = cur;
                float rad = -app->settings.rotationDeg * (3.14159265f / 180.0f);
                float c = std::cos(rad), s = std::sin(rad);
                float localDx = stepDx * c - stepDy * s;
                float localDy = stepDx * s + stepDy * c;
                app->physics.setDragging(app->settings.enableDragAnimation, app->settings.flipHorizontal ? -localDx : localDx, localDy);
                SetWindowPos(hwnd, nullptr, nx, ny, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            }
            return 0;

        case WM_LBUTTONUP:
            if (app && app->peekDragging && hwnd == app->hwnd) {
                app->peekDragging = false;
                if (GetCapture() == hwnd) ReleaseCapture();
                return 0;
            }
            if (app && app->isRotating) {
                app->isRotating = false;
                ReleaseCapture();
                if (!app->rotateMoved) {
                    app->settings.flipHorizontal = !app->settings.flipHorizontal;
                }
                app->settings.saveToRegistry();
                refreshSettingsWindow(*app);
                return 0;
            }
            if (app && app->activeResizeCorner >= 0) {
                app->activeResizeCorner = -1;
                ReleaseCapture();
                RECT wr = {};
                GetWindowRect(hwnd, &wr);
                app->settings.posX = wr.left;
                app->settings.posY = wr.top;
                app->settings.saveToRegistry();
                refreshSettingsWindow(*app);
                return 0;
            }
            if (app && app->isDragging && app->dragMouseButton != 2) {
                app->isDragging = false;
                app->dragMouseButton = 0;
                app->physics.setDragging(false);
                if (GetCapture() == hwnd) ReleaseCapture();
                RECT wr = {};
                GetWindowRect(hwnd, &wr);
                app->settings.posX = wr.left;
                app->settings.posY = wr.top;
                app->settings.saveToRegistry();
                refreshSettingsWindow(*app);
            }
            return 0;

        case WM_MOUSEWHEEL:
            if (app && hwnd == app->hwnd) {
                bool altHeld = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
                if (!app->settings.fullClickThrough || altHeld) {
                    short wheelDelta = GET_WHEEL_DELTA_WPARAM(wParam);
                    if (wheelDelta != 0) {
                        float steps = (float)wheelDelta / (float)WHEEL_DELTA;
                        float stepFactor = ((GET_KEYSTATE_WPARAM(wParam) & MK_CONTROL) != 0) ? 0.08f : 0.06f;
                        float factor = 1.0f + std::clamp(steps * stepFactor, -0.25f, 0.25f);
                        app->settings.scale = std::clamp(app->settings.scale * factor, 0.45f, 2.50f);
                        applyWindowScaleAndPosition(*app, true, true);
                        refreshSettingsWindow(*app);
                    }
                }
                return 0;
            }
            break;

        case WM_RBUTTONDOWN:
            if (app && hwnd == app->hwnd) {
                bool altHeld = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
                if (!app->settings.fullClickThrough || altHeld) {
                    app->rButtonDown = true;
                    GetCursorPos(&app->rButtonDownCursor);
                    SetCapture(hwnd);
                }
            }
            return 0;

        case WM_RBUTTONUP:
            if (app && hwnd == app->hwnd) {
                if (app->isDragging && app->dragMouseButton == 2) {
                    app->isDragging = false;
                    app->dragMouseButton = 0;
                    app->physics.setDragging(false);
                    if (GetCapture() == hwnd) ReleaseCapture();
                    RECT wr = {};
                    GetWindowRect(hwnd, &wr);
                    app->settings.posX = wr.left;
                    app->settings.posY = wr.top;
                    app->settings.saveToRegistry();
                    refreshSettingsWindow(*app);
                    return 0;
                }
                if (app->rButtonDown) {
                    app->rButtonDown = false;
                    if (GetCapture() == hwnd) ReleaseCapture();
                    POINT pt = {};
                    GetCursorPos(&pt);
                    if ((GetAsyncKeyState(VK_MENU) & 0x8000) != 0) {
                        // Defer opening the popup menu until shortly after Alt is released so Windows'
                        // WM_SYSKEYUP/SC_KEYMENU finishes cleanly before TrackPopupMenu enters its modal loop.
                        app->pendingMenuAfterAlt = true;
                        app->pendingMenuAltUpTime = 0.0;
                        app->pendingMenuPt = pt;
                    } else {
                        showContextMenu(*app, pt);
                    }
                }
            }
            return 0;

        case WM_SYSCOMMAND:
            if ((wParam & 0xFFF0) == SC_KEYMENU) return 0;
            break;

        case WM_CANCELMODE:
        case WM_CAPTURECHANGED:
            if (app && hwnd == app->hwnd) {
                app->peekDragging = false;
                app->rButtonDown = false;
                app->dragMouseButton = 0;
                if (app->isDragging) {
                    app->isDragging = false;
                    app->physics.setDragging(false);
                }
            }
            return 0;

        case WM_TRAYICON:
            if (app && lParam == WM_LBUTTONDBLCLK) {
                if (!app->isVisible || app->hiddenByFullscreen) {
                    setPetVisible(*app, true);
                }
            } else if (app && (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP || lParam == WM_CONTEXTMENU)) {
                POINT pt = {};
                GetCursorPos(&pt);
                showContextMenu(*app, pt);
            }
            return 0;

        case WM_HOTKEY:
            if (app && app->peekHotkeyId && wParam == static_cast<WPARAM>(app->peekHotkeyId)) {
                if ((LOWORD(lParam) & (MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_WIN)) != app->peekHotkeyModifiers
                    || HIWORD(lParam) != app->peekHotkeyKey) return 0;
                if (app->recordingPeekHotkey) settings_ui::cancelPeekShortcutRecording(*app);
                else togglePeek(*app);
                return 0;
            }
            if (app && wParam == HOTKEY_CLICKTHROUGH_ID) {
                if (app->recordingPeekHotkey) {
                    app->recordingPeekHotkey = false;
                    settings_ui::syncPeekShortcutControls(*app, app->settings.isEnglish
                        ? L"That combination is already used for click-through."
                        : L"该组合已用于鼠标穿透，请换一个。");
                    return 0;
                }
                app->settings.fullClickThrough = !app->settings.fullClickThrough;
                app->settings.saveToRegistry();
                if (app->settings.fullClickThrough) {
                    showTrayBalloon(*app,
                        L"Cat-CXMT \u5DF2\u5F00\u542F\u5B8C\u5168\u9F20\u6807\u7A7F\u900F",
                        L"\u518D\u6B21\u6309 Ctrl+Alt+Shift+P \u6216\u6309\u4F4F Alt \u53F3\u952E\u5C0F\u732B\u5373\u53EF\u53D6\u6D88");
                } else {
                    showTrayBalloon(*app,
                        L"Cat-CXMT \u5DF2\u53D6\u6D88\u5B8C\u5168\u9F20\u6807\u7A7F\u900F",
                        L"\u73B0\u5728\u53EF\u4EE5\u6B63\u5E38\u62D6\u52A8\u3001\u6478\u5934\u548C\u53F3\u952E\u6253\u5F00\u83DC\u5355\u4E86");
                }
            }
            return 0;

        case WM_WAKE_EXISTING:
            if (app && app->hwnd && hwnd == app->menuOwnerHwnd) {
                if (app->isTucked) togglePeek(*app);
                if (!app->isVisible || app->hiddenByFullscreen) setPetVisible(*app, true);
                settings_ui::showOpeningGreeting(*app);
                return 1;
            }
            return 0;

        case WM_ERASEBKGND:
            if (app && hwnd == app->hwnd) return 1;
            break;

        case WM_PAINT:
            if (app && hwnd == app->hwnd) {
                PAINTSTRUCT ps = {};
                HDC hdc = BeginPaint(hwnd, &ps);
                if (app->memDC && app->bufW > 0 && app->bufH > 0) {
                    BitBlt(hdc, 0, 0, app->bufW, app->bufH, app->memDC, 0, 0, SRCCOPY);
                }
                EndPaint(hwnd, &ps);
                return 0;
            }
            break;

        case WM_PRINT:
        case WM_PRINTCLIENT:
            if (app && hwnd == app->hwnd) {
                HDC hdc = (HDC)wParam;
                if (hdc && app->memDC && app->bufW > 0 && app->bufH > 0) {
                    BitBlt(hdc, 0, 0, app->bufW, app->bufH, app->memDC, 0, 0, SRCCOPY);
                }
                return 0;
            }
            break;

        case WM_DROPFILES:
            // A .kurocat dropped onto the cat is imported and worn right away.
            if (app) importDroppedFiles(*app, (HDROP)wParam);
            else DragFinish((HDROP)wParam);
            return 0;

        case WM_CLOSE:
            if (app && hwnd == app->menuOwnerHwnd) return 0;
            break;

        case WM_DESTROY:
            if (hwnd == (app ? app->hwnd : nullptr)) {
                KillTimer(hwnd, TIMER_RENDER);
                if (app) {
                    if (app->sessionNotifyRegistered) {
                        WTSUnRegisterSessionNotification(hwnd);
                        app->sessionNotifyRegistered = false;
                    }
                    if (app->foregroundHook) {
                        UnhookWinEvent(app->foregroundHook);
                        app->foregroundHook = nullptr;
                    }
                    // Delete tray icon while menuOwnerHwnd (nid.hWnd) is still a valid window!
                    Shell_NotifyIconW(NIM_DELETE, &app->nid);
                    app->nid.hWnd = nullptr;
                    if (app->trayIcon) { DestroyIcon(app->trayIcon); app->trayIcon = nullptr; }
                    if (app->menuOwnerHwnd) {
                        UnregisterHotKey(app->menuOwnerHwnd, HOTKEY_CLICKTHROUGH_ID);
                        if (app->peekHotkeyId) UnregisterHotKey(app->menuOwnerHwnd, app->peekHotkeyId);
                        DestroyWindow(app->menuOwnerHwnd);
                        app->menuOwnerHwnd = nullptr;
                    }
                    if (app->dressingRoom) DestroyWindow(app->dressingRoom);
                    app->destroyBuffer();
                }
                PostQuitMessage(0);
            }
            return 0;
    }
    if (g_msgTaskbarCreated != 0 && msg == g_msgTaskbarCreated && app && hwnd == app->menuOwnerHwnd) {
        registerTrayIcon(*app);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void CALLBACK onForegroundChanged(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD) {
    // A game just came to the front: many make themselves topmost right after showing, so
    // re-assert our own topmost state shortly afterwards instead of staying buried ("vanished").
    if (g_app && !g_app->inContextMenu) g_app->pendingTopmostTime = nowSeconds() + 0.4;
}

/// Asks the already-running KuroCat to exit and waits for it. Builds <= 1.3.2 do not know
/// WM_REQUEST_QUIT, but they shut down cleanly when their overlay window receives WM_CLOSE.
} // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int) {
    { // skins carrying a newer minAppVersion are refused with an upgrade hint
        std::wstring v = APP_VERSION;
        SkinSpec::appVersion.assign(v.begin(), v.end());
    }
    // Enable best available DPI awareness (Per-Monitor V2 on Win10/11, Per-Monitor on Win8.1, System DPI on Win7)
    enableBestDpiAwareness();

    const auto launch = parseLaunchArguments();
    if (!launch.valid) return launch.failureCode;
    if (launch.isLauncher) return startCatForSkill();
    const std::wstring ownerClass = std::wstring(TRAY_OWNER_CLASS) + std::to_wstring(launch.hostPid);
    HANDLE hMutex = CreateMutexW(nullptr, FALSE, (L"Local\\SangouCIMI-" + std::to_wstring(launch.hostPid)).c_str());
    DWORD mutexStatus = GetLastError();
    if (!hMutex) {
        if (launch.hostProcess) CloseHandle(launch.hostProcess);
        return 3;
    }
    if (mutexStatus == ERROR_ALREADY_EXISTS) {
        bool delivered = false;
        for (int attempt = 0; attempt < 30 && !delivered; ++attempt) {
            if (HWND owner = FindWindowW(ownerClass.c_str(), nullptr)) {
                DWORD_PTR response = 0;
                delivered = SendMessageTimeoutW(owner, WM_WAKE_EXISTING, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK,
                                                250, &response) != 0 && response == 1;
            }
            if (!delivered) Sleep(50);
        }
        CloseHandle(hMutex);
        if (launch.hostProcess) CloseHandle(launch.hostProcess);
        if (delivered) signalCatReady(launch.startupNotifyPid);
        return delivered ? 0 : 3;
    }

    AppState app;
    app.hostProcess = launch.hostProcess;
    app.launchArguments = launch.arguments;
    app.startupNotifyPid = launch.startupNotifyPid;
    g_app = &app;
    app.settings.loadFromRegistry();
    if (app.settings.petName != CatSettings::defaultPetName) {
        cimi::syncInstalledSkillName(app.settings.petName, CatSettings::defaultPetName);
    }
    app.settings.enableDragAnimation = true;
    app.settings.enableAnger = true;
    app.settings.showKeyLegends = true;
    app.settings.showKeyBadges = true;
    SkinLibrary::customDir() = utf8ToWide(app.settings.customSkinsDir);
    KeyboardLayout::levelKeyboard() = app.settings.levelKeyboard;
    CatSettings::loadStatsFromRegistry(app.statsDay, app.input.totalKeystrokesToday, app.physics.totalPetSessions);
    app.lastSavedPetSessions = app.physics.totalPetSessions;
    app.skins.reload();
    app.kbLibrary.reload();
    app.settings.obsCaptureMode = 0;
    app.settings.obsHideDesktop = false;
    app.settings.runAsAdmin = false;

    g_msgTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

    HRESULT comHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    Gdiplus::GdiplusStartupInput gdipInput;
    ULONG_PTR gdipToken = 0;
    Gdiplus::GdiplusStartup(&gdipToken, &gdipInput, nullptr);

    app.input.onKeyDown = [&](PhysicalKey k) {
        std::string today = CatSettings::todayDateString();
        if (today != app.statsDay) {
            app.statsDay = today;
            app.input.totalKeystrokesToday = 1;
            CatSettings::saveStatsToRegistry(app.statsDay, app.input.totalKeystrokesToday, app.physics.totalPetSessions);
        } else if (app.input.totalKeystrokesToday % 10 == 0) {
            CatSettings::saveStatsToRegistry(app.statsDay, app.input.totalKeystrokesToday, app.physics.totalPetSessions);
        }
        if (!app.isTucked) app.physics.triggerKeyDown(k, app.settings, activeSkin(app).typingStyle == SkinTypingStyle::Douni, &app.input.activeKeys);
    };
    app.input.onMouseClick = [&](int btn, bool down) {
        if (!app.isTucked) app.physics.triggerMouseClick(btn, down, app.settings, activeSkin(app).renderStyle == SkinRenderStyle::Douni || activeSkin(app).renderStyle == SkinRenderStyle::Beagle);
    };

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = OVERLAY_CLASS;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);

    // Dedicated hidden tray/menu owner window (NO WS_EX_NOACTIVATE / WS_EX_TRANSPARENT)
    WNDCLASSEXW trayWc = {};
    trayWc.cbSize = sizeof(trayWc);
    trayWc.lpfnWndProc = wndProc;
    trayWc.hInstance = hInst;
    trayWc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    trayWc.lpszClassName = ownerClass.c_str();
    RegisterClassExW(&trayWc);

    app.menuOwnerHwnd = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_LAYERED,
        trayWc.lpszClassName,
        L"Cat-CXMT",
        WS_POPUP,
        0, 0, 1, 1,
        nullptr, nullptr, hInst, nullptr
    );
    if (app.menuOwnerHwnd) {
        SetLayeredWindowAttributes(app.menuOwnerHwnd, 0, 0, LWA_ALPHA);
    }

    int initW = (int)std::round(CatPhysics::CanvasWidth * app.settings.scale);
    int initH = (int)std::round(CatPhysics::CanvasHeight * app.settings.scale);
    int initX = 0, initY = 0;
    if (app.settings.posX != -99999 && app.settings.posY != -99999) {
        initX = app.settings.posX; initY = app.settings.posY;
    } else {
        computeDefaultOrigin(initW, initH, initX, initY);
    }

    DWORD exStyle = WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW
                  | (app.settings.alwaysOnTop ? WS_EX_TOPMOST : 0);

    app.hwnd = CreateWindowExW(
        exStyle,
        wc.lpszClassName,
        L"Cat-CXMT",
        WS_POPUP,
        initX, initY, initW, initH,
        nullptr, nullptr, hInst, nullptr
    );
    if (!app.hwnd) {
        if (app.menuOwnerHwnd) DestroyWindow(app.menuOwnerHwnd);
        Gdiplus::GdiplusShutdown(gdipToken);
        if (app.hostProcess) CloseHandle(app.hostProcess);
        if (hMutex) CloseHandle(hMutex);
        if (SUCCEEDED(comHr)) CoUninitialize();
        return 1;
    }

    applyWindowScaleAndPosition(app, false);
    DragAcceptFiles(app.hwnd, TRUE);   // drop a .kurocat onto the cat to wear it
    app.input.registerRawInput(app.hwnd);
    registerTrayIcon(app);

    // Win+L / fast-user-switch notifications (see recoverAfterSystemEvent)
    app.sessionNotifyRegistered = WTSRegisterSessionNotification(app.hwnd, NOTIFY_FOR_THIS_SESSION) != FALSE;
    // Foreground changes (games launching) -> re-assert topmost
    app.foregroundHook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr,
                                         onForegroundChanged, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);

    // Global shortcut Ctrl+Alt+Shift+P to toggle full click-through anytime!
    if (app.menuOwnerHwnd) {
        RegisterHotKey(app.menuOwnerHwnd, HOTKEY_CLICKTHROUGH_ID, MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, 'P');
        settings_ui::replacePeekHotkey(app, app.settings.hideHotkeyModifiers, app.settings.hideHotkeyVirtualKey);
    }

    ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);
    app.lastTickTime = nowSeconds();
    settings_ui::showOpeningGreeting(app);
    tickAndRender(app);
    app.nextFrameTime = nowSeconds() + FRAME_INTERVAL;
    SetTimer(app.hwnd, TIMER_RENDER, 16, nullptr);

    app.audioPollingEnabled.store(app.settings.autoHeadphonesOnMusic, std::memory_order_relaxed);
    app.audioThread = std::thread([&app]() {
        HRESULT hrCom = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        double startedAt = -1.0;
        double lastSeenAt = -1.0;
        double headphonesAt = -1.0;
        while (!app.audioThreadStop.load(std::memory_order_relaxed)) {
            const bool enabled = app.audioPollingEnabled.load(std::memory_order_relaxed);
            const double now = nowSeconds();
            const double grace = headphonesAt < 0.0 ? 2.4 : 10.0;
            if (!enabled || (lastSeenAt >= 0.0 && now - lastSeenAt > grace)) {
                startedAt = lastSeenAt = headphonesAt = -1.0;
            }
            bool denied = false;
            const bool playing = enabled && isSystemAudioPlaying(denied);
            app.audioAccessDenied.store(enabled && denied, std::memory_order_relaxed);
            if (playing) {
                if (startedAt < 0.0) startedAt = now;
                lastSeenAt = now;
                if (headphonesAt < 0.0 && now - startedAt >= 1.5) headphonesAt = now;
            }
            app.audioSustainedPlaying.store(headphonesAt >= 0.0, std::memory_order_relaxed);
            app.audioMeetingOvertime.store(headphonesAt >= 0.0 && now - headphonesAt >= 3600.0, std::memory_order_relaxed);
            std::unique_lock<std::mutex> lk(app.audioThreadMu);
            app.audioThreadCv.wait_for(lk, std::chrono::milliseconds(800), [&app]() {
                return app.audioThreadStop.load(std::memory_order_relaxed);
            });
        }
        if (SUCCEEDED(hrCom)) CoUninitialize();
    });

    // Frame loop. WM_TIMER is only generated when the queue is empty, so a 1000-8000 Hz gaming mouse
    // (one WM_INPUT per report) could starve it and freeze the cat. Here frames are driven by time:
    // drain messages for at most ~10 ms, then render if a frame is due. WM_TIMER still calls
    // renderIfDue() so the cat keeps animating inside menus / message boxes (their own modal loops).
    MSG msg = {};
    int exitCode = 0;
    bool running = true;
    while (running) {
        double now = nowSeconds();
        double waitSec = std::clamp(app.nextFrameTime - now, 0.0, 0.25);
        if (waitSec > 0.0) {
            MsgWaitForMultipleObjectsEx(app.hostProcess ? 1 : 0, app.hostProcess ? &app.hostProcess : nullptr,
                                         (DWORD)(waitSec * 1000.0), QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        }
        double drainUntil = nowSeconds() + 0.010;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running = false;
                exitCode = (int)msg.wParam;
                break;
            }
            if (settings_ui::recordPeekHotkeyMessage(app, msg)) continue;
            if (app.settingsWnd && (msg.hwnd == app.settingsWnd || IsChild(app.settingsWnd, msg.hwnd))
                && (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN) && msg.wParam == VK_TAB
                && IsDialogMessageW(app.settingsWnd, &msg)) continue;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (nowSeconds() > drainUntil) break;
        }
        if (!running) break;
        renderIfDue(app);
        housekeeping(app);
    }

    app.audioThreadStop.store(true, std::memory_order_relaxed);
    app.audioThreadCv.notify_all();
    if (app.audioThread.joinable()) app.audioThread.join();

    CatSettings::saveStatsToRegistry(app.statsDay, app.input.totalKeystrokesToday, app.physics.totalPetSessions);
    g_app = nullptr;
    CatRenderer::cleanupGdiplusCaches();
    Gdiplus::GdiplusShutdown(gdipToken);
    if (SUCCEEDED(comHr)) CoUninitialize();
    if (app.hostProcess) CloseHandle(app.hostProcess);
    if (hMutex) CloseHandle(hMutex);
    if (app.restartRequested) {
        wchar_t path[32768] = {};
        DWORD length = GetModuleFileNameW(nullptr, path, (DWORD)std::size(path));
        if (length > 0 && length < std::size(path)) launchProcessArgs(path, app.launchArguments);
    }
    return exitCode;
}
