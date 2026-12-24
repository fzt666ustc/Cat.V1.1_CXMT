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
#include <shlwapi.h>
#include <tlhelp32.h>
#include <algorithm>
using std::min;
using std::max;
#include <objidl.h>
#include <gdiplus.h>
#include <wtsapi32.h>
#include <string>
#include <vector>
#include <unordered_set>
#include <cmath>
#include <cstdlib>
#include <cwchar>
#include <cwctype>
#include <atomic>
#include <cstring>
#include <random>
#include "KeyMap.hpp"
#include "InputEngine.hpp"
#include "CatPhysics.hpp"
#include "CatRenderer.hpp"
#include "DeskRuntime.hpp"
#include "SkinLibrary.hpp"
#include "SangouGreetings.hpp"
#include "HealthGreetings.hpp"
#include "SecretDirector.hpp"
#include "PeekGreeting.hpp"
#include "CimiWakeName.hpp"
#include "MeetingVisibility.hpp"
#include "MeetingAudio.hpp"
#include "KeySoundPlayer.hpp"
#include "SettingsAppearance.hpp"
#include "CatPopupMenu.hpp"
#include "WindowSurface.hpp"
#include "PawWall.hpp"
#include "PawPanel.hpp"
#include "StartupTasks.hpp"
#include "WindowsScreenshotAvoidance.hpp"
#include "SharingPrivacy.hpp"
#include <dwmapi.h>
#include "WindowsShortcutLogic.hpp"
#include "WindowsReleaseHandoff.hpp"
#include <limits>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "wtsapi32.lib")

#if defined(__clang__) && !defined(__EXCEPTIONS) && !defined(_MSC_VER)
namespace __cxxabiv1 {
extern "C" char* __cxa_demangle(const char*, char*, std::size_t*, int* status) {
	if (status) *status = -2;
	return nullptr;
}
}
#endif

namespace {

constexpr const wchar_t* APP_VERSION = L"1.7.1";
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

constexpr const wchar_t* SETTINGS_WINDOW_CLASS = L"KuroCatSettingsWindowClass";

struct RenderedPoseSnapshot {
	int w = 0, h = 0;
	std::string skinId;
	std::string kbSkinId;
	int coatTheme = 0;
	int eyeTheme = 0;
	int tabletMode = 0;
	bool overrideSkinIris = false;
	bool whiteOutline = true;
	bool levelKeyboard = true;
	bool showKeyLegends = true;
	bool isTucked = false;
	bool isMeetingOvertime = false;
	bool flipHorizontal = false;
	int rotationDeg10 = 0;
	bool isEditMode = false;
	bool showKeyOverlay = false;
	bool hasFloatingBadges = false;
	bool hasParticles = false;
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
	int eyeGazeX10 = 0, eyeGazeY10 = 0;
	int leftPawY10 = 0, rightPawY10 = 0, thirdPawY10 = 0;
	int breath100 = 0, blink100 = 0, sleep100 = 0;
	int tail10 = 0, purr100 = 0, happy100 = 0;
	int anger100 = 0, dizzy100 = 0, hunt100 = 0, scruff100 = 0;
	int sparkleCount = 0, zzzCount = 0, noteCount = 0;
	int music100 = 0, musicPhase20 = 0, marquee20 = 0;
	int neckPendulum1000 = 0;
	KeyboardMarqueeMode marqueeMode = KeyboardMarqueeMode::Sweep;

	bool operator==(const RenderedPoseSnapshot& o) const {
		return w == o.w && h == o.h &&
			 skinId == o.skinId && kbSkinId == o.kbSkinId &&
			 coatTheme == o.coatTheme && eyeTheme == o.eyeTheme &&
			 tabletMode == o.tabletMode &&
			 overrideSkinIris == o.overrideSkinIris &&
			 whiteOutline == o.whiteOutline &&
			 levelKeyboard == o.levelKeyboard &&
			 showKeyLegends == o.showKeyLegends &&
			 isTucked == o.isTucked &&
			 isMeetingOvertime == o.isMeetingOvertime &&
			 flipHorizontal == o.flipHorizontal && rotationDeg10 == o.rotationDeg10 &&
			 isEditMode == o.isEditMode && showKeyOverlay == o.showKeyOverlay &&
			 hasFloatingBadges == o.hasFloatingBadges && hasParticles == o.hasParticles &&
			 isEnglish == o.isEnglish &&
			 isMusicPlaying == o.isMusicPlaying && foregroundBlocksKeys == o.foregroundBlocksKeys &&
			 leftMouseDown == o.leftMouseDown && rightMouseDown == o.rightMouseDown &&
			 activeKeyCount == o.activeKeyCount && activeKeyHash == o.activeKeyHash &&
			 totalKeystrokesToday == o.totalKeystrokesToday && totalPetSessions == o.totalPetSessions &&
			 headX10 == o.headX10 && headY10 == o.headY10 &&
			 eyeGazeX10 == o.eyeGazeX10 && eyeGazeY10 == o.eyeGazeY10 &&
			 leftPawY10 == o.leftPawY10 && rightPawY10 == o.rightPawY10 && thirdPawY10 == o.thirdPawY10 &&
			 breath100 == o.breath100 && blink100 == o.blink100 && sleep100 == o.sleep100 &&
			 tail10 == o.tail10 && purr100 == o.purr100 && happy100 == o.happy100 &&
			 anger100 == o.anger100 && dizzy100 == o.dizzy100 && hunt100 == o.hunt100 && scruff100 == o.scruff100 &&
			 sparkleCount == o.sparkleCount && zzzCount == o.zzzCount && noteCount == o.noteCount &&
			 music100 == o.music100 && musicPhase20 == o.musicPhase20 &&
			 neckPendulum1000 == o.neckPendulum1000 &&
			 marquee20 == o.marquee20 && marqueeMode == o.marqueeMode;
	}
};

#include "../../shared/CatInteraction.h"
enum class ToastKind { OpeningGreeting, ScheduledGreeting, HourlyReport, Interaction, PawReminder };

// The audio provider can still be inside COM after the last window closes.
// No background callback owns or reads the stack-allocated AppState.
struct AudioMonitor {
	std::atomic<bool> audioPollingEnabled{false};
	std::atomic<uint32_t> audioGeneration{1};
	std::atomic<uint64_t> audioObservation{0};
	std::atomic<bool> audioThreadStop{false};
	SRWLOCK audioThreadMu = SRWLOCK_INIT;
	CONDITION_VARIABLE audioThreadCv = CONDITION_VARIABLE_INIT;
	KeySoundPlayer keySound;
};
using AudioRef = std::shared_ptr<AudioMonitor>;

// The shell may take time to accept a tray icon. Give it a private icon
// copy and no pointer to the UI. A busy shell must not delay the pet either.
struct TrayRequest {
	NOTIFYICONDATAW icon{};
	bool registered = false;
	void run() {
		DWORD process = 0;
		GetWindowThreadProcessId(icon.hWnd, &process);
		if (process == GetCurrentProcessId())
			registered = Shell_NotifyIconW(NIM_ADD, &icon) || Shell_NotifyIconW(NIM_MODIFY, &icon);
		if (icon.hIcon) DestroyIcon(icon.hIcon);
	}
};

struct AppState {
	bool preparing = false, cancelStartup = false;
	boot::Job<TrayRequest> trayRequest;
	boot::Job<boot::Login> login;
	boot::Job<boot::Libraries> libraries;
	paw::Book notes;
	paw::health::Rotation healthPhrases;
	paw::Panel notePanel;
	paw::Wall wall;
	windows_shortcut::Chord noteKey{'N', MOD_CONTROL | MOD_ALT};
	int noteKeyId=0;
	bool recordingNote=false, noteUnavailable=false, noteQuiet=false;
	unsigned notePrivate=0;
	double pendingNoteKeyUntil=0;
	double nextNoteCheck=0, peekNoteEnd=0;
	std::vector<paw::Id> peekIds;
	HWND hwnd = nullptr;
	HWND menuOwnerHwnd = nullptr; // Non-NOACTIVATE helper window so TrackPopupMenu from tray NEVER fails!
	HICON trayIcon = nullptr;
	NOTIFYICONDATAW nid = {};
	bool trayIconRegistered = false;

	CatSettings settings;
	windows_startup::Result startupStatus;
	InputEngine input;
	CatPhysics physics;
	catdesk::Runtime desk;
	SkinLibrary skins;
	KeyboardSkinLibrary kbLibrary;
	HWND settingsWnd = nullptr;     // unified native Settings window (nullptr when closed)
	HFONT settingsFont = nullptr;
	HFONT settingsBoldFont = nullptr;
	HFONT settingsTitleFont = nullptr;
	HFONT settingsSubFont = nullptr;
	settings_appearance::Colors settingsColors{};
	bool settingsDark = false;
	bool settingsUpdating = false;
	int settingsTab = 0;            // 0 = Appearance, 1 = Interaction, 2 = System
	float settingsScale = 1.0f;
	std::vector<settings_appearance::PageControl> settingsTabCtrls[3];
	int settingsScroll[3]{}, settingsWheel=0, settingsThumb=-1;
	struct {
		int target=-1;
		UINT lines=3;
		ULONGLONG due=0;
	} scrollFrame;
	struct { HWND held=nullptr,pending=nullptr; float grip=0; } slider;
	bool settingsLayout=false;

	bool isVisible = true;
	bool isTucked = false;
	MeetingVisibility meetingVisibility;
	AudioRef audio = std::make_shared<AudioMonitor>();
	KeySoundPlayer& keySound = audio->keySound;
	bool peekDragging = false;
	bool peekPlaced = false;
	bool peekPositionChosen = false;
	int peekDragOffsetY = 0;
	int peekOffsetFromBottom = 0;
	POINT lastPeekCursor = { LONG_MIN, LONG_MIN };
	HMONITOR peekMonitor = nullptr;
	InputEngine quietInput;
	HANDLE hostProcess = nullptr;
	bool restartRequested = false;
	std::wstring launchArguments;
	DWORD startupNotifyPid = 0;
	paw::ink::SpeechBubble greeting;
	std::wstring lastGreeting;
	double toastStartedAt = -10.0;
	sangou::greetings::HourlyAnnouncement hourlyReport;
	std::array<std::optional<DWORD>, 5> lastScheduledGreetingDay;
	PeekGreeting peekGreeting;
	ToastKind toastKind = ToastKind::OpeningGreeting;
	CTLive interactionLive{};
	CTMemory interactionMemory{};
	bool interactionLoaded = false;
	bool interactionFullscreen = false;
	double interactionMove = 0;
	SecretDirector secrets;
	CsState secretHistory{};
	bool secretHistoryLoaded = false;
	double lastShortcutActivity = -10;

	bool pendingOpeningToast = false;
	bool sessionSuspended = false;
	bool screensAsleep = false;
	bool inputWarningShown = false;
	bool audioWarningShown = false;
	int peekHotkeyId = 0;
	UINT peekHotkeyModifiers = 0;
	UINT peekHotkeyKey = 0;
	windows_shortcut::CaptureGuard shortcutGuard;
	windows_shortcut::Chord pendingPeekChord{};
	bool hasPendingPeekEdit = false;
	bool peekNoteIsError = false;
	windows_shortcut::Chord pendingScreenshotChord{};
	bool hasPendingScreenshotEdit = false;
	bool screenshotNoteIsError = false;
	bool hiddenByFullscreen = false;
	bool hiddenByScreenshot = false;
	bool hiddenByShare = false;
	bool awaitShareCheck = false;
	shareprivacy::Monitor shareMonitor;
	HWINEVENTHOOK shareHook = nullptr;
	bool shielded() const { return hiddenByScreenshot || hiddenByShare; }
	bool bindCaptureOnPresent = true;
	bool captureExclusionConfirmed = false;
	HHOOK prefixWatch = nullptr;
	UINT firstModifier = 0;
	double prefixDeadline = 0;
	int captureRetries = 0;
	double nextCaptureRetry = 0;
	windows_screenshot::AvoidanceTracker screenshotAvoidance;
	windows_screenshot::OverlayBaseline screenshotBaseline;
	double lastScreenshotPollTime = 0.0;
	bool lastScreenshotOverlayVisible = false;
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
	CatHitZone lastPetZone = CatHitZone::None;
	Pt lastHoverCanvas = {};
	std::string statsDay;
	int lastSavedPetSessions = 0;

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

	double nextFrameTime = 0.0;
	double lastRenderTime = 0.0;
	double nextHousekeepingTime = 0.0;
	double nextMeetingUpdateTime = 0.0;
	double pendingTopmostTime = 0.0;
	int ulwFailures = 0;
	bool isElevated = false;
	bool foregroundBlocksKeys = false;   // foreground app runs as admin -> Windows (UIPI) hides its keys from us
	double lastBlockedForegroundTime = 0.0;
	double blockedForegroundSince = 0.0;
	bool warnedElevatedForeground = false;
	HWINEVENTHOOK foregroundHook = nullptr;

	bool forceRedraw = true;
	RenderedPoseSnapshot lastRenderedPose;
	HANDLE audioThread = nullptr;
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

void pauseInteractions(AppState& app) {
	ct_pause(&app.interactionLive);
	if (app.toastKind == ToastKind::Interaction && !app.greeting.empty()) {
		app.greeting.clear();
		app.forceRedraw = true;
	}
}

void pauseSecrets(AppState& app) {
	if (app.secrets.running()) {
		app.physics.secret = {};
		app.forceRedraw = true;
		app.nextFrameTime = 0;
	}
	app.secrets.pause();
}

void dismissAnnouncements(AppState& app) {
	if (app.desk.drag>=0) {
		app.desk.finishDrag(false);
		if(GetCapture()==app.hwnd)ReleaseCapture();
	}
	app.desk.pause();
	if(app.physics.secret.id==catdesk::CarePose){app.physics.secret={};app.forceRedraw=true;}
	pauseSecrets(app);
	pauseInteractions(app);
	if (!app.greeting.empty()) app.forceRedraw = true;
	app.greeting.clear();
	app.hourlyReport.dismiss();
	app.peekGreeting.dismiss();
}

void skipCurrentHour(AppState& app) {
	SYSTEMTIME time{};
	GetLocalTime(&time);
	app.hourlyReport.skipOnRestore({time.wYear, time.wMonth, time.wDay}, time.wHour, time.wMinute);
}

void showTrayBalloon(AppState& app, const wchar_t* title, const wchar_t* body) {
	if (app.hiddenByShare || app.trayRequest.pending()) return;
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
	// A maximized, captioned document can extend past the monitor edge
	// when the taskbar auto-hides. Only exempt a real non-client title bar.
	if (IsZoomed(fg) && (GetWindowLongPtrW(fg,GWL_STYLE)&WS_CAPTION)==WS_CAPTION) {
		POINT client{};
		if (ClientToScreen(fg,&client) && client.y>mi.rcMonitor.top+2) return false;
	}
	return wr.left <= mi.rcMonitor.left + 2 && wr.top <= mi.rcMonitor.top + 2 &&
		 wr.right >= mi.rcMonitor.right - 2 && wr.bottom >= mi.rcMonitor.bottom - 2;
}

bool hasVisibleWindowAbove(HWND hwnd) {
	if (!hwnd) return false;
	HWND prev = GetWindow(hwnd, GW_HWNDPREV);
	int steps = 0;
	while (prev && steps++ < 16) {
		if (IsWindowVisible(prev) && GetWindow(prev,GW_OWNER)!=hwnd) {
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
	if (HMODULE hUser32 = GetModuleHandleW(L"user32.dll")) {
		using SetDpiCtxFn = BOOL(WINAPI*)(HANDLE);
		auto fn = reinterpret_cast<SetDpiCtxFn>(GetProcAddress(hUser32, "SetProcessDpiAwarenessContext"));
		if (fn && fn(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)))) {
			return;
		}
	}
	if (HMODULE hShcore = LoadLibraryW(L"shcore.dll")) {
		using SetDpiAwareFn = HRESULT(WINAPI*)(int);
		auto fn = reinterpret_cast<SetDpiAwareFn>(GetProcAddress(hShcore, "SetProcessDpiAwareness"));
		bool ok = (fn && SUCCEEDED(fn(2)));
		FreeLibrary(hShcore);
		if (ok) return;
	}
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

void signalStartupEvent(DWORD launcherId, const wchar_t* suffix = L"") {
	if (!launcherId) return;
	HANDLE ready = OpenEventW(EVENT_MODIFY_STATE, FALSE, (startupEventName(launcherId) + suffix).c_str());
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

	HANDLE switching = CreateEventW(nullptr, TRUE, FALSE, (startupEventName(launcherId) + L".Switch").c_str());
	if (!switching || GetLastError() == ERROR_ALREADY_EXISTS) {
		if (switching) CloseHandle(switching);
		CloseHandle(ready);
		return 6;
	}

	HANDLE answered = CreateEventW(nullptr, TRUE, FALSE, (startupEventName(launcherId) + L".Answered").c_str());
	if (!answered || GetLastError() == ERROR_ALREADY_EXISTS) {
		if (answered) CloseHandle(answered);
		CloseHandle(switching);
		CloseHandle(ready);
		return 6;
	}
	HANDLE process = nullptr;
	if (!launchProcessArgs(path, L"--skill --ready-for " + std::to_wstring(launcherId), &process)) {
		const DWORD error = GetLastError();
		CloseHandle(answered);
		CloseHandle(switching);
		CloseHandle(ready);
		return error == ERROR_ACCESS_DENIED || error == ERROR_ELEVATION_REQUIRED
			|| error == ERROR_ACCESS_DISABLED_BY_POLICY || error == ERROR_INVALID_IMAGE_HASH ? 5 : 6;
	}
	const HANDLE events[] = { ready, process, switching };
	DWORD status = WaitForMultipleObjects(ARRAYSIZE(events), events, FALSE, 10000);
	if (status == WAIT_OBJECT_0 + 2) {
		// The user can take longer than the startup timeout to answer the version prompt.
		const HANDLE dialogEvents[] = { ready, process, answered };
		status = WaitForMultipleObjects(ARRAYSIZE(dialogEvents), dialogEvents, FALSE, INFINITE);
		if (status == WAIT_OBJECT_0 + 2) status = WaitForMultipleObjects(2, events, FALSE, 20000);
	}
	CloseHandle(answered);
	CloseHandle(switching);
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

void fillTrayTipText(wchar_t* buffer, size_t capacity, bool english = false) {
	wcsncpy_s(buffer, capacity,
			 english ? L"Cat-CXMT \u00B7 Desktop Pet" : L"Cat-CXMT \u00B7 \u684C\u9762\u5BA0\u7269",
			 _TRUNCATE);
}

void collectTrayIcon(AppState& app, DWORD wait = 0) {
	if (auto result = app.trayRequest.take(wait)) {
		app.trayIconRegistered = result->registered;
		if (app.preparing) boot::mark(result->registered ? "tray.ok" : "tray.failed");
	}
}

void registerTrayIcon(AppState& app) {
	if (app.trayRequest.pending()) return;
	if (!app.trayIcon) app.trayIcon = createCatTrayIcon();
	app.nid = {};
	app.nid.cbSize = sizeof(app.nid);
	app.nid.hWnd = app.menuOwnerHwnd ? app.menuOwnerHwnd : app.hwnd;
	app.nid.uID = 1;
	app.nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
	app.nid.uCallbackMessage = WM_TRAYICON;
	app.nid.hIcon = app.trayIcon;
	fillTrayTipText(app.nid.szTip, sizeof(app.nid.szTip) / sizeof(app.nid.szTip[0]), app.settings.isEnglish);
	TrayRequest work{app.nid};
	work.icon.hIcon = CopyIcon(app.trayIcon);
	if (!app.trayRequest.start(work)) {
		if (work.icon.hIcon) DestroyIcon(work.icon.hIcon);
		return;
	}
	collectTrayIcon(app, app.preparing ? 60 : 0);
}

void updateTrayTip(AppState& app) {
	if (app.trayRequest.pending()) return;
	if (!app.nid.hWnd || !IsWindow(app.nid.hWnd)) return;
	NOTIFYICONDATAW tipNid = app.nid;
	tipNid.uFlags = NIF_TIP;
	fillTrayTipText(tipNid.szTip, sizeof(tipNid.szTip) / sizeof(tipNid.szTip[0]), app.settings.isEnglish);
	if (!Shell_NotifyIconW(NIM_MODIFY, &tipNid)) {
		registerTrayIcon(app);
	} else {
		wcscpy_s(app.nid.szTip, tipNid.szTip);
	}
}

void ensureTrayIcon(AppState& app) {
	if (app.trayRequest.pending()) return;
	if (!app.nid.hWnd || !IsWindow(app.nid.hWnd)) {
		registerTrayIcon(app);
		return;
	}
	NOTIFYICONDATAW mod = app.nid;
	mod.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
	fillTrayTipText(mod.szTip, sizeof(mod.szTip) / sizeof(mod.szTip[0]), app.settings.isEnglish);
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
	} else if (!hasWakeMessage && count == 2 && wcscmp(args[1], L"--autostart") == 0) {
		result.valid = true;
		result.arguments = L"--autostart";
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
	app.peekGreeting.follow(app.hwnd);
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
		int oldMidX = r.left + (r.right-r.left)/2; // stable for odd widths on left-hand monitors
		int oldBotY = r.bottom;
		x = oldMidX - newW / 2;
		y = oldBotY - newH;
	} else if (x == -99999 || y == -99999) {
		computeDefaultOrigin(newW, newH, x, y);
	}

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
	return app.settings.alwaysOnTop;
}

// A settings window left behind an office application is not an active edit.
bool workingIn(HWND window) {
	if (!window || !IsWindowVisible(window) || IsIconic(window)) return false;
	HWND fg=GetForegroundWindow();
	return fg==window || (fg && GetAncestor(fg,GA_ROOTOWNER)==window);
}

void assertTopmost(AppState& app) {
	if (!app.hwnd || !app.isVisible || app.hiddenByFullscreen || app.shielded() || app.inContextMenu) return;
	if (!shouldCatBeTopmost(app) || app.notePanel.visible() || workingIn(app.settingsWnd)) return;
	SetWindowPos(app.hwnd, HWND_TOPMOST, 0, 0, 0, 0,
				SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_NOSENDCHANGING);
}

void applyScreenshotCaptureExclusion(AppState& app) {
	if (app.hwnd && IsWindow(app.hwnd)) {
		const bool applied = windows_screenshot::applyWindowCaptureExclusion(app.hwnd, app.settings.hideInScreenshots);
		app.captureExclusionConfirmed = applied && app.settings.hideInScreenshots;
		app.bindCaptureOnPresent = !applied || !IsWindowVisible(app.hwnd);
		if (applied) app.captureRetries = 0;
		app.nextCaptureRetry = nowSeconds() + 1.0;
	}
	app.peekGreeting.applyCaptureExclusion(app.settings.hideInScreenshots);
	app.wall.exclude(app.settings.hideInScreenshots);
	app.notePanel.sync(app.settings.isEnglish,app.settings.hideInScreenshots,app.shielded());
}

void cancelPetGesture(AppState& app) {
	app.desk.finishDrag(false);
	app.isRotating = app.peekDragging = app.rButtonDown = false;
	app.activeResizeCorner = -1;
	app.dragMouseButton = 0;
	if (app.isDragging || app.physics.isScruffDragging_) {
		app.isDragging = false;
		app.physics.setDragging(false);
	}
	if (app.hwnd && GetCapture() == app.hwnd) ReleaseCapture();
}

void presentShield(AppState& app, bool flush) {
	const bool hidden = app.shielded();
	if (hidden) {
		pauseSecrets(app);
		pauseInteractions(app);
	}
	if (!app.hwnd || !IsWindow(app.hwnd)) return;
	if (hidden) {
		app.settings.isEditMode = false;
		cancelPetGesture(app);
		app.peekGreeting.dismiss();
		app.physics.clearScrollReading();
		ShowWindow(app.hwnd, SW_HIDE);
		app.wall.hide();
		app.notePanel.sync(app.settings.isEnglish,app.settings.hideInScreenshots,true);
		if (flush) DwmFlush(); // never wait on the compositor in an input callback
	} else if (app.isVisible && !app.hiddenByFullscreen && !app.screensAsleep && !app.sessionSuspended) {
		const double now = nowSeconds();
		app.lastTickTime = now;
		app.lastRenderTime = now;
		app.nextFrameTime = 0.0;
		app.forceRedraw = true;
		ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);
		applyScreenshotCaptureExclusion(app);
		assertTopmost(app);
	}
}

void setHiddenByScreenshot(AppState& app, bool hidden, bool flush = true) {
	const bool before = app.shielded();
	app.hiddenByScreenshot = hidden;
	if (before != app.shielded()) presentShield(app, flush);
}

// Never let an audio change, a snip ending, or a second launch release a
// different privacy owner. Only the UI thread touches the pet or its panels.
BOOL CALLBACK closePrivateModal(HWND w, LPARAM) {
	wchar_t cls[64]{};
	GetClassNameW(w, cls, ARRAYSIZE(cls));
	if (IsWindowVisible(w) && (!wcscmp(cls,L"KuroCatRenameModalDlg") || !wcscmp(cls,L"#32770"))) {
		ShowWindow(w, SW_HIDE);
		PostMessageW(w, WM_CLOSE, 0, 0);
	}
	return TRUE;
}

void syncSharing(AppState& app, DWORD initialWait = 0) {
	if (initialWait) app.shareMonitor.waitForInitialScan(initialWait);
	if (!app.shareMonitor.pending()) app.awaitShareCheck = false;
	const bool detected = app.shareMonitor.hidden();
	const bool hidden = app.settings.manualPrivacy ||
		(app.settings.hideWhenSharing && (detected || app.awaitShareCheck));
	if (hidden == app.hiddenByShare) return;
	const bool before = app.shielded();
	app.hiddenByShare = hidden;
	app.notePanel.setSharing(hidden);
	app.physics.mousePressLeft.target = app.physics.mousePressMiddle.target = app.physics.mousePressRight.target = 0;
	app.pendingNoteKeyUntil = 0;
	app.pendingMenuAfterAlt = false;
	app.physics.clearKeyPresentation();
	app.physics.clearScrollReading();
	if (hidden) {
		ShowWindow(app.hwnd, SW_HIDE);
		app.wall.hide();
		app.peekIds.clear();
		app.pendingOpeningToast = false;
		dismissAnnouncements(app);
		app.keySound.pause();
		if (app.inContextMenu) EndMenu();
		EnumThreadWindows(GetCurrentThreadId(), closePrivateModal, 0);
		if (app.settingsWnd) {
			ShowWindow(app.settingsWnd, SW_HIDE);
			PostMessageW(app.settingsWnd, WM_CLOSE, 0, 0);
		}
	} else {
		skipCurrentHour(app);
	}
	if (before != app.shielded()) presentShield(app, true);
}

// A show event only schedules a fresh check. It is never evidence of sharing.
void CALLBACK sharingWindowAppeared(HWINEVENTHOOK, DWORD, HWND w, LONG object, LONG child, DWORD, DWORD) {
	if (!g_app || !w || object != OBJID_WINDOW || child || !g_app->settings.hideWhenSharing) return;
	if (GetWindowLongPtrW(w,GWL_STYLE) & WS_CHILD) {
		// A client can reveal the sharing controls in a pre-existing tool window.
		HWND root=GetAncestor(w,GA_ROOT);
		RECT area{};
		if(!root||!GetWindowRect(root,&area)||area.right-area.left<110||
		   area.bottom-area.top<12||area.bottom-area.top>360) return;
	}
	static ULONGLONG previous = 0;
	const auto now = GetTickCount64();
	if (now - previous < 80) return;
	previous = now;
	g_app->shareMonitor.request();
}

void configureSharing(AppState& app, bool startup = false) {
	if (app.settings.hideWhenSharing) {
		if (!app.shareMonitor.start(app.hwnd)) {
			showTrayBalloon(app, app.settings.isEnglish ? L"Share detection unavailable" : L"共享检测不可用",
				app.settings.isEnglish ? L"Right-click the tray icon to hide manually." : L"请在共享前右键托盘图标，选择手动隐身。");
		}
		if (!app.shareHook) app.shareHook = SetWinEventHook(EVENT_OBJECT_SHOW,EVENT_OBJECT_SHOW,
			nullptr,sharingWindowAppeared,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
	} else {
		if (app.shareHook) UnhookWinEvent(app.shareHook);
		app.shareHook = nullptr;
		app.shareMonitor.disable();
	}
	app.awaitShareCheck = startup || app.shareMonitor.pending();
	syncSharing(app, app.awaitShareCheck ? 125 : 0);
}

// A third-party registered hotkey may run ahead of our queued WM_INPUT.
// Watch only for the second modifier while a real Ctrl or Shift is down.
// No hotkey registration, input suppression, key history or elevated rights.
void endScreenshotPrefix(AppState& app) {
	if (app.prefixWatch) {
		UnhookWindowsHookEx(app.prefixWatch);
		app.prefixWatch = nullptr;
	}
	app.firstModifier = 0;
}

bool canPrepareScreenshot(const AppState& app) {
	return app.settings.hideInScreenshots && app.isVisible && !app.hiddenByFullscreen &&
				 !app.screensAsleep && !app.sessionSuspended && !app.shortcutGuard.isActionsSuspended() &&
				 !app.shielded() && app.settings.screenshotHotkeyVirtualKey &&
				 app.settings.screenshotHotkeyModifiers == (MOD_CONTROL | MOD_SHIFT);
}

LRESULT CALLBACK onScreenshotModifier(int code, WPARAM msg, LPARAM param) {
	AppState* app = g_app;
	if (code == HC_ACTION && app && app->prefixWatch) {
		const UINT bit = windows_screenshot::modifierBit(reinterpret_cast<const KBDLLHOOKSTRUCT*>(param)->vkCode);
		const bool second = (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) &&
												(bit | app->firstModifier) == (MOD_CONTROL | MOD_SHIFT);
		const double now = nowSeconds();
		const bool arm = second && now < app->prefixDeadline && canPrepareScreenshot(*app) &&
										 !(GetAsyncKeyState(VK_MENU) & 0x8000) && !(GetAsyncKeyState(VK_LWIN) & 0x8000) &&
										 !(GetAsyncKeyState(VK_RWIN) & 0x8000);
		endScreenshotPrefix(*app);
		if (arm && app->screenshotAvoidance.prepare(now, GetClipboardSequenceNumber()))
			setHiddenByScreenshot(*app, true, false);
	}
	return CallNextHookEx(nullptr, code, msg, param);
}

void beginScreenshot(AppState& app, double now, UINT vk, UINT mods, bool instant) {
	if (instant) app.screenshotBaseline.cancel();
	else app.screenshotBaseline.begin(now);
	const bool region = vk == 'A' && mods == (MOD_CONTROL | MOD_SHIFT);
	if (app.screenshotAvoidance.triggerFromShortcut(now, GetClipboardSequenceNumber(), instant, region))
		setHiddenByScreenshot(app, true);
}

void handleScreenshotRawKeyDown(AppState& app, UINT vk, UINT mods) {
	endScreenshotPrefix(app);
	if (!app.settings.hideInScreenshots || !app.isVisible || app.hiddenByFullscreen ||
		app.screensAsleep || app.sessionSuspended || app.shortcutGuard.isActionsSuspended()) {
		return;
	}
	const double now = nowSeconds();
	// InputEngine dispatches key-down before inserting the key into its
	// physical set. Include this modifier even if the OS snapshot is late.
	const UINT cleanMods = (mods | windows_screenshot::modifierBit(vk)) & windows_screenshot::kAllowedMods;
	const windows_screenshot::Chord saved{ app.settings.screenshotHotkeyVirtualKey, app.settings.screenshotHotkeyModifiers };
	if (canPrepareScreenshot(app) && (cleanMods == MOD_CONTROL || cleanMods == MOD_SHIFT) &&
			windows_screenshot::modifierBit(vk) == cleanMods) {
		app.firstModifier = cleanMods;
		app.prefixDeadline = now + 0.65;
		// One event at most. If unavailable the raw input path below still works.
		app.prefixWatch = SetWindowsHookExW(WH_KEYBOARD_LL, onScreenshotModifier, GetModuleHandleW(nullptr), 0);
	}
	if (windows_screenshot::AvoidanceTracker::isPreparation(saved, vk, cleanMods)) {
		const bool alreadyPrepared = app.screenshotAvoidance.prepared();
		if (app.screenshotAvoidance.prepare(now, GetClipboardSequenceNumber())) setHiddenByScreenshot(app, true);
		else if (alreadyPrepared) DwmFlush();
		return;
	}
	if (app.screenshotAvoidance.prepared() && !saved.matches(vk,cleanMods))
		app.screenshotAvoidance.releasePreparation(now);
	if (vk == VK_ESCAPE && cleanMods == 0) {
		app.screenshotBaseline.cancel();
		app.screenshotAvoidance.handleEscapeKey(now);
		return;
	}
	if (vk == VK_RETURN && cleanMods == 0) {
		app.screenshotAvoidance.handleConfirmKey(now);
		return;
	}
	const int builtIn = windows_screenshot::builtInWindowsCaptureKind(vk, cleanMods);
	if (builtIn != 0 || saved.matches(vk, cleanMods)) {
		beginScreenshot(app, now, vk, cleanMods, builtIn == 1);
	}
}

void handleScreenshotMouseClick(AppState& app, int button, bool isDown) {
	if (!app.settings.hideInScreenshots || !app.screenshotAvoidance.isAvoiding()) return;
	app.screenshotAvoidance.handleMouseButton(button, isDown, nowSeconds(), app.lastScreenshotOverlayVisible);
}

void updateScreenshotAvoidance(AppState& app, double now) {
	if (app.prefixWatch && (now >= app.prefixDeadline || !canPrepareScreenshot(app))) endScreenshotPrefix(app);
	if (!app.settings.hideInScreenshots) {
		app.lastScreenshotOverlayVisible = false;
		app.screenshotBaseline.ready = false;
		app.screenshotBaseline.cancel();
		if (app.screenshotAvoidance.reset()) {
			setHiddenByScreenshot(app, false);
		}
		return;
	}
	if (!app.isVisible || app.hiddenByFullscreen || app.screensAsleep || app.sessionSuspended) {
		return;
	}
	if (app.screenshotAvoidance.prepared()) {
		const bool held = (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_SHIFT) & 0x8000);
		app.screenshotAvoidance.checkPreparation(now, held);
	}
	// Bound retries when a newly created layered surface or DWM is not ready.
	if (!app.captureExclusionConfirmed && app.captureRetries < 3 && !app.shielded() &&
			now >= app.nextCaptureRetry && app.hwnd && IsWindowVisible(app.hwnd)) {
		++app.captureRetries;
		applyScreenshotCaptureExclusion(app);
		app.bindCaptureOnPresent = false;
	}
	const double pollInterval = app.screenshotAvoidance.isAvoiding() ? 0.05 : 0.28;
	if (now - app.lastScreenshotPollTime >= pollInterval) {
		app.lastScreenshotPollTime = now;
		app.lastScreenshotOverlayVisible = windows_screenshot::isScreenshotOverlayVisible(
			GetCurrentProcessId(), app.screenshotBaseline, app.screenshotAvoidance.isAvoiding(), now);
		if (app.screenshotAvoidance.dragging()) {
			const int primary = app.input.isMouseButtonsSwapped() ? VK_RBUTTON : VK_LBUTTON;
			app.screenshotAvoidance.checkPointer(now, (GetAsyncKeyState(primary) & 0x8000) != 0,
																					app.lastScreenshotOverlayVisible);
			// If RAW missed the up, the next real press must not be deduplicated.
			if (!app.screenshotAvoidance.dragging()) app.input.leftMouseDown = false;
		}
	}
	// An inactive tracker with no overlay cannot consume a clipboard change.
	// Keep preparation, capture retries and overlay detection above this guard.
	if (!app.lastScreenshotOverlayVisible && !app.screenshotAvoidance.isAvoiding()) return;
	const auto action = app.screenshotAvoidance.poll(
		now, true, app.lastScreenshotOverlayVisible, GetClipboardSequenceNumber());
	if (action == windows_screenshot::AvoidanceTracker::Action::HideNow) {
		setHiddenByScreenshot(app, true);
	} else if (action == windows_screenshot::AvoidanceTracker::Action::RestoreNow) {
		app.screenshotBaseline.cancel();
		setHiddenByScreenshot(app, false);
	}
}

void setPetVisible(AppState& app, bool visible, bool showHintBalloon = false) {
	if (!visible) {
		dismissAnnouncements(app);
		app.keySound.pause();
	}
	if (visible && (!app.isVisible || app.hiddenByFullscreen)) skipCurrentHour(app);
	app.isVisible = visible;
	app.hiddenByFullscreen = false;
	if (app.hwnd && IsWindow(app.hwnd)) {
		ShowWindow(app.hwnd, (visible && !app.shielded() && !app.sessionSuspended && !app.screensAsleep) ? SW_SHOWNOACTIVATE : SW_HIDE);
		if (visible && !app.shielded() && !app.sessionSuspended && !app.screensAsleep) {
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
	app.lastPetZone = CatHitZone::None;
	app.settings.isEditMode = false;
	app.physics.setDragging(false);
	app.input.resetAllState();
	app.quietInput.resetAllState();
	app.isTucked = tucked;
	if (app.isTucked) {
		dismissAnnouncements(app);
		app.peekMonitor = MonitorFromWindow(app.hwnd, MONITOR_DEFAULTTONEAREST);
		app.physics.prepareForPeek();
		positionPeek(app);
	} else {
		app.peekGreeting.dismiss();
		skipCurrentHour(app);
		applyWindowScaleAndPosition(app, false, false);
	}
	app.forceRedraw = true;
	app.nextFrameTime = 0.0;
}

enum MeetingFlag : unsigned {
	MeetingActive = 1u << 0,
	MeetingHeadphones = 1u << 1,
	MeetingTuckReady = 1u << 2,
	MeetingOvertime = 1u << 3,
	MeetingAccessDenied = 1u << 4,
	MeetingSound = 1u << 5,
};

unsigned currentMeetingFlags(const AppState& app) {
	const uint64_t status = app.audio->audioObservation.load();
	return app.audio->audioPollingEnabled.load() && (status >> 32) == app.audio->audioGeneration.load()
		? static_cast<unsigned>(status) : 0;
}

void togglePeek(AppState& app) {
	app.meetingVisibility.manualChange((currentMeetingFlags(app) & MeetingActive) != 0);
	setPeek(app, !app.isTucked);
}

void recoverAfterSystemEvent(AppState& app, bool resume = false) {
	if (!app.hwnd) return;
	if (!app.trayIconRegistered) registerTrayIcon(app);
	double now = nowSeconds();
	app.input.resetAllState();
	app.captureRetries = 0;
	app.input.registerRawInput(app.hwnd);
	app.input.lastMouseMoveTime = now; // wake the cat up so it visibly greets the user again
	app.destroyBuffer();
	app.ulwFailures = 0;
	cancelPetGesture(app);
	if (resume) app.desk.readMotion();
	if (resume || app.hiddenByShare) {
		app.awaitShareCheck = true;
		app.shareMonitor.recheck();
	} else app.shareMonitor.request();
	syncSharing(app);
	app.lastTickTime = now;
	app.nextFrameTime = 0.0;
	app.lastRenderTime = now;
	KillTimer(app.hwnd, TIMER_RENDER);
	SetTimer(app.hwnd, TIMER_RENDER, 16, nullptr);
	app.lastScreenshotPollTime = now - 1.0;
	updateScreenshotAvoidance(app, now);
	applyScreenshotCaptureExclusion(app);
	app.bindCaptureOnPresent = true;
	if (app.isVisible && !app.hiddenByFullscreen && !app.shielded() && !app.sessionSuspended && !app.screensAsleep)
		ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);
	applyWindowScaleAndPosition(app, false, false);
	app.pendingTopmostTime = now + 1.5; // some games re-assert topmost shortly after a mode switch
}

bool canPlayPetAudio(const AppState& app) {
	return app.isVisible && !app.hiddenByFullscreen && !app.shielded() && !app.sessionSuspended && !app.screensAsleep;
}

bool isWideKeySound(PhysicalKey key) {
	switch (key) {
		case PhysicalKey::Space: case PhysicalKey::Enter: case PhysicalKey::Backspace:
		case PhysicalKey::LeftShift: case PhysicalKey::RightShift: case PhysicalKey::CapsLock:
			return true;
		default:
			return false;
	}
}

void updateMeetingAudioPolling(AppState& app) {
	const bool enabled = !app.screensAsleep && !app.sessionSuspended &&
		(app.settings.autoHeadphonesOnMusic || app.settings.autoTuckInMeeting || app.settings.autoMuteInMeeting ||
		 app.settings.interactionMode > 0 || app.settings.secretMoments || app.notes.prefs.enabled || app.desk.layout.count > 0);
	AcquireSRWLockExclusive(&app.audio->audioThreadMu);
	const bool unchanged = app.audio->audioPollingEnabled.exchange(enabled) == enabled;
	if (!unchanged) app.audio->audioGeneration.fetch_add(1);
	ReleaseSRWLockExclusive(&app.audio->audioThreadMu);
	if (!unchanged) WakeAllConditionVariable(&app.audio->audioThreadCv);
}

void updateMeetingPresentation(AppState& app, double now) {
	updateMeetingAudioPolling(app);
	const unsigned flags = currentMeetingFlags(app);
	const bool active = (flags & MeetingActive) != 0;
	const bool headphones = app.settings.autoHeadphonesOnMusic && (flags & MeetingHeadphones) != 0;
	const bool overtime = headphones && (flags & MeetingOvertime) != 0;
	app.keySound.setMeetingMuted((active && app.settings.autoMuteInMeeting) || app.notes.quiet());
	if (app.physics.isMusicPlaying != headphones || app.physics.isMeetingOvertime != overtime) {
		app.physics.isMusicPlaying = headphones;
		app.physics.isMeetingOvertime = overtime;
		app.forceRedraw = true;
		app.nextFrameTime = std::min(app.nextFrameTime, now);
	}

	const bool canChange = app.isVisible && !app.screensAsleep && !app.sessionSuspended &&
		!app.inContextMenu && !app.isDragging && !app.peekDragging && !app.isRotating && !app.settings.isEditMode;
	const auto change = app.meetingVisibility.update(app.settings.autoTuckInMeeting,
		active, (flags & MeetingTuckReady) != 0, app.isTucked, canChange);
	if (change != MeetingVisibility::Change::None) setPeek(app, change == MeetingVisibility::Change::Tuck);

	if ((flags & MeetingAccessDenied) != 0 && !app.audioWarningShown) {
		app.audioWarningShown = true;
		showTrayBalloon(app, app.settings.isEnglish ? L"Cat audio setup" : L"Cat 暂时无法检测播放声音",
			app.settings.isEnglish
				? L"Select a playback device in Settings > System > Sound. If access is managed, ask IT to check playback access."
				: L"请在「设置 → 系统 → 声音」选择播放设备。若公司策略限制访问，请联系 IT 检查。");
	}
}

DWORD WINAPI pollMeetingAudioThread(LPVOID param) {
	std::unique_ptr<AudioRef> owner(static_cast<AudioRef*>(param));
	AudioMonitor& app = **owner;
	const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	const bool comReady = SUCCEEDED(comResult) || comResult == RPC_E_CHANGED_MODE;
	MeetingAudioTimeline timeline;
	uint32_t previousGeneration = 0;
	AcquireSRWLockExclusive(&app.audioThreadMu);
	while (!app.audioThreadStop.load()) {
		while (!(app.audioThreadStop.load() || app.audioPollingEnabled.load())) {
			SleepConditionVariableSRW(&app.audioThreadCv, &app.audioThreadMu, INFINITE, 0);
		}
		if (app.audioThreadStop.load()) break;
		const uint32_t generation = app.audioGeneration.load();
		if (generation != previousGeneration) {
			timeline = {};
			previousGeneration = generation;
		}

		ReleaseSRWLockExclusive(&app.audioThreadMu);
		const auto sample = comReady
			? meeting_audio::sampleExternalPlayback(app.keySound.isHoldingDevice())
			: meeting_audio::Sample{};
		const double now = nowSeconds();
		timeline.update(now, sample.playing, sample.sessionActive);
		unsigned flags = 0;
		if (timeline.meetingActive()) flags |= MeetingActive;
		if (timeline.headphonesOn()) flags |= MeetingHeadphones;
		if (timeline.shouldAutoTuck(now)) flags |= MeetingTuckReady;
		if (timeline.overtime(now)) flags |= MeetingOvertime;
		if (sample.accessDenied) flags |= MeetingAccessDenied;
		if (sample.playing) flags |= MeetingSound;
		app.audioObservation.store((static_cast<uint64_t>(generation) << 32) | flags);
		AcquireSRWLockExclusive(&app.audioThreadMu);

		const ULONGLONG deadline = GetTickCount64() + 250;
		while (!(app.audioThreadStop.load() || app.audioGeneration.load() != generation)) {
			const ULONGLONG cur = GetTickCount64();
			if (cur >= deadline) break;
			SleepConditionVariableSRW(&app.audioThreadCv, &app.audioThreadMu, static_cast<DWORD>(deadline - cur), 0);
		}
	}
	ReleaseSRWLockExclusive(&app.audioThreadMu);
	if (SUCCEEDED(comResult)) CoUninitialize();
	return 0;
}

void housekeeping(AppState& app) {
	double now = nowSeconds();
	if (now < app.nextHousekeepingTime) return;
	syncSharing(app);
	app.nextHousekeepingTime = now + 0.5;
	if (!app.hwnd) return;
	if (!app.trayIconRegistered) registerTrayIcon(app);

	if (!app.input.isRawInputRegistered && !app.inputWarningShown) {
		app.inputWarningShown = true;
		showTrayBalloon(app, app.settings.isEnglish ? L"Cat input setup" : L"Cat 暂时无法感应键盘",
			app.settings.isEnglish
				? L"Use desktop CIMI in your signed-in Windows session. If company policy blocks Cat.exe, ask IT to approve it."
				: L"请在已登录的 Windows 桌面运行 CIMI。若公司策略拦截 Cat.exe，请联系 IT 放行。");
	}
	bool fullscreenFg = isForegroundFullscreen(app.hwnd);
	app.interactionFullscreen = fullscreenFg;

	if (app.isVisible && app.settings.autoHideFullscreen) {
		if (fullscreenFg) {
			if (!app.hiddenByFullscreen) {
				app.hiddenByFullscreen = true;
				dismissAnnouncements(app);
				app.keySound.pause();
				ShowWindow(app.hwnd, SW_HIDE);
			}
		} else if (app.hiddenByFullscreen) {
			app.hiddenByFullscreen = false;
			skipCurrentHour(app);
			if (!app.shielded() && !app.screensAsleep && !app.sessionSuspended) {
				ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);
				app.lastTickTime = now;
				app.lastRenderTime = now;
				assertTopmost(app);
			}
		}
	} else if (app.hiddenByFullscreen) {
		app.hiddenByFullscreen = false;
		skipCurrentHour(app);
		if (app.isVisible && !app.shielded() && !app.sessionSuspended && !app.screensAsleep) {
			ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);
			app.lastTickTime = now;
			app.lastRenderTime = now;
			assertTopmost(app);
		}
	}

	updateMeetingPresentation(app, now);
	const bool effectivelyVisible = app.isVisible && !app.hiddenByFullscreen && !app.shielded() && !app.screensAsleep && !app.sessionSuspended;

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

void refreshSettingsWindow(AppState& app);

bool importSkinFile(AppState& app, const std::wstring& path) {
	std::string id, error;
	std::wstring base = path.substr(path.find_last_of(L"\\/") == std::wstring::npos ? 0 : path.find_last_of(L"\\/") + 1);
	if (!app.skins.importFile(path, id, error)) {
		std::wstring msg = L"「" + base + L"」：" + utf8ToWide(error);
		MessageBoxW(app.menuOwnerHwnd, msg.c_str(), L"无法导入这个皮肤", MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND);
		return false;
	}
	app.settings.overrideSkinIris = false;
	app.settings.customSkin = id;
	app.desk.needsLayout=true;
	app.settings.saveToRegistry();
	const SkinSpec* s = app.skins.find(id);
	std::wstring msg = L"✓ 已换上「" + (s ? utf8ToWide(s->name) : std::wstring(L"新皮肤")) + L"」";
	if (s && !s->author.empty()) msg += L"（作者：" + utf8ToWide(s->author) + L"）";
	if (s) {
		int dup = 0;
		for (const auto& item : app.skins.skins) if (item.name == s->name) ++dup;
		if (dup > 1) msg += L" · 存在同名皮肤，已附加短编号区分";
	}
	showTrayBalloon(app, app.settings.isEnglish ? L"Cat Skin" : L"Cat 皮肤", msg.c_str());
	return true;
}

bool importKeyboardSkinFile(AppState& app, const std::wstring& path) {
	std::string id, error;
	size_t slash = path.find_last_of(L"\\/");
	std::wstring base = path.substr(slash == std::wstring::npos ? 0 : slash + 1);
	if (!app.kbLibrary.importFile(path, id, error)) {
		std::wstring msg = L"「" + base + L"」：" + utf8ToWide(error);
		MessageBoxW(app.menuOwnerHwnd, msg.c_str(),
					app.settings.isEnglish ? L"Failed to Import Keyboard Skin" : L"无法导入这个键盘皮肤",
					MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND);
		return false;
	}
	app.settings.customKeyboard = id;
	app.settings.saveToRegistry();
	const KeyboardSkinSpec* kb = app.kbLibrary.find(id);
	std::wstring msg = L"✓ 已换上键盘皮肤「" + (kb ? utf8ToWide(kb->name) : std::wstring(L"新键盘")) + L"」";
	if (kb && !kb->author.empty()) msg += L"（作者：" + utf8ToWide(kb->author) + L"）";
	showTrayBalloon(app, app.settings.isEnglish ? L"Cat Keyboard Skin" : L"Cat 键盘皮肤", msg.c_str());
	return true;
}

bool hasExtensionIgnoreCase(const std::wstring& path, const wchar_t* targetExt) {
	size_t slash = path.find_last_of(L"\\/");
	size_t dot = path.find_last_of(L'.');
	if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash)) return false;
	return _wcsicmp(path.c_str() + dot + 1, targetExt) == 0;
}

void deskResult(AppState& app,catdesk::Result result,bool manual){
	using R=catdesk::Result;
	if(!manual && result==R::Old)return;
	const bool en=app.settings.isEnglish;
	if(result==R::Applied){
		app.wall.workspaceChanged();
		if(app.physics.secret.id==catdesk::CarePose)app.physics.secret={};
		app.forceRedraw=true;app.nextFrameTime=0;
	}
	const wchar_t* text=nullptr;
	switch(result){
		case R::Applied:text=en?L"Saved on this PC. Drag an item to move it.":L"已应用到本机，可在桌面拖动摆件。";break;
		case R::NoRoom:text=en?L"Put away an item or move a skin prop and try again.":L"这里放不下，请先收起一件或移开皮肤上的摆件。";break;
		case R::Storage:case R::Locked:text=en?L"Could not save. The previous arrangement is intact.":L"未能保存，原来的工位已保留。";break;
		case R::Old:text=en?L"Already applied or superseded. Your desk is unchanged.":L"已应用过或有更新的布置，工位保持原样。";break;
		default:text=en?L"Reopen the local workshop to create a new .catdesk.":L"请从当前工坊重新生成 .catdesk 文件。";break;
	}
	if(!app.shielded()&&!app.sessionSuspended&&!app.screensAsleep&&!app.screenshotAvoidance.isAvoiding())
		showTrayBalloon(app,en?L"Cat workspace":L"Cat 工位布置",text);
}
void importDesk(AppState& app,const std::wstring& path){
	app.desk.useSkin(activeSkin(app));
	deskResult(app,app.desk.receive(path,false),true);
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
	bool imported = false;
	for (const auto& f : files) {
		if (hasExtensionIgnoreCase(f,L"catdesk")) {
			importDesk(app,f);
		} else if (app.libraries.pending()) {
			showTrayBalloon(app, L"Cat", app.settings.isEnglish ? L"Skins are loading. Try importing again shortly." : L"皮肤正在加载，请稍后再导入。");
			break;
		} else if (KeyboardSkinLibrary::looksLikeKeyboardFile(f)) {
			imported = importKeyboardSkinFile(app, f) || imported;
		} else if (hasExtensionIgnoreCase(f, L"kurocat")) {
			imported = importSkinFile(app, f) || imported;
		}
	}
	if (imported) refreshSettingsWindow(app);
}

static std::wstring queryDefaultBrowserExe() {
	using AssocQueryStringWFn = decltype(&AssocQueryStringW);
	HMODULE shlwapi = LoadLibraryW(L"shlwapi.dll");
	if (!shlwapi) return {};
	auto query = reinterpret_cast<AssocQueryStringWFn>(
		reinterpret_cast<void*>(GetProcAddress(shlwapi, "AssocQueryStringW")));
	std::wstring exe;
	if (query) {
		for (const wchar_t* scheme : {L"https", L"http"}) {
			DWORD len = 0;
			query(ASSOCF_IS_PROTOCOL, ASSOCSTR_EXECUTABLE, scheme, L"open", nullptr, &len);
			if (len > 1 && len < 32768) {
				std::wstring buf(len, L'\0');
				if (SUCCEEDED(query(ASSOCF_IS_PROTOCOL, ASSOCSTR_EXECUTABLE, scheme, L"open", buf.data(), &len))) {
					buf.resize(wcslen(buf.c_str()));
					const DWORD attrs = GetFileAttributesW(buf.c_str());
					if (attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY)) {
						exe = std::move(buf);
						break;
					}
				}
			}
		}
	}
	FreeLibrary(shlwapi);
	if (!exe.empty()) {
		std::wstring lower = exe;
		for (wchar_t& ch : lower) ch = static_cast<wchar_t>(towlower(ch));
		if (lower.find(L"rundll32.exe") != std::wstring::npos ||
			lower.find(L"explorer.exe") != std::wstring::npos) {
			return {};
		}
	}
	return exe;
}

void openOfflineSkinWorkshop(AppState& app) {
	const std::wstring exePath = windows_startup::currentExecutablePath();
	const auto check = windows_release::inspectLocalWorkshop(exePath, windows_release::kOfflineWorkshopVersion);
	if (check.status != windows_release::WorkshopStatus::Ok) {
		const std::wstring msg = windows_release::formatWorkshopErrorMessage(check, app.settings.isEnglish);
		MessageBoxW(app.hwnd,
			msg.c_str(),
			app.settings.isEnglish ? L"Offline Skin Workshop Verification Failed" : L"无法打开本目录皮肤离线工厂",
			MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
		return;
	}

	wchar_t resolved[32768]{};
	const DWORD fullLen = GetFullPathNameW(check.indexPath.c_str(), ARRAYSIZE(resolved), resolved, nullptr);
	const std::wstring fullPath = (fullLen > 0 && fullLen < ARRAYSIZE(resolved))
		? std::wstring(resolved, fullLen)
		: check.indexPath;

	app.desk.load();app.desk.useSkin(activeSkin(app));
	std::wstring fileUrl = windows_release::buildWorkshopFileUrl(fullPath, windows_release::kOfflineWorkshopVersion);
	if(!fileUrl.empty())fileUrl+=(app.settings.isEnglish?L"&lang=en":L"&lang=zh")+app.desk.open(nowSeconds(),-1);
	const std::wstring browserExe = queryDefaultBrowserExe();
	if (!browserExe.empty() && !fileUrl.empty()) {
		const std::wstring args = L"\"" + fileUrl + L"\"";
		const auto res = ShellExecuteW(app.hwnd, L"open", browserExe.c_str(), args.c_str(), nullptr, SW_SHOWNORMAL);
		if (reinterpret_cast<INT_PTR>(res) > 32) return;
	}
	if (!fileUrl.empty()) {
		const auto urlRes = ShellExecuteW(app.hwnd, L"open", fileUrl.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		if (reinterpret_cast<INT_PTR>(urlRes) > 32) return;
	}
	const auto result = ShellExecuteW(app.hwnd, L"open", fullPath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	if (reinterpret_cast<INT_PTR>(result) > 32) return;

	const std::wstring fallbackMsg = app.settings.isEnglish
		? (L"Failed to launch a browser for:\n" + fullPath + L"\n\nPlease set a default web browser or open this file directly in Edge/Chrome.")
		: (L"无法调用浏览器打开本目录工坊：\n" + fullPath + L"\n\n请先设置默认浏览器，或直接用 Edge / Chrome 打开该文件。");
	MessageBoxW(app.hwnd,
		fallbackMsg.c_str(),
		app.settings.isEnglish ? L"Couldn’t Open the Offline Skin Workshop" : L"无法打开皮肤离线工厂",
		MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
}

void chooseSkinFile(AppState& app) {
	typedef BOOL (WINAPI *GetOpenFileNameFn)(LPOPENFILENAMEW);
	HMODULE dlg = LoadLibraryW(L"comdlg32.dll");
	auto getOpen = dlg ? (GetOpenFileNameFn)(void*)GetProcAddress(dlg, "GetOpenFileNameW") : nullptr;
	if (!getOpen) {
		if (dlg) FreeLibrary(dlg);
		MessageBoxW(app.hwnd, app.settings.isEnglish ? L"Drop the .kurocat or .catdesk file onto Cat." : L"无法打开文件选择框，请把 .kurocat 或 .catdesk 文件拖到小猫身上。", L"Cat 皮肤", MB_OK | MB_ICONWARNING);
		return;
	}
	wchar_t file[MAX_PATH * 4] = {0};
	OPENFILENAMEW ofn = {};
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = app.hwnd;
	ofn.lpstrFilter = app.settings.isEnglish ?
		L"Cat skins and workspaces\0*.kurocat;*.catdesk\0All files\0*.*\0" :
		L"Cat 皮肤与工位布置\0*.kurocat;*.catdesk\0所有文件\0*.*\0";
	ofn.lpstrFile = file;
	ofn.nMaxFile = (DWORD)(sizeof(file) / sizeof(file[0]));
	ofn.lpstrTitle = app.settings.isEnglish ? L"Import Skin or Workspace" : L"导入猫咪皮肤或工位布置";
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER | OFN_NOCHANGEDIR;
	BOOL ok = getOpen(&ofn);
	FreeLibrary(dlg);
	if (ok) {
		if (hasExtensionIgnoreCase(file,L"catdesk")) importDesk(app,file);
		else if (KeyboardSkinLibrary::looksLikeKeyboardFile(file)) importKeyboardSkinFile(app, file);
		else importSkinFile(app, file);
	}
}

void refreshSettingsWindow(AppState& app);

namespace settings_ui {
bool isWindowsDarkMode();
void applyDwmDarkTitleBar(HWND hwnd, bool dark);
}

struct RenameDialogState {
	std::wstring value;
	bool accepted = false;
	bool done = false;
	bool dark = false;
	bool allowEmpty = false;
	bool remove = false;
	float scale = 1.0f;
	HWND editHwnd = nullptr;
	HWND okBtn = nullptr;
	HWND cancelBtn = nullptr;
	HFONT titleFont = nullptr;
	HFONT hintFont = nullptr;
	HFONT bodyFont = nullptr;
	HFONT boldFont = nullptr;
	HBRUSH bgBrush = nullptr;
	HBRUSH fieldBrush = nullptr;
};

static LRESULT CALLBACK renameBtnHoverProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
										 UINT_PTR id, DWORD_PTR) {
	if (msg == WM_NCDESTROY) {
		RemovePropW(hwnd, L"CatCtrlHover");
		RemoveWindowSubclass(hwnd, renameBtnHoverProc, id);
		return DefSubclassProc(hwnd, msg, wp, lp);
	}
	if (msg == WM_MOUSEMOVE) {
		if (!GetPropW(hwnd, L"CatCtrlHover")) {
			SetPropW(hwnd, L"CatCtrlHover", reinterpret_cast<HANDLE>(1));
			TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
			TrackMouseEvent(&tme);
			InvalidateRect(hwnd, nullptr, FALSE);
		}
	} else if (msg == WM_MOUSELEAVE) {
		RemovePropW(hwnd, L"CatCtrlHover");
		InvalidateRect(hwnd, nullptr, FALSE);
	}
	return DefSubclassProc(hwnd, msg, wp, lp);
}

static bool renameHasNonBlankText(HWND edit) {
	if (!edit) return false;
	wchar_t buf[128]{};
	GetWindowTextW(edit, buf, ARRAYSIZE(buf));
	for (const wchar_t* p = buf; *p; ++p) {
		if (!std::iswspace(*p)) return true;
	}
	return false;
}

static LRESULT CALLBACK RenameDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	auto* st = reinterpret_cast<RenameDialogState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
	switch (msg) {
		case WM_NCCREATE: {
			auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
			SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
			return TRUE;
		}
		case WM_ERASEBKGND:
			if (st && st->bgBrush) {
				RECT rc{};
				GetClientRect(hwnd, &rc);
				FillRect(reinterpret_cast<HDC>(wParam), &rc, st->bgBrush);
				return TRUE;
			}
			break;
		case WM_PAINT: {
			PAINTSTRUCT ps{};
			HDC hdc = BeginPaint(hwnd, &ps);
			if (st) {
				using namespace settings_appearance;
				const auto theme = colors(st->dark);
				const float k = st->scale;
				RECT client{};
				GetClientRect(hwnd, &client);
				fill(hdc, client, theme.canvas);
				Gdiplus::Graphics g(hdc);
				g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
				rounded(g,.5f,.5f,client.right-1.f,client.bottom-1.f,13*k,theme.canvas,theme.border,1.f);
				const bool editing = st->editHwnd && GetFocus() == st->editHwnd;
				rounded(g, 20.0f * k + 0.5f, 62.0f * k + 0.5f, 324.0f * k - 1.0f, 34.0f * k - 1.0f,
						8.0f * k, st->remove ? theme.card : theme.field, editing ? theme.accent : theme.border,
						editing ? 1.5f * k : 1.0f);
			}
			EndPaint(hwnd, &ps);
			return 0;
		}
		case WM_NCHITTEST: {
			auto hit=DefWindowProcW(hwnd,msg,wParam,lParam);
			return hit==HTCLIENT?HTCAPTION:hit;
		}
		case WM_CTLCOLORSTATIC:
			if (st) {
				const auto theme = settings_appearance::colors(st->dark);
				HDC dc = reinterpret_cast<HDC>(wParam);
				const int cid = GetDlgCtrlID(reinterpret_cast<HWND>(lParam));
				SetBkMode(dc, TRANSPARENT);
				SetBkColor(dc, theme.canvas);
				SetTextColor(dc, cid == 1003 ? theme.muted : theme.text);
				if(cid==1004){SetBkColor(dc,theme.field);return reinterpret_cast<LRESULT>(st->fieldBrush);}
				return reinterpret_cast<LRESULT>(st->bgBrush);
			}
			break;
		case WM_CTLCOLOREDIT:
			if (st) {
				const auto theme = settings_appearance::colors(st->dark);
				HDC dc = reinterpret_cast<HDC>(wParam);
				SetBkMode(dc, OPAQUE);
				SetBkColor(dc, theme.field);
				SetTextColor(dc, theme.text);
				return reinterpret_cast<LRESULT>(st->fieldBrush);
			}
			break;
		case WM_DRAWITEM: {
			const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
			if (!st || !item || item->CtlType != ODT_BUTTON) break;
			using namespace settings_appearance;
			const auto theme = colors(st->dark);
			const float k = st->scale;
			RECT r = item->rcItem;
			fill(item->hDC, r, theme.canvas);
			const bool primary = item->CtlID == IDOK;
			const bool disabled = (item->itemState & ODS_DISABLED) != 0;
			const bool selected = (item->itemState & ODS_SELECTED) != 0;
			const bool focused = (item->itemState & ODS_FOCUS) != 0;
			const bool hovered = isControlHovered(item->hwndItem);

			COLORREF bg = theme.card;
			COLORREF fg = theme.text;
			COLORREF border = focused ? theme.accent : theme.border;
			if (disabled) {
				bg = primary ? theme.switchOff : theme.canvas;
				fg = theme.muted;
				border = theme.border;
			} else if (primary) {
				bg = st->remove ? (selected ? RGB(157,35,34) : hovered ? RGB(184,45,44) : RGB(206,57,53))
												: (selected || hovered ? theme.accentHover : theme.accent);
				fg = st->remove ? RGB(255,255,255) : theme.accentText;
				border = focused ? theme.text : bg;
			} else {
				bg = selected ? theme.pressed : hovered ? theme.hover : theme.card;
				fg = theme.text;
				border = (focused || hovered) ? theme.accent : theme.border;
			}
			{
				Gdiplus::Graphics g(item->hDC);
				g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
				rounded(g, r.left + 0.75f, r.top + 0.75f, r.right - r.left - 1.5f,
						r.bottom - r.top - 1.5f, 8.0f * k, bg, border,
						focused ? 1.5f * k : 1.0f);
			}
			wchar_t caption[64]{};
			GetWindowTextW(item->hwndItem, caption, ARRAYSIZE(caption));
			r.left += static_cast<LONG>(std::lround(6 * k));
			r.right -= static_cast<LONG>(std::lround(6 * k));
			drawText(item->hDC, primary ? st->boldFont : st->bodyFont, caption, r, fg, DT_CENTER);
			return TRUE;
		}
		case WM_COMMAND: {
			const int id = LOWORD(wParam);
			const int code = HIWORD(wParam);
			if (id == 1001 && st) {
				if (code == EN_SETFOCUS || code == EN_KILLFOCUS) {
					InvalidateRect(hwnd, nullptr, FALSE);
				} else if (code == EN_CHANGE && !st->allowEmpty && st->okBtn) {
					const BOOL canSave = renameHasNonBlankText(st->editHwnd) ? TRUE : FALSE;
					if (IsWindowEnabled(st->okBtn) != canSave) {
						EnableWindow(st->okBtn, canSave);
						InvalidateRect(st->okBtn, nullptr, FALSE);
					}
				}
				return 0;
			}
			if (id == IDOK && st) {
				if (!st->allowEmpty && !renameHasNonBlankText(st->editHwnd)) return 0;
				wchar_t buf[128]{};
				if(!st->remove){
					if(!st->editHwnd)return 0;
					GetWindowTextW(st->editHwnd, buf, ARRAYSIZE(buf));
					st->value = buf;
				}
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
		case WM_DESTROY:
			if (st) st->done = true;
			return 0;
	}
	return DefWindowProcW(hwnd, msg, wParam, lParam);
}

bool promptRenameDialog(HWND owner, bool english, const wchar_t* title, const wchar_t* prompt,
						const wchar_t* hint, std::wstring& value, int maxLength, bool allowEmpty, bool remove=false) {
	static bool registered = false;
	constexpr const wchar_t* clsName = L"KuroCatRenameModalDlg";
	HINSTANCE inst = GetModuleHandleW(nullptr);
	if (!registered) {
		WNDCLASSEXW wc{};
		wc.cbSize = sizeof(wc);
		wc.lpfnWndProc = RenameDlgProc;
		wc.hInstance = inst;
		wc.lpszClassName = clsName;
		wc.hbrBackground = nullptr;
		wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		registered = RegisterClassExW(&wc) != 0;
	}

	const HMONITOR monitor = owner && IsWindow(owner)
		? MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST)
		: MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
	MONITORINFO monitorInfo{};
	monitorInfo.cbSize = sizeof(monitorInfo);
	RECT work{};
	if (GetMonitorInfoW(monitor, &monitorInfo)) work = monitorInfo.rcWork;
	else SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);

	const float scale = std::max(0.85f, monitorDpiScale(monitor));
	const auto px = [scale](int v) { return static_cast<int>(std::lround(v * scale)); };

	RenameDialogState st;
	st.value = value;
	st.dark = settings_ui::isWindowsDarkMode();
	st.remove=remove;
	st.allowEmpty = allowEmpty;
	st.scale = scale;

	const auto theme = settings_appearance::colors(st.dark);
	st.bgBrush = CreateSolidBrush(theme.canvas);
	st.fieldBrush = CreateSolidBrush(remove?theme.card:theme.field);
	const wchar_t* face = english ? L"Segoe UI" : paw::paper::cjkFace();
	const auto makeFont = [&](int size, int weight) {
		return CreateFontW(-px(size), 0, 0, 0, weight, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
			DEFAULT_PITCH | FF_SWISS, face);
	};
	st.titleFont = makeFont(17, FW_SEMIBOLD);
	st.hintFont = makeFont(12, FW_NORMAL);
	st.bodyFont = makeFont(14, FW_NORMAL);
	st.boldFont = makeFont(14, FW_SEMIBOLD);

	const int clientW = px(364);
	const int clientH = px(158);
	const DWORD dlgStyle = WS_POPUP | WS_CLIPCHILDREN;
	const DWORD dlgExStyle = WS_EX_CONTROLPARENT;
	RECT frame{0, 0, clientW, clientH};
	AdjustWindowRectEx(&frame, dlgStyle, FALSE, dlgExStyle);
	const int roughW = frame.right - frame.left;
	const int roughH = frame.bottom - frame.top;

	HWND dlg = CreateWindowExW(
		dlgExStyle, clsName, title, dlgStyle,
		work.left + (work.right - work.left - roughW) / 2,
		work.top + (work.bottom - work.top - roughH) / 2,
		roughW, roughH, owner, nullptr, inst, &st);
	if (!dlg) {
		if (st.bgBrush) DeleteObject(st.bgBrush);
		if (st.fieldBrush) DeleteObject(st.fieldBrush);
		for (HFONT f : {st.titleFont, st.hintFont, st.bodyFont, st.boldFont}) if (f) DeleteObject(f);
		return false;
	}

	settings_ui::applyDwmDarkTitleBar(dlg, st.dark);
	{
		RECT cr{}, wr{};
		GetClientRect(dlg, &cr);
		GetWindowRect(dlg, &wr);
		const int addW = std::max(0, clientW - static_cast<int>(cr.right));
		const int addH = std::max(0, clientH - static_cast<int>(cr.bottom));
		const int ww = (wr.right - wr.left) + addW;
		const int wh = (wr.bottom - wr.top) + addH;
		int targetX = work.left + (work.right - work.left - ww) / 2;
		int targetY = work.top + (work.bottom - work.top - wh) / 2;
		if (owner && IsWindow(owner) && IsWindowVisible(owner)) {
			RECT ownerRc{};
			if (GetWindowRect(owner, &ownerRc)) {
				targetX = (ownerRc.left + ownerRc.right - ww) / 2;
				targetY = (ownerRc.top + ownerRc.bottom - wh) / 2;
			}
		}
		targetX = std::clamp(targetX, static_cast<int>(work.left),
							static_cast<int>(std::max(work.left, work.right - ww)));
		targetY = std::clamp(targetY, static_cast<int>(work.top),
							static_cast<int>(std::max(work.top, work.bottom - wh)));
		SetWindowPos(dlg, HWND_TOP, targetX, targetY, ww, wh, SWP_NOACTIVATE);
		cat_surface::roundWindow(dlg,st.scale);
	}

	HWND promptLbl = CreateWindowExW(0, L"STATIC", prompt, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
		px(20), px(16), px(324), px(20), dlg, reinterpret_cast<HMENU>(1002), inst, nullptr);
	HWND hintLbl = CreateWindowExW(0, L"STATIC", hint, WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS,
		px(20), px(38), px(324), px(18), dlg, reinterpret_cast<HMENU>(1003), inst, nullptr);
	HWND skinLabel = remove ? CreateWindowExW(0,L"STATIC",st.value.c_str(),
			WS_CHILD|WS_VISIBLE|SS_LEFT|SS_NOPREFIX|SS_ENDELLIPSIS|SS_CENTERIMAGE,
			px(30),px(65),px(304),px(28),dlg,reinterpret_cast<HMENU>(1004),inst,nullptr) : nullptr;
	if(!remove)st.editHwnd = CreateWindowExW(0, L"EDIT", st.value.c_str(),
		WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
		px(30), px(70), px(304), px(20), dlg, reinterpret_cast<HMENU>(1001), inst, nullptr);
	st.cancelBtn = CreateWindowExW(0, L"BUTTON", english ? L"Cancel" : L"\u53D6\u6D88",
		WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
		px(166), px(112), px(84), px(30), dlg, reinterpret_cast<HMENU>(IDCANCEL), inst, nullptr);
	st.okBtn = CreateWindowExW(0, L"BUTTON", remove ? (english ? L"Delete" : L"删除") : (english ? L"Save" : L"保存"),
		WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
		px(260), px(112), px(84), px(30), dlg, reinterpret_cast<HMENU>(IDOK), inst, nullptr);

	SendMessageW(promptLbl, WM_SETFONT, reinterpret_cast<WPARAM>(st.titleFont), TRUE);
	SendMessageW(hintLbl, WM_SETFONT, reinterpret_cast<WPARAM>(st.hintFont), TRUE);
	SendMessageW(remove?skinLabel:st.editHwnd, WM_SETFONT, reinterpret_cast<WPARAM>(st.bodyFont), TRUE);
	SendMessageW(st.cancelBtn, WM_SETFONT, reinterpret_cast<WPARAM>(st.bodyFont), TRUE);
	SendMessageW(st.okBtn, WM_SETFONT, reinterpret_cast<WPARAM>(st.boldFont), TRUE);
	if (st.cancelBtn) SetWindowSubclass(st.cancelBtn, renameBtnHoverProc, 1, 0);
	if (st.okBtn) SetWindowSubclass(st.okBtn, renameBtnHoverProc, 2, 0);
	if (st.editHwnd) {
		SendMessageW(st.editHwnd, EM_SETLIMITTEXT, static_cast<WPARAM>(maxLength), 0);
		SendMessageW(st.editHwnd, EM_SETSEL, 0, -1);
	}
	if (!allowEmpty && st.okBtn && !renameHasNonBlankText(st.editHwnd)) {
		EnableWindow(st.okBtn, FALSE);
	}

	const bool disabledOwner = owner && IsWindow(owner) && IsWindowEnabled(owner);
	if (disabledOwner) EnableWindow(owner, FALSE);
	ShowWindow(dlg, SW_SHOWNORMAL);
	SetForegroundWindow(dlg);
	if(remove) SetFocus(st.cancelBtn);
	if (st.editHwnd) {
		SetFocus(st.editHwnd);
		SendMessageW(st.editHwnd, EM_SETSEL, 0, -1);
	}

	MSG m{};
	BOOL messageResult = TRUE;
	while (!st.done && (messageResult = GetMessageW(&m, nullptr, 0, 0)) > 0) {
		if (m.message == WM_KEYDOWN && (m.hwnd == dlg || IsChild(dlg, m.hwnd))) {
			if (m.wParam == VK_ESCAPE) {
				PostMessageW(dlg, WM_COMMAND, IDCANCEL, 0);
				continue;
			}
			if (m.wParam == VK_RETURN) {
				const bool onCancel = remove ? GetFocus()!=st.okBtn : GetFocus()==st.cancelBtn;
				PostMessageW(dlg, WM_COMMAND, onCancel ? IDCANCEL : IDOK, 0);
				continue;
			}
		}
		if (!IsDialogMessageW(dlg, &m)) {
			TranslateMessage(&m);
			DispatchMessageW(&m);
		}
	}

	if (IsWindow(dlg)) DestroyWindow(dlg);
	if (disabledOwner && IsWindow(owner)) {
		EnableWindow(owner, TRUE);
		SetForegroundWindow(owner);
	}
	if (st.bgBrush) DeleteObject(st.bgBrush);
	if (st.fieldBrush) DeleteObject(st.fieldBrush);
	for (HFONT f : {st.titleFont, st.hintFont, st.bodyFont, st.boldFont}) if (f) DeleteObject(f);
	if (messageResult == 0) PostQuitMessage(static_cast<int>(m.wParam));

	if (!st.accepted) return false;
	value = std::move(st.value);
	return true;
}

bool promptRenamePet(AppState& app) {
	const bool en = app.settings.isEnglish;
	HWND owner = app.settingsWnd && IsWindow(app.settingsWnd) ? app.settingsWnd : app.menuOwnerHwnd;
	std::wstring nextName = app.settings.petName;
	if (!promptRenameDialog(
			owner, en,
			en ? L"Rename Pet" : L"\u91CD\u547D\u540D\u684C\u5BA0",
			en ? L"Pet Name" : L"\u684C\u5BA0\u540D\u5B57",
			en ? L"Up to 16 chars \u00B7 Leave blank for \u4E8C\u72D7; syncs CIMI on save"
			 : L"\u6700\u591A 16 \u5B57 \u00B7 \u7559\u7A7A\u6062\u590D\u300C\u4E8C\u72D7\u300D\uFF0C\u4FDD\u5B58\u540E\u540C\u6B65 CIMI \u53E3\u4EE4",
			nextName, static_cast<int>(CatSettings::maxPetNameLength), /*allowEmpty=*/true)) {
		return false;
	}

	if (!app.settings.setPetName(nextName)) {
		MessageBoxW(owner, en ? L"Could not save the pet name." : L"\u684C\u5BA0\u540D\u5B57\u4FDD\u5B58\u5931\u8D25\u3002",
					L"Cat", MB_OK | MB_ICONWARNING);
		return false;
	}
	const auto sync = cimi::syncInstalledSkillName(app.settings.petName, CatSettings::defaultPetName);
	refreshSettingsWindow(app);
	if (sync == cimi::SkillSync::failed) {
		MessageBoxW(owner,
			en ? L"The name was saved, but the installed CIMI skill description could not be updated. You can still say \u4E8C\u72D7."
			 : L"\u540D\u5B57\u5DF2\u4FDD\u5B58\uFF0CCIMI \u7684\u6280\u80FD\u63CF\u8FF0\u6682\u65F6\u672A\u80FD\u66F4\u65B0\u3002\u4ECD\u53EF\u7528\u300C\u4E8C\u72D7\u300D\u5524\u9192\u3002",
			L"Cat", MB_OK | MB_ICONINFORMATION);
	}
	return true;
}

bool promptRenameSkin(AppState& app, std::string id) {
	const SkinSpec* s = app.skins.find(id);
	if (!s) return false;
	const bool en = app.settings.isEnglish;
	HWND owner = app.settingsWnd && IsWindow(app.settingsWnd) ? app.settingsWnd : app.menuOwnerHwnd;
	std::wstring nextName = utf8ToWide(s->name);
	if (!promptRenameDialog(
			owner, en,
			en ? L"Rename Skin" : L"\u91CD\u547D\u540D\u76AE\u80A4",
			en ? L"Skin Name" : L"\u76AE\u80A4\u540D\u79F0",
			en ? L"Up to 40 chars \u00B7 Updates the skin list right away"
			 : L"\u6700\u591A 40 \u5B57 \u00B7 \u4FDD\u5B58\u540E\u7ACB\u5373\u66F4\u65B0\u76AE\u80A4\u5217\u8868\u540D\u79F0",
			nextName, 40, /*allowEmpty=*/false)) {
		return false;
	}

	std::string newNameUtf8 = wideToUtf8(nextName);
	std::string newId, err;
	if (!app.skins.rename(id, newNameUtf8, newId, err)) {
		MessageBoxW(owner, utf8ToWide(err).c_str(),
					en ? L"Rename Failed" : L"\u91CD\u547D\u540D\u5931\u8D25", MB_OK | MB_ICONWARNING);
		return false;
	}
	if (app.settings.customSkin == id) {
		app.settings.customSkin = newId;
		app.settings.saveToRegistry();
	}
	refreshSettingsWindow(app);
	return true;
}

void confirmDeleteSkin(AppState& app) {
	const auto id = app.settings.customSkin;
	const auto* skin = app.skins.find(id);
	if (!skin || !app.skins.canDelete(id)) return;

	const bool en = app.settings.isEnglish;
	auto name = utf8ToWide(app.skins.displayName(*skin));
	if(!promptRenameDialog(app.settingsWnd,en,en ? L"Delete Skin" : L"删除皮肤",
			en ? L"Permanently delete this skin?" : L"永久删除这款皮肤？",
			en ? L"Only the copy in Cat will be removed." : L"仅移除 Cat 中的副本，原文件仍可重新导入。",
			name,0,true,true))return;
	if (!app.skins.remove(id)) {
		MessageBoxW(app.settingsWnd, en ? L"Couldn’t delete this skin." : L"无法删除这款皮肤。",
					en ? L"Delete Skin" : L"删除皮肤", MB_OK | MB_ICONWARNING);
		refreshSettingsWindow(app);
		return;
	}
	app.settings.customSkin.clear();
	app.settings.overrideSkinIris = false;
	app.settings.saveToRegistry();
	app.forceRedraw = true;
	refreshSettingsWindow(app);
}

namespace settings_ui {
enum CtrlId : int {
	ID_COAT_COMBO = 2001,
	ID_BTN_RENAME_SKIN,
	ID_BTN_DELETE_SKIN,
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
	ID_CHK_MEETING_TUCK,
	ID_CHK_MEETING_MUTE,
	ID_CHK_ALWAYS_HUNT,
	ID_KEY_SOUND,
	ID_KEY_SOUND_VOLUME,
	ID_KEY_SOUND_VALUE,
	ID_PURR_MODE,
	ID_PURR_VOLUME,
	ID_PURR_VALUE,
	ID_HEADER_TITLE,
	ID_LBL_COAT,
	ID_LBL_KB,
	ID_LBL_EYE,
	ID_LBL_ROT,
	ID_LBL_SCALE,
	ID_LBL_TYPING_LIMB,
	ID_LBL_MARQUEE_MODE,
	ID_LBL_KEY_SOUND,
	ID_LBL_KEY_SOUND_VOL,
	ID_LBL_PURR_MODE,
	ID_LBL_PURR_VOL,
	ID_LBL_PEEK_SHORTCUT,
	ID_LBL_PET_NAME,
	ID_LBL_PRIVACY,
	ID_LBL_LANG,
	ID_CHK_MOUSE_BUBBLES,
	ID_PET_NAME_VAL,
	ID_BTN_RENAME_PET,
	ID_AUTOSTART_NOTE,
	ID_CHK_HIDE_SCREENSHOTS,
	ID_LBL_SCREENSHOT_HOTKEY,
	ID_SCREENSHOT_HOTKEY,
	ID_BTN_SCREENSHOT_SAVE,
	ID_BTN_SCREENSHOT_RESET,
	ID_BTN_SCREENSHOT_CLEAR,
	ID_LBL_SCREENSHOT_MANUAL,
	ID_CHK_SS_MOD_CTRL,
	ID_CHK_SS_MOD_ALT,
	ID_CHK_SS_MOD_SHIFT,
	ID_CHK_SS_MOD_WIN,
	ID_COMBO_SS_KEY,
	ID_SCREENSHOT_HOTKEY_NOTE,
	ID_BTN_PEEK_SAVE,
	ID_LBL_INTERACTION,
	ID_INTERACTION_MODE,
	ID_INTERACTION_NOTE,
	ID_CHK_SECRET_MOMENTS,
	ID_SECRET_NOTE,
	ID_NOTES, ID_NOTES_LOOK, ID_NOTES_HEALTH, ID_NOTES_CHORD, ID_NOTES_HINT, ID_SETTINGS_CLOSE,
	ID_CHK_HIDE_SHARE, ID_SHARE_NOTE
};

bool noteConflict(const AppState& a, windows_shortcut::Chord c) {
	return a.notes.prefs.enabled && windows_shortcut::chordsEqual(c,a.noteKey);
}
void suspendNoteKey(AppState& a) {
	if(a.noteKeyId)UnregisterHotKey(a.menuOwnerHwnd,a.noteKeyId);
	a.noteKeyId=0;
}
bool tryNoteKey(AppState& a,windows_shortcut::Chord c) {
	using namespace windows_shortcut;
	if(!a.menuOwnerHwnd || !isValidPeekChord(c) ||
		 chordsEqual(c,{a.settings.hideHotkeyVirtualKey,a.settings.hideHotkeyModifiers}) ||
		 checkPeekConflict(c,{a.settings.screenshotHotkeyVirtualKey,a.settings.screenshotHotkeyModifiers})!=ConflictKind::None) return false;
	if(a.noteKeyId&&chordsEqual(c,a.noteKey))return true;
	int id=a.noteKeyId==114?115:114;
	if(!RegisterHotKey(a.menuOwnerHwnd,id,c.mods|MOD_NOREPEAT,c.vk))return false;
	suspendNoteKey(a);a.noteKeyId=id;a.noteKey=c;return true;
}
void syncNotesControls(AppState& a,const wchar_t* msg=nullptr){
	HWND h=a.settingsWnd;if(!h||!IsWindow(h))return;
	bool en=a.settings.isEnglish, on=a.notes.prefs.enabled;
	CheckDlgButton(h,ID_NOTES,on?BST_CHECKED:BST_UNCHECKED);
	SetDlgItemTextW(h,ID_NOTES,en?L"Paw Notes":L"猫爪便签");
	SetDlgItemTextW(h,ID_NOTES_LOOK,en?L"Appearance":L"便签外观");
	SetDlgItemTextW(h,ID_NOTES_HEALTH,en?L"Health":L"健康提醒");
	auto txt=windows_shortcut::formatShortcutCaption(a.noteKey,en,true);
	SetDlgItemTextW(h,ID_NOTES_CHORD,a.recordingNote?(en?L"Press keys…":L"按下组合键…"):txt.c_str());
	SetDlgItemTextW(h,ID_NOTES_HINT,msg?msg:a.noteUnavailable?
		(en?L"Shortcut in use. Click to choose another.":L"快捷键已被占用，请点击上方组合键重新设置。"):
		(en?L"Click the box to view notes. Click the shortcut to change it.":L"点纸盒查看便签，按快捷键写一张。点击上方组合键可更改。"));
	for(int id:{ID_NOTES_LOOK,ID_NOTES_HEALTH,ID_NOTES_CHORD})EnableWindow(GetDlgItem(h,id),on);
	InvalidateRect(h,nullptr,FALSE);
}
void resumeNoteKey(AppState& a){
	if(!a.notes.prefs.enabled) {suspendNoteKey(a);a.noteUnavailable=false;}
	else if(!a.shortcutGuard.isActionsSuspended()) a.noteUnavailable=!tryNoteKey(a,a.noteKey);
}
void suspendGlobalPeekHotkey(AppState& app) {
	suspendNoteKey(app);
	if (app.menuOwnerHwnd && app.peekHotkeyId) {
		UnregisterHotKey(app.menuOwnerHwnd, app.peekHotkeyId);
		app.peekHotkeyId = 0;
	}
}

bool ensureRegisteredPeekHotkey(AppState& app, UINT modifiers, UINT key) {
	if (!app.menuOwnerHwnd) return false;
	if (app.peekHotkeyId && app.peekHotkeyModifiers == modifiers && app.peekHotkeyKey == key) {
		return true;
	}
	const int nextId = app.peekHotkeyId == HOTKEY_PEEK_ID ? HOTKEY_PEEK_NEXT_ID : HOTKEY_PEEK_ID;
	if (!RegisterHotKey(app.menuOwnerHwnd, nextId, modifiers | MOD_NOREPEAT, key)) {
		return false;
	}
	if (app.peekHotkeyId) UnregisterHotKey(app.menuOwnerHwnd, app.peekHotkeyId);
	app.peekHotkeyId = nextId;
	app.peekHotkeyModifiers = modifiers;
	app.peekHotkeyKey = key;
	return true;
}

void resumeGlobalPeekHotkey(AppState& app) {
	if (!app.menuOwnerHwnd || app.shortcutGuard.isActionsSuspended()) return;
	ensureRegisteredPeekHotkey(app, app.settings.hideHotkeyModifiers, app.settings.hideHotkeyVirtualKey);
	resumeNoteKey(app);
}

UINT currentAsyncModifierMask() {
	UINT mods = 0;
	if (GetAsyncKeyState(VK_CONTROL) & 0x8000) mods |= MOD_CONTROL;
	if (GetAsyncKeyState(VK_MENU) & 0x8000) mods |= MOD_ALT;
	if (GetAsyncKeyState(VK_SHIFT) & 0x8000) mods |= MOD_SHIFT;
	if ((GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000)) mods |= MOD_WIN;
	return mods;
}

void pollShortcutReleaseGuard(AppState& app, double now) {
	if (!app.shortcutGuard.isWaitingForRelease()) return;
	const UINT vk = app.shortcutGuard.trackedMainKey();
	const bool mainDown = vk != 0 && ((GetAsyncKeyState(static_cast<int>(vk)) & 0x8000) != 0);
	const UINT heldMods = currentAsyncModifierMask();
	if (app.shortcutGuard.pollRelease(now, mainDown, heldMods)) {
		resumeGlobalPeekHotkey(app);
	}
}

void syncPeekShortcutControls(AppState& app, const wchar_t* feedback = nullptr, bool isError = false) {
	if (!app.settingsWnd || !IsWindow(app.settingsWnd)) return;
	const bool english = app.settings.isEnglish;
	const windows_shortcut::Chord saved{ app.settings.hideHotkeyVirtualKey, app.settings.hideHotkeyModifiers };
	const windows_shortcut::Chord shown = app.hasPendingPeekEdit ? app.pendingPeekChord : saved;
	const bool recording = app.shortcutGuard.isRecordingPeek() && !app.recordingNote;
	const std::wstring caption = recording
		? (english ? L"Press a shortcut…" : L"请按下新的快捷键…")
		: windows_shortcut::formatShortcutCaption(shown, english, true);
	SetDlgItemTextW(app.settingsWnd, ID_PEEK_SHORTCUT, caption.c_str());
	if (HWND btn = GetDlgItem(app.settingsWnd, ID_PEEK_SHORTCUT)) InvalidateRect(btn, nullptr, FALSE);
	if (HWND saveBtn = GetDlgItem(app.settingsWnd, ID_BTN_PEEK_SAVE)) {
		const bool canSave = !recording && app.hasPendingPeekEdit && windows_shortcut::isValidPeekChord(app.pendingPeekChord);
		EnableWindow(saveBtn, canSave ? TRUE : FALSE);
		InvalidateRect(saveBtn, nullptr, FALSE);
	}

	app.peekNoteIsError = isError;
	std::wstring defaultNote;
	if (!feedback) {
		if (recording) {
			defaultNote = english
				? L"Press Ctrl / Alt / Win + key. Esc cancels; Cat stays still while recording."
				: L"按 Ctrl / Alt / Win + 按键，Esc 取消；录制期间桌宠暂停触发。";
		} else if (app.hasPendingPeekEdit && windows_shortcut::isValidPeekChord(app.pendingPeekChord)) {
			const std::wstring pendingText = windows_shortcut::formatShortcutCaption(app.pendingPeekChord, english, true);
			defaultNote = english
				? (L"Pending: " + pendingText + L" (click Save to apply, Esc cancels)")
				: (L"待保存：" + pendingText + L"（点击「保存」后生效，按 Esc 取消）");
		} else if (!app.peekHotkeyId && !app.shortcutGuard.isActionsSuspended()) {
			app.peekNoteIsError = true;
			defaultNote = english
				? L"This shortcut is unavailable. Choose another combination."
				: L"当前快捷键无法注册，请换一个组合。";
		} else {
			const std::wstring savedText = windows_shortcut::formatShortcutCaption(saved, english, true);
			defaultNote = english
				? (L"Active: " + savedText + L" · Click to record a new shortcut.")
				: (L"当前生效：" + savedText + L" · 点击按钮可重新录制。");
		}
		feedback = defaultNote.c_str();
	}
	SetDlgItemTextW(app.settingsWnd, ID_PEEK_SHORTCUT_NOTE, feedback);
	if (HWND noteWnd = GetDlgItem(app.settingsWnd, ID_PEEK_SHORTCUT_NOTE)) InvalidateRect(noteWnd, nullptr, TRUE);
}

bool replacePeekHotkey(AppState& app, UINT modifiers, UINT key, bool showSavedToast = false) {
	const windows_shortcut::Chord candidate = windows_shortcut::normalizedChord({ key, modifiers });
	if (!windows_shortcut::isValidPeekChord(candidate)) {
		syncPeekShortcutControls(app, app.settings.isEnglish
			? L"Add Ctrl, Alt, or Win to the key you want to use."
			: L"请在选定的按键前加 Ctrl、Alt 或 Win。", true);
		return false;
	}

	const windows_shortcut::Chord savedScreenshot{ app.settings.screenshotHotkeyVirtualKey, app.settings.screenshotHotkeyModifiers };
	if(noteConflict(app,candidate)){
		syncPeekShortcutControls(app,app.settings.isEnglish?L"Already used for Paw Notes.":L"这个组合键已用于猫爪便签。",true);
		return false;
	}
	const auto conflict = windows_shortcut::checkPeekConflict(candidate, savedScreenshot);
	if (conflict != windows_shortcut::ConflictKind::None) {
		app.hasPendingPeekEdit = false;
		app.pendingPeekChord = {};
		if (!app.shortcutGuard.isActionsSuspended()) resumeGlobalPeekHotkey(app);
		syncPeekShortcutControls(app, windows_shortcut::conflictMessage(conflict, app.settings.isEnglish), true);
		return false;
	}

	const UINT prevKey = app.settings.hideHotkeyVirtualKey;
	const UINT prevMods = app.settings.hideHotkeyModifiers;

	if (app.shortcutGuard.isActionsSuspended()) {
		syncPeekShortcutControls(app, app.settings.isEnglish
			? L"Release the shortcut keys, then click Save."
			: L"请松开快捷键后再点保存。");
		return false;
	}
	if (!ensureRegisteredPeekHotkey(app, candidate.mods, candidate.vk)) {
		resumeGlobalPeekHotkey(app);
		syncPeekShortcutControls(app, app.settings.isEnglish
			? L"That combination is in use or reserved by Windows. Try another."
			: L"该组合已被系统或其他程序占用，请换一个。", true);
		return false;
	}

	app.settings.hideHotkeyModifiers = candidate.mods;
	app.settings.hideHotkeyVirtualKey = candidate.vk;
	if (!app.settings.saveToRegistry()) {
		app.settings.hideHotkeyModifiers = prevMods;
		app.settings.hideHotkeyVirtualKey = prevKey;
		if (!app.shortcutGuard.isActionsSuspended()) ensureRegisteredPeekHotkey(app, prevMods, prevKey);
		syncPeekShortcutControls(app, app.settings.isEnglish
			? L"Failed to save shortcut to registry. Previous setting kept."
			: L"写入设置失败，已保留原隐藏桌宠快捷键。", true);
		return false;
	}

	app.hasPendingPeekEdit = false;
	app.pendingPeekChord = {};
	if (showSavedToast) {
		const std::wstring keyText = windows_shortcut::formatShortcutCaption(candidate, app.settings.isEnglish, true);
		const std::wstring msg = app.settings.isEnglish
			? (L"Saved: " + keyText)
			: (L"已保存：" + keyText);
		syncPeekShortcutControls(app, msg.c_str(), false);
	} else {
		syncPeekShortcutControls(app);
	}
	return true;
}

void cancelPeekShortcutRecording(AppState& app, bool waitForRelease = false, UINT releaseVk = 0) {
	const bool wasRecording = app.shortcutGuard.isRecordingPeek();
	if (app.recordingNote){app.recordingNote=false;syncNotesControls(app);}
	const bool hadPending = app.hasPendingPeekEdit;
	if (!wasRecording && !hadPending) return;
	app.hasPendingPeekEdit = false;
	app.pendingPeekChord = {};
	if (wasRecording) {
		if (waitForRelease) {
			app.shortcutGuard.enterWaitRelease(releaseVk);
		} else {
			app.shortcutGuard.forceIdle();
			resumeGlobalPeekHotkey(app);
		}
	}
	syncPeekShortcutControls(app);
}

void syncScreenshotManualPicker(AppState& app, windows_shortcut::Chord shown) {
	if (!app.settingsWnd || !IsWindow(app.settingsWnd)) return;
	const bool prevUpdating = app.settingsUpdating;
	app.settingsUpdating = true;
	const UINT mods = shown.mods & windows_shortcut::kAllowedMods;
	auto setModChk = [&](int cid, bool on) {
		if (HWND ctl = GetDlgItem(app.settingsWnd, cid)) {
			SendMessageW(ctl, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
			InvalidateRect(ctl, nullptr, FALSE);
		}
	};
	setModChk(ID_CHK_SS_MOD_CTRL, (mods & MOD_CONTROL) != 0);
	setModChk(ID_CHK_SS_MOD_ALT, (mods & MOD_ALT) != 0);
	setModChk(ID_CHK_SS_MOD_SHIFT, (mods & MOD_SHIFT) != 0);
	setModChk(ID_CHK_SS_MOD_WIN, (mods & MOD_WIN) != 0);
	if (HWND keyCb = GetDlgItem(app.settingsWnd, ID_COMBO_SS_KEY)) {
		const int idx = shown.vk ? windows_shortcut::findManualKeyIndex(shown.vk) : -1;
		SendMessageW(keyCb, CB_SETCURSEL, idx >= 0 ? static_cast<WPARAM>(idx) : static_cast<WPARAM>(-1), 0);
		InvalidateRect(keyCb, nullptr, FALSE);
	}
	app.settingsUpdating = prevUpdating;
}

void syncScreenshotShortcutControls(AppState& app, const wchar_t* feedback = nullptr, bool isError = false, bool syncManual = true) {
	if (!app.settingsWnd || !IsWindow(app.settingsWnd)) return;
	const bool english = app.settings.isEnglish;
	const windows_shortcut::Chord saved{ app.settings.screenshotHotkeyVirtualKey, app.settings.screenshotHotkeyModifiers };
	const windows_shortcut::Chord shown = app.hasPendingScreenshotEdit ? app.pendingScreenshotChord : saved;
	const bool recording = app.shortcutGuard.isRecordingScreenshot();
	const std::wstring caption = recording
		? (english ? L"Press screenshot key…" : L"请按下截图快捷键…")
		: windows_shortcut::formatShortcutCaption(shown, english, false);
	SetDlgItemTextW(app.settingsWnd, ID_SCREENSHOT_HOTKEY, caption.c_str());
	if (HWND btn = GetDlgItem(app.settingsWnd, ID_SCREENSHOT_HOTKEY)) InvalidateRect(btn, nullptr, FALSE);
	if (HWND saveBtn = GetDlgItem(app.settingsWnd, ID_BTN_SCREENSHOT_SAVE)) {
		const bool canSave = !recording && app.hasPendingScreenshotEdit && shown.isValid();
		EnableWindow(saveBtn, canSave ? TRUE : FALSE);
		InvalidateRect(saveBtn, nullptr, FALSE);
	}
	if (HWND clearBtn = GetDlgItem(app.settingsWnd, ID_BTN_SCREENSHOT_CLEAR)) {
		EnableWindow(clearBtn, (!recording && (shown.vk != 0 || saved.vk != 0)) ? TRUE : FALSE);
		InvalidateRect(clearBtn, nullptr, FALSE);
	}
	if (syncManual) {
		syncScreenshotManualPicker(app, shown);
	}

	app.screenshotNoteIsError = isError;
	std::wstring defaultNote;
	if (!feedback) {
		if (recording) {
			defaultNote = english
				? L"Press ` (below Esc), F1–F12, PrtScn, or Ctrl/Alt combo. Esc cancels; or pick below."
				: L"按下 ·（Esc下方）、F1–F12 或组合键，Esc 取消；若被截图软件占用可在下方手动选。";
		} else if (app.hasPendingScreenshotEdit) {
			if (shown.isValid()) {
				const std::wstring keyText = windows_shortcut::formatShortcutCaption(shown, english, false);
				defaultNote = english
					? (L"Pending: " + keyText + L" (click Save to apply, Esc cancels)")
					: (L"待保存：" + keyText + L"（点击「保存」后生效，按 Esc 取消）");
			} else {
				app.screenshotNoteIsError = true;
				defaultNote = english
					? L"Letters/digits need Ctrl, Alt, or Win. Single keys: ` / F1–F12 / PrtScn."
					: L"字母/数字键需勾选 Ctrl、Alt 或 Win；单键可选 · / F1–F12 / PrtScn。";
			}
		} else if (app.settings.screenshotConflictOnUpgrade) {
			app.screenshotNoteIsError = true;
			defaultNote = english
				? L"Previous screenshot key conflicted with Hide Mode. Hide Mode kept; pick a new key."
				: L"升级检测到与隐藏桌宠键冲突，已保留隐藏桌宠键，请重选截图避让键。";
		} else if (!app.settings.hideInScreenshots) {
			defaultNote = english ? L"Screenshot hiding is off. The saved key is inactive."
														: L"截图避让已关闭，保存的快捷键暂不生效。";
		} else if (!app.captureExclusionConfirmed) {
			defaultNote = english ? L"Windows exclusion unconfirmed. Match the shortcut to your snipping tool."
														: L"系统未确认窗口排除，请将快捷键设为实际截图键，使用选区避让。";
		} else if (saved.isValid()) {
			const std::wstring keyText = windows_shortcut::formatShortcutCaption(saved, english, false);
			defaultNote = english
				? (L"Active: " + keyText + L" (passive watch, won’t block capture tools)")
				: (L"已生效：" + keyText + L"（截图时自动隐藏，不拦截原截图工具）");
		} else {
			defaultNote = english
				? L"No custom key set. Still hides for Win+Shift+S, PrtScn & common snippers."
				: L"未设自定义键；仍自动防截屏并避让 Win+Shift+S、PrtScn 与常见截图。";
		}
		feedback = defaultNote.c_str();
	}
	SetDlgItemTextW(app.settingsWnd, ID_SCREENSHOT_HOTKEY_NOTE, feedback);
	if (HWND noteWnd = GetDlgItem(app.settingsWnd, ID_SCREENSHOT_HOTKEY_NOTE)) InvalidateRect(noteWnd, nullptr, TRUE);
}

void cancelScreenshotShortcutRecording(AppState& app, bool waitForRelease = false, UINT releaseVk = 0) {
	const bool wasRecording = app.shortcutGuard.isRecordingScreenshot();
	const bool hadPending = app.hasPendingScreenshotEdit;
	if (!wasRecording && !hadPending) return;
	app.hasPendingScreenshotEdit = false;
	app.pendingScreenshotChord = {};
	if (wasRecording) {
		if (waitForRelease) {
			app.shortcutGuard.enterWaitRelease(releaseVk);
		} else {
			app.shortcutGuard.forceIdle();
			resumeGlobalPeekHotkey(app);
		}
	}
	syncScreenshotShortcutControls(app);
}

bool commitScreenshotShortcut(AppState& app, windows_shortcut::Chord candidate) {
	candidate = windows_shortcut::normalizedChord(candidate);
	if (!candidate.isValid()) {
		syncScreenshotShortcutControls(app, app.settings.isEnglish
			? L"Invalid shortcut. Choose ` / F1–F12 / PrtScn or add Ctrl / Alt / Win."
			: L"快捷键无效：请选 · / F1–F12 / PrtScn，或搭配 Ctrl / Alt / Win。", true);
		return false;
	}
	const windows_shortcut::Chord savedHide{ app.settings.hideHotkeyVirtualKey, app.settings.hideHotkeyModifiers };
	if(noteConflict(app,candidate)){
		syncScreenshotShortcutControls(app,app.settings.isEnglish?L"Already used for Paw Notes.":L"这个组合键已用于猫爪便签。",true);
		return false;
	}
	const auto conflict = windows_shortcut::checkScreenshotConflict(candidate, savedHide);
	if (conflict != windows_shortcut::ConflictKind::None) {
		app.hasPendingScreenshotEdit = false;
		app.pendingScreenshotChord = {};
		syncScreenshotShortcutControls(app, windows_shortcut::conflictMessage(conflict, app.settings.isEnglish), true);
		return false;
	}

	const UINT prevKey = app.settings.screenshotHotkeyVirtualKey;
	const UINT prevMods = app.settings.screenshotHotkeyModifiers;
	const bool prevConfigured = app.settings.screenshotHotkeyConfigured;
	const bool prevConflict = app.settings.screenshotConflictOnUpgrade;

	app.settings.screenshotHotkeyVirtualKey = candidate.vk;
	app.settings.screenshotHotkeyModifiers = candidate.mods;
	app.settings.screenshotHotkeyConfigured = true;
	app.settings.screenshotConflictOnUpgrade = false;
	if (!app.settings.saveToRegistry()) {
		app.settings.screenshotHotkeyVirtualKey = prevKey;
		app.settings.screenshotHotkeyModifiers = prevMods;
		app.settings.screenshotHotkeyConfigured = prevConfigured;
		app.settings.screenshotConflictOnUpgrade = prevConflict;
		syncScreenshotShortcutControls(app, app.settings.isEnglish
			? L"Failed to save shortcut to registry. Previous setting kept."
			: L"写入设置失败，已保留原截图快捷键。", true);
		return false;
	}

	app.hasPendingScreenshotEdit = false;
	app.pendingScreenshotChord = {};
	const std::wstring keyText = windows_shortcut::formatShortcutCaption(candidate, app.settings.isEnglish, false);
	const bool en = app.settings.isEnglish;
	std::wstring msg = (en ? L"Saved: " : L"已保存：") + keyText;
	if (!app.settings.hideInScreenshots)
		msg += en ? L" (screenshot hiding is off)" : L"（截图避让已关闭）";
	else if (!app.captureExclusionConfirmed)
		msg += en ? L" (shortcut fallback)" : L"（系统未确认窗口排除，将按快捷键避让）";
	syncScreenshotShortcutControls(app, msg.c_str(), false);
	return true;
}

void stageScreenshotManualSelection(AppState& app) {
	if (!app.settingsWnd || !IsWindow(app.settingsWnd)) return;
	if (app.shortcutGuard.isRecordingScreenshot()) {
		app.shortcutGuard.forceIdle();
		resumeGlobalPeekHotkey(app);
	}
	auto isChk = [&](int cid) {
		HWND ctl = GetDlgItem(app.settingsWnd, cid);
		return ctl && SendMessageW(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
	};
	UINT mods = 0;
	if (isChk(ID_CHK_SS_MOD_CTRL)) mods |= MOD_CONTROL;
	if (isChk(ID_CHK_SS_MOD_ALT)) mods |= MOD_ALT;
	if (isChk(ID_CHK_SS_MOD_SHIFT)) mods |= MOD_SHIFT;
	if (isChk(ID_CHK_SS_MOD_WIN)) mods |= MOD_WIN;

	UINT vk = 0;
	if (HWND keyCb = GetDlgItem(app.settingsWnd, ID_COMBO_SS_KEY)) {
		const LRESULT sel = SendMessageW(keyCb, CB_GETCURSEL, 0, 0);
		const auto& opts = windows_shortcut::manualKeyOptions();
		if (sel >= 0 && static_cast<size_t>(sel) < opts.size()) {
			vk = opts[static_cast<size_t>(sel)].vk;
		}
	}
	if (vk == 0) {
		vk = app.hasPendingScreenshotEdit && app.pendingScreenshotChord.vk
			? app.pendingScreenshotChord.vk
			: (app.settings.screenshotHotkeyVirtualKey ? app.settings.screenshotHotkeyVirtualKey : VK_OEM_3);
	}
	app.pendingScreenshotChord = { vk, mods };
	app.hasPendingScreenshotEdit = true;
	syncScreenshotShortcutControls(app, nullptr, false, false);
}

UINT resolveRecordedVirtualKey(const MSG& message) {
	UINT key = static_cast<UINT>(message.wParam);
	const UINT scan = (static_cast<UINT>(message.lParam) >> 16) & 0xffu;
	const bool isExtended = (message.lParam & (1LL << 24)) != 0;
	if (key == VK_PROCESSKEY || key == VK_PACKET) {
		UINT extScan = scan | (isExtended ? 0xe000u : 0u);
		key = MapVirtualKeyExW(extScan, MAPVK_VSC_TO_VK_EX, GetKeyboardLayout(0));
	}
	return windows_shortcut::normalizePhysicalVirtualKey(key, scan, isExtended);
}

UINT currentMessageModifierMask(const MSG& message) {
	UINT modifiers = 0;
	if ((GetKeyState(VK_CONTROL) < 0) || (GetAsyncKeyState(VK_CONTROL) & 0x8000)) modifiers |= MOD_CONTROL;
	if ((GetKeyState(VK_MENU) < 0) || (GetAsyncKeyState(VK_MENU) & 0x8000) ||
		(message.message == WM_SYSKEYDOWN && (message.lParam & (1LL << 29)))) modifiers |= MOD_ALT;
	if ((GetKeyState(VK_SHIFT) < 0) || (GetAsyncKeyState(VK_SHIFT) & 0x8000)) modifiers |= MOD_SHIFT;
	if ((GetKeyState(VK_LWIN) < 0) || (GetKeyState(VK_RWIN) < 0) ||
		(GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000)) modifiers |= MOD_WIN;
	return modifiers;
}

bool handleSettingsShortcutMessage(AppState& app, const MSG& message) {
	const bool inSettings = app.settingsWnd &&
		(message.hwnd == app.settingsWnd || IsChild(app.settingsWnd, message.hwnd));

	if (app.shortcutGuard.isWaitingForRelease()) {
		if (message.message == WM_KEYUP || message.message == WM_SYSKEYUP) {
			pollShortcutReleaseGuard(app, nowSeconds());
			return inSettings;
		}
		if (inSettings && (message.message == WM_KEYDOWN || message.message == WM_SYSKEYDOWN ||
						 message.message == WM_CHAR || message.message == WM_SYSCHAR)) {
			return true;
		}
		return false;
	}

	if (!inSettings) return false;

	if ((message.message == WM_KEYDOWN || message.message == WM_SYSKEYDOWN) && message.wParam == VK_ESCAPE &&
		!app.shortcutGuard.isRecording()) {
		if (app.hasPendingPeekEdit || app.hasPendingScreenshotEdit) {
			if (app.hasPendingPeekEdit) {
				app.hasPendingPeekEdit = false;
				app.pendingPeekChord = {};
				syncPeekShortcutControls(app);
			}
			if (app.hasPendingScreenshotEdit) {
				app.hasPendingScreenshotEdit = false;
				app.pendingScreenshotChord = {};
				syncScreenshotShortcutControls(app);
			}
			return true;
		}
		return false;
	}

	if (!app.shortcutGuard.isRecording()) return false;

	const bool isKeyDown = (message.message == WM_KEYDOWN || message.message == WM_SYSKEYDOWN);
	const bool isPrtScnUp = (message.message == WM_KEYUP && message.wParam == VK_SNAPSHOT);
	if (!isKeyDown && !isPrtScnUp) {
		return message.message == WM_CHAR || message.message == WM_SYSCHAR;
	}
	if (isKeyDown && (message.lParam & (1LL << 30))) return true;

	const UINT key = resolveRecordedVirtualKey(message);
	const UINT modifiers = currentMessageModifierMask(message);

	if (key == VK_ESCAPE) {
		if (app.shortcutGuard.isRecordingPeek()) cancelPeekShortcutRecording(app, true, VK_ESCAPE);
		else cancelScreenshotShortcutRecording(app, true, VK_ESCAPE);
		return true;
	}
	if (key == 0 || windows_screenshot::isModifierVirtualKey(key)) return true;

	const windows_shortcut::Chord chord = windows_shortcut::normalizedChord({ key, modifiers });
	if(app.recordingNote){
		bool ok=tryNoteKey(app,chord);
		app.recordingNote=false;
		if(ok) {
			DWORD data=MAKELONG(chord.vk,chord.mods);
			LONG rc=RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\Cat.V1_CXMT",L"PawNoteShortcut",REG_DWORD,&data,sizeof(data));
			app.noteUnavailable=false;
			syncNotesControls(app,rc==ERROR_SUCCESS?nullptr:(app.settings.isEnglish?L"Active until exit only.":L"写入设置失败，本次有效。"));
		}else{
			syncNotesControls(app,app.settings.isEnglish?L"Choose another key with Ctrl, Alt or Win. Previous setting kept.":L"组合无效或已占用，已保留原设置。请搭配 Ctrl、Alt 或 Win。");
		}
		app.shortcutGuard.enterWaitRelease(chord.vk);
		return true;
	}
	if (app.shortcutGuard.isRecordingPeek()) {
		if (!windows_shortcut::isValidPeekChord(chord)) {
			syncPeekShortcutControls(app, app.settings.isEnglish
				? L"Add Ctrl, Alt, or Win to the key you want to record."
				: L"请在选定的按键前加 Ctrl、Alt 或 Win。", true);
			return true;
		}
		app.pendingPeekChord = chord;
		app.hasPendingPeekEdit = true;
		app.shortcutGuard.enterWaitRelease(chord.vk);
		syncPeekShortcutControls(app);
		return true;
	}

	if (!chord.isValid()) {
		syncScreenshotShortcutControls(app, app.settings.isEnglish
			? L"Use ` (below Esc), F1–F12, PrtScn, or add Ctrl / Alt / Win."
			: L"请使用 ·（Esc下方）、F1–F12、PrtScn 或加上 Ctrl / Alt 组合键。", true, false);
		return true;
	}
	app.pendingScreenshotChord = chord;
	app.hasPendingScreenshotEdit = true;
	app.shortcutGuard.enterWaitRelease(chord.vk);
	syncScreenshotShortcutControls(app);
	return true;
}

void selectPrivacy(AppState& app, KeyboardPrivacy mode) {
	if (mode == app.settings.keyboardPrivacy) return;
	pauseSecrets(app);
	if (mode!=KeyboardPrivacy::Off) {
		// Hide private pixels before a potentially slow settings write.
		app.wall.hide();
		if (!app.peekIds.empty()) {app.peekGreeting.dismiss();app.peekIds.clear();}
		app.notePanel.close();
	}
	app.settings.keyboardPrivacy = mode;
	app.physics.clearKeyPresentation();
	app.physics.clearMouseBubbles();
	app.settings.saveToRegistry();
	if (app.settingsWnd) SendMessageW(GetDlgItem(app.settingsWnd, ID_PRIVACY_COMBO), CB_SETCURSEL, static_cast<WPARAM>(mode), 0);
	app.forceRedraw = true;
	app.nextFrameTime = nowSeconds();
}

void refreshAutoStartStatus(AppState& app) {
	if (app.login.pending()) return;
	const auto live = windows_startup::queryStatus(windows_startup::currentExecutablePath());
	if (!(app.settings.launchAtStartup != live.isEffectivelyEnabled() &&
		 (app.startupStatus.status == windows_startup::Status::BlockedByPolicy ||
		 app.startupStatus.status == windows_startup::Status::Failed))) {
		app.startupStatus = live;
	}
}

void syncAutoStartControls(const AppState& app) {
	if (!app.settingsWnd || !IsWindow(app.settingsWnd)) return;
	if (HWND chk = GetDlgItem(app.settingsWnd, ID_CHK_AUTOSTART)) {
		EnableWindow(chk, !app.login.pending());
		SendMessageW(chk, BM_SETCHECK, app.settings.launchAtStartup ? BST_CHECKED : BST_UNCHECKED, 0);
		InvalidateRect(chk, nullptr, FALSE);
	}
	if (HWND note = GetDlgItem(app.settingsWnd, ID_AUTOSTART_NOTE)) {
		const std::wstring desc = app.login.pending()
			? (app.settings.isEnglish ? L"Checking sign-in settings…" : L"正在检查登录启动设置…")
			: windows_startup::statusDescription(app.startupStatus, app.settings.isEnglish);
		SetWindowTextW(note, desc.c_str());
		InvalidateRect(note, nullptr, TRUE);
	}
}

constexpr double toastDuration(ToastKind kind) {
	return kind==ToastKind::PawReminder ? paw::Wall::reminderSeconds :
			kind==ToastKind::HourlyReport ? 5.0 : kind==ToastKind::Interaction ? 7.0 : 12.0;
}

void startGreeting(AppState& app, std::wstring text, ToastKind kind) {
	if (text.empty()) return;
	// Use the same announcement slot and renderer. Only the scheduled / opening
	// producers write greeting history. A note must never be saved there.
	if (kind!=ToastKind::PawReminder && (app.wall.reminding()||!app.peekIds.empty()))return;
	if (app.isTucked) {
		const auto until=nowSeconds()+toastDuration(kind);
		app.peekGreeting.show(app.hwnd,text.c_str(),
				monitorDpiScale(MonitorFromWindow(app.hwnd,MONITOR_DEFAULTTONEAREST)),until,app.settings.hideInScreenshots);
		if(kind==ToastKind::PawReminder){
			app.peekNoteEnd=until;
			if(!app.peekGreeting.hwnd())app.peekIds.clear();
		}
		return;
	}
	app.greeting.start(std::move(text),kind==ToastKind::HourlyReport,kind==ToastKind::PawReminder);
	app.toastKind=kind;
	app.toastStartedAt=nowSeconds();
	app.forceRedraw = true;
	app.nextFrameTime = app.toastStartedAt;
}

constexpr wchar_t greetingRegistryPath[] = L"Software\\Cat.V1_CXMT";

// Read only from the running copy. Never fall back to a previous install or to a network service.
std::string readInteractionCopy() {
	std::wstring path(32768, L'\0');
	const DWORD n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
	if (!n || n >= path.size()) return {};
	path.resize(n);
	const auto slash = path.find_last_of(L"\\/");
	if (slash == std::wstring::npos) return {};
	path.resize(slash + 1);
	path += L"Interaction.tsv";
	HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) return {};
	LARGE_INTEGER length{};
	std::string data;
	if (GetFileSizeEx(file, &length) && length.QuadPart > 0 && length.QuadPart <= 1048576) {
		data.resize(static_cast<size_t>(length.QuadPart));
		DWORD bytes = 0;
		if (!ReadFile(file, data.data(), static_cast<DWORD>(data.size()), &bytes, nullptr) || bytes != data.size())
			data.clear();
	}
	CloseHandle(file);
	return data;
}

bool blocksAmbientReactions(const AppState& app) {
	const auto& s = app.settings;
	return app.wall.animating()||app.wall.pressing()||app.notePanel.visible()||s.keyboardPrivacy != KeyboardPrivacy::Off || s.isEditMode ||
			app.isTucked || !app.isVisible || app.hiddenByFullscreen || app.interactionFullscreen ||
			app.screensAsleep || app.sessionSuspended || app.shielded() || app.lastScreenshotOverlayVisible ||
			app.screenshotAvoidance.isAvoiding() || app.shortcutGuard.isActionsSuspended() ||
			app.isDragging || app.isRotating || app.activeResizeCorner >= 0 || app.inContextMenu ||
			(app.settingsWnd && IsWindowVisible(app.settingsWnd)) || app.pendingOpeningToast ||
			(currentMeetingFlags(app) & (MeetingActive | MeetingSound | MeetingAccessDenied));
}

// Independent of key animations and speech. A burst of pointer events must not
// change the draw probabilities by consuming the same random stream.
uint32_t secretRandom() {
	static std::minstd_rand rng([] {
		FILETIME stamp{};
		LARGE_INTEGER counter{};
		GetSystemTimeAsFileTime(&stamp);
		QueryPerformanceCounter(&counter);
		return stamp.dwLowDateTime ^ counter.LowPart ^ GetCurrentProcessId();
	}());
	return rng();
}

double secretRoll() {
	return (secretRandom() - std::minstd_rand::min()) /
				 (std::minstd_rand::max() - std::minstd_rand::min() + 1.0);
}

void saveSecrets(const CsState& history) {
	// Retain the original reader's 216-byte record for version handoff.
	RegSetKeyValueW(HKEY_CURRENT_USER, greetingRegistryPath, L"SecretHistory", REG_BINARY, &history, CS_CADENCE_SIZE);
	RegSetKeyValueW(HKEY_CURRENT_USER, greetingRegistryPath, L"SecretHistoryAffinity", REG_BINARY, &history, sizeof(history));
}

CsState& loadSecrets(AppState& app) {
	auto& state = app.secretHistory;
	if (!app.secretHistoryLoaded) {
		state = {};
		DWORD size = CS_CADENCE_SIZE;
		if (RegGetValueW(HKEY_CURRENT_USER, greetingRegistryPath, L"SecretHistory", RRF_RT_REG_BINARY,
										 nullptr, &state, &size) != ERROR_SUCCESS ||
				(size != CS_LEGACY_SIZE && size != CS_CADENCE_SIZE)) {
			state = {};
		} else if (size == CS_CADENCE_SIZE) {
			// A downgraded app could have advanced the history in the meantime.
			CsState extended{};
			DWORD bytes = sizeof(extended);
			if (RegGetValueW(HKEY_CURRENT_USER, greetingRegistryPath, L"SecretHistoryAffinity", RRF_RT_REG_BINARY,
											 nullptr, &extended, &bytes) == ERROR_SUCCESS && bytes == sizeof(extended) &&
					std::memcmp(&state, &extended, CS_CADENCE_SIZE) == 0) state = extended;
		}
		if (cs_init(&state, secretRandom())) saveSecrets(state);
		app.secretHistoryLoaded = true;
	}
	return state;
}

int secretDay(const SYSTEMTIME& local) {
	using sangou::greetings::detail::ordinal;
	return static_cast<int>(ordinal({local.wYear, local.wMonth, local.wDay}) - ordinal({1970, 1, 1}));
}

bool supportsSecretMoves(const SkinSpec& skin) {
	return skin.renderStyle == SkinRenderStyle::Standard && skin.palette.body.a > 0.05 &&
				 !(skin.builtIn && skin.id == "builtin:4");
}

void recordSecretPet(AppState& app, bool session, bool head) {
	if (!app.settings.secretMoments) return;
	SYSTEMTIME local{};
	GetLocalTime(&local);
	auto& state = loadSecrets(app);
	const int day = secretDay(local);
	const auto now = std::time(nullptr);
	const bool changed = session && cs_pet(&state, now, day);
	const bool headChanged = head && cs_head(&state, now, day);
	if (changed || headChanged) saveSecrets(state);
}

int drawSecret(AppState& app, bool sleeping, CsRound& round) {
	SYSTEMTIME local{};
	GetLocalTime(&local);
	const auto date = sangou::greetings::todayInChina();
	auto& state = loadSecrets(app);
	const CsState before = state;
	const double chance = secretRoll(), rare = secretRoll(), choice = secretRoll(), habit = secretRoll();
	const int id = cs_attempt(&state, &round, std::time(nullptr), secretDay(local), local.wDayOfWeek, local.wDay,
												 local.wHour * 60 + local.wMinute, sangou::greetings::daysUntilPayday(date) == 0,
												 sangou::greetings::detail::holidayPlan(date).has_value(), sleeping, chance, rare, choice, habit);
	if (std::memcmp(&state, &before, sizeof(state))) saveSecrets(state);
	return id;
}

void updateSecretMotion(AppState& app, double now, const SkinSpec& skin) {
	if (!app.settings.secretMoments || (!app.greeting.empty() && !app.secrets.dreaming()) || blocksAmbientReactions(app) ||
			!supportsSecretMoves(skin) ||
			app.pendingMenuAfterAlt || app.peekDragging) {
		pauseSecrets(app);
		return;
	}
	const auto& input = app.input;
	auto& cat = app.physics;
	const double latest = std::max({input.lastKeyActivityTime, app.lastShortcutActivity,
		input.lastMouseClickTime, input.lastMouseWheelTime, cat.interactionScrollTime()});
	const bool busy = app.demoActive || !input.activeKeys.empty() ||
		input.leftMouseDown || input.rightMouseDown || input.otherMouseDown || now - latest < 0.16 ||
		cat.petHeadIntensity > 0.06f || cat.petBodyIntensity > 0.06f ||
		cat.scruffDrag.value > 0.02f || cat.scruffDizzyIntensity.value > 0.02f ||
		cat.huntIntensity.value > 0.02f || cat.dizzyIntensity.value > 0.02f;
	auto& director = app.secrets;
	const bool wasRunning = director.running();
	director.tick(now, skin.id, busy, now - input.lastMouseMoveTime < 0.12,
								cat.lieIntensity.value > 0.92f && cat.sleepiness > 0.94f,
								cat.lieIntensity.value < 0.01f && !cat.isYawning_ && cat.sleepiness < 0.05f,
								cat.headYaw.value, secretRoll, [&](bool sleeping, CsRound& round) {
									return drawSecret(app, sleeping, round);
								}, !app.greeting.empty());
	if (director.running()) {
		cat.secret = sampleSecretPose(director.id, director.elapsed, director.gain * director.visibility, director.side);
		if (director.dreaming()) cat.secret.dreamClock=director.clock;
		app.nextFrameTime = std::min(app.nextFrameTime, now + FRAME_INTERVAL);
	} else if (wasRunning) {
		cat.secret = {};
	}
	// The ordinary pose cache does not include the prop timeline. Repaint once
	// more on exit, even when all the normal pose fields are unchanged.
	if (wasRunning || director.running()) app.forceRedraw = true;
}

void updateDeskMotion(AppState& app,double now,const SkinSpec& skin){
	auto& d=app.desk;
	auto& cat=app.physics;
	if(!d.layout.count&&!d.director.running()&&cat.secret.id!=catdesk::CarePose)return;
	const auto& input=app.input;
	// Desk care follows its own preference and the same privacy gates as
	// other cat actions. A remote client's UI effects setting is not an opt-out.
	const bool allowed=!d.locked&&!app.secrets.running()&&!app.wall.animating()&&app.greeting.empty()&&
		!blocksAmbientReactions(app)&&supportsSecretMoves(skin)&&!app.pendingMenuAfterAlt&&!app.peekDragging&&
		d.drag<0&&cat.lieIntensity.value<.03f&&cat.sleepiness<.08f&&!cat.isYawning_;
	const double latest=std::max({input.lastKeyActivityTime,input.lastMouseMoveTime,app.lastShortcutActivity,
		input.lastMouseClickTime,input.lastMouseWheelTime,cat.interactionScrollTime()});
	bool busy=app.demoActive||!input.activeKeys.empty()||input.leftMouseDown||input.rightMouseDown||
		input.otherMouseDown||now-latest<.16||cat.petHeadIntensity>.06f||cat.petBodyIntensity>.06f||
		cat.scruffDrag.value>.005f||cat.scruffDizzyIntensity.value>.02f||cat.huntIntensity.value>.02f||cat.dizzyIntensity.value>.02f;
	const auto& sh=skin.shape;
	catdesk::Reach r{sh.armSpacing,sh.bodyWidth,sh.armLength,sh.armRootY,sh.headScale};
	if(d.director.step(d.book,d.layout,now,d.today,std::time(nullptr),d.night,r,allowed,busy,d.time)){
		d.pending=true;d.flush();d.redraw=true;
	}
	if(d.director.running()){
		const auto& m=d.director.m;int k=m.target.id;
		cat.secret=m.pose(d.book.data[k].fishAge(k));app.forceRedraw=true;
		app.nextFrameTime=std::min(app.nextFrameTime,now+FRAME_INTERVAL);
	}else if(cat.secret.id==catdesk::CarePose){cat.secret={};app.forceRedraw=true;}
}

void updateInteractions(AppState& app, double now, const SYSTEMTIME& time) {
	const auto& s = app.settings;
	if (!s.interactionMode || app.secrets.running() || app.desk.director.running() || app.desk.drag>=0 || blocksAmbientReactions(app)) {
		pauseInteractions(app);
		return;
	}
	if (!app.greeting.empty()) {
		ct_pause(&app.interactionLive);
		return;
	}
	const int scene = ct_observe(&app.interactionLive, now, app.input.totalKeystrokesToday,
				app.physics.headTravel, app.physics.interactionScrollTime(), app.interactionMove, app.input.lastMouseMoveTime);
	if (scene < 0 || ct_clock_block(time.wHour*3600 + time.wMinute*60 + time.wSecond,
																 s.dailyGreetingEnabled, s.hourlyAnnouncement)) return;
	auto& memory = app.interactionMemory;
	if (!app.interactionLoaded) {
		DWORD size = sizeof(memory);
		if (RegGetValueW(HKEY_CURRENT_USER, greetingRegistryPath, L"InteractionHistory", RRF_RT_REG_BINARY,
										 nullptr, &memory, &size) != ERROR_SUCCESS || size != sizeof(memory)) memory = {};
		ct_validate(&memory);
		app.interactionLoaded = true;
	}
	FILETIME stamp{};
	GetSystemTimeAsFileTime(&stamp);
	const uint64_t ticks = (static_cast<uint64_t>(stamp.dwHighDateTime) << 32) | stamp.dwLowDateTime;
	const uint32_t epoch = static_cast<uint32_t>(ticks / 10000000 - 11644473600ULL);
	if (!ct_allowed(&memory, s.interactionMode, scene, epoch)) return;
	// Mix both clocks before sampling to avoid quantized system clock boundaries.
	uint32_t seed = stamp.dwLowDateTime ^ static_cast<uint32_t>(now * 1000000);
	seed ^= seed >> 16; seed *= 0x7feb352du; seed ^= seed >> 15; seed *= 0x846ca68bu; seed ^= seed >> 16;
	if (static_cast<int>(seed % 100) >= ct_chance(s.interactionMode, scene)) return;
	const auto data = readInteractionCopy();
	char line[512]{};
	if (!ct_pick(&memory, scene, seed, epoch, s.isEnglish, data.data(), static_cast<int>(data.size()), line, sizeof(line))) return;
	std::wstring message = utf8ToWide(line);
	const auto at = message.find(L"{pet}");
	if (at != std::wstring::npos) message.replace(at, 5, s.petName);
	if (message.empty()) return;
	RegSetKeyValueW(HKEY_CURRENT_USER, greetingRegistryPath, L"InteractionHistory", REG_BINARY, &memory, sizeof(memory));
	startGreeting(app, std::move(message), ToastKind::Interaction);
}

void finishInteractionDrag(AppState& app) {
	if (!app.settings.interactionMode || app.settings.isEditMode) return;
	POINT cursor{};
	RECT win{};
	if (!GetCursorPos(&cursor) || !GetWindowRect(app.hwnd, &win)) return;
	double distance = 80 * monitorDpiScale(MonitorFromWindow(app.hwnd, MONITOR_DEFAULTTONEAREST));
	if (std::hypot(cursor.x - app.dragStartCursor.x, cursor.y - app.dragStartCursor.y) >= distance &&
			std::hypot(win.left - app.dragStartWinOrigin.x, win.top - app.dragStartWinOrigin.y) >= distance)
		app.interactionMove = nowSeconds();
}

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
	switch (period) {
		case sangou::greetings::GreetingPeriod::lunch: return 0;
		case sangou::greetings::GreetingPeriod::evening: return 1;
		case sangou::greetings::GreetingPeriod::overtime: return 2;
		case sangou::greetings::GreetingPeriod::midnight: return 3;
		case sangou::greetings::GreetingPeriod::lunchBreak: return 4;
		default: return 0;
	}
}

constexpr const wchar_t* scheduledGreetingValues[]{
	L"LastLunchGreetingDay",
	L"LastEveningGreetingDay",
	L"LastOvertimeGreetingDay",
	L"LastMidnightGreetingDay",
	L"LastLunchBreakGreetingDay",
};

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
	if (app.hiddenByShare) return;
	if (app.notes.suppressTimed() || !app.settings.dailyGreetingEnabled) {
		app.pendingOpeningToast = false;
		return;
	}
	if (!app.isVisible || app.hiddenByFullscreen || app.isTucked || app.screensAsleep || app.sessionSuspended ||
		app.wall.reminding() || (!app.greeting.empty() && app.toastKind != ToastKind::OpeningGreeting)) {
		app.pendingOpeningToast = true;
		return;
	}
	app.pendingOpeningToast = false;
	using namespace sangou::greetings;
	SYSTEMTIME time{};
	GetLocalTime(&time);
	const CivilDay localDay{time.wYear, time.wMonth, time.wDay};
	const auto date = todayInChina();
	loadLastGreeting(app);
	std::wstring line;
	if (const auto period = scheduledPeriod(time.wHour, time.wMinute); period && usesWeeklyOpeningGreeting(date)) {
		line = takeScheduledGreeting(app, time, *period);
		if (!line.empty() && time.wMinute == 0) {
			app.hourlyReport.skipOnRestore(localDay, time.wHour, time.wMinute);
		}
	}
	if (line.empty()) line = openingGreeting(date, app.settings.isEnglish, app.lastGreeting, app.settings.petName, localDay);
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
	if(app.notes.suppressTimed()){
		// The remainder of the release minute suppresses missed scheduled
		// broadcasts, not the waiting note that has just become eligible.
		const bool clear=!app.greeting.empty() && (app.notes.quiet() ||
				app.toastKind!=ToastKind::PawReminder || !app.wall.reminding());
		if(clear)app.greeting.clear();
		app.hourlyReport.dismiss();app.pendingOpeningToast=false;
		if(app.peekIds.empty())app.peekGreeting.dismiss();
		pauseInteractions(app);return clear;
	}
	SYSTEMTIME time{};
	GetLocalTime(&time);
	updateInteractions(app, now, time);
	const sangou::greetings::CivilDay localDay{time.wYear, time.wMonth, time.wDay};
	const auto period = app.settings.dailyGreetingEnabled
		? sangou::greetings::scheduledPeriod(time.wHour, time.wMinute) : std::nullopt;
	if (app.isTucked) {
		if(app.peekIds.empty())app.peekGreeting.expire(now);
		if (period && app.peekIds.empty() && !app.peekGreeting.hwnd()) {
			auto line = takeScheduledGreeting(app, time, *period);
			if (!line.empty()) {
				rememberGreeting(app, line);
				startGreeting(app,std::move(line),ToastKind::ScheduledGreeting);
			}
		}
		return false;
	}
	if (app.settings.hourlyAnnouncement) app.hourlyReport.observe(localDay, time.wHour, time.wMinute, time.wSecond);
	else app.hourlyReport.dismiss();
	// Paper owns the clock for both the raised card and its greeting. Do not
	// consume a scheduled line until that clock finishes, and never queue a
	// stale period. This also reserves the slot for a redacted reminder.
	if (app.wall.reminding()) return false;
	if (app.toastKind==ToastKind::PawReminder) app.greeting.clear();
	if (!app.greeting.empty() && now - app.toastStartedAt < toastDuration(app.toastKind)) return true;
	const bool wasVisible = !app.greeting.empty();
	app.greeting.clear();
	if (app.pendingOpeningToast) showOpeningGreeting(app);
	if (app.greeting.empty() && period) {
		auto line = takeScheduledGreeting(app, time, *period);
		if (!line.empty()) {
			rememberGreeting(app, line);
			if (time.wMinute == 0) app.hourlyReport.skipOnRestore(localDay, time.wHour, time.wMinute);
			startGreeting(app, std::move(line), ToastKind::ScheduledGreeting);
		}
	}
	if (app.greeting.empty() && app.hourlyReport.take(localDay, time.wHour, time.wMinute)) {
		startGreeting(app, hourlyCaption(time, app.settings.isEnglish), ToastKind::HourlyReport);
	}
	return wasVisible || !app.greeting.empty();
}

void drawGreeting(Gdiplus::Graphics& g, AppState& app, double now) {
	// The private paper layer paints this exact greeting for a reminder. Keep
	// note contents out of the pet bitmap cached while a screen share ends.
	if (app.greeting.empty() || app.toastKind==ToastKind::PawReminder) return;
	const auto& skin=activeSkin(app);
	const auto head=CatRenderer::headPosition(app.physics,skin);
	auto& speech=app.greeting;
	Gdiplus::Matrix transform;Gdiplus::REAL matrix[6]{};
	g.GetTransform(&transform);transform.GetElements(matrix);
	speech.measureAt(matrix[0],matrix[3]);
	speech.drawGreeting(g,speech.left(head.x,CatPhysics::CanvasWidth),speech.top(head.y,skin.shape.headScale),
			now-app.toastStartedAt,toastDuration(app.toastKind));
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
		if (FAILED(fn(hwnd, 20, &v, sizeof(v)))) fn(hwnd, 19, &v, sizeof(v));
		const DWORD round = 2;
		const auto theme = settings_appearance::colors(dark);
		fn(hwnd, 33, &round, sizeof(round)); // Rounded caption on Windows 11
		fn(hwnd, 35, &theme.canvas, sizeof(theme.canvas));
		fn(hwnd, 36, &theme.text, sizeof(theme.text));
	}
	FreeLibrary(dwm);
}

void syncSoundSettings(HWND hwnd, const CatSettings& settings) {
	const auto sync = [&](int modeId, int sliderId, int valueId, int mode, int volume) {
		SendMessageW(GetDlgItem(hwnd, modeId), CB_SETCURSEL, mode, 0);
		HWND slider = GetDlgItem(hwnd, sliderId);
		SendMessageW(slider, TBM_SETPOS, TRUE, volume);
		EnableWindow(slider, mode != 0);
		InvalidateRect(slider, nullptr, FALSE);
		SetWindowTextW(GetDlgItem(hwnd, valueId), (std::to_wstring(volume) + L"%").c_str());
	};
	sync(ID_KEY_SOUND, ID_KEY_SOUND_VOLUME, ID_KEY_SOUND_VALUE, settings.keySoundProfile, settings.keySoundVolume);
	sync(ID_PURR_MODE, ID_PURR_VOLUME, ID_PURR_VALUE, settings.purrMode, settings.purrVolume);
}

void rebuildCombosAndSync(AppState& app, bool skipLangCombo = false, bool reloadKeyboard = true);

void repopulateCombo(HWND combo, std::initializer_list<const wchar_t*> options, int sel) {
	if (!combo) return;
	SendMessageW(combo, CB_RESETCONTENT, 0, 0);
	for (const wchar_t* option : options) {
		SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(option));
	}
	SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(sel), 0);
	InvalidateRect(combo, nullptr, FALSE);
}

void refreshSettingsFonts(AppState& app) {
	HWND hwnd = app.settingsWnd;
	if (!hwnd || !IsWindow(hwnd)) return;
	const float k = app.settingsScale;
	const auto px = [k](int value) { return static_cast<int>(std::lround(value * k)); };
	const wchar_t* face = app.settings.isEnglish ? L"Segoe UI" : paw::paper::cjkFace();
	const auto makeFont = [&](int size, int weight) {
		return CreateFontW(-px(size), 0, 0, 0, weight, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
			DEFAULT_PITCH | FF_SWISS, face);
	};
	HFONT newFont = makeFont(14, FW_NORMAL);
	HFONT newBold = makeFont(14, FW_SEMIBOLD);
	HFONT newTitle = makeFont(17, FW_SEMIBOLD);
	HFONT newSub = makeFont(12, FW_NORMAL);
	if (!newFont || !newBold || !newTitle || !newSub) {
		if (newFont) DeleteObject(newFont);
		if (newBold) DeleteObject(newBold);
		if (newTitle) DeleteObject(newTitle);
		if (newSub) DeleteObject(newSub);
		return;
	}
	HFONT oldFont = app.settingsFont;
	HFONT oldBold = app.settingsBoldFont;
	HFONT oldTitle = app.settingsTitleFont;
	HFONT oldSub = app.settingsSubFont;
	app.settingsFont = newFont;
	app.settingsBoldFont = newBold;
	app.settingsTitleFont = newTitle;
	app.settingsSubFont = newSub;

	for (HWND child = GetWindow(hwnd, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
		const int cid = GetDlgCtrlID(child);
		HFONT targetFont = app.settingsFont;
		if (cid == ID_HEADER_TITLE) targetFont = app.settingsTitleFont;
		else if (cid == ID_HEADER_SUB || cid == ID_PEEK_SHORTCUT_NOTE || cid == ID_PET_NAME_NOTE ||
				cid == ID_NOTES_HINT || cid == ID_SECRET_NOTE || cid == ID_INTERACTION_NOTE || cid == ID_PRIVACY_NOTE || cid == ID_AUTOSTART_NOTE || cid == ID_SHARE_NOTE || cid == ID_SCREENSHOT_HOTKEY_NOTE ||
				cid == ID_CHK_SS_MOD_CTRL || cid == ID_CHK_SS_MOD_ALT ||
				cid == ID_CHK_SS_MOD_SHIFT || cid == ID_CHK_SS_MOD_WIN) {
			targetFont = app.settingsSubFont;
		}
		SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(targetFont), FALSE);
	}
	if (oldFont) DeleteObject(oldFont);
	if (oldBold) DeleteObject(oldBold);
	if (oldTitle) DeleteObject(oldTitle);
	if (oldSub) DeleteObject(oldSub);
}

void syncInteractionMode(HWND hwnd, const CatSettings& settings) {
	const int mode = settings.interactionMode;
	SendMessageW(GetDlgItem(hwnd, ID_INTERACTION_MODE), CB_SETCURSEL, mode, 0);
	const wchar_t* hints[] = { L"我会安静陪着你，不影响定时播报哦～", L"偶尔搭句话，陪主人忙里偷个闲～", L"有好多小话想跟你说，忙的时候我会乖乖等你～" };
	const wchar_t* hintsEn[] = { L"Quiet company. Scheduled greetings stay independent.", L"A little company during a natural pause.", L"More little chats, but only when you pause." };
	SetDlgItemTextW(hwnd, ID_INTERACTION_NOTE, settings.isEnglish ? hintsEn[mode] : hints[mode]);
	if (HWND note = GetDlgItem(hwnd, ID_INTERACTION_NOTE)) InvalidateRect(note, nullptr, TRUE);
}

void refreshSettingsLanguage(AppState& app, bool fromLangCombo = false) {
	HWND hwnd = app.settingsWnd;
	if (!hwnd || !IsWindow(hwnd)) return;
	HWND prevFocus = GetFocus();
	const bool en = app.settings.isEnglish;
	const auto tr = [&](const wchar_t* zh, const wchar_t* eng) -> const wchar_t* { return en ? eng : zh; };
	const auto setText = [&](int id, const wchar_t* caption) {
		if (HWND ctl = GetDlgItem(hwnd, id)) SetWindowTextW(ctl, caption);
	};

	app.settingsUpdating = true;
	SetWindowTextW(hwnd, tr(L"Cat \u8BBE\u7F6E", L"Cat Settings"));
	setText(ID_SETTINGS_CLOSE, tr(L"关闭",L"Close"));
	setText(ID_HEADER_TITLE, tr(L"Cat \u8BBE\u7F6E", L"Cat Settings"));
	setText(ID_TAB_0, tr(L"\u5916\u89C2", L"Appearance"));
	setText(ID_TAB_1, tr(L"\u4E92\u52A8", L"Interaction"));
	setText(ID_TAB_2, tr(L"\u7CFB\u7EDF", L"System"));

	setText(ID_LBL_COAT, tr(L"\u732B\u54AA\u76AE\u80A4", L"Cat Skin"));
	setText(ID_BTN_RENAME_SKIN, tr(L"\u6539\u540D\u2026", L"Rename\u2026"));
	setText(ID_BTN_DELETE_SKIN, tr(L"\u5220\u9664", L"Delete"));
	setText(ID_LBL_KB, tr(L"\u952E\u76D8\u914D\u8272", L"Keyboard"));
	setText(ID_LBL_EYE, tr(L"\u77B3\u8272", L"Eye Color"));
	setText(ID_BTN_EDIT_MODE, tr(L"\u6846\u9009\u8C03\u6574", L"Edit Box"));
	setText(ID_CHK_OUTLINE, tr(L"\u767D\u8272\u5916\u63CF\u8FB9\uFF08\u8D34\u7EB8\u98CE\uFF09", L"White Sticker Outline"));
	setText(ID_CHK_FLIP, tr(L"\u6C34\u5E73\u955C\u50CF\u7FFB\u8F6C", L"Flip Horizontal"));
	setText(ID_LBL_ROT, tr(L"\u65CB\u8F6C\u89D2\u5EA6", L"Rotation"));
	setText(ID_BTN_ROT_ZERO, tr(L"\u56DE\u6B63 0\u00B0", L"Reset 0\u00B0"));
	setText(ID_LBL_SCALE, tr(L"\u684C\u5BA0\u5927\u5C0F", L"Scale"));
	setText(ID_BTN_RESET_POS, tr(L"\u91CD\u7F6E\u4F4D\u7F6E", L"Reset"));

	setText(ID_LBL_TYPING_LIMB, tr(L"\u591A\u952E\u6253\u5B57\u65B9\u5F0F", L"Multi-Key Typing"));
	int limbIdx = app.settings.footEasterEgg
		? (app.settings.tailEasterEgg ? 0 : 1)
		: (app.settings.tailEasterEgg ? 2 : 3);
	repopulateCombo(GetDlgItem(hwnd, ID_TYPING_LIMB_COMBO), {
		tr(L"\u540E\u811A + \u5C3E\u5DF4\uFF083 \u952E\u540E\u811A / 4 \u952E\u5C3E\u5DF4\uFF09", L"Hind Foot + Tail (3-Key / 4-Key)"),
		tr(L"\u4EC5\u540E\u811A\u6253\u5B57", L"3rd Hind Foot Only"),
		tr(L"\u4EC5\u5C3E\u5DF4\u6253\u5B57", L"Tail Typing Only"),
		tr(L"\u4EC5\u4E24\u53EA\u524D\u722A\u6253\u5B57", L"Two Front Paws Only")
	}, limbIdx);
	setText(ID_CHK_MARQUEE, tr(L"\u952E\u76D8\u8DD1\u9A6C\u706F\u6D41\u5149", L"Keyboard RGB Marquee"));
	setText(ID_LBL_MARQUEE_MODE, tr(L"\u8DD1\u9A6C\u706F\u6A21\u5F0F", L"Marquee Mode"));
	repopulateCombo(GetDlgItem(hwnd, ID_MARQUEE_MODE), {
		tr(L"\u5FAA\u73AF\u64AD\u653E\u5168\u90E8\uFF08\u81EA\u52A8\u8F6E\u6362\uFF09", L"Cycle All (Auto-Rotate)"),
		tr(L"\u5355\u5411\u626B\u63CF\uFF08\u5DE6 \u2192 \u53F3\uFF0C\u539F\u7248\uFF09", L"Single Sweep (Left \u2192 Right)"),
		tr(L"\u5FAA\u73AF\u73AF\u7ED5\uFF08\u65E0\u7F1D\u8854\u63A5\uFF09", L"Loop Wrap (Seamless)"),
		tr(L"\u6D9F\u6F2A\u6269\u6563\uFF08\u4E2D\u5FC3\u5411\u4E24\u4FA7\uFF09", L"Ripple (Centre \u2192 Edges)")
	}, (static_cast<int>(app.settings.marqueeMode) + 1) % 4);
	setText(ID_CHK_LEVEL_KEYBOARD, tr(L"\u952E\u76D8\u6C34\u5E73\u6446\u653E", L"Level Keyboard"));
	setText(ID_CHK_ALWAYS_HUNT, tr(L"\u59CB\u7EC8\u4FDD\u6301\u72E9\u730E\u59FF\u6001", L"Always Stay in Hunting Pose"));
	setText(ID_LBL_KEY_SOUND, tr(L"\u952E\u76D8\u97F3\u6548", L"Keyboard Sound"));
	repopulateCombo(GetDlgItem(hwnd, ID_KEY_SOUND), {
		tr(L"\u5173\u95ED", L"Off"),
		tr(L"\u7EA2\u8F74\uFF08\u7EBF\u6027 \u00B7 \u6C89\u7A33\uFF09", L"Linear (Red Switch)"),
		tr(L"\u8336\u8F74\uFF08\u6BB5\u843D \u00B7 \u6E29\u6DA6\uFF09", L"Tactile (Brown Switch)"),
		tr(L"\u9752\u8F74\uFF08\u6E05\u8106 \u00B7 \u5494\u54D2\uFF09", L"Clicky (Blue Switch)"),
		tr(L"\u9EBB\u5C06\u97F3\uFF08\u539A\u6DA6 \u00B7 \u54AF\u54D2\uFF09", L"Mahjong (Marbly Thock)")
	}, app.settings.keySoundProfile);
	setText(ID_LBL_KEY_SOUND_VOL, tr(L"\u97F3\u6548\u97F3\u91CF", L"Sound Volume"));
	setText(ID_LBL_PURR_MODE, tr(L"\u547C\u565C\u58F0", L"Cat Purring"));
	repopulateCombo(GetDlgItem(hwnd, ID_PURR_MODE), {
		tr(L"\u5173\u95ED", L"Off"),
		tr(L"\u6478\u5934\u4E0E\u7761\u89C9", L"Pet & Sleep"),
		tr(L"\u5E38\u9A7B\u767D\u566A\u97F3\uFF08\u751F\u6C14\uFF0F\u7729\u6655\u505C\u6B62\uFF09", L"Always White Noise")
	}, app.settings.purrMode);
	setText(ID_LBL_PURR_VOL, tr(L"\u547C\u565C\u97F3\u91CF", L"Purr Volume"));
	setText(ID_LBL_PEEK_SHORTCUT, tr(L"\u9690\u85CF\u6A21\u5F0F\u5FEB\u6377\u952E", L"Hide Mode Shortcut"));
	setText(ID_BTN_PEEK_SAVE, tr(L"\u4FDD\u5B58", L"Save"));
	setText(ID_PEEK_SHORTCUT_RESET, tr(L"\u6062\u590D\u9ED8\u8BA4", L"Reset"));
	setText(ID_LBL_PET_NAME, tr(L"\u684C\u5BA0\u540D\u5B57", L"Pet Name"));
	setText(ID_BTN_RENAME_PET, tr(L"\u6539\u540D\u2026", L"Rename\u2026"));
	setText(ID_PET_NAME_NOTE, tr(L"\u5728 CIMI \u547C\u53EB\u81EA\u5B9A\u4E49\u540D\u5B57\u6216\u300C\u4E8C\u72D7\u300D\uFF0C\u684C\u5BA0\u90FD\u4F1A\u51FA\u73B0\u3002",
								L"Say your custom name or \u4E8C\u72D7 in CIMI to wake Cat."));
	setText(ID_LBL_PRIVACY, tr(L"\u9632\u7AA5\u6A21\u5F0F", L"Privacy Mode"));
	repopulateCombo(GetDlgItem(hwnd, ID_PRIVACY_COMBO), {
		tr(L"\u5173\u95ED\uFF1A\u6B63\u5E38\u663E\u793A\u6309\u952E", L"Off: Show actual keys"),
		tr(L"\u4F4E\uFF1A\u9690\u85CF\u6309\u952E\u5B57\u7B26", L"Low: Hide key labels"),
		tr(L"\u9AD8\uFF1A\u663E\u793A\u6A21\u62DF\u6309\u952E", L"High: Simulate keys")
	}, static_cast<int>(app.settings.keyboardPrivacy));
	setText(ID_CHK_MOUSE_BUBBLES, tr(L"\u663E\u793A\u9F20\u6807\u6309\u952E\u6C14\u6CE1", L"Show Mouse Click Bubbles"));
	setText(ID_CHK_SECRET_MOMENTS, tr(L"秘密小动作", L"Secret Moves"));
	setText(ID_SECRET_NOTE, tr(L"偶尔偷偷做些小动作，陪主人度过忙碌的一天～", L"Little surprises to keep you company on busy days."));
	setText(ID_PRIVACY_NOTE, tr(L"Cat \u5728\u672C\u673A\u8FD0\u884C\uFF0C\u65E0\u9700\u8054\u7F51\uFF0C\u4E5F\u4E0D\u4F1A\u4FDD\u5B58\u4F60\u7684\u8F93\u5165\u5185\u5BB9\u3002",
								L"Cat works offline on this device and never saves what you type."));

	setText(ID_CHK_TOPMOST, tr(L"\u5168\u5C4F\u5E94\u7528\u4E0A\u65B9\u7F6E\u9876\u663E\u793A", L"Always On Top"));
	setText(ID_CHK_AUTOHIDE_FS, tr(L"\u5168\u5C4F\u5E94\u7528\u65F6\u81EA\u52A8\u9690\u85CF", L"Auto-Hide in Fullscreen"));
	setText(ID_CHK_CLICKTHROUGH, tr(L"\u5B8C\u5168\u9F20\u6807\u7A7F\u900F\uFF08\u6309\u4F4F Alt \u62D6\u52A8\uFF09", L"Full Click-Through (Alt)"));
	setText(ID_CHK_AUTO_HEADPHONES, tr(L"\u4F1A\u8BAE\u81EA\u52A8\u6234\u8033\u673A", L"Meeting Headphones"));
	setText(ID_CHK_MEETING_TUCK, tr(L"\u4F1A\u8BAE\u81EA\u52A8\u9690\u85CF\u684C\u5BA0", L"Auto-Hide Pet During Meetings"));
	setText(ID_CHK_MEETING_MUTE, tr(L"\u4F1A\u8BAE\u81EA\u52A8\u5173\u95ED\u97F3\u6548", L"Mute Cat Sounds During Meetings"));
	setText(ID_CHK_HOURLY, tr(L"\u6574\u70B9\u732B\u5934\u62A5\u65F6", L"Hourly Announcement"));
	setText(ID_CHK_GREETING, tr(L"定时猫头播报", L"Scheduled Cat Greetings"));
	setText(ID_LBL_INTERACTION, tr(L"互动气泡", L"Interaction Bubbles"));
	repopulateCombo(GetDlgItem(hwnd, ID_INTERACTION_MODE), {
		tr(L"安静", L"Quiet"), tr(L"偶尔说", L"Sometimes"), tr(L"话唠", L"Chatty")
	}, app.settings.interactionMode);
	syncInteractionMode(hwnd, app.settings);
	setText(ID_CHK_AUTOSTART, tr(L"\u5F00\u673A\u81EA\u52A8\u542F\u52A8", L"Launch at Windows Sign-In"));
	setText(ID_LBL_LANG, tr(L"\u8BED\u8A00 / Language", L"Language"));
	setText(ID_CHK_HIDE_SCREENSHOTS, tr(L"\u622A\u56FE\u81EA\u52A8\u9690\u85CF\u732B\u732B", L"Hide Cat in Screenshots"));
	setText(ID_LBL_SCREENSHOT_HOTKEY, tr(L"\u81EA\u5B9A\u4E49\u622A\u56FE\u5FEB\u6377\u952E", L"Screenshot Key"));
	setText(ID_BTN_SCREENSHOT_SAVE, tr(L"\u4FDD\u5B58", L"Save"));
	setText(ID_BTN_SCREENSHOT_RESET, tr(L"\u9ED8\u8BA4", L"Reset"));
	setText(ID_BTN_SCREENSHOT_CLEAR, tr(L"\u6E05\u9664", L"Clear"));
	setText(ID_LBL_SCREENSHOT_MANUAL, tr(L"\u624B\u52A8\u7EC4\u5408\uFF08\u9632\u51B2\u7A81\uFF09", L"Manual Pick"));
	if (HWND keyCb = GetDlgItem(hwnd, ID_COMBO_SS_KEY)) {
		const LRESULT prevSel = SendMessageW(keyCb, CB_GETCURSEL, 0, 0);
		SendMessageW(keyCb, CB_RESETCONTENT, 0, 0);
		for (const auto& opt : windows_shortcut::manualKeyOptions()) {
			SendMessageW(keyCb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en ? opt.labelEn : opt.labelZh));
		}
		SendMessageW(keyCb, CB_SETCURSEL, prevSel, 0);
		InvalidateRect(keyCb, nullptr, FALSE);
	}

	refreshSettingsFonts(app);
	rebuildCombosAndSync(app, fromLangCombo);
	app.settingsUpdating = false;
	app.forceRedraw = true;
	app.nextFrameTime = 0.0;
	RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
	if (prevFocus && IsWindow(prevFocus) && IsWindowVisible(prevFocus) && GetFocus() != prevFocus) {
		SetFocus(prevFocus);
	}
}

void rebuildCombosAndSync(AppState& app, bool skipLangCombo, bool reloadKeyboard) {
	HWND hwnd = app.settingsWnd;
	if (!hwnd) return;
	app.settingsUpdating = true;
	bool en = app.settings.isEnglish;
	auto tr = [&](const wchar_t* zh, const wchar_t* eng) -> const wchar_t* { return en ? eng : zh; };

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
		if (HWND hDelete = GetDlgItem(hwnd, ID_BTN_DELETE_SKIN)) {
			EnableWindow(hDelete, app.skins.canDelete(app.settings.customSkin));
			InvalidateRect(hDelete, nullptr, TRUE);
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

	if (reloadKeyboard && !app.libraries.pending()) app.kbLibrary.reload();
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

	int scalePct = std::clamp((int)std::lround(app.settings.scale * 100.0f), 45, 250);
	SendMessageW(GetDlgItem(hwnd, ID_SCALE_SCROLL), TBM_SETPOS, TRUE, scalePct);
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
	setChk(ID_CHK_MEETING_MUTE, app.settings.autoMuteInMeeting);
	setChk(ID_CHK_ALWAYS_HUNT, app.settings.alwaysHunt);
	syncSoundSettings(hwnd, app.settings);
	setChk(ID_CHK_CLICKTHROUGH, app.settings.fullClickThrough);
	setChk(ID_CHK_GREETING, app.settings.dailyGreetingEnabled);
	syncInteractionMode(hwnd, app.settings);
	setChk(ID_CHK_HOURLY, app.settings.hourlyAnnouncement);
	setChk(ID_CHK_MOUSE_BUBBLES, app.settings.showMouseClickBubbles);
	setChk(ID_CHK_SECRET_MOMENTS, app.settings.secretMoments);
	syncNotesControls(app);
	SetDlgItemTextW(hwnd, ID_CHK_HIDE_SHARE, tr(L"共享屏幕时自动隐身", L"Hide Cat While Sharing"));
	SetDlgItemTextW(hwnd, ID_SHARE_NOTE, tr(L"识别飞书、钉钉的共享提示。重要会议请提前右键托盘图标手动隐身。", L"Feishu / DingTalk. For privacy, hide from the tray before sharing."));
	setChk(ID_CHK_HIDE_SHARE, app.settings.hideWhenSharing);
	setChk(ID_CHK_HIDE_SCREENSHOTS, app.settings.hideInScreenshots);
	if (HWND nameVal = GetDlgItem(hwnd, ID_PET_NAME_VAL)) {
		SetWindowTextW(nameVal, app.settings.petName.c_str());
		InvalidateRect(nameVal, nullptr, FALSE);
	}
	SendMessageW(GetDlgItem(hwnd, ID_PRIVACY_COMBO), CB_SETCURSEL, (WPARAM)app.settings.keyboardPrivacy, 0);
	syncPeekShortcutControls(app);
	syncAutoStartControls(app);
	syncScreenshotShortcutControls(app);

	int limbIdx = app.settings.footEasterEgg
		? (app.settings.tailEasterEgg ? 0 : 1)
		: (app.settings.tailEasterEgg ? 2 : 3);
	SendMessageW(GetDlgItem(hwnd, ID_TYPING_LIMB_COMBO), CB_SETCURSEL, (WPARAM)limbIdx, 0);
	if (!skipLangCombo) {
		HWND langCb = GetDlgItem(hwnd, ID_LANG_COMBO);
		const WPARAM targetLang = static_cast<WPARAM>(app.settings.isEnglish ? 1 : 0);
		if (langCb && SendMessageW(langCb, CB_GETCURSEL, 0, 0) != static_cast<LRESULT>(targetLang)) {
			SendMessageW(langCb, CB_SETCURSEL, targetLang, 0);
		}
	}

	app.settingsUpdating = false;
}
} // namespace settings_ui

void showSettingsWindow(AppState& app);

void refreshSettingsWindow(AppState& app) {
	if (app.settingsWnd && IsWindow(app.settingsWnd)) {
		settings_ui::rebuildCombosAndSync(app);
	}
}

namespace settings_view {
using namespace settings_appearance;
int px(const AppState& a,int v){ return int(std::lround(v*a.settingsScale)); }
struct Range {
	int top, bottom, last, pos, left, right, thumb, length, travel;
	Range(const AppState& a) {
		RECT client{};GetClientRect(a.settingsWnd,&client);
		top=px(a,96);bottom=client.bottom-px(a,8);
		const int page=a.settingsTab==0?appearanceHeight:a.settingsTab==1?height:systemHeight;
		last=std::max(0,px(a,page)-int(client.bottom));
		pos=std::clamp(a.settingsScroll[a.settingsTab],0,last);
		left=client.right-px(a,17); right=client.right-px(a,2);
		const int track=std::max(1,bottom-top);
		length=std::clamp(MulDiv(track,track,track+last),std::min(track,px(a,34)),track);
		travel=track-length;
		thumb=top+(last?MulDiv(pos,travel,last):0);
	}
};
constexpr UINT_PTR ScrollFrameId=0x4353;
void discardFrame(AppState& a){
	if(a.scrollFrame.target>=0 && a.settingsWnd)KillTimer(a.settingsWnd,ScrollFrameId);
	a.scrollFrame.target=-1;
}
void layout(AppState& a,int requested,bool switching=false){
	discardFrame(a);
	HWND win=a.settingsWnd;
	if(!win||a.settingsLayout)return;
	Range r(a);
	int& offset=a.settingsScroll[a.settingsTab];
	int next=std::clamp(requested,0,r.last);
	if(!switching&&offset==next)return;
	a.settingsLayout=true;
	offset=next;
	auto& rows=a.settingsTabCtrls[a.settingsTab];
	constexpr UINT flags=SWP_NOZORDER|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOREDRAW|SWP_NOCOPYBITS;
	HDWP batch=BeginDeferWindowPos(int(rows.size()));
	for(auto& row:rows){
		row.prepare(next,r.top,r.bottom,switching);
		if(batch)batch=DeferWindowPos(batch,row.h,nullptr,row.left(),row.y-next,0,0,flags);
	}
	const bool moved=batch&&EndDeferWindowPos(batch);
	for(auto& row:rows){
		if(moved||SetWindowPos(row.h,nullptr,row.left(),row.y-next,0,0,flags))
			row.finish();
	}
	if(switching)for(auto& row:rows) ShowWindow(row.h,SW_SHOWNA);
	a.settingsLayout=false;
	// Compose the fixed header and page together once per merged frame.
	RedrawWindow(win,nullptr,nullptr,RDW_INVALIDATE|RDW_NOERASE|RDW_ALLCHILDREN);
}
void flushFrame(AppState& a){
	if(a.scrollFrame.target>=0)layout(a,a.scrollFrame.target);
}
void request(AppState& a,int y){
	auto& f=a.scrollFrame;
	bool first=f.target<0;
	f.target=y;
	const auto now=GetTickCount64();
	if(first){
		f.due=now+16;
		if(!SetTimer(a.settingsWnd,ScrollFrameId,12,nullptr))flushFrame(a);
	}else if(now>=f.due)flushFrame(a); // Continuous input can delay low-priority timers.
}
void wheel(AppState& a,WPARAM wp){
	if(a.settingsThumb>=0||a.slider.held||a.settingsLayout)return;
	Range r(a);if(!r.last)return;
	const auto& f=a.scrollFrame;
	int distance=f.lines==WHEEL_PAGESCROLL?r.bottom-r.top-px(a,32):px(a,18)*int(std::min(f.lines,12u));
	// Preserve the sub-pixel remainder of a precision wheel. Clamp each
	// individual delta, so reversing at a boundary responds immediately.
	a.settingsWheel+=int(GET_WHEEL_DELTA_WPARAM(wp))*distance;
	int delta=a.settingsWheel/WHEEL_DELTA;
	a.settingsWheel%=WHEEL_DELTA;
	int from=f.target>=0?f.target:r.pos;
	int to=std::clamp(from-delta,0,r.last);
	if((to==0&&a.settingsWheel>0)||(to==r.last&&a.settingsWheel<0))a.settingsWheel=0;
	if(to!=from)request(a,to);
}
void reveal(AppState& a, HWND child){
	if(a.settingsLayout||!a.settingsWnd)return;
	for(auto& row:a.settingsTabCtrls[a.settingsTab])if(row.h==child){
		discardFrame(a);a.settingsWheel=0;
		Range r(a);
		RECT rc{};GetWindowRect(child,&rc);
		int y=row.y-r.pos, h=rc.bottom-rc.top;
		if(y<r.top) layout(a,row.y-r.top-px(a,9));
		else if(y+h>r.bottom)layout(a,row.y+h-r.bottom+px(a,9));
		return;
	}
}
bool navigate(AppState& a,WPARAM key){
	if(a.shortcutGuard.isRecording())return false;
	Range r(a);
	if(!r.last)return false;
	int line=r.bottom-r.top-px(a,36);
	if(key==VK_PRIOR||key==VK_NEXT) layout(a,(a.scrollFrame.target>=0?a.scrollFrame.target:r.pos)+(key==VK_PRIOR?-line:line));
	else if((key==VK_HOME||key==VK_END)&&(GetKeyState(VK_CONTROL)&0x8000))layout(a,key==VK_HOME?0:r.last);
	else return false;
	return true;
}
void paint(AppState& a,Gdiplus::Graphics& g){
	Range r(a);
	const float k=a.settingsScale;
	auto state=g.Save();
	g.SetClip(Gdiplus::Rect(0,r.top,px(a,width),r.bottom-r.top),Gdiplus::CombineModeIntersect);
	g.TranslateTransform(0,-float(r.pos));
	drawPage(g,a.settingsColors,a.settingsTab,k);
	g.Restore(state);
	const auto& theme=a.settingsColors;
	rounded(g,margin*k+.5f,tabTop*k+.5f,(width-2*margin)*k-1.f,
			tabHeight*k-1.f,10*k,theme.group,theme.border,1.f);
	if(r.last){
		float bar=(a.settingsThumb>=0?7:5)*k;
		rounded(g,(r.left+r.right-bar)*.5f,float(r.thumb),bar,float(r.length),bar*.5f,
				a.settingsThumb>=0?theme.accent:cat_surface::highContrast()?theme.text:(a.settingsDark?RGB(143,144,153):RGB(177,171,162)));
	}
}
}

namespace settings_slider {
using namespace settings_ui;

void flush(AppState& app,bool preview) {
	HWND h=app.slider.pending;
	if(!h)return;
	app.slider.pending=nullptr;
	app.settings.saveToRegistry();
	if(!preview||!IsWindowEnabled(h)||!canPlayPetAudio(app))return;
	if(GetDlgCtrlID(h)==ID_KEY_SOUND_VOLUME && app.settings.keySoundProfile)
		app.keySound.preview();
	else if(GetDlgCtrlID(h)==ID_PURR_VOLUME && app.settings.purrMode)
		app.keySound.previewPurr();
}

void finish(AppState& app,HWND h,bool preview) {
	// Releasing capture can synchronously send another TB_ENDTRACK. Resolve
	// pending state first so a cancelled drag can't play an audio preview.
	if(app.slider.pending==h)flush(app,preview);
	if(app.slider.held==h) {
		app.slider.held=nullptr;
		if(GetCapture()==h) ReleaseCapture();
		InvalidateRect(h,nullptr,FALSE);
	}
}

// Preview changes in memory. The final coordinate supplied on button-up may
// differ from the most recent mouse move when Windows coalesces messages.
void change(AppState& app,HWND h,int code) {
	const int id=GetDlgCtrlID(h);
	if(id!=ID_SCALE_SCROLL&&id!=ID_ROT_SCROLL&&id!=ID_KEY_SOUND_VOLUME&&id!=ID_PURR_VOLUME)return;
	if(app.slider.pending&&app.slider.pending!=h)flush(app,false);
	int pos=int(SendMessageW(h,TBM_GETPOS,0,0));
	int label=0;
	auto& s=app.settings;
	if(id==ID_ROT_SCROLL) {
		// Pointer-only snap. Arrow keys must be able to leave 0 and +/-90.
		if(code==TB_THUMBTRACK||code==TB_THUMBPOSITION) {
			for(int stop:{-90,0,90})if(std::abs(pos-stop)<=3 && pos!=stop) {
				pos=stop;
				SendMessageW(h,TBM_SETPOS,TRUE,pos);
				break;
			}
		}
		if(s.rotationDeg!=float(pos)){s.rotationDeg=float(pos);label=ID_ROT_VAL;}
	} else if(id==ID_SCALE_SCROLL) {
		if(s.scale!=pos/100.f) {
			s.scale=pos/100.f;
			applyWindowScaleAndPosition(app,true,false);
			RECT r{};
			if(!app.isTucked&&GetWindowRect(app.hwnd,&r)){s.posX=r.left;s.posY=r.top;}
			label=ID_SCALE_VAL;
		}
	} else if(id==ID_KEY_SOUND_VOLUME&&s.keySoundVolume!=pos) {
		s.keySoundVolume=pos;
		app.keySound.configure(s.keySoundProfile,pos);
		label=ID_KEY_SOUND_VALUE;
	} else if(id==ID_PURR_VOLUME&&s.purrVolume!=pos) {
		s.purrVolume=pos;
		app.keySound.configurePurr(s.purrMode,pos);
		label=ID_PURR_VALUE;
	}
	if(label) {
		app.slider.pending=h;
		if(id==ID_SCALE_SCROLL||id==ID_ROT_SCROLL){app.forceRedraw=true;app.nextFrameTime=0.;}
		HWND value=GetDlgItem(app.settingsWnd,label);
		SetWindowTextW(value,(std::to_wstring(pos)+(id==ID_ROT_SCROLL?L"\u00B0":L"%")).c_str());
		InvalidateRect(h,nullptr,FALSE);
		UpdateWindow(h);
		UpdateWindow(value);
	}
	if(code==TB_ENDTRACK)flush(app,true);
}

bool pointer(AppState& app,HWND h,UINT msg,WPARAM wp,LPARAM lp) {
	auto& d=app.slider;
	const bool start=msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK;
	const bool release=msg==WM_LBUTTONUP;
	if(msg==WM_CAPTURECHANGED&&d.held!=h)return false;
	if(msg==WM_CAPTURECHANGED||msg==WM_CANCELMODE||msg==WM_KILLFOCUS||
		 (msg==WM_ENABLE&&!wp)||(msg==WM_SHOWWINDOW&&!wp)||msg==WM_DESTROY) {
		finish(app,h,false);
		return false;
	}
	if(!start&&d.held!=h)return false;
	if(msg==WM_MOUSEWHEEL)return true;
	if(msg==WM_KEYDOWN&&wp==VK_ESCAPE){finish(app,h,false);return true;}
	if(!start&&!release&&msg!=WM_MOUSEMOVE)return false;
	if(msg==WM_MOUSEMOVE && !(wp&MK_LBUTTON))return true;
	if(!IsWindowEnabled(h))return true;
	RECT rc{};GetClientRect(h,&rc);
	const settings_appearance::TrackAxis axis(h,rc,app.settingsScale);
	const int x=short(LOWORD(lp));
	if(start) {
		SetFocus(h);
		SetCapture(h);
		d.held=h;
		d.grip=std::abs(x-axis.thumb)<=10.5f*app.settingsScale?x-axis.thumb:0.f;
		InvalidateRect(h,nullptr,FALSE);
	}
	const int pos=axis.valueAt(x-d.grip);
	if(int(SendMessageW(h,TBM_GETPOS,0,0))!=pos) {
		SendMessageW(h,TBM_SETPOS,TRUE,pos);
		change(app,h,TB_THUMBTRACK);
	}
	if(release||GetCapture()!=h)finish(app,h,release);
	return true;
}
} // namespace settings_slider


void switchSettingsTab(AppState& app, int tab) {
	if(app.slider.held)settings_slider::finish(app,app.slider.held,false);
	settings_slider::flush(app,false);
	settings_ui::cancelPeekShortcutRecording(app);
	settings_ui::cancelScreenshotShortcutRecording(app);
	if(!app.settingsWnd)return;
	if(app.scrollFrame.target>=0)app.settingsScroll[app.settingsTab]=app.scrollFrame.target;
	settings_view::discardFrame(app);
	if(app.settingsThumb>=0&&GetCapture()==app.settingsWnd)ReleaseCapture();
	app.settingsTab=std::clamp(tab,0,2);
	app.settingsWheel=0;app.settingsThumb=-1;
	for(int t=0;t<3;++t)if(t!=app.settingsTab)
		for(auto& entry:app.settingsTabCtrls[t])ShowWindow(entry.h,SW_HIDE);
	settings_view::layout(app,app.settingsScroll[app.settingsTab],true);
}


LRESULT CALLBACK settingsControlPaintProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
										UINT_PTR id, DWORD_PTR context) {
	auto* app = reinterpret_cast<AppState*>(context);
	const auto kind = static_cast<settings_appearance::Control>(id);
	const bool track=kind==settings_appearance::Control::Trackbar;
	if (app && app->settingsWnd) {
		if (msg==WM_LBUTTONDOWN||msg==WM_LBUTTONDBLCLK){
			// Freeze the control *before* a slider captures the pointer. Pinned
			// tabs keep the pending offset for the page we're leaving.
			const int id=GetDlgCtrlID(hwnd);
			if(id<settings_ui::ID_TAB_0||id>settings_ui::ID_TAB_2){
				settings_view::discardFrame(*app);
				app->settingsWheel=0;
			}
		}
		if(track&&settings_slider::pointer(*app,hwnd,msg,wp,lp))return 0;
		// Focus may be restored by activation, DPI changes or a combo closing.
		// Only explicit keyboard navigation should move the viewport.
		if (msg == WM_MOUSEWHEEL || msg == WM_KEYDOWN) {
			const bool open = kind == settings_appearance::Control::Combo &&
					SendMessageW(hwnd, CB_GETDROPPEDSTATE, 0, 0);
			if (!open) {
				if (msg == WM_MOUSEWHEEL) { settings_view::wheel(*app,wp); return 0; }
				if (!(track&&(wp==VK_PRIOR||wp==VK_NEXT))&&settings_view::navigate(*app,wp)) return 0;
				if(wp==VK_SPACE||wp==VK_RETURN||wp==VK_LEFT||wp==VK_RIGHT||wp==VK_UP||wp==VK_DOWN)
					settings_view::reveal(*app,hwnd);
			}
		}
	}
	if (msg == WM_NCDESTROY) {
		RemovePropW(hwnd, L"CatCtrlHover");
		RemoveWindowSubclass(hwnd, settingsControlPaintProc, id);
		return DefSubclassProc(hwnd, msg, wp, lp);
	}
	if (msg == WM_MOUSEMOVE) {
		if (!GetPropW(hwnd, L"CatCtrlHover")) {
			SetPropW(hwnd, L"CatCtrlHover", reinterpret_cast<HANDLE>(1));
			TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
			TrackMouseEvent(&tme);
			InvalidateRect(hwnd, nullptr, FALSE);
		}
	} else if (msg == WM_MOUSELEAVE) {
		RemovePropW(hwnd, L"CatCtrlHover");
		InvalidateRect(hwnd, nullptr, FALSE);
	}
	if (kind != settings_appearance::Control::Edit && kind != settings_appearance::Control::HoverOnly) {
		if (msg == WM_ERASEBKGND) return TRUE;
		if (msg == WM_PAINT || msg == WM_PRINTCLIENT) {
			PAINTSTRUCT paint{};
			HDC dc = msg == WM_PAINT ? BeginPaint(hwnd, &paint) : reinterpret_cast<HDC>(wp);
			if (dc) settings_appearance::drawControl(hwnd, dc, app->settingsColors, app->settingsScale, kind);
			if (msg == WM_PAINT) EndPaint(hwnd, &paint);
			return 0;
		}
	}
	const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
	if (!IsWindow(hwnd)) return result;
	if(track) {
		if(msg==WM_KEYUP&&app&&app->slider.pending==hwnd&&!app->slider.held)
			settings_slider::flush(*app,true);
		if((msg==TBM_SETPOS&&wp)||msg==TBM_SETRANGEMIN||msg==TBM_SETRANGEMAX)
			InvalidateRect(hwnd,nullptr,FALSE);
	}
	switch (msg) {
		case WM_SETFOCUS:
		case WM_KILLFOCUS:
			if (kind == settings_appearance::Control::Edit) {
				HWND parent = GetParent(hwnd);
				RECT rect{};
				GetWindowRect(hwnd, &rect);
				MapWindowPoints(nullptr, parent, reinterpret_cast<POINT*>(&rect), 2);
				const int pad = static_cast<int>(std::ceil(12 * app->settingsScale));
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
		case WM_SETTINGCHANGE:
		case WM_SYSCOLORCHANGE:
		case WM_THEMECHANGED:
			if(app&&hwnd==app->settingsWnd){
				SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&app->scrollFrame.lines,0);
				app->settingsDark=settings_ui::isWindowsDarkMode();
				app->settingsColors=settings_appearance::colors(app->settingsDark);
				RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
			}
			break;
		case WM_TIMER:
			if(wParam==settings_view::ScrollFrameId&&app&&app->settingsWnd==hwnd){
				settings_view::flushFrame(*app);
				return 0;
			}
			break;
		case WM_MOUSEWHEEL:
			if (app && app->settingsWnd) settings_view::wheel(*app,wParam);
			return 0;
		case WM_KEYDOWN:
			if (app && app->settingsWnd && settings_view::navigate(*app,wParam)) return 0;
			break;
		case WM_LBUTTONDOWN:
			if (app && app->settingsWnd) {
				settings_view::Range r(*app);
				int x=(short)LOWORD(lParam),y=(short)HIWORD(lParam);
				if (r.last && x>=r.left && x<=r.right && y>=r.top && y<r.bottom) {
					settings_view::discardFrame(*app);
					app->settingsWheel=0;
					if (y>=r.thumb && y<r.thumb+r.length) {
						app->settingsThumb=y-r.thumb;
						SetCapture(hwnd);
						InvalidateRect(hwnd,nullptr,FALSE);
					} else {
						int page=r.bottom-r.top-settings_view::px(*app,30);
						settings_view::layout(*app,r.pos+(y<r.thumb?-page:page));
					}
					return 0;
				}
			}
			break;
		case WM_MOUSEMOVE:
		case WM_LBUTTONUP:
			if (app && app->settingsThumb>=0 && GetCapture()==hwnd) {
				// Ignore synthetic moves during capture changes. Commit the actual release point.
				if (msg == WM_LBUTTONUP || (wParam & MK_LBUTTON)) {
					settings_view::Range r(*app);
					int drag=int((short)HIWORD(lParam))-r.top-app->settingsThumb;
					if (r.travel) {
						int goal=MulDiv(std::clamp(drag,0,r.travel),r.last,r.travel);
						if(msg==WM_LBUTTONUP)settings_view::layout(*app,goal);
						else settings_view::request(*app,goal);
					}
				}
				if (msg == WM_MOUSEMOVE) return 0;
			} else break;
			[[fallthrough]];
		case WM_CAPTURECHANGED:
		case WM_CANCELMODE:
			if (app && app->settingsThumb>=0) {
				settings_view::discardFrame(*app);
				app->settingsThumb=-1;
				if (GetCapture()==hwnd) ReleaseCapture();
				InvalidateRect(hwnd,nullptr,FALSE);
			}
			break;
		case WM_NCHITTEST: {
			auto hit=DefWindowProcW(hwnd,msg,wParam,lParam);
			POINT p{(short)LOWORD(lParam),(short)HIWORD(lParam)};
			ScreenToClient(hwnd,&p);
			if(app&&hit==HTCLIENT && p.y<app->settingsScale*54)return HTCAPTION;
			return hit;
		}
		case WM_ERASEBKGND:
			return TRUE; // WM_PAINT fills the whole invalid region.
		case WM_NOTIFY:
			if (const auto* nm = reinterpret_cast<const NMHDR*>(lParam); nm && nm->code == NM_CUSTOMDRAW) {
				using namespace settings_ui;
				const UINT_PTR cid = nm->idFrom;
				if (cid == ID_ROT_SCROLL || cid == ID_SCALE_SCROLL ||
					cid == ID_KEY_SOUND_VOLUME || cid == ID_PURR_VOLUME) {
					return CDRF_SKIPDEFAULT;
				}
			}
			break;
		case WM_PAINT: {
			PAINTSTRUCT ps{};
			HDC hdc = BeginPaint(hwnd, &ps);
			if (app) {
				const float k=app->settingsScale;
				RECT rc{};GetClientRect(hwnd,&rc);
				const auto& theme=app->settingsColors;
				{
					Gdiplus::Graphics g(hdc);
					g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
					settings_appearance::rounded(g,.5f,.5f,rc.right-1.f,rc.bottom-1.f,13*k,theme.canvas,theme.border,1);
					settings_view::paint(*app,g);
				}
				paw::paper::Canvas header(hdc,k,app->settings.isEnglish);
				header.g.TranslateTransform(2.f,4.f);header.cat();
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
				const auto& theme = app->settingsColors;
				const HDC dc = reinterpret_cast<HDC>(wParam);
				const HWND ctl = reinterpret_cast<HWND>(lParam);
				const int cid = ctl ? GetDlgCtrlID(ctl) : 0;
				const bool muted = cid == ID_HEADER_SUB || cid == ID_PET_NAME_NOTE || cid == ID_PEEK_SHORTCUT_NOTE
					|| cid == ID_NOTES_HINT || cid == ID_SECRET_NOTE || cid == ID_INTERACTION_NOTE || cid == ID_PRIVACY_NOTE || cid == ID_AUTOSTART_NOTE || cid == ID_SHARE_NOTE || cid == ID_SCREENSHOT_HOTKEY_NOTE
					|| cid == ID_SCALE_VAL || cid == ID_ROT_VAL
					|| cid == ID_KEY_SOUND_VALUE || cid == ID_PURR_VALUE;
				const bool warnAutoStart = cid == ID_AUTOSTART_NOTE &&
					(app->startupStatus.status == windows_startup::Status::BlockedByPolicy ||
					app->startupStatus.status == windows_startup::Status::DisabledByTaskManager ||
					app->startupStatus.status == windows_startup::Status::Failed);
				const bool warnShortcut = (cid == ID_PEEK_SHORTCUT_NOTE && app->peekNoteIsError) ||
					(cid == ID_SCREENSHOT_HOTKEY_NOTE && app->screenshotNoteIsError);
				const bool field = msg == WM_CTLCOLOREDIT;
				const bool header = cid == ID_HEADER_TITLE || cid == ID_HEADER_SUB;
				const COLORREF background = field ? theme.field : header ? theme.canvas : theme.card;
				// WS_CLIPCHILDREN leaves the old pixels beneath a moved STATIC.
				// Erase the complete label box, including the area after its text.
				if(msg==WM_CTLCOLORSTATIC&&ctl){
					RECT rect{}; GetClientRect(ctl,&rect);
					settings_appearance::fill(dc,rect,background);
				}
				SetBkMode(dc, field ? OPAQUE : TRANSPARENT);
				SetBkColor(dc, background);
				SetTextColor(dc, (warnAutoStart || warnShortcut) ? theme.danger : muted ? theme.muted : theme.text);
				SetDCBrushColor(dc, background);
				return reinterpret_cast<LRESULT>(GetStockObject(DC_BRUSH));
			}
			break;
		case WM_MEASUREITEM:
			if (auto* item = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam); item && app && item->CtlType == ODT_COMBOBOX) {
				item->itemHeight = static_cast<UINT>(std::lround(26 * app->settingsScale));
				return TRUE;
			}
			break;
		case WM_HSCROLL:
			if(app&&!app->settingsUpdating&&lParam)
				settings_slider::change(*app,reinterpret_cast<HWND>(lParam),LOWORD(wParam));
			return 0;
		case WM_DRAWITEM: {
			const auto* item = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
			if (!item || !app) break;
			using namespace settings_appearance;
			using namespace settings_ui;
			const auto& theme = app->settingsColors;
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
					rounded(g, r.left + 4 * k, r.top + 1.5f * k, r.right - r.left - 8 * k,
							r.bottom - r.top - 3 * k, 6 * k, theme.accent);
				}
				const auto text = comboCaption(item->hwndItem, static_cast<LRESULT>(static_cast<int>(item->itemID)));
				r.left += std::lround(12 * k);
				r.right -= std::lround(8 * k);
				drawText(item->hDC, app->settingsFont, text.c_str(), r, highlight ? theme.accentText : theme.text, DT_LEFT);
				return TRUE;
			}
			if (item->CtlType != ODT_BUTTON) break;

			const auto id = static_cast<int>(item->CtlID);
			const bool tab = id >= ID_TAB_0 && id <= ID_TAB_2;
			const bool currentTab = tab && id - ID_TAB_0 == app->settingsTab;
			const bool destructive = id == ID_BTN_DELETE_SKIN;
			const bool disabled = (item->itemState & ODS_DISABLED) != 0;
			const bool hovered = isControlHovered(item->hwndItem);
			fill(item->hDC, r, tab ? theme.group : theme.card);

			COLORREF bg = theme.field;
			COLORREF fg = theme.text;
			COLORREF outline = focused && !disabled ? theme.accent : theme.border;
			if(id==ID_SETTINGS_CLOSE){
				fill(item->hDC,r,theme.canvas);
				paw::paper::Canvas icon(item->hDC,k,app->settings.isEnglish);
				if(focused||hovered||selected)icon.box({1,1,28,28},app->settingsDark?0x4e3937:0xf4e1dc,14);
				icon.mark(paw::paper::Mark::close,15,15,hovered||selected?0xc44338:app->settingsDark?0xefe5d4:0x6f6358,16);
				return TRUE;
			}
			const bool recordingBtn = (id == (app->recordingNote?ID_NOTES_CHORD:ID_PEEK_SHORTCUT) && app->shortcutGuard.isRecordingPeek()) ||
									 (id == ID_SCREENSHOT_HOTKEY && app->shortcutGuard.isRecordingScreenshot());
			if (disabled) {
				bg = theme.canvas;
				fg = theme.muted;
				outline = theme.border;
			} else if (recordingBtn) {
				bg = theme.hover;
				fg = theme.accent;
				outline = theme.accent;
			} else if (tab) {
				if (currentTab) {
					bg = theme.card;
					fg = theme.text;
					outline = focused ? theme.accent : theme.border;
				} else {
					bg = selected ? theme.pressed : hovered ? theme.hover : theme.group;
					fg = hovered || selected ? theme.text : theme.muted;
					outline = focused ? theme.accent : CLR_INVALID;
				}
			} else if (destructive) {
				bg = selected ? theme.dangerHover : hovered ? theme.dangerHover : theme.field;
				fg = (selected || hovered) ? theme.danger : theme.text;
				outline = (selected || hovered || focused) ? theme.danger : theme.border;
			} else {
				bg = selected ? theme.pressed : hovered ? theme.hover : theme.field;
				fg = theme.text;
				outline = (focused || hovered || selected) ? theme.accent : theme.border;
			}
			if (!tab || currentTab || focused || selected || hovered) {
				Gdiplus::Graphics g(item->hDC);
				g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
				rounded(g, r.left + 0.75f, r.top + 0.75f, r.right - r.left - 1.5f,
						r.bottom - r.top - 1.5f, (tab ? 7.5f : 8.0f) * k, bg, outline,
						focused ? 1.5f * k : 1.0f);
			}
			wchar_t caption[160]{};
			GetWindowTextW(item->hwndItem, caption, ARRAYSIZE(caption));
			r.left += std::lround(5 * k);
			r.right -= std::lround(5 * k);
			drawText(item->hDC, currentTab ? app->settingsBoldFont : app->settingsFont,
					caption, r, fg, DT_CENTER);
			return TRUE;
		}
		case WM_COMMAND: {
			if (!app || app->settingsUpdating || app->hiddenByShare) return 0;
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
					app->forceRedraw = true;
					app->nextFrameTime = 0.0;
					refreshSettingsWindow(*app);
				} else if (id == ID_EYE_COMBO && sel <= (int)EyeColorTheme::OliveGold) {
					app->settings.overrideSkinIris = true;
					app->settings.eyeTheme = (EyeColorTheme)sel;
					app->settings.saveToRegistry();
					app->forceRedraw = true;
					app->nextFrameTime = 0.0;
				} else if (id == ID_KB_COMBO) {
					if (sel < 3) {
						app->settings.customKeyboard.clear();
						app->settings.keyboardTheme = (KeyboardTheme)sel;
					} else if ((size_t)(sel - 3) < app->kbLibrary.skins.size()) {
						app->settings.customKeyboard = app->kbLibrary.skins[sel - 3].id;
					}
					app->settings.saveToRegistry();
					app->forceRedraw = true;
					app->nextFrameTime = 0.0;
				} else if (id == ID_TYPING_LIMB_COMBO && sel <= 3) {
					app->settings.footEasterEgg = (sel == 0 || sel == 1);
					app->settings.tailEasterEgg = (sel == 0 || sel == 2);
					app->settings.saveToRegistry();
				} else if (id == ID_MARQUEE_MODE && sel <= 3) {
					app->settings.marqueeMode = static_cast<KeyboardMarqueeMode>((sel + 3) % 4);
					app->settings.saveToRegistry();
					app->forceRedraw = true;
				} else if (id == ID_INTERACTION_MODE && sel >= 0 && sel <= 2) {
					app->settings.interactionMode = sel;
					pauseInteractions(*app);
					app->settings.saveToRegistry();
					settings_ui::syncInteractionMode(hwnd, app->settings);
				} else if (id == ID_PRIVACY_COMBO && sel <= 2) {
					settings_ui::selectPrivacy(*app, static_cast<KeyboardPrivacy>(sel));
				} else if (id == ID_KEY_SOUND && sel <= 4) {
					app->settings.keySoundProfile = sel;
					app->keySound.configure(sel, app->settings.keySoundVolume);
					syncSoundSettings(hwnd, app->settings);
					app->settings.saveToRegistry();
					if (canPlayPetAudio(*app) && sel != 0) app->keySound.preview();
				} else if (id == ID_PURR_MODE && sel <= 2) {
					app->settings.purrMode = sel;
					app->keySound.configurePurr(sel, app->settings.purrVolume);
					syncSoundSettings(hwnd, app->settings);
					app->settings.saveToRegistry();
					if (canPlayPetAudio(*app) && sel != 0) app->keySound.previewPurr();
				} else if (id == ID_COMBO_SS_KEY) {
					settings_ui::stageScreenshotManualSelection(*app);
				} else if (id == ID_LANG_COMBO) {
					bool newEn = (sel == 1);
					if (newEn != app->settings.isEnglish) {
						app->settings.isEnglish = newEn;
						kuro_i18n::currentLanguage() = newEn ? kuro_i18n::LANG_EN : kuro_i18n::LANG_ZH;
						app->settings.saveToRegistry();
						updateTrayTip(*app);
						refreshSettingsLanguage(*app, true);
					}
				}
				return 0;
			}
			if (code == BN_CLICKED) {
				auto isChk = [&](int cid) { return SendMessageW(GetDlgItem(hwnd, cid), BM_GETCHECK, 0, 0) == BST_CHECKED; };
				switch (id) {
					case ID_SETTINGS_CLOSE: PostMessageW(hwnd,WM_CLOSE,0,0);break;
					case ID_TAB_0:
					case ID_TAB_1:
					case ID_TAB_2:
						settings_ui::cancelPeekShortcutRecording(*app);
						settings_ui::cancelScreenshotShortcutRecording(*app);
						switchSettingsTab(*app, id - ID_TAB_0);
						break;
					case ID_BTN_RENAME_SKIN:
						if (!app->settings.customSkin.empty()) promptRenameSkin(*app, app->settings.customSkin);
						break;
					case ID_BTN_DELETE_SKIN:
						confirmDeleteSkin(*app);
						break;
					case ID_BTN_ROT_ZERO:
						app->settings.rotationDeg = 0.0f;
						app->settings.saveToRegistry();
						app->forceRedraw = true;
						app->nextFrameTime = 0.0;
						refreshSettingsWindow(*app);
						break;
					case ID_BTN_RESET_POS:
						app->settings.scale = 0.70f;
						app->settings.rotationDeg = 0.0f;
						app->settings.flipHorizontal = false;
						app->settings.posX = -99999;
						app->settings.posY = -99999;
						app->peekPositionChosen = false;
						app->peekOffsetFromBottom = 0;
						applyWindowScaleAndPosition(*app, false, true);
						app->forceRedraw = true;
						app->nextFrameTime = 0.0;
						refreshSettingsWindow(*app);
						break;
					case ID_BTN_EDIT_MODE:
						if (app->isTucked) togglePeek(*app);
						app->settings.isEditMode = !app->settings.isEditMode;
						app->forceRedraw = true;
						app->nextFrameTime = 0.0;
						break;
					case ID_CHK_FLIP:
						app->settings.flipHorizontal = isChk(id);
						app->settings.saveToRegistry();
						app->forceRedraw = true;
						app->nextFrameTime = 0.0;
						break;
					case ID_CHK_OUTLINE:
						app->settings.whiteOutline = isChk(id);
						app->settings.saveToRegistry();
						app->forceRedraw = true;
						app->nextFrameTime = 0.0;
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
					case ID_NOTES:{
						auto p=app->notes.prefs;p.enabled=isChk(id);
						bool ok=app->notes.settings(p);
						if(!app->notes.prefs.enabled){
							app->notePanel.close();app->wall.hide();
							if(app->recordingNote)cancelPeekShortcutRecording(*app);
						}
						resumeNoteKey(*app);syncNotesControls(*app,ok?nullptr:app->notes.message(app->settings.isEnglish).c_str());
						app->forceRedraw=true;updateMeetingAudioPolling(*app);
						break;
					}
					case ID_NOTES_CHORD:
						cancelScreenshotShortcutRecording(*app);
						if(app->recordingNote)cancelPeekShortcutRecording(*app);
						else {
							cancelPeekShortcutRecording(*app);suspendGlobalPeekHotkey(*app);
							app->shortcutGuard.beginRecordingPeek();app->recordingNote=true;
							SetFocus(GetDlgItem(hwnd,ID_NOTES_CHORD));syncNotesControls(*app);
						}break;
					case ID_NOTES_HEALTH:
					case ID_NOTES_LOOK: {
						RECT area{};GetWindowRect(hwnd,&area);
						if(id==ID_NOTES_HEALTH)app->notePanel.health(area);
						else app->notePanel.appearance(area);
						break;
					}
					case ID_CHK_SECRET_MOMENTS:
						app->settings.secretMoments = isChk(id);
						pauseSecrets(*app);
						updateMeetingAudioPolling(*app);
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
						app->forceRedraw = true;
						app->nextFrameTime = 0.0;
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
							skipCurrentHour(*app);
							if (app->isVisible && !app->shielded() && !app->sessionSuspended && !app->screensAsleep) { ShowWindow(app->hwnd, SW_SHOWNOACTIVATE); assertTopmost(*app); }
						}
						app->nextHousekeepingTime = 0.0;
						break;
					case ID_CHK_AUTO_HEADPHONES:
						app->settings.autoHeadphonesOnMusic = isChk(id);
						app->settings.saveToRegistry();
						updateMeetingPresentation(*app, nowSeconds());
						break;
					case ID_CHK_MEETING_TUCK:
						app->settings.autoTuckInMeeting = isChk(id);
						app->settings.saveToRegistry();
						updateMeetingPresentation(*app, nowSeconds());
						break;
					case ID_CHK_MEETING_MUTE:
						app->settings.autoMuteInMeeting = isChk(id);
						app->settings.saveToRegistry();
						updateMeetingPresentation(*app, nowSeconds());
						break;
					case ID_CHK_ALWAYS_HUNT:
						app->settings.alwaysHunt = isChk(id);
						app->settings.saveToRegistry();
						app->forceRedraw = true;
						app->nextFrameTime = 0.0;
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
					case ID_CHK_MOUSE_BUBBLES:
						app->settings.showMouseClickBubbles = isChk(id);
						if (!app->settings.showMouseClickBubbles) {
							app->physics.clearMouseBubbles();
						}
						app->settings.saveToRegistry();
						app->forceRedraw = true;
						app->nextFrameTime = 0.0;
						break;
					case ID_CHK_AUTOSTART: {
						if (app->login.pending()) break;
						const bool want = isChk(id);
						const auto path = windows_startup::currentExecutablePath();
						const windows_startup::RegistryBackend registry;
						const LONG saved = registry.writePreference(want);
						if (saved == ERROR_SUCCESS) {
							app->settings.launchAtStartup = want;
							app->startupStatus = windows_startup::applyPreference(want, path, registry);
						} else {
							const auto live = windows_startup::queryStatus(path, registry);
							app->startupStatus = {windows_startup::Status::Failed,
								static_cast<DWORD>(saved), live.actualEnabled};
						}
						settings_ui::syncAutoStartControls(*app);
						break;
					}
					case ID_BTN_RENAME_PET:
						promptRenamePet(*app);
						break;
					case ID_PEEK_SHORTCUT:
						settings_ui::cancelScreenshotShortcutRecording(*app);
						if (app->shortcutGuard.isRecordingPeek()) {
							settings_ui::cancelPeekShortcutRecording(*app);
						} else {
							settings_ui::suspendGlobalPeekHotkey(*app);
							app->shortcutGuard.beginRecordingPeek();
							SetFocus(GetDlgItem(hwnd, ID_PEEK_SHORTCUT));
							settings_ui::syncPeekShortcutControls(*app);
						}
						break;
					case ID_BTN_PEEK_SAVE:
						if (app->hasPendingPeekEdit && windows_shortcut::isValidPeekChord(app->pendingPeekChord)) {
							settings_ui::replacePeekHotkey(*app, app->pendingPeekChord.mods, app->pendingPeekChord.vk, true);
						}
						break;
					case ID_PEEK_SHORTCUT_RESET:
						settings_ui::cancelPeekShortcutRecording(*app);
						settings_ui::replacePeekHotkey(*app, windows_shortcut::kDefaultPeekChord.mods,
													 windows_shortcut::kDefaultPeekChord.vk, true);
						break;
					case ID_CHK_HIDE_SHARE:
						app->settings.hideWhenSharing = isChk(id);
						app->settings.saveToRegistry();
						configureSharing(*app);
						break;
					case ID_CHK_HIDE_SCREENSHOTS:
						app->captureRetries = 0;
						app->settings.hideInScreenshots = isChk(id);
						app->settings.saveToRegistry();
						applyScreenshotCaptureExclusion(*app);
						if (!app->settings.hideInScreenshots) {
							app->lastScreenshotOverlayVisible = false;
							app->screenshotAvoidance.reset();
							setHiddenByScreenshot(*app, false);
						} else {
							app->lastScreenshotPollTime = nowSeconds() - 1.0;
							updateScreenshotAvoidance(*app, nowSeconds());
						}
						settings_ui::syncScreenshotShortcutControls(*app);
						break;
					case ID_SCREENSHOT_HOTKEY:
						settings_ui::cancelPeekShortcutRecording(*app);
						if (app->shortcutGuard.isRecordingScreenshot()) {
							settings_ui::cancelScreenshotShortcutRecording(*app);
						} else {
							settings_ui::suspendGlobalPeekHotkey(*app);
							app->shortcutGuard.beginRecordingScreenshot();
							SetFocus(GetDlgItem(hwnd, ID_SCREENSHOT_HOTKEY));
							settings_ui::syncScreenshotShortcutControls(*app);
						}
						break;
					case ID_BTN_SCREENSHOT_SAVE: {
						if (!app->hasPendingScreenshotEdit) {
							settings_ui::syncScreenshotShortcutControls(*app, app->settings.isEnglish
								? L"Record or pick a new shortcut first, then click Save."
								: L"请先录制或手动选择新的快捷键，再点击「保存」。", false, false);
						} else {
							settings_ui::commitScreenshotShortcut(*app, app->pendingScreenshotChord);
						}
						break;
					}
					case ID_BTN_SCREENSHOT_RESET:
						settings_ui::cancelScreenshotShortcutRecording(*app);
						settings_ui::commitScreenshotShortcut(*app, windows_shortcut::kDefaultScreenshotChord);
						break;
					case ID_BTN_SCREENSHOT_CLEAR: {
						settings_ui::cancelScreenshotShortcutRecording(*app);
						const UINT prevKey = app->settings.screenshotHotkeyVirtualKey;
						const UINT prevMods = app->settings.screenshotHotkeyModifiers;
						const bool prevCfg = app->settings.screenshotHotkeyConfigured;
						const bool prevConflict = app->settings.screenshotConflictOnUpgrade;
						app->settings.screenshotHotkeyVirtualKey = 0;
						app->settings.screenshotHotkeyModifiers = 0;
						app->settings.screenshotHotkeyConfigured = true;
						app->settings.screenshotConflictOnUpgrade = false;
						if (!app->settings.saveToRegistry()) {
							app->settings.screenshotHotkeyVirtualKey = prevKey;
							app->settings.screenshotHotkeyModifiers = prevMods;
							app->settings.screenshotHotkeyConfigured = prevCfg;
							app->settings.screenshotConflictOnUpgrade = prevConflict;
							settings_ui::syncScreenshotShortcutControls(*app, app->settings.isEnglish
								? L"Failed to save cleared shortcut."
								: L"清除失败，未能写入设置。", true);
						} else {
							settings_ui::syncScreenshotShortcutControls(*app, app->settings.isEnglish
								? L"Custom screenshot shortcut cleared."
								: L"已清除自定义截图快捷键。", false);
						}
						break;
					}
					case ID_CHK_SS_MOD_CTRL:
					case ID_CHK_SS_MOD_ALT:
					case ID_CHK_SS_MOD_SHIFT:
					case ID_CHK_SS_MOD_WIN:
						settings_ui::stageScreenshotManualSelection(*app);
						break;
				}
			}
			return 0;
		}
		case WM_ACTIVATE:
			if (app) {
				if (LOWORD(wParam) == WA_INACTIVE) {
					settings_ui::cancelPeekShortcutRecording(*app);
					settings_ui::cancelScreenshotShortcutRecording(*app);
				} else {
					settings_ui::refreshAutoStartStatus(*app);
					settings_ui::syncAutoStartControls(*app);
				}
			}
			break;
		case WM_SYSCOMMAND:
			if (app && app->shortcutGuard.isActionsSuspended() && (wParam & 0xfff0) == SC_KEYMENU) return 0;
			break;
		case WM_CLOSE:
			DestroyWindow(hwnd);
			return 0;

		case WM_DESTROY:
			if (app && app->settingsWnd == hwnd) {
				if(app->slider.held)settings_slider::finish(*app,app->slider.held,false);
				settings_slider::flush(*app,false);
				settings_view::discardFrame(*app);
				app->settingsThumb=-1;
				app->settingsWnd = nullptr;
				app->recordingNote=false;
				app->hasPendingPeekEdit = false;
				app->pendingPeekChord = {};
				app->hasPendingScreenshotEdit = false;
				app->pendingScreenshotChord = {};
				if (app->shortcutGuard.isActionsSuspended()) {
					app->shortcutGuard.forceIdle();
					settings_ui::resumeGlobalPeekHotkey(*app);
				}
				for (int t = 0; t < 3; ++t) app->settingsTabCtrls[t].clear();
				if (app->settingsFont) { DeleteObject(app->settingsFont); app->settingsFont = nullptr; }
				if (app->settingsBoldFont) { DeleteObject(app->settingsBoldFont); app->settingsBoldFont = nullptr; }
				if (app->settingsTitleFont) { DeleteObject(app->settingsTitleFont); app->settingsTitleFont = nullptr; }
				if (app->settingsSubFont) { DeleteObject(app->settingsSubFont); app->settingsSubFont = nullptr; }
			}
			return 0;
	}
	return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void showSettingsWindow(AppState& app) {
	if (app.hiddenByShare) return;
	pauseSecrets(app);
	if (app.settingsWnd && IsWindow(app.settingsWnd)) {
		settings_ui::refreshAutoStartStatus(app);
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
	const DWORD style = WS_POPUP | WS_SYSMENU | WS_CLIPCHILDREN;
	RECT frame{};
	AdjustWindowRectEx(&frame, style, FALSE, 0);
	const int frameW = frame.right - frame.left;
	const int frameH = frame.bottom - frame.top;
	const int workW = work.right - work.left;
	const int workH = work.bottom - work.top;
	constexpr int maxTabHeight = 472;
	const float k = std::max(0.55f, std::min({ dpiScale, (workW - frameW - 24.0f) / width,
														(workH - frameH - 24.0f) / maxTabHeight }));
	app.settingsScale = k;
	const auto px = [k](int value) { return static_cast<int>(std::lround(value * k)); };

	settings_ui::refreshAutoStartStatus(app);

	app.settingsDark = isWindowsDarkMode();
	app.settingsColors = colors(app.settingsDark);
	SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&app.scrollFrame.lines,0);
	const wchar_t* face = app.settings.isEnglish ? L"Segoe UI" : paw::paper::cjkFace();
	const auto font = [&](int size, int weight) {
		return CreateFontW(-px(size), 0, 0, 0, weight, FALSE, FALSE, FALSE,
			DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
			DEFAULT_PITCH | FF_SWISS, face);
	};
	app.settingsFont = font(14, FW_NORMAL);
	app.settingsBoldFont = font(14, FW_SEMIBOLD);
	app.settingsTitleFont = font(17, FW_SEMIBOLD);
	app.settingsSubFont = font(12, FW_NORMAL);

	const auto tr = [&](const wchar_t* zh, const wchar_t* en) { return app.settings.isEnglish ? en : zh; };
	const int winW = px(width) + frameW;
	const int winH = px(maxTabHeight) + frameH;
	HWND win = CreateWindowExW(WS_EX_CONTROLPARENT | WS_EX_APPWINDOW | WS_EX_COMPOSITED, SETTINGS_WINDOW_CLASS,
		tr(L"Cat \u8BBE\u7F6E", L"Cat Settings"), style, work.left + (workW - winW) / 2,
		work.top + (workH - winH) / 2, winW, winH, nullptr, nullptr, inst, nullptr);
	if (!win) {
		for (auto* handle : { &app.settingsFont, &app.settingsBoldFont, &app.settingsTitleFont, &app.settingsSubFont }) {
			if (*handle) DeleteObject(*handle);
			*handle = nullptr;
		}
		return;
	}

	app.settingsWnd = win;
	cat_surface::roundWindow(win, k);
	for (auto& controls : app.settingsTabCtrls) controls.clear();
	applyDwmDarkTitleBar(win, app.settingsDark);

	const auto add = [&](int page, const wchar_t* cls, const wchar_t* caption, DWORD controlStyle,
						int x, int y, int w, int h, int id = 0, HFONT controlFont = nullptr) {
		if (page >= 0) controlStyle |= WS_CLIPSIBLINGS;
		HWND control = CreateWindowExW(0, cls, caption, WS_CHILD | WS_VISIBLE | controlStyle,
			px(x), px(y), px(w), px(h), win, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), inst, nullptr);
		if (control) {
			SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(controlFont ? controlFont : app.settingsFont), TRUE);
			if (page >= 0) app.settingsTabCtrls[page].push_back({control,px(x),px(y)});
		}
		return control;
	};
	const auto skinControl = [&](HWND control, Control type) {
		if (control) SetWindowSubclass(control, settingsControlPaintProc, static_cast<UINT_PTR>(type),
									 reinterpret_cast<DWORD_PTR>(&app));
	};
	const auto label = [&](int page, const wchar_t* caption, int y, int id = 0, int rowH = 30) {
		add(page, L"STATIC", caption, SS_LEFT | SS_NOPREFIX | SS_CENTERIMAGE | SS_ENDELLIPSIS,
			rowLeft, y, fieldLeft - rowLeft - 12, rowH, id);
	};
	const auto note = [&](int page, const wchar_t* caption, int y, int id, int h = 18) {
		add(page, L"STATIC", caption, SS_LEFT | SS_NOPREFIX | SS_ENDELLIPSIS,
			rowLeft, y, rowRight - rowLeft, h, id, app.settingsSubFont);
	};
	const auto button = [&](int page, const wchar_t* caption, int x, int y, int w, int id, int h = 30) {
		const HWND control = add(page, L"BUTTON", caption, BS_OWNERDRAW | WS_TABSTOP, x, y, w, h, id);
		skinControl(control, Control::HoverOnly);
		return control;
	};
	const auto combo = [&](int page, int y, int w, int id, std::initializer_list<const wchar_t*> options = {}) {
		const auto control = add(page, L"COMBOBOX", L"", CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS |
			WS_VSCROLL | WS_TABSTOP, fieldLeft, y, w, 218, id);
		if (control) {
			skinControl(control, Control::Combo);
			SendMessageW(control, CB_SETITEMHEIGHT, 0, px(26));
			SendMessageW(control, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), px(24));
			for (const wchar_t* caption : options) SendMessageW(control, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(caption));
		}
		return control;
	};
	const auto toggle = [&](int page, const wchar_t* caption, int y, int id, int h = 30) {
		const auto control = add(page, L"BUTTON", caption, BS_AUTOCHECKBOX | WS_TABSTOP,
								rowLeft, y, rowRight - rowLeft, h, id);
		skinControl(control, Control::Switch);
	};
	const auto slider = [&](const wchar_t* caption, int y, int id, int valId, int buttonId,
							int lower, int upper, const wchar_t* buttonText, int labelId = 0) {
		label(0, caption, y, labelId, 30);
		const HWND track = add(0, TRACKBAR_CLASSW, L"", TBS_NOTICKS | WS_TABSTOP,
							 fieldLeft, y, 188, 30, id);
		skinControl(track, Control::Trackbar);
		SendMessageW(track, TBM_SETRANGEMIN, FALSE, lower);
		SendMessageW(track, TBM_SETRANGEMAX, TRUE, upper);
		SendMessageW(track, TBM_SETLINESIZE, 0, id == ID_SCALE_SCROLL ? 2 : 1);
		SendMessageW(track, TBM_SETPAGESIZE, 0, id == ID_SCALE_SCROLL ? 10 : 15);
		const HWND value = add(0, L"STATIC", L"", SS_RIGHT | SS_NOPREFIX, 400, y + 4, 46, 22, valId);
		skinControl(value, Control::SliderValue);
		button(0, buttonText, 454, y, rowRight - 454, buttonId, 30);
	};
	const auto audioSlider = [&](const wchar_t* caption, int y, int id, int valueId, int labelId = 0) {
		label(1, caption, y, labelId, 26);
		const HWND track = add(1, TRACKBAR_CLASSW, L"", TBS_NOTICKS | WS_TABSTOP,
							 fieldLeft, y, 282, 26, id);
		skinControl(track, Control::Trackbar);
		SendMessageW(track, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
		SendMessageW(track, TBM_SETLINESIZE, 0, 1);
		SendMessageW(track, TBM_SETPAGESIZE, 0, 10);
		const HWND value = add(1, L"STATIC", L"", SS_RIGHT | SS_NOPREFIX,
							 496, y + 2, 48, 22, valueId);
		skinControl(value, Control::SliderValue);
	};

	add(-1, L"STATIC", tr(L"Cat \u8BBE\u7F6E", L"Cat Settings"), SS_LEFT | SS_NOPREFIX,
		57, 10, width - 120, 23, ID_HEADER_TITLE, app.settingsTitleFont);
	add(-1, L"STATIC", L"", SS_LEFT | SS_ENDELLIPSIS | SS_NOPREFIX,
		57, 33, width - 120, 17, ID_HEADER_SUB, app.settingsSubFont);
	button(-1,tr(L"关闭",L"Close"),width-50,13,30,ID_SETTINGS_CLOSE,30);

	const int tabWidth = (width - 2 * margin - 6) / 3;
	const wchar_t* tabs[] = { tr(L"\u5916\u89C2", L"Appearance"), tr(L"\u4E92\u52A8", L"Interaction"), tr(L"\u7CFB\u7EDF", L"System") };
	for (int tab = 0; tab < 3; ++tab)
		button(-1, tabs[tab], margin + 3 + tab * tabWidth, tabTop + 3, tabWidth, ID_TAB_0 + tab, tabHeight - 6);

	const int fieldW = rowRight - fieldLeft;

	label(0, tr(L"\u732B\u54AA\u76AE\u80A4", L"Cat Skin"), 112, ID_LBL_COAT);
	combo(0, 112, 188, ID_COAT_COMBO);
	button(0, tr(L"\u6539\u540D\u2026", L"Rename\u2026"), 404, 112, 72, ID_BTN_RENAME_SKIN);
	button(0, tr(L"\u5220\u9664", L"Delete"), 482, 112, rowRight - 482, ID_BTN_DELETE_SKIN);
	label(0, tr(L"\u952E\u76D8\u914D\u8272", L"Keyboard"), 158, ID_LBL_KB);
	combo(0, 158, fieldW, ID_KB_COMBO);
	label(0, tr(L"\u77B3\u8272", L"Eye Color"), 204, ID_LBL_EYE);
	combo(0, 204, 238, ID_EYE_COMBO);
	button(0, tr(L"\u6846\u9009\u8C03\u6574", L"Edit Box"), 454, 204, rowRight - 454, ID_BTN_EDIT_MODE);

	toggle(0, tr(L"\u767D\u8272\u5916\u63CF\u8FB9\uFF08\u8D34\u7EB8\u98CE\uFF09", L"White Sticker Outline"), 262, ID_CHK_OUTLINE);
	toggle(0, tr(L"\u6C34\u5E73\u955C\u50CF\u7FFB\u8F6C", L"Flip Horizontal"), 307, ID_CHK_FLIP);
	slider(tr(L"\u65CB\u8F6C\u89D2\u5EA6", L"Rotation"), 352, ID_ROT_SCROLL, ID_ROT_VAL, ID_BTN_ROT_ZERO, -180, 180,
		 tr(L"\u56DE\u6B63 0\u00B0", L"Reset 0\u00B0"), ID_LBL_ROT);
	slider(tr(L"\u684C\u5BA0\u5927\u5C0F", L"Scale"), 399, ID_SCALE_SCROLL, ID_SCALE_VAL, ID_BTN_RESET_POS, 45, 250,
		 tr(L"\u91CD\u7F6E\u4F4D\u7F6E", L"Reset"), ID_LBL_SCALE);

	label(1, tr(L"\u591A\u952E\u6253\u5B57\u65B9\u5F0F", L"Multi-Key Typing"), 111, ID_LBL_TYPING_LIMB);
	combo(1, 111, fieldW, ID_TYPING_LIMB_COMBO, {
		tr(L"\u540E\u811A + \u5C3E\u5DF4\uFF083 \u952E\u540E\u811A / 4 \u952E\u5C3E\u5DF4\uFF09", L"Hind Foot + Tail (3-Key / 4-Key)"),
		tr(L"\u4EC5\u540E\u811A\u6253\u5B57", L"3rd Hind Foot Only"),
		tr(L"\u4EC5\u5C3E\u5DF4\u6253\u5B57", L"Tail Typing Only"),
		tr(L"\u4EC5\u4E24\u53EA\u524D\u722A\u6253\u5B57", L"Two Front Paws Only")
	});
	toggle(1, tr(L"\u952E\u76D8\u8DD1\u9A6C\u706F\u6D41\u5149", L"Keyboard RGB Marquee"), 153, ID_CHK_MARQUEE);
	label(1, tr(L"\u8DD1\u9A6C\u706F\u6A21\u5F0F", L"Marquee Mode"), 194, ID_LBL_MARQUEE_MODE);
	combo(1, 194, fieldW, ID_MARQUEE_MODE, {
		tr(L"\u5FAA\u73AF\u64AD\u653E\u5168\u90E8\uFF08\u81EA\u52A8\u8F6E\u6362\uFF09", L"Cycle All (Auto-Rotate)"),
		tr(L"\u5355\u5411\u626B\u63CF\uFF08\u5DE6 \u2192 \u53F3\uFF0C\u539F\u7248\uFF09", L"Single Sweep (Left \u2192 Right)"),
		tr(L"\u5FAA\u73AF\u73AF\u7ED5\uFF08\u65E0\u7F1D\u8854\u63A5\uFF09", L"Loop Wrap (Seamless)"),
		tr(L"\u6D9F\u6F2A\u6269\u6563\uFF08\u4E2D\u5FC3\u5411\u4E24\u4FA7\uFF09", L"Ripple (Centre \u2192 Edges)")
	});
	toggle(1, tr(L"\u952E\u76D8\u6C34\u5E73\u6446\u653E", L"Level Keyboard"), 235, ID_CHK_LEVEL_KEYBOARD);

	toggle(1, tr(L"\u59CB\u7EC8\u4FDD\u6301\u72E9\u730E\u59FF\u6001", L"Always Stay in Hunting Pose"), 286, ID_CHK_ALWAYS_HUNT, 28);
	label(1, tr(L"\u952E\u76D8\u97F3\u6548", L"Keyboard Sound"), 325, ID_LBL_KEY_SOUND);
	combo(1, 325, fieldW, ID_KEY_SOUND, {
		tr(L"\u5173\u95ED", L"Off"),
		tr(L"\u7EA2\u8F74\uFF08\u7EBF\u6027 \u00B7 \u6C89\u7A33\uFF09", L"Linear (Red Switch)"),
		tr(L"\u8336\u8F74\uFF08\u6BB5\u843D \u00B7 \u6E29\u6DA6\uFF09", L"Tactile (Brown Switch)"),
		tr(L"\u9752\u8F74\uFF08\u6E05\u8106 \u00B7 \u5494\u54D2\uFF09", L"Clicky (Blue Switch)"),
		tr(L"\u9EBB\u5C06\u97F3\uFF08\u539A\u6DA6 \u00B7 \u54AF\u54D2\uFF09", L"Mahjong (Marbly Thock)")
	});
	audioSlider(tr(L"\u97F3\u6548\u97F3\u91CF", L"Sound Volume"), 365, ID_KEY_SOUND_VOLUME, ID_KEY_SOUND_VALUE, ID_LBL_KEY_SOUND_VOL);
	label(1, tr(L"\u547C\u565C\u58F0", L"Cat Purring"), 401, ID_LBL_PURR_MODE);
	combo(1, 401, fieldW, ID_PURR_MODE, {
		tr(L"\u5173\u95ED", L"Off"),
		tr(L"\u6478\u5934\u4E0E\u7761\u89C9", L"Pet & Sleep"),
		tr(L"\u5E38\u9A7B\u767D\u566A\u97F3\uFF08\u751F\u6C14\uFF0F\u7729\u6655\u505C\u6B62\uFF09", L"Always White Noise")
	});
	audioSlider(tr(L"\u547C\u565C\u97F3\u91CF", L"Purr Volume"), 442, ID_PURR_VOLUME, ID_PURR_VALUE, ID_LBL_PURR_VOL);

	label(1, tr(L"\u9690\u85CF\u6A21\u5F0F\u5FEB\u6377\u952E", L"Hide Mode Shortcut"), 491, ID_LBL_PEEK_SHORTCUT, 28);
	button(1, L"", fieldLeft, 491, 174, ID_PEEK_SHORTCUT, 28);
	button(1, tr(L"\u4FDD\u5B58", L"Save"), fieldLeft + 180, 491, 64, ID_BTN_PEEK_SAVE, 28);
	button(1, tr(L"\u6062\u590D\u9ED8\u8BA4", L"Reset"), fieldLeft + 250, 491, rowRight - (fieldLeft + 250), ID_PEEK_SHORTCUT_RESET, 28);
	note(1, L"", 523, ID_PEEK_SHORTCUT_NOTE, 16);

	label(1, tr(L"\u684C\u5BA0\u540D\u5B57", L"Pet Name"), petNameRowY, ID_LBL_PET_NAME, 28);
	HWND petNameVal = add(1, L"STATIC", app.settings.petName.c_str(), SS_LEFT | SS_NOPREFIX,
						 fieldLeft, petNameRowY, 238, 28, ID_PET_NAME_VAL);
	skinControl(petNameVal, Control::ValuePill);
	button(1, tr(L"\u6539\u540D\u2026", L"Rename\u2026"), 454, petNameRowY, rowRight - 454, ID_BTN_RENAME_PET, 28);
	note(1, tr(L"\u5728 CIMI \u547C\u53EB\u81EA\u5B9A\u4E49\u540D\u5B57\u6216\u300C\u4E8C\u72D7\u300D\uFF0C\u684C\u5BA0\u90FD\u4F1A\u51FA\u73B0\u3002",
			 L"Say your custom name or \u4E8C\u72D7 in CIMI to wake Cat."), 581, ID_PET_NAME_NOTE, 16);

	label(1, tr(L"\u9632\u7AA5\u6A21\u5F0F", L"Privacy Mode"), 605, ID_LBL_PRIVACY);
	combo(1, 605, fieldW, ID_PRIVACY_COMBO, {
		tr(L"\u5173\u95ED\uFF1A\u6B63\u5E38\u663E\u793A\u6309\u952E", L"Off: Show actual keys"),
		tr(L"\u4F4E\uFF1A\u9690\u85CF\u6309\u952E\u5B57\u7B26", L"Low: Hide key labels"),
		tr(L"\u9AD8\uFF1A\u663E\u793A\u6A21\u62DF\u6309\u952E", L"High: Simulate keys")
	});
	toggle(1, tr(L"\u663E\u793A\u9F20\u6807\u6309\u952E\u6C14\u6CE1", L"Show Mouse Click Bubbles"), 645, ID_CHK_MOUSE_BUBBLES, 28);
	note(1, tr(L"Cat \u5728\u672C\u673A\u8FD0\u884C\uFF0C\u65E0\u9700\u8054\u7F51\uFF0C\u4E5F\u4E0D\u4F1A\u4FDD\u5B58\u4F60\u7684\u8F93\u5165\u5185\u5BB9\u3002",
			 L"Cat works offline on this device and never saves what you type."), 676, ID_PRIVACY_NOTE, 18);
	toggle(1, tr(L"秘密小动作", L"Secret Moves"), 715, ID_CHK_SECRET_MOMENTS, 28);
	note(1, tr(L"偶尔偷偷做些小动作，陪主人度过忙碌的一天～",
			 L"Little surprises to keep you company on busy days."), 743, ID_SECRET_NOTE, 18);
	auto notesToggle=add(1,L"BUTTON",L"",BS_AUTOCHECKBOX|WS_TABSTOP,rowLeft,771,150,28,ID_NOTES);
	skinControl(notesToggle,Control::Switch);
	button(1,L"",196,771,102,ID_NOTES_LOOK,28);
	button(1,L"",306,771,90,ID_NOTES_HEALTH,28);
	button(1,L"",404,771,140,ID_NOTES_CHORD,28);
	note(1,L"",804,ID_NOTES_HINT,18);

	toggle(2, tr(L"\u5168\u5C4F\u5E94\u7528\u4E0A\u65B9\u7F6E\u9876\u663E\u793A", L"Always On Top"), 111, ID_CHK_TOPMOST);
	toggle(2, tr(L"\u5168\u5C4F\u5E94\u7528\u65F6\u81EA\u52A8\u9690\u85CF", L"Auto-Hide in Fullscreen"), 154, ID_CHK_AUTOHIDE_FS);
	toggle(2, tr(L"\u5B8C\u5168\u9F20\u6807\u7A7F\u900F\uFF08\u6309\u4F4F Alt \u62D6\u52A8\uFF09", L"Full Click-Through (Alt)"), 197, ID_CHK_CLICKTHROUGH);
	toggle(2, tr(L"\u4F1A\u8BAE\u81EA\u52A8\u6234\u8033\u673A", L"Meeting Headphones"), 253, ID_CHK_AUTO_HEADPHONES);
	toggle(2, tr(L"\u4F1A\u8BAE\u81EA\u52A8\u9690\u85CF\u684C\u5BA0", L"Auto-Hide Pet During Meetings"), 296, ID_CHK_MEETING_TUCK);
	toggle(2, tr(L"\u4F1A\u8BAE\u81EA\u52A8\u5173\u95ED\u97F3\u6548", L"Mute Cat Sounds During Meetings"), 338, ID_CHK_MEETING_MUTE);
	toggle(2, tr(L"\u6574\u70B9\u732B\u5934\u62A5\u65F6", L"Hourly Announcement"), 380, ID_CHK_HOURLY);
	toggle(2, tr(L"定时猫头播报", L"Scheduled Cat Greetings"), 422, ID_CHK_GREETING);
	label(2, tr(L"互动气泡", L"Interaction Bubbles"), 463, ID_LBL_INTERACTION);
	combo(2, 463, fieldW, ID_INTERACTION_MODE, { tr(L"安静", L"Quiet"), tr(L"偶尔说", L"Sometimes"), tr(L"话唠", L"Chatty") });
	note(2, L"", 495, ID_INTERACTION_NOTE, 18);
	toggle(2, tr(L"\u5F00\u673A\u81EA\u52A8\u542F\u52A8", L"Launch at Windows Sign-In"), 523, ID_CHK_AUTOSTART);
	note(2, L"", 555, ID_AUTOSTART_NOTE, 18);
	label(2, tr(L"\u8BED\u8A00 / Language", L"Language"), 585, ID_LBL_LANG);
	combo(2, 585, fieldW, ID_LANG_COMBO, {L"\u7B80\u4F53\u4E2D\u6587", L"English"});
	toggle(2, tr(L"\u622A\u56FE\u81EA\u52A8\u9690\u85CF\u732B\u732B", L"Hide Cat in Screenshots"), 641, ID_CHK_HIDE_SCREENSHOTS);
	label(2, tr(L"\u81EA\u5B9A\u4E49\u622A\u56FE\u5FEB\u6377\u952E", L"Screenshot Key"), 682, ID_LBL_SCREENSHOT_HOTKEY, 28);
	button(2, L"", fieldLeft, 682, 156, ID_SCREENSHOT_HOTKEY, 28);
	button(2, tr(L"\u4FDD\u5B58", L"Save"), fieldLeft + 162, 682, 54, ID_BTN_SCREENSHOT_SAVE, 28);
	button(2, tr(L"\u9ED8\u8BA4", L"Reset"), fieldLeft + 222, 682, 54, ID_BTN_SCREENSHOT_RESET, 28);
	button(2, tr(L"\u6E05\u9664", L"Clear"), fieldLeft + 282, 682, rowRight - (fieldLeft + 282), ID_BTN_SCREENSHOT_CLEAR, 28);

	label(2, tr(L"\u624B\u52A8\u7EC4\u5408\uFF08\u9632\u51B2\u7A81\uFF09", L"Manual Pick"), 716, ID_LBL_SCREENSHOT_MANUAL, 28);
	auto modPill = [&](const wchar_t* caption, int x, int w, int cid) {
		const HWND ctl = add(2, L"BUTTON", caption, BS_AUTOCHECKBOX | WS_TABSTOP, x, 716, w, 28, cid, app.settingsSubFont);
		skinControl(ctl, Control::ModPill);
	};
	modPill(L"Ctrl",  fieldLeft,       40, ID_CHK_SS_MOD_CTRL);
	modPill(L"Alt",   fieldLeft + 44,  36, ID_CHK_SS_MOD_ALT);
	modPill(L"Shift", fieldLeft + 84,  46, ID_CHK_SS_MOD_SHIFT);
	modPill(L"Win",   fieldLeft + 134, 42, ID_CHK_SS_MOD_WIN);
	if (HWND keyCb = add(2, L"COMBOBOX", L"", CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS |
						WS_VSCROLL | WS_TABSTOP, fieldLeft + 182, 716, rowRight - (fieldLeft + 182), 218, ID_COMBO_SS_KEY)) {
		skinControl(keyCb, Control::Combo);
		SendMessageW(keyCb, CB_SETITEMHEIGHT, 0, px(26));
		SendMessageW(keyCb, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), px(22));
		for (const auto& opt : windows_shortcut::manualKeyOptions()) {
			SendMessageW(keyCb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(app.settings.isEnglish ? opt.labelEn : opt.labelZh));
		}
	}
	note(2, L"", 752, ID_SCREENSHOT_HOTKEY_NOTE, 18);
	toggle(2, L"", 795, ID_CHK_HIDE_SHARE);
	note(2, L"", 825, ID_SHARE_NOTE, 18);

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

// The tray remains a deliberate escape route. No statistics, skin names
// or note contents appear in the reduced menu during a share.
void showContextMenu(AppState& app, POINT screenPt, bool tray = false) {
	syncSharing(app);
	if (app.inContextMenu || app.screensAsleep || app.sessionSuspended) return;
	HMENU menu = CreatePopupMenu();
	if (!menu) return;
	bool en = app.settings.isEnglish;
	auto tr = [&](const wchar_t* zh, const wchar_t* eng) -> const wchar_t* { return en ? eng : zh; };

	constexpr UINT manual = 7401, disableAuto = 7402;
	const bool privateMenu = app.hiddenByShare;
	if (privateMenu && !tray) { DestroyMenu(menu); return; }
	HMENU coatMenu = nullptr, privacy = nullptr;
	enum : UINT { statusBonus = 1, statusPayday, statusStats };
	if (!privateMenu) {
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

	AppendMenuW(menu, MF_STRING, CMD_TOGGLE_VISIBLE,
		app.isTucked ? tr(L"显示桌宠", L"Show Pet") : tr(L"隐藏桌宠", L"Hide Pet"));

	coatMenu = CreatePopupMenu();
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
	AppendMenuW(coatMenu, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(coatMenu, MF_STRING, CMD_OPEN_WORKSHOP, tr(L"皮肤离线工厂", L"Offline Skin Workshop"));
	if (app.libraries.pending())
		AppendMenuW(coatMenu, MF_STRING | MF_GRAYED, CMD_IMPORT_SKIN, tr(L"正在加载皮肤…", L"Loading skins…"));
	else AppendMenuW(coatMenu, MF_STRING, CMD_IMPORT_SKIN, tr(L"导入皮肤…", L"Import Skin…"));
	AppendMenuW(menu, MF_POPUP, (UINT_PTR)coatMenu, tr(L"猫咪皮肤", L"Cat Skin"));

	privacy = CreatePopupMenu();
	const auto checkPrivacy = [&](KeyboardPrivacy mode) { return app.settings.keyboardPrivacy == mode ? MF_CHECKED : 0; };
	AppendMenuW(privacy, MF_STRING | checkPrivacy(KeyboardPrivacy::Off), CMD_PRIVACY_OFF, tr(L"关", L"Off"));
	AppendMenuW(privacy, MF_STRING | checkPrivacy(KeyboardPrivacy::Low), CMD_PRIVACY_LOW, tr(L"低", L"Low"));
	AppendMenuW(privacy, MF_STRING | checkPrivacy(KeyboardPrivacy::High), CMD_PRIVACY_HIGH, tr(L"高", L"High"));
	AppendMenuW(menu, MF_POPUP, (UINT_PTR)privacy, tr(L"防窥模式", L"Privacy Mode"));

	if (tray) AppendMenuW(menu, MF_STRING, manual, tr(L"手动隐身", L"Hide until I return"));
	AppendMenuW(menu, MF_STRING, CMD_OPEN_SETTINGS, tr(L"设置…", L"Settings…"));

	AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(menu, MF_STRING, CMD_RESTART, tr(L"重启Cat", L"Restart Cat"));
	}
	if (tray && privateMenu) {
		if (app.settings.hideWhenSharing && (app.awaitShareCheck || app.shareMonitor.hidden())) {
			HMENU recovery = CreatePopupMenu();
			AppendMenuW(recovery, MF_STRING, disableAuto, tr(L"确认已结束，关闭自动隐身", L"Sharing ended. Turn off detection"));
			AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(recovery), tr(L"已自动隐身", L"Hidden automatically"));
		}
		AppendMenuW(menu, MF_STRING, manual, app.settings.manualPrivacy
			? tr(L"结束手动隐身", L"End manual hide") : tr(L"手动隐身", L"Hide until I return"));
	}

	AppendMenuW(menu, MF_STRING, CMD_QUIT, tr(L"退出Cat", L"Quit Cat"));

	HWND menuOwner = app.menuOwnerHwnd ? app.menuOwnerHwnd : app.hwnd;
	app.inContextMenu = true;
	pauseSecrets(app);
	pauseInteractions(app);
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
		if (coatMenu && item.hSubMenu == coatMenu) return Icon::Skin;
		if (privacy && item.hSubMenu == privacy) return Icon::Privacy;
		switch (item.wID) {
			case statusBonus: return Icon::Bonus;
			case statusPayday: return Icon::Payday;
			case statusStats: return Icon::Stats;
			case manual: case CMD_TOGGLE_VISIBLE: return Icon::Visibility;
			case CMD_OPEN_SETTINGS: return Icon::Settings;
			case CMD_RESTART: return Icon::Restart;
			case CMD_QUIT: return Icon::Quit;
			default: return Icon::None;
		}
	});
	RECT pet{};
	const bool hasPetRect = !app.shielded() && app.isVisible && !app.hiddenByFullscreen && app.hwnd && GetWindowRect(app.hwnd, &pet);
	const auto menuPlace = CatPopupMenu::computePlacement(
		screenPt, work, hasPetRect, pet,
		style.rootWidth(), style.submenuWidth(), style.cascadeWidth(),
		dpi, GetSystemMetrics(SM_MENUDROPALIGNMENT) != 0);
	TPMPARAMS placement{};
	placement.cbSize = sizeof(placement);
	placement.rcExclude = menuPlace.excludeRect;
	TPMPARAMS* exclusion = menuPlace.useExclude ? &placement : nullptr;
	UINT cmd=0;
	{
		cat_surface::MenuFrame roundedMenus(dpi);
		cmd=TrackPopupMenuEx(menu,menuPlace.flags,menuPlace.anchor.x,menuPlace.anchor.y,menuOwner,exclusion);
	}
	PostMessageW(menuOwner, WM_NULL, 0, 0);
	if (app.menuOwnerHwnd) {
		ShowWindow(menuOwner, SW_HIDE);
	}
	app.inContextMenu = false;
	DestroyMenu(menu);
	if (petWasTopmost) assertTopmost(app);

	syncSharing(app);
	if (app.hiddenByShare != privateMenu) return;
	switch (cmd) {
		case manual:
			app.settings.manualPrivacy = !app.settings.manualPrivacy;
			app.settings.saveToRegistry();
			syncSharing(app);
			break;
		case disableAuto:
			app.settings.hideWhenSharing = false;
			app.settings.saveToRegistry();
			configureSharing(app);
			break;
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
		case CMD_OPEN_WORKSHOP:
			openOfflineSkinWorkshop(app);
			break;
		case CMD_IMPORT_SKIN:
			if (!app.libraries.pending()) chooseSkinFile(app);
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
			}
			break;
	}
	refreshSettingsWindow(app);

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
		p.neckPendulumAngle, p.neckPendulumVel,
		p.mouseOffset.x.value, p.mouseOffset.y.value, p.time
	};
	for (float v : vals) {
		if (!std::isfinite(v) || std::fabs(v) > 1.0e6f) return false;
	}
	return true;
}

int defaultOffwork(const AppState& a) {
	for (const auto& d : activeSkin(a).decorations)
		if (d.countdown == DeskCountdown::Offwork) return d.offworkMinutes;
	return 1050;
}

void collectStartup(AppState& a, DWORD headStart = 0) {
	collectTrayIcon(a);
	if (auto login = a.login.take()) {
		a.startupStatus = login->status;
		settings_ui::syncAutoStartControls(a);
	}
	if (a.inContextMenu || a.desk.drag >= 0) return;
	if (auto result = a.libraries.take(headStart)) {
		a.skins = std::move(result->skins);
		a.kbLibrary = std::move(result->keyboard);
		if (a.notes.fresh && !a.notes.revision) a.notes.prefs.offwork = defaultOffwork(a);
		a.forceRedraw = true;
		a.nextFrameTime = 0;
		if (a.settingsWnd && IsWindow(a.settingsWnd)) settings_ui::rebuildCombosAndSync(a, false, false);
	}
}

struct LoadNotes {
	int off;
	paw::Book b{};
	void run() {
		boot::mark("notes.begin");
		const auto hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		b.workday=[](time_t t){auto c=paw::local(t);return catdesk::noteWorkday({c.tm_year+1900,c.tm_mon+1,c.tm_mday});};
		b.load(L"",off);
		if (SUCCEEDED(hr)) CoUninitialize();
		boot::mark(b.readOnly ? "notes.read_only" : "notes.end");
	}
};

void setupPawNotes(AppState& a, paw::Book&& loaded){
	a.notes = std::move(loaded);
	auto& b=a.notes;
	a.wall.bind(a.hwnd,b);
	a.healthPhrases.load(settings_ui::greetingRegistryPath);
	a.wall.careDelivered=[&a](int kind){a.healthPhrases.delivered(kind);};
	a.wall.liftEnded=[&a]{
		if(a.toastKind==ToastKind::PawReminder){a.greeting.clear();a.forceRedraw=true;}
	};
	a.notePanel.bind(b);
	a.notePanel.sample=paw::ink::sample;
	a.notePanel.wallStatus=[&a](paw::Id id){return a.wall.status(id);};
	a.notePanel.shortcut=[&a]{
		a.notePanel.close();showSettingsWindow(a);switchSettingsTab(a,1);
		if (a.settingsWnd) {
			// The panel can jump here while the pointer is still down. Reveal the entire group.
			settings_view::layout(a,settings_view::Range(a).last);
			SetFocus(GetDlgItem(a.settingsWnd,settings_ui::ID_NOTES_CHORD));
		}
	};
	a.wall.open=[&a](bool list,paw::Id id){
		if(a.shielded()||a.sessionSuspended||!a.notes.prefs.enabled)return;
		RECT r{};GetWindowRect(a.hwnd,&r);
		if(list)a.notePanel.drawer(r);else a.notePanel.edit(r,id);
	};
	a.wall.changed=a.notePanel.changed=[&a]{
		a.forceRedraw=true;a.nextFrameTime=a.nextMeetingUpdateTime=a.nextNoteCheck=0;
	};
	DWORD val=0,bytes=sizeof(val);
	if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\Cat.V1_CXMT",L"PawNoteShortcut",RRF_RT_REG_DWORD,nullptr,&val,&bytes)==ERROR_SUCCESS){
		windows_shortcut::Chord c{LOWORD(val),HIWORD(val)};
		if(windows_shortcut::isValidPeekChord(c)) a.noteKey=windows_shortcut::normalizedChord(c);
	}
	a.notePanel.sync(a.settings.isEnglish,a.settings.hideInScreenshots);
}

// Only the aggregate idle interval is used here. A busy keyboard can never
// take the pet out of meeting mode or bypass the user's one-hour quiet period.
void updatePawNotes(AppState& a,double now){
	const bool en=a.settings.isEnglish,quiet=a.notes.quiet();
	const bool meeting=(currentMeetingFlags(a)&(MeetingActive|MeetingSound))!=0;
	const bool screen=a.shielded()||a.screenshotAvoidance.isAvoiding();
	const bool locked=a.sessionSuspended||a.screensAsleep;
	const bool redacted=a.settings.keyboardPrivacy!=KeyboardPrivacy::Off;
	const bool full=a.interactionFullscreen||a.hiddenByFullscreen;
	const bool privacy=meeting||redacted||locked;
	// A region selector can be full-screen even with capture protection off.
	// Keep user-opened notes available. Timed reminders still skip full-screen.
	LASTINPUTINFO li{sizeof(li),0};
	double idle=GetLastInputInfo(&li)?double(DWORD(GetTickCount()-li.dwTime))/1000.:300;
	// Some remote sessions report a stale or unavailable last-input tick.
	// Count only observed key/button/wheel activity. Cursor motion is also
	// initialized on startup and restore and cannot serve as a fallback.
	if(idle>=180){
		const auto& in=a.input;
		const double seen=std::max({in.lastKeyActivityTime,in.lastMouseClickTime,in.lastMouseWheelTime});
		if(seen>0 && seen<=now)idle=std::min(idle,now-seen);
	}
	const bool away=idle>=180;
	unsigned state=unsigned(meeting)|(unsigned(away)<<1)|(unsigned(full&&a.settings.hideInScreenshots&&!screen)<<2)
								 |(unsigned(a.settings.keyboardPrivacy)<<3);
	if((state&~a.notePrivate)||locked)a.notePanel.close();
	a.notePrivate=state;
	// Confirmed capture closes private detail like the Mac client. A Ctrl+Shift
	// prefix alone just hides it while the main key is undecided.
	if(screen&&!a.screenshotAvoidance.prepared())a.notePanel.close();
	a.notePanel.sync(en,a.settings.hideInScreenshots,screen);
	if(quiet!=a.noteQuiet){
		a.noteQuiet=quiet;
		if(quiet){
			a.greeting.clear();a.peekGreeting.dismiss();a.pendingOpeningToast=false;
			a.hourlyReport.dismiss();pauseInteractions(a);a.forceRedraw=true;
		}
		a.keySound.setMeetingMuted(quiet||(a.settings.autoMuteInMeeting&&meeting));
	}
	const bool unavailable=screen||!a.isVisible||a.hiddenByFullscreen||a.settings.isEditMode;
	const bool on=!unavailable&&!locked&&!away&&a.notes.prefs.enabled;
	const bool usingPanel=a.isTucked?a.notePanel.visible():workingIn(a.notePanel.hwnd());
	if(!on||!a.isTucked||privacy||quiet||full||a.notePanel.visible()||
			(!a.peekIds.empty()&&!a.notes.stillDue(a.peekIds))){
		if(!a.peekIds.empty()){a.peekIds.clear();a.peekGreeting.dismiss();}
	}else if(!a.peekIds.empty()&&now>=a.peekNoteEnd){
		if(a.peekGreeting.hwnd())a.notes.presented(a.peekIds);
		a.peekIds.clear();a.peekGreeting.dismiss();
	}
	if(a.wall.animating()&&(!on||a.isTucked||full||quiet||meeting||usingPanel))
		a.wall.interrupt();
	bool offeredCare=false;
	if(now>=a.nextNoteCheck){
		a.nextNoteCheck=now+.25;
		paw::Scene scene{};
		scene.meeting=meeting;scene.fullscreen=full;scene.screenshot=unavailable;
		scene.locked=locked;scene.redacted=redacted;scene.tucked=a.isTucked;
		scene.busy=(a.isTucked&&redacted)||a.wall.pressing()||(a.wall.animating()&&!a.wall.careActive())||
				usingPanel||a.inContextMenu||a.desk.drag>=0||a.isDragging||a.peekDragging||
				!a.peekIds.empty()||workingIn(a.settingsWnd)||a.demoActive||a.physics.scruffDrag.value>.005f;
		// Only a personal task may preempt an already playing greeting or break.
		// A sleeping pet is not evidence the user left. Use the same wake-up
		// springs as a personal note, without synthesizing activity or input.
		scene.showingCare=a.wall.careActive();
		scene.ambientBusy=(a.secrets.running()&&!a.secrets.dreaming())||a.desk.director.running()||
				!a.greeting.empty()||a.pendingOpeningToast||a.peekGreeting.hwnd()||scene.showingCare;
		auto offer=a.notes.tick(scene,double(GetTickCount64())/1000.,idle);
		if(on&&offer.kind){
			std::wstring line;
			offeredCare=offer.kind>1;
			if(offer.kind==1){
				pauseInteractions(a);
				pauseSecrets(a);
				if(a.desk.director.running())a.desk.pause();
				if(a.physics.secret.id==catdesk::CarePose)a.physics.secret={};
				if(!redacted&&!offer.ids.empty()){
					if(auto* n=a.notes.get(offer.ids.front())){
						line=n->title;
						if(offer.ids.size()>1)line+=L"  +"+std::to_wstring(offer.ids.size()-1);
					}
				}
			}
			if(!a.isTucked){
				a.wall.offer(offer,redacted,en);
				if(offer.kind>1&&!redacted)
					line=a.healthPhrases.peek(offer.kind,en);
			}else if(!line.empty())a.peekIds=offer.ids;
			if(line.empty()){a.greeting.clear();a.forceRedraw=true;}
			else settings_ui::startGreeting(a,std::move(line),ToastKind::PawReminder);
		}
	}
	if(a.wall.reminding()&&a.toastKind==ToastKind::PawReminder&&on&&!privacy&&!quiet){
		const auto& skin=activeSkin(a);
		const auto head=CatRenderer::headPosition(a.physics,skin);
		a.wall.followHead(a.greeting,head.x,head.y,skin.shape.headScale);
	}
	const bool fullPrivacy=full&&a.settings.hideInScreenshots;
	a.wall.update(on&&!a.isTucked,en,redacted||meeting||quiet||fullPrivacy,
			a.settings.keyboardPrivacy==KeyboardPrivacy::High||meeting||quiet||fullPrivacy,
			a.settings.fullClickThrough&&!(GetAsyncKeyState(VK_MENU)&0x8000),
			a.settings.hideInScreenshots,!a.greeting.empty()||a.notePanel.visible(),a.settings.flipHorizontal,a.settings.rotationDeg);
	if(offeredCare&&!a.wall.careVisible())a.wall.interrupt();
}


void tickAndRender(AppState& app) {
	if (!app.isVisible || app.hiddenByFullscreen || app.shielded() || app.screensAsleep || app.sessionSuspended || !app.hwnd) return;

	double now = nowSeconds();
	app.lastRenderTime = now;
	float dt = (float)(now - app.lastTickTime);
	app.lastTickTime = now;
	if (dt <= 0.0f || dt > 0.2f) dt = 1.0f / 60.0f;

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
	app.desk.step(now,curSkin,!app.isTucked);
	if(app.desk.redraw){app.forceRedraw=true;app.desk.redraw=false;}
	bool isClassicBuiltIn = (curSkin.id == "builtin:0" || curSkin.id == "builtin:1" || curSkin.id == "builtin:2" || curSkin.id == "builtin:3");
	Pt peekPointer{};
	bool hasPeekPointer = false;
	if (app.isTucked && !app.peekDragging) {
		POINT cursor = {};
		if (GetCursorPos(&cursor)) {
			if (cursor.x != app.lastPeekCursor.x || cursor.y != app.lastPeekCursor.y) {
				app.lastPeekCursor = cursor;
				app.input.lastMouseMoveTime = now;
			}
			const Pt viewPoint{ (float)(cursor.x - wr.left) * 130.0f / (float)w,
								(float)(cursor.y - wr.top) * 139.0f / (float)h };
			peekPointer = CatRenderer::peekCanvasPoint(viewPoint);
			hasPeekPointer = true;
		}
	}
	app.physics.step(dt, wr, app.isTucked ? app.quietInput : app.input, app.settings,
					curSkin.typingStyle == SkinTypingStyle::Douni,
					curSkin.renderStyle == SkinRenderStyle::Douni,
					isClassicBuiltIn,
					curSkin.renderStyle == SkinRenderStyle::Beagle, app.isTucked, hasPeekPointer ? &peekPointer : nullptr, app.wall.reminding());
	if (!physicsLooksSane(app.physics)) {
		int pets = app.physics.totalPetSessions;
		app.physics = CatPhysics();
		app.physics.totalPetSessions = pets;
	}
	if (app.settings.purrMode != 0 && canPlayPetAudio(app)) {
		const auto& p = app.physics;
		app.keySound.updatePurrMood(std::max(p.petHeadIntensity, p.petBodyIntensity),
			p.sleepiness, app.isTucked ? 0.0f : p.lieIntensity.value, p.angerIntensity.value,
			p.dizzyIntensity.value, p.scruffDizzyIntensity.value);
	}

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
	if (app.desk.drag<0 && !app.isDragging && !app.peekDragging && app.activeResizeCorner < 0 && !app.isRotating) {
		POINT cur = {};
		GetCursorPos(&cur);
		// The owned paper window is in front of the entire pet surface.
		// Its drag must not also count as a stroke on the cat underneath.
		if (PtInRect(&wr, cur) && !app.wall.pressing() && !app.wall.covers(cur)) {
			Pt rawCp = {
				(float)(cur.x - wr.left) / (float)w * CatPhysics::CanvasWidth,
				(float)(cur.y - wr.top)  / (float)h * CatPhysics::CanvasHeight
			};
			if (!app.isTucked && app.settings.isEditMode) {
				setClickThrough(app.hwnd, false);
				app.lastPetZone = CatHitZone::None;
			} else {
				const Pt viewPoint{ (float)(cur.x - wr.left) * 130.0f / w, (float)(cur.y - wr.top) * 139.0f / h };
				Pt cp = app.isTucked ? CatRenderer::peekCanvasPoint(viewPoint)
					: CatRenderer::canvasPointToCatSpace(rawCp, app.settings.flipHorizontal, app.settings.rotationDeg);
				CatHitZone zone = app.isTucked ? CatRenderer::peekHitTest(viewPoint, app.physics, curSkin)
					: CatRenderer::hitTest(cp, app.physics, curSkin);
				app.physics.updateTailHover(app.isTucked ? nullptr : &cp);
				// Keep dragging on the keys, but only a stroke on the cat counts.
				const bool onTorso = zone == CatHitZone::Body && !app.isTucked &&
						curSkin.renderStyle == SkinRenderStyle::Standard && cp.y < 232.0f;
				if (zone == CatHitZone::Head || onTorso) {
					bool skipPetForHunt = ((curSkin.renderStyle == SkinRenderStyle::Douni || curSkin.renderStyle == SkinRenderStyle::Beagle) && app.physics.huntIntensity.value > 0.20f);
					if (!skipPetForHunt && app.lastPetZone == zone) {
						float d = std::hypot(cp.x - app.lastHoverCanvas.x, cp.y - app.lastHoverCanvas.y);
						if (d > 1.2f && d < 80.0f) {
							const bool head = app.physics.registerPetStroke(cp, d, zone == CatHitZone::Head, app.settings,
									app.settings.secretMoments && settings_ui::supportsSecretMoves(curSkin));
							const bool session = app.physics.totalPetSessions != app.lastSavedPetSessions;
							if (session) app.desk.stroke();
							if (session || head) settings_ui::recordSecretPet(app, session, head);
							if (session) {
								app.lastSavedPetSessions = app.physics.totalPetSessions;
								CatSettings::saveStatsToRegistry(app.statsDay, app.input.totalKeystrokesToday, app.physics.totalPetSessions);
							}
						}
					}
					app.lastHoverCanvas = cp;
					app.lastPetZone = zone;
				} else {
					app.lastPetZone = CatHitZone::None;
				}
				bool altHeld = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
				bool holdClickable = app.rButtonDown || app.pendingMenuAfterAlt;
				const bool onItem=!app.isTucked&&app.desk.hit({cp.x,cp.y})>=0;
				bool clickThrough = !holdClickable && ((app.settings.fullClickThrough && !altHeld)
								 || (zone == CatHitZone::None&&!onItem));
				setClickThrough(app.hwnd, clickThrough);
			}
		} else {
			app.lastPetZone = CatHitZone::None;
			app.physics.updateTailHover(nullptr);
			bool holdClickable = app.rButtonDown || app.pendingMenuAfterAlt;
			bool clickThrough = !holdClickable;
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
				return; // A menu command can reload skins, invalidating curSkin.
			}
		} else {
			app.pendingMenuAltUpTime = 0.0;
		}
	}

	if (settings_ui::updateGreeting(app, now)) app.forceRedraw = true;
	settings_ui::updateSecretMotion(app, now, curSkin);
	settings_ui::updateDeskMotion(app,now,curSkin);
	if(app.wall.pose(app.physics.secret,app.settings.flipHorizontal,app.settings.rotationDeg))app.forceRedraw=true;
	RenderedPoseSnapshot curPose;
	curPose.w = w;
	curPose.h = h;
	curPose.skinId = curSkin.id;
	curPose.kbSkinId = activeKeyboardSkin(app).id;
	curPose.coatTheme = (int)app.settings.coatTheme;
	curPose.eyeTheme = (int)app.settings.eyeTheme;
	curPose.tabletMode = app.settings.tabletMode;
	curPose.overrideSkinIris = app.settings.overrideSkinIris;
	curPose.whiteOutline = app.settings.whiteOutline;
	curPose.levelKeyboard = app.settings.levelKeyboard;
	curPose.showKeyLegends = app.settings.showKeyLegends;
	curPose.isTucked = app.isTucked;
	curPose.isMeetingOvertime = app.physics.isMeetingOvertime;
	curPose.flipHorizontal = app.settings.flipHorizontal;
	curPose.rotationDeg10 = (int)std::lround(app.settings.rotationDeg * 10.0f);
	curPose.isEditMode = !app.isTucked && app.settings.isEditMode;
	curPose.showKeyOverlay = app.settings.showKeyBadges;
	curPose.hasFloatingBadges = !app.isTucked && !app.physics.floatingKeycaps.empty();
	curPose.hasParticles = !app.physics.sparkles.empty();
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
	curPose.headX10 = (int)std::lround(app.physics.bodyShiftX.value * 10.0f + app.physics.headYaw.value * 60.0f + app.physics.headTilt.value * 60.0f);
	curPose.headY10 = (int)std::lround(app.physics.headOffsetY.value * 10.0f + app.physics.headPitch.value * 60.0f);
	curPose.eyeGazeX10 = (int)std::lround(app.physics.eyeGaze.x.value * 60.0f);
	curPose.eyeGazeY10 = (int)std::lround(app.physics.eyeGaze.y.value * 60.0f);
	curPose.leftPawY10 = (int)std::lround(app.physics.leftPaw.y.value * 10.0f);
	curPose.rightPawY10 = (int)std::lround(app.physics.rightPaw.y.value * 10.0f);
	curPose.thirdPawY10 = (int)std::lround(app.physics.hindFoot.y.value * 10.0f);
	curPose.breath100 = (int)std::lround(app.physics.breathingOffset() * 100.0f);
	curPose.blink100 = (int)std::lround(app.physics.blinkProgress() * 100.0f);
	curPose.sleep100 = (int)std::lround(app.physics.sleepiness * 100.0f);
	curPose.tail10 = (int)std::lround(app.physics.tailTip.x.value * 10.0f + app.physics.tailPhase * 10.0f);
	curPose.purr100 = (int)std::lround(app.physics.petHeadIntensity * 100.0f);
	curPose.happy100 = (int)std::lround(app.physics.petBodyIntensity * 100.0f);
	curPose.anger100 = (int)std::lround(app.physics.angerIntensity.value * 100.0f);
	curPose.dizzy100 = (int)std::lround(app.physics.dizzyIntensity.value * 100.0f);
	curPose.hunt100 = (int)std::lround(app.physics.huntIntensity.value * 100.0f);
	curPose.scruff100 = (int)std::lround(app.physics.scruffDrag.value * 100.0f);
	curPose.sparkleCount = (int)app.physics.sparkles.size();
	curPose.music100 = (int)std::lround(app.physics.musicIntensity * 100.0f);
	curPose.musicPhase20 = (app.physics.musicIntensity > 0.01f) ? (int)std::lround(app.physics.musicPhase * 20.0f) : 0;
	curPose.neckPendulum1000 = (int)std::lround(app.physics.neckPendulumAngle * 1000.0f);
	curPose.marquee20 = app.settings.keyboardMarquee ? (int)std::lround(app.physics.marqueePhase * 20.0f) : 0;
	if (app.settings.keyboardMarquee) curPose.marqueeMode = app.physics.effectiveMarqueeMode;

	if (!app.forceRedraw && !curPose.hasFloatingBadges && !curPose.hasParticles && curPose == app.lastRenderedPose) {
		return;
	}
	app.lastRenderedPose = curPose;
	app.forceRedraw = false;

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
		CatRenderer::draw(g, app.physics, app.settings, curSkin, activeKeyboardSkin(app),false,&app.desk);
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
		if (app.bindCaptureOnPresent && IsWindowVisible(app.hwnd)) {
			// The layered surface may not have existed at window creation.
			// Retry once, not every frame on unsupported compositors.
			applyScreenshotCaptureExclusion(app);
			app.bindCaptureOnPresent = false;
		}
		app.ulwFailures = 0;
		if (app.startupNotifyPid) {
			signalStartupEvent(app.startupNotifyPid);
			app.startupNotifyPid = 0;
		}
	} else if (++app.ulwFailures > 30) {
		app.ulwFailures = 0;
		app.destroyBuffer();
	}
}

double desiredFrameInterval(const AppState& app, double now) {
	if (app.shortcutGuard.isWaitingForRelease()) return FRAME_INTERVAL;
	if (app.screenshotAvoidance.isAvoiding()) return 0.05;
	if (!app.isVisible || app.hiddenByFullscreen || app.shielded() || app.screensAsleep || app.sessionSuspended) return 0.25;
	if (app.isTucked) {
		if (app.peekDragging || app.physics.petHeadIntensity > 0.05f ||
			(now - app.input.lastMouseMoveTime < 1.5) ||
			std::fabs(app.physics.headYaw.velocity) > 0.02f ||
			std::fabs(app.physics.headPitch.velocity) > 0.02f ||
			std::fabs(app.physics.eyeGaze.x.velocity) > 0.02f ||
			std::fabs(app.physics.eyeGaze.y.velocity) > 0.02f) return FRAME_INTERVAL;
		if (app.physics.musicIntensity > 0.01f || app.physics.isMusicPlaying || !app.physics.sparkles.empty()) return 0.05;
		return 1.0 / 15.0;
	}
	bool active = app.wall.animating()||app.wall.pressing()||app.desk.drag>=0 || app.desk.director.running() || app.secrets.running() || !app.greeting.empty() || !app.input.activeKeys.empty() ||
				 app.input.leftMouseDown || app.input.rightMouseDown || app.input.otherMouseDown ||
				 app.demoActive || app.isDragging || app.activeResizeCorner >= 0 ||
				 app.isRotating || app.pendingMenuAfterAlt ||
				 (now - app.input.lastKeyActivityTime < 1.5) ||
				 (now - app.input.lastMouseMoveTime < 1.5) ||
				 (now - app.input.lastMouseClickTime < 1.5) ||
				 app.physics.isScrollReadingActive() ||
				 app.physics.petHeadIntensity > 0.05f ||
				 app.physics.petBodyIntensity > 0.05f ||
				 std::fabs(app.physics.neckPendulumAngle) > 0.004f ||
				 std::fabs(app.physics.neckPendulumVel) > 0.04f;
	if (active) return FRAME_INTERVAL; // 60 Hz when active
	if (app.physics.musicIntensity > 0.01f || app.physics.isMusicPlaying) return 0.05; // 20 Hz for smooth headphones & rhythm
	if (app.physics.sleepiness > 0.5f) return 0.10; // 10 Hz when sleeping
	return 0.05; // 20 Hz when idle awake
}

void renderIfDue(AppState& app) {
	if (app.hostProcess && WaitForSingleObject(app.hostProcess, 0) != WAIT_TIMEOUT) {
		quitApp(app);
		return;
	}
	double now = nowSeconds();
	settings_ui::pollShortcutReleaseGuard(app, now);
	syncSharing(app);
	updateScreenshotAvoidance(app, now);
	if(app.pendingNoteKeyUntil>0){
		if(now>=app.pendingNoteKeyUntil || app.sessionSuspended || app.screensAsleep ||
			 !app.notes.prefs.enabled || (app.screenshotAvoidance.isAvoiding()&&!app.screenshotAvoidance.prepared()))
			app.pendingNoteKeyUntil=0;
		else if(!app.shielded()&&!app.screenshotAvoidance.isAvoiding()){
			app.pendingNoteKeyUntil=0;
			RECT area{};GetWindowRect(app.hwnd,&area);
			app.notePanel.quickEntry(area);
		}
	}
	if (now >= app.nextMeetingUpdateTime) {
		app.nextMeetingUpdateTime = now + 0.20;
		updateMeetingPresentation(app, now);
	}
	if(!app.desk.delivery.path.empty()&&!app.sessionSuspended&&!app.screensAsleep&&
		 !app.shielded()&&!app.screenshotAvoidance.isAvoiding()&&!app.inContextMenu)
		deskResult(app,app.desk.poll(now),false);
	if (now < app.nextFrameTime) return;
	updatePawNotes(app,now);
	double interval = desiredFrameInterval(app, now);
	app.nextFrameTime = (now - app.nextFrameTime < interval) ? app.nextFrameTime + interval
															: now + interval;
	tickAndRender(app);
}

Pt deskPointer(const AppState& app,LPARAM pos){
	// Use the event position. By the time a busy frame finishes drawing, the
	// cursor may already have left a tiny cup or crossed onto the cat's tail.
	RECT r{};GetClientRect(app.hwnd,&r);
	Pt raw{static_cast<short>(LOWORD(pos))*CatPhysics::CanvasWidth/std::max(1L,r.right),
				 static_cast<short>(HIWORD(pos))*CatPhysics::CanvasHeight/std::max(1L,r.bottom)};
	return CatRenderer::canvasPointToCatSpace(raw,app.settings.flipHorizontal,app.settings.rotationDeg);
}

// CS_DBLCLKS replaces the second press with WM_LBUTTONDBLCLK. Both
// messages must hit the same visible object, including a second quick drag.
bool beginDeskDrag(AppState& app,LPARAM pos){
	if(app.isTucked||app.settings.isEditMode||!app.desk.layout.count)return false;
	const Pt p=deskPointer(app,pos);
	const int item=app.desk.hit({p.x,p.y});
	if(item<0||CatRenderer::deskCovered(p,app.physics,activeSkin(app))||
	   !app.desk.grab(item,{p.x,p.y}))return false;
	app.lastPetZone=CatHitZone::None;
	SetCapture(app.hwnd);
	return true;
}

// Until the private note book (including quiet mode) is ready, keep the
// pet hidden. Pump only version, wake and exit on the two Cat windows.
LRESULT preparingMessage(AppState& app, HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
	if (msg == windows_release::kMsgQueryCxmtVersion) return windows_release::kCxmtReleaseCode;
	if (msg == WM_WAKE_EXISTING) return app.cancelStartup ? 0 : 1;
	if (msg == WM_REQUEST_QUIT || msg == WM_CLOSE) {
		app.cancelStartup = true;
		EndMenu();
		return 1;
	}
	if (msg == WM_TRAYICON && (l == WM_RBUTTONUP || l == WM_CONTEXTMENU || l == WM_LBUTTONUP)) {
		auto menu = CreatePopupMenu();
		if (!menu) return 0;
		AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, app.settings.isEnglish ? L"Starting Cat…" : L"正在启动 Cat…");
		AppendMenuW(menu, MF_STRING, CMD_QUIT, app.settings.isEnglish ? L"Quit Cat" : L"退出 Cat");
		POINT point{};
		GetCursorPos(&point);
		if (hwnd == app.menuOwnerHwnd) ShowWindow(hwnd, SW_SHOWNA);
		SetForegroundWindow(hwnd);
		if (TrackPopupMenuEx(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, point.x, point.y, hwnd, nullptr) == CMD_QUIT)
			app.cancelStartup = true;
		DestroyMenu(menu);
		if (hwnd == app.menuOwnerHwnd) ShowWindow(hwnd, SW_HIDE);
		PostMessageW(hwnd, WM_NULL, 0, 0);
		return 0;
	}
	return DefWindowProcW(hwnd, msg, w, l);
}

bool prepareNotes(AppState& app) {
	boot::Job<LoadNotes> job;
	if (app.cancelStartup || !job.start({defaultOffwork(app)})) return false;
	boot::mark("tray.begin");
	registerTrayIcon(app);
	const auto end = GetTickCount64() + 8000;
	while (!app.cancelStartup && GetTickCount64() < end) {
		collectTrayIcon(app);
		if (auto notes = job.take()) {
			setupPawNotes(app, std::move(notes->b));
			return true;
		}
		MSG msg{};
		for (int count = 0; count < 32 && !app.cancelStartup && PeekMessageW(&msg,nullptr,0,0,PM_REMOVE); ++count) {
			if (msg.message == WM_QUIT) app.cancelStartup = true;
			else DispatchMessageW(&msg);
		}
		if (!app.cancelStartup) MsgWaitForMultipleObjectsEx(0,nullptr,20,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
	}
	boot::mark(app.cancelStartup ? "startup.cancel" : "notes.timeout", app.cancelStartup ? 0 : ERROR_TIMEOUT);
	return false;
}

LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	AppState* app = g_app;
	if (app && app->preparing && (hwnd == app->hwnd || hwnd == app->menuOwnerHwnd))
		return preparingMessage(*app, hwnd, msg, wParam, lParam);
	if(app && hwnd==app->hwnd) {
		if(msg==WM_WINDOWPOSCHANGED && lParam)app->wall.ownerPosition(*reinterpret_cast<const WINDOWPOS*>(lParam));
		if(msg==WM_NCHITTEST && !app->isDragging && app->desk.drag<0 &&
		   app->wall.covers({GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)}))return HTTRANSPARENT;
	}
	if (app && hwnd == app->hwnd && msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST) {
		if (app->shielded() || app->screensAsleep || app->sessionSuspended) return 0;
		// A desk drag owns the left button until release. A second button or
		// wheel tick must not open a menu or change the coordinate scale.
		if (app->desk.drag >= 0) {
			if (msg == WM_MOUSEMOVE && !(wParam & MK_LBUTTON)) {
				cancelPetGesture(*app); // missed button-up: discard the preview
				return 0;
			}
			if (msg != WM_MOUSEMOVE && msg != WM_LBUTTONUP) return 0;
		}
		// Preserve a gesture which began on the cat. A new gesture belongs
		// to the visible paper, including wheel input routed via focus.
		if (msg==WM_LBUTTONDOWN || msg==WM_LBUTTONDBLCLK || msg==WM_MOUSEWHEEL) {
			POINT pt{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
			if (msg!=WM_MOUSEWHEEL) ClientToScreen(hwnd,&pt);
			if (app->wall.pressing()) return 0;
			if(app->wall.covers(pt)){
				// A queued hit on the old surface must not be lost during a z-order change.
				if(msg!=WM_MOUSEWHEEL)app->wall.forwardPress(pt,wParam);
				return 0;
			}
		}
	}
	switch (msg) {
		case WM_MEASUREITEM:
			if (CatPopupMenu::measure(reinterpret_cast<MEASUREITEMSTRUCT*>(lParam))) return TRUE;
			break;

		case WM_DRAWITEM:
			if (CatPopupMenu::draw(reinterpret_cast<const DRAWITEMSTRUCT*>(lParam))) return TRUE;
			break;

		case WM_INITMENUPOPUP:
			CatPopupMenu::onSubmenuPopup(reinterpret_cast<HMENU>(wParam), true);
			break;

		case 0x0125: // WM_UNINITMENUPOPUP
			CatPopupMenu::onSubmenuPopup(reinterpret_cast<HMENU>(wParam), false);
			break;

		case WM_INPUT:
			if (app) {
				const double prevMove = app->input.lastMouseMoveTime;
				app->input.handleRawInput(lParam);
				if (!app->isTucked || app->input.lastMouseMoveTime != prevMove) {
					app->nextFrameTime = std::min(app->nextFrameTime, nowSeconds());
				}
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
						app->sessionSuspended = true; ShowWindow(app->hwnd, SW_HIDE);
						cancelPetGesture(*app);
						app->wall.hide();app->notePanel.close();
						dismissAnnouncements(*app);
						app->input.resetAllState();
						app->keySound.pause();
						updateMeetingPresentation(*app, nowSeconds());
						break;
					case WTS_SESSION_UNLOCK:
					case WTS_SESSION_LOGON:
					case WTS_CONSOLE_CONNECT:
					case WTS_REMOTE_CONNECT:
						app->sessionSuspended = false;
						updateMeetingPresentation(*app, nowSeconds());
						recoverAfterSystemEvent(*app, true);
						break;
					default:
						break;
				}
			}
			return 0;

		case WM_POWERBROADCAST:
			if (app && hwnd == app->hwnd) {
				if (wParam == PBT_APMSUSPEND) {
					app->screensAsleep = true; ShowWindow(app->hwnd, SW_HIDE);
					cancelPetGesture(*app);
					app->wall.hide();app->notePanel.close();
					dismissAnnouncements(*app);
					app->keySound.pause();
					updateMeetingPresentation(*app, nowSeconds());
				} else if (wParam == PBT_APMRESUMEAUTOMATIC || wParam == PBT_APMRESUMESUSPEND) {
					app->screensAsleep = false;
					updateMeetingPresentation(*app, nowSeconds());
					recoverAfterSystemEvent(*app, true);
				}
			}
			return TRUE;

		case WM_SETTINGCHANGE:
			if(app&&hwnd==app->hwnd){app->desk.readMotion();app->wall.workAreaChanged();}
			break;
		case WM_ENDSESSION:
			if(app&&wParam&&hwnd==app->hwnd)app->desk.flush();
			break;
		case WM_TIMECHANGE:
			if (app && hwnd == app->hwnd) {
				dismissAnnouncements(*app);
				app->nextFrameTime = 0.0;
			}
			return 0;

		case WM_DWMCOMPOSITIONCHANGED:
			if (app && hwnd == app->hwnd) {
				app->captureRetries = 0;
				applyScreenshotCaptureExclusion(*app);
				app->bindCaptureOnPresent = true;
				app->forceRedraw = true;
			}
			return 0;

		case WM_DISPLAYCHANGE:
			if (app && hwnd == app->hwnd) {app->wall.workAreaChanged();recoverAfterSystemEvent(*app);}
			return 0;

		case windows_release::kMsgQueryCxmtVersion:
			return static_cast<LRESULT>(windows_release::kCxmtReleaseCode);

		case WM_REQUEST_QUIT:
			if (app) quitApp(*app);
			return 1;

		case WM_SETCURSOR:
			if (LOWORD(lParam) == HTCLIENT) {
				if (app && hwnd == app->hwnd && !app->isTucked && app->settings.isEditMode) {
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
				if ((!app->settings.fullClickThrough||(GetAsyncKeyState(VK_MENU)&0x8000))&&
				    beginDeskDrag(*app,lParam)) return 0;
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
				if(beginDeskDrag(*app,lParam))return 0;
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
			if(app&&hwnd==app->hwnd&&app->desk.drag>=0){
				Pt at=deskPointer(*app,lParam);app->desk.move({at.x,at.y});return 0;
			}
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
			if(app&&hwnd==app->hwnd&&app->desk.drag>=0){
				Pt at=deskPointer(*app,lParam);app->desk.move({at.x,at.y});
				bool persisted=app->desk.finishDrag(true);
				if(GetCapture()==hwnd)ReleaseCapture();
				if(!persisted)deskResult(*app,catdesk::Result::Storage,true);
				return 0;
			}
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
				settings_ui::finishInteractionDrag(*app);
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
					settings_ui::finishInteractionDrag(*app);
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
			if (app && hwnd == app->hwnd) cancelPetGesture(*app);
			return 0;

		case shareprivacy::Changed:
			if (app && hwnd == app->hwnd) syncSharing(*app);
			return 0;

		case WM_TRAYICON:
			if (app) syncSharing(*app);
			if (app && app->hiddenByShare && lParam != WM_RBUTTONUP && lParam != WM_CONTEXTMENU) return 0;
			if (app && lParam == WM_LBUTTONDBLCLK) {
				// A wake request must not expose a still-active screen selection.
				if (app->shielded()) updateScreenshotAvoidance(*app, nowSeconds());
				if (!app->isVisible || app->hiddenByFullscreen) {
					setPetVisible(*app, true);
				}
			} else if (app && (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP || lParam == WM_CONTEXTMENU)) {
				POINT pt = {};
				GetCursorPos(&pt);
				showContextMenu(*app, pt, true);
			}
			return 0;

		case WM_HOTKEY:
			if (app) syncSharing(*app);
			if (app && (app->hiddenByShare || app->screensAsleep || app->sessionSuspended)) return 0;
			if(app && app->noteKeyId && wParam==WPARAM(app->noteKeyId)) {
				if(!app->shortcutGuard.isActionsSuspended()&&app->notes.prefs.enabled&&!app->screensAsleep&&
						!app->sessionSuspended&&HIWORD(lParam)==app->noteKey.vk&&
						(LOWORD(lParam)&windows_shortcut::kAllowedMods)==app->noteKey.mods) {
					if(app->screenshotAvoidance.prepared()){
						const double t=nowSeconds();
						app->screenshotAvoidance.releasePreparation(t);
						app->pendingNoteKeyUntil=t+.8;
					}else if(!app->shielded()&&!app->screenshotAvoidance.isAvoiding()){
						RECT area{};GetWindowRect(app->hwnd,&area);
						app->notePanel.quickEntry(area);
					}
				}
				return 0;
			}
			if (app && app->peekHotkeyId && wParam == static_cast<WPARAM>(app->peekHotkeyId)) {
				if (app->shortcutGuard.isActionsSuspended()) return 0;
				if ((LOWORD(lParam) & (MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_WIN)) != app->peekHotkeyModifiers
					|| HIWORD(lParam) != app->peekHotkeyKey) return 0;
				togglePeek(*app);
				return 0;
			}
			if (app && wParam == HOTKEY_CLICKTHROUGH_ID) {
				if (app->shortcutGuard.isRecordingPeek()) {
					bool wasNote=app->recordingNote;
					settings_ui::cancelPeekShortcutRecording(*app, true, 'P');
					if(wasNote){
						settings_ui::syncNotesControls(*app,app->settings.isEnglish?L"Already used for click-through.":L"该组合已用于鼠标穿透，请换一个。");
						return 0;
					}
					settings_ui::syncPeekShortcutControls(*app, app->settings.isEnglish
						? L"That combination is already used for click-through."
						: L"该组合已用于鼠标穿透，请换一个。", true);
					return 0;
				}
				if (app->shortcutGuard.isRecordingScreenshot()) {
					settings_ui::cancelScreenshotShortcutRecording(*app, true, 'P');
					settings_ui::syncScreenshotShortcutControls(*app, app->settings.isEnglish
						? L"That combination is already used for click-through."
						: L"该组合已用于鼠标穿透，请换一个。", true);
					return 0;
				}
				if (app->shortcutGuard.isWaitingForRelease()) return 0;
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
			if (app) syncSharing(*app);
			if (app && (app->hiddenByShare || app->screensAsleep || app->sessionSuspended)) return 1;
			if (app && app->hwnd && (hwnd == app->menuOwnerHwnd || hwnd == app->hwnd)) {
				// A wake request must not expose a still-active screen selection.
				if (app->shielded()) updateScreenshotAvoidance(*app, nowSeconds());
				if (app->isTucked) togglePeek(*app);
				if (!app->isVisible || app->hiddenByFullscreen) setPetVisible(*app, true);
				if (!app->shielded()) settings_ui::showOpeningGreeting(*app);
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
				if (app->settings.hideInScreenshots || app->shielded()) return 0;
				HDC hdc = (HDC)wParam;
				if (hdc && app->memDC && app->bufW > 0 && app->bufH > 0) {
					BitBlt(hdc, 0, 0, app->bufW, app->bufH, app->memDC, 0, 0, SRCCOPY);
				}
				return 0;
			}
			break;

		case WM_DROPFILES:
			if (app) syncSharing(*app);
			if (app && !app->hiddenByShare) importDroppedFiles(*app, (HDROP)wParam);
			else DragFinish((HDROP)wParam);
			return 0;

		case WM_CLOSE:
			if (app && hwnd == app->menuOwnerHwnd) return 0;
			break;

		case WM_DESTROY:
			if (hwnd == (app ? app->hwnd : nullptr)) {
				KillTimer(hwnd, TIMER_RENDER);
				if (app) {
					app->peekGreeting.dismiss();
					if (app->sessionNotifyRegistered) {
						WTSUnRegisterSessionNotification(hwnd);
						app->sessionNotifyRegistered = false;
					}
					endScreenshotPrefix(*app);
					if (app->shareHook) { UnhookWinEvent(app->shareHook); app->shareHook = nullptr; }
					if (app->foregroundHook) {
						UnhookWinEvent(app->foregroundHook);
						app->foregroundHook = nullptr;
					}
					collectTrayIcon(*app);
					if (!app->trayRequest.pending()) Shell_NotifyIconW(NIM_DELETE, &app->nid);
					app->nid.hWnd = nullptr;
					if (app->trayIcon) { DestroyIcon(app->trayIcon); app->trayIcon = nullptr; }
					if (app->menuOwnerHwnd) {
						UnregisterHotKey(app->menuOwnerHwnd, HOTKEY_CLICKTHROUGH_ID);
						if (app->peekHotkeyId) UnregisterHotKey(app->menuOwnerHwnd, app->peekHotkeyId);
						DestroyWindow(app->menuOwnerHwnd);
						app->menuOwnerHwnd = nullptr;
					}
					if (app->settingsWnd) DestroyWindow(app->settingsWnd);
					app->destroyBuffer();
				}
				PostQuitMessage(0);
			}
			return 0;
	}
	if (g_msgTaskbarCreated != 0 && msg == g_msgTaskbarCreated && app && hwnd == app->menuOwnerHwnd) {
		app->trayIconRegistered = false;
		registerTrayIcon(*app);
		return 0;
	}
	return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void CALLBACK onForegroundChanged(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD) {
	if (g_app && !g_app->inContextMenu) g_app->pendingTopmostTime = nowSeconds() + 0.4;
}

bool isCursorOverCatForWheelZoom(const AppState& app, UINT mods) {
	if (!app.hwnd || !IsWindow(app.hwnd) || !app.isVisible || app.isTucked ||
		app.hiddenByFullscreen || app.shielded()) {
		return false;
	}
	const bool altHeld = ((mods & MOD_ALT) != 0) || ((GetAsyncKeyState(VK_MENU) & 0x8000) != 0);
	if (app.settings.fullClickThrough && !altHeld) return false;
	RECT wr{};
	POINT cur{};
	if (!GetWindowRect(app.hwnd, &wr) || !GetCursorPos(&cur) || !PtInRect(&wr, cur)) return false;
	const int w = wr.right - wr.left;
	const int h = wr.bottom - wr.top;
	if (w <= 0 || h <= 0) return false;
	if (app.settings.isEditMode) return true;
	const Pt rawCp{
		static_cast<float>(cur.x - wr.left) / static_cast<float>(w) * CatPhysics::CanvasWidth,
		static_cast<float>(cur.y - wr.top) / static_cast<float>(h) * CatPhysics::CanvasHeight
	};
	const Pt cp = CatRenderer::canvasPointToCatSpace(rawCp, app.settings.flipHorizontal, app.settings.rotationDeg);
	return CatRenderer::hitTest(cp, app.physics, activeSkin(app)) != CatHitZone::None;
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int) {
	boot::begin();
	boot::mark("entry");
	{ // skins carrying a newer minAppVersion are refused with an upgrade hint
		std::wstring v = APP_VERSION;
		SkinSpec::appVersion.assign(v.begin(), v.end());
	}
	enableBestDpiAwareness();

	const auto launch = parseLaunchArguments();
	if (!launch.valid) { boot::mark("arguments.failed", launch.failureCode); return launch.failureCode; }
	if (launch.isLauncher) return startCatForSkill();
	const bool autoStarted = launch.arguments == windows_startup::kAutoStartFlag;
	const auto exePath = windows_startup::currentExecutablePath();
	if (autoStarted && !windows_startup::shouldLaunchAtSignIn(exePath)) return 0;

	const std::wstring ownerClass = std::wstring(TRAY_OWNER_CLASS) + std::to_wstring(launch.hostPid);
	const std::wstring sharedOwnerClass = std::wstring(TRAY_OWNER_CLASS) + L"0";

	ULONGLONG handoffDeadline = 0;
	const auto findRunningCatWindow = [&]() -> HWND {
		const wchar_t* targets[] = { OVERLAY_CLASS, ownerClass.c_str(), sharedOwnerClass.c_str() };
		for (int attempt = 0; attempt < 20; ++attempt) {
			for (const wchar_t* cls : targets) {
				if (HWND target = FindWindowW(cls, nullptr)) return target;
			}
			Sleep(50);
		}
		return nullptr;
	};

	// Owner and overlay normally share a thread. A single budget bounds all
	// probes even when a window exists but the UI is no longer pumping.
	const auto request = [&](HWND target, UINT message, DWORD_PTR& result) {
		const auto now = GetTickCount64();
		if (!target || now >= handoffDeadline) return false;
		const auto wait = static_cast<DWORD>(std::min<ULONGLONG>(250, handoffDeadline - now));
		SetLastError(ERROR_SUCCESS);
		return SendMessageTimeoutW(target, message, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, wait, &result) != 0;
	};
	const auto wakeRunningInstance = [&]() -> bool {
		while (GetTickCount64() < handoffDeadline) {
			DWORD_PTR response = 0;
			for (const auto cls : {ownerClass.c_str(), sharedOwnerClass.c_str(), OVERLAY_CLASS}) {
				if (request(FindWindowW(cls, nullptr), WM_WAKE_EXISTING, response) && response == 1) return true;
			}
			Sleep(50);
		}
		return false;
	};

	const auto readRegistryEnglish = []() -> bool {
		DWORD val = 0, sz = sizeof(val);
		return RegGetValueW(HKEY_CURRENT_USER, L"Software\\Cat.V1_CXMT", L"LanguageEnglish",
							RRF_RT_REG_DWORD, nullptr, &val, &sz) == ERROR_SUCCESS && val != 0;
	};

	const auto handleExistingInstance = [&]() -> int {
		if (autoStarted) return 1;
		boot::mark("handoff.begin");
		handoffDeadline = GetTickCount64() + 2500;
		HWND runningWnd = findRunningCatWindow();
		DWORD_PTR runningVer = 0;
		// A genuine pre-1.9 window returns zero successfully. A timeout
		// provides no version and must never offer to close that process.
		if (!request(runningWnd, windows_release::kMsgQueryCxmtVersion, runningVer)) {
			boot::mark(runningWnd ? "handoff.no_reply" : "handoff.no_window", runningWnd ? GetLastError() : 0);
			return wakeRunningInstance() ? 1 : -1;
		}
		const auto decision = windows_release::decideExistingInstanceAction(
			static_cast<uint32_t>(runningVer), windows_release::kCxmtReleaseCode, autoStarted);
		if (decision == windows_release::ExistingInstanceAction::ReuseExisting) {
			return wakeRunningInstance() ? 1 : -1;
		}

		signalStartupEvent(launch.startupNotifyPid, L".Switch");
		const bool en = readRegistryEnglish();
		const std::wstring oldExePath = windows_release::queryWindowExePath(runningWnd);
		const std::wstring prompt = windows_release::formatSwitchToNewPrompt(oldExePath, en);
		const int choice = MessageBoxW(nullptr, prompt.c_str(),
			en ? L"Switch to New Cat" : L"切换到新版 Cat",
			MB_YESNO | MB_ICONINFORMATION | MB_SETFOREGROUND | MB_TOPMOST);
		signalStartupEvent(launch.startupNotifyPid, L".Answered");
		if (choice != IDYES) {
			handoffDeadline = GetTickCount64() + 2500;
			return wakeRunningInstance() ? 1 : -1;
		}

		DWORD oldPid = 0;
		GetWindowThreadProcessId(runningWnd, &oldPid);
		HANDLE oldProc = oldPid ? OpenProcess(SYNCHRONIZE, FALSE, oldPid) : nullptr;
		PostMessageW(runningWnd, WM_REQUEST_QUIT, 0, 0);
		if (HWND ov = FindWindowW(OVERLAY_CLASS, nullptr)) {
			PostMessageW(ov, WM_CLOSE, 0, 0);
		}

		bool exited = false;
		if (oldProc) {
			exited = (WaitForSingleObject(oldProc, 5000) == WAIT_OBJECT_0);
			CloseHandle(oldProc);
		}
		for (int waitStep = 0; !oldProc && waitStep < 40; ++waitStep) {
			if (!FindWindowW(OVERLAY_CLASS, nullptr) && !FindWindowW(sharedOwnerClass.c_str(), nullptr)) {
				exited = true;
				break;
			}
			Sleep(50);
		}
		if (!exited) {
			MessageBoxW(nullptr,
				en ? L"Could not exit the older Cat process automatically. Please right-click the older Cat tray icon and choose Quit Cat, then run this new version again."
				 : L"未能自动退出旧版 Cat。请先右键旧版托盘图标选择「退出 Cat」，再重新运行新版。",
				en ? L"Switch to New Cat" : L"切换到新版 Cat",
				MB_OK | MB_ICONWARNING | MB_SETFOREGROUND | MB_TOPMOST);
			return -1;
		}
		return 0;
	};

	boot::mark("instance.begin");
	HANDLE hSessionMutex = CreateMutexW(nullptr, FALSE, L"Local\\Cat.V1_CXMT.DesktopInstance");
	const DWORD sessionMutexStatus = GetLastError();
	if (!hSessionMutex) {
		boot::mark("instance.failed", GetLastError());
		if (launch.hostProcess) CloseHandle(launch.hostProcess);
		return 3;
	}
	if (sessionMutexStatus == ERROR_ALREADY_EXISTS) {
		const int outcome = handleExistingInstance();
		if (outcome != 0) {
			CloseHandle(hSessionMutex);
			if (launch.hostProcess) CloseHandle(launch.hostProcess);
			if (outcome == 1) signalStartupEvent(launch.startupNotifyPid);
			boot::mark(outcome == 1 ? "handoff.ok" : "handoff.failed", outcome == 1 ? 0 : 3);
			return outcome == 1 ? 0 : 3;
		}
	}

	HANDLE hMutex = CreateMutexW(nullptr, FALSE, (L"Local\\SangouCIMI-" + std::to_wstring(launch.hostPid)).c_str());
	const DWORD mutexStatus = GetLastError();
	if (!hMutex) {
		boot::mark("host_mutex.failed", GetLastError());
		CloseHandle(hSessionMutex);
		if (launch.hostProcess) CloseHandle(launch.hostProcess);
		return 3;
	}
	if (mutexStatus == ERROR_ALREADY_EXISTS || FindWindowW(OVERLAY_CLASS, nullptr)) {
		const int outcome = handleExistingInstance();
		if (outcome != 0) {
			CloseHandle(hMutex);
			CloseHandle(hSessionMutex);
			if (launch.hostProcess) CloseHandle(launch.hostProcess);
			if (outcome == 1) signalStartupEvent(launch.startupNotifyPid);
			boot::mark(outcome == 1 ? "handoff.ok" : "handoff.failed", outcome == 1 ? 0 : 3);
			return outcome == 1 ? 0 : 3;
		}
	}

	boot::mark("settings.begin");
	AppState app;
	app.hostProcess = launch.hostProcess;
	app.launchArguments = autoStarted ? L"--preview" : launch.arguments;
	app.startupNotifyPid = launch.startupNotifyPid;
	g_app = &app;
	app.settings.loadFromRegistry();
	const windows_startup::RegistryBackend startupRegistry;
	DWORD startupPreference = 1;
	const LONG startupPreferenceRead = startupRegistry.readPreference(startupPreference);
	if (startupPreferenceRead == ERROR_SUCCESS) app.settings.launchAtStartup = startupPreference != 0;
	if (startupPreferenceRead == ERROR_SUCCESS || startupPreferenceRead == ERROR_FILE_NOT_FOUND) {
		if (!app.login.start({exePath, autoStarted, app.settings.launchAtStartup}))
			app.startupStatus = {windows_startup::Status::Failed, GetLastError(), false};
	} else {
		app.startupStatus = {windows_startup::Status::Failed, static_cast<DWORD>(startupPreferenceRead), false};
	}
	kuro_i18n::currentLanguage() = app.settings.isEnglish ? kuro_i18n::LANG_EN : kuro_i18n::LANG_ZH;
	boot::mark("settings.end", startupPreferenceRead == ERROR_FILE_NOT_FOUND ? 0 : startupPreferenceRead);
	app.keySound.configure(app.settings.keySoundProfile, app.settings.keySoundVolume);
	app.keySound.configurePurr(app.settings.purrMode, app.settings.purrVolume);
	if (app.settings.petName != CatSettings::defaultPetName) {
		boot::mark("skill.begin");
		cimi::syncInstalledSkillName(app.settings.petName, CatSettings::defaultPetName);
		boot::mark("skill.end");
	}
	app.settings.enableDragAnimation = true;
	app.settings.enableAnger = true;
	app.settings.showKeyLegends = true;
	app.settings.showKeyBadges = true;
	SkinLibrary::customDir() = utf8ToWide(app.settings.customSkinsDir);
	KeyboardLayout::levelKeyboard() = app.settings.levelKeyboard;
	CatSettings::loadStatsFromRegistry(app.statsDay, app.input.totalKeystrokesToday, app.physics.totalPetSessions);
	app.lastSavedPetSessions = app.physics.totalPetSessions;
	app.libraries.start({SkinLibrary::customDir(), SkinSpec::appVersion, kuro_i18n::currentLanguage()});
	boot::mark("graphics.begin");
	app.settings.obsCaptureMode = 0;
	app.settings.obsHideDesktop = false;
	app.settings.runAsAdmin = false;

	g_msgTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");

	HRESULT comHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

	Gdiplus::GdiplusStartupInput gdipInput;
	ULONG_PTR gdipToken = 0;
	const auto graphics = Gdiplus::GdiplusStartup(&gdipToken, &gdipInput, nullptr);
	boot::mark("graphics.end", graphics);
	if (graphics != Gdiplus::Ok) {
		if (SUCCEEDED(comHr)) CoUninitialize();
		if (app.hostProcess) CloseHandle(app.hostProcess);
		CloseHandle(hMutex);
		CloseHandle(hSessionMutex);
		return 1;
	}

	app.input.onKeyDown = [&](PhysicalKey k) {
		std::string today = CatSettings::todayDateString();
		if (today != app.statsDay) {
			app.statsDay = today;
			app.input.totalKeystrokesToday = 1;
			CatSettings::saveStatsToRegistry(app.statsDay, app.input.totalKeystrokesToday, app.physics.totalPetSessions);
		} else if (app.input.totalKeystrokesToday % 10 == 0) {
			CatSettings::saveStatsToRegistry(app.statsDay, app.input.totalKeystrokesToday, app.physics.totalPetSessions);
		}
		if (canPlayPetAudio(app))
			app.keySound.keyDown(app.settings.keyboardPrivacy == KeyboardPrivacy::Off && isWideKeySound(k));
		if (!app.isTucked && !app.hiddenByShare) app.physics.triggerKeyDown(k, app.settings, activeSkin(app).typingStyle == SkinTypingStyle::Douni, &app.input.activeKeys);
	};
	app.input.onKeyUp = [&](PhysicalKey key) {
		if (canPlayPetAudio(app))
			app.keySound.keyUp(app.settings.keyboardPrivacy == KeyboardPrivacy::Off && isWideKeySound(key));
	};
	app.input.onMouseClick = [&](int btn, bool down) {
		handleScreenshotMouseClick(app, btn, down);
		if (!app.isTucked && !app.hiddenByShare) app.physics.triggerMouseClick(btn, down, app.settings, activeSkin(app).renderStyle == SkinRenderStyle::Douni || activeSkin(app).renderStyle == SkinRenderStyle::Beagle);
	};
	app.input.onMouseWheel = [&](short wheelDelta, UINT mods) {
		if (wheelDelta == 0) return;
		if ((mods & MOD_CONTROL) != 0 || (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0) return;
		if (!app.isVisible || app.isTucked || app.hiddenByFullscreen || app.shielded() ||
			app.screenshotAvoidance.isAvoiding() || app.screensAsleep || app.sessionSuspended ||
			app.isDragging || app.peekDragging || app.isRotating || app.activeResizeCorner >= 0 ||
			app.physics.isScruffDragging_) {
			return;
		}
		POINT pos{};
		if (app.wall.pressing() || (GetCursorPos(&pos) && app.wall.covers(pos)) ||
			isCursorOverCatForWheelZoom(app, mods)) return;
		const bool douniOrBeagle = activeSkin(app).renderStyle == SkinRenderStyle::Douni ||
								 activeSkin(app).renderStyle == SkinRenderStyle::Beagle;
		app.physics.triggerMouseWheel(wheelDelta, nowSeconds(), douniOrBeagle);
		app.nextFrameTime = std::min(app.nextFrameTime, nowSeconds());
	};
	app.input.onRawVKeyDown = [&](UINT vk, UINT mods) {
		app.lastShortcutActivity = nowSeconds();
		handleScreenshotRawKeyDown(app, vk, mods);
	};
	app.input.onRawVKeyUp = [&](UINT vk, UINT mods) {
		endScreenshotPrefix(app);
		// A release can be the only main-key event delivered by a hotkey owner.
		// Require an uncancelled prefix and the exact configured chord.
		if (app.screenshotAvoidance.waitingForMainKey() && app.settings.hideInScreenshots &&
				!app.shortcutGuard.isActionsSuspended()) {
			const windows_screenshot::Chord saved{app.settings.screenshotHotkeyVirtualKey, app.settings.screenshotHotkeyModifiers};
			if (saved.matches(vk, mods)) beginScreenshot(app, nowSeconds(), vk, mods, false);
		}
		if (windows_screenshot::modifierBit(vk) & (MOD_CONTROL | MOD_SHIFT))
			app.screenshotAvoidance.releasePreparation(nowSeconds());
		settings_ui::pollShortcutReleaseGuard(app, nowSeconds());
	};

	WNDCLASSEXW wc = {};
	wc.cbSize = sizeof(wc);
	wc.style = CS_DBLCLKS;
	wc.lpfnWndProc = wndProc;
	wc.hInstance = hInst;
	wc.lpszClassName = OVERLAY_CLASS;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	RegisterClassExW(&wc);

	WNDCLASSEXW trayWc = {};
	trayWc.cbSize = sizeof(trayWc);
	trayWc.lpfnWndProc = wndProc;
	trayWc.hInstance = hInst;
	trayWc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	trayWc.lpszClassName = ownerClass.c_str();
	RegisterClassExW(&trayWc);

	app.preparing = true;
	boot::mark("window.begin");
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
		app.preparing = false;
		boot::mark("window.failed", GetLastError());
		if (app.menuOwnerHwnd) DestroyWindow(app.menuOwnerHwnd);
		Gdiplus::GdiplusShutdown(gdipToken);
		if (app.hostProcess) CloseHandle(app.hostProcess);
		if (hMutex) CloseHandle(hMutex);
		if (hSessionMutex) CloseHandle(hSessionMutex);
		if (SUCCEEDED(comHr)) CoUninitialize();
		return 1;
	}

	applyWindowScaleAndPosition(app, false);
	applyScreenshotCaptureExclusion(app);
	boot::mark("window.ok");
	// Preserve the usual first frame on fast local disks. On a redirected
	// or slow profile, keep the saved skin IDs and use built-ins temporarily.
	collectStartup(app, 120);
	const bool prepared = prepareNotes(app);
	app.preparing = false;
	if (!prepared) {
		quitApp(app);
		g_app = nullptr;
		Gdiplus::GdiplusShutdown(gdipToken);
		if (SUCCEEDED(comHr)) CoUninitialize();
		if (app.hostProcess) CloseHandle(app.hostProcess);
		CloseHandle(hMutex);
		CloseHandle(hSessionMutex);
		return app.cancelStartup ? 0 : 1;
	}
	if (app.trayRequest.pending()) boot::mark("tray.pending");
	DragAcceptFiles(app.hwnd, TRUE);   // import local .kurocat or .catdesk files
	boot::mark("input.begin");
	boot::mark(app.input.registerRawInput(app.hwnd) ? "input.ok" : "input.failed");
	configureSharing(app, true);
	boot::mark(app.awaitShareCheck ? "share.pending" : "share.checked");
	if(app.notes.readOnly&&app.notes.prefs.enabled)
		showTrayBalloon(app,app.settings.isEnglish?L"Paw Notes":L"猫爪便签",
				app.settings.isEnglish?L"Notes could not be loaded. Check your local Notes folder. No files were replaced.":
				L"便签暂时无法读取，请检查本机便签目录。原有文件已保留。");

	boot::mark("session.begin");
	app.sessionNotifyRegistered = WTSRegisterSessionNotification(app.hwnd, NOTIFY_FOR_THIS_SESSION) != FALSE;
	boot::mark("session.end", app.sessionNotifyRegistered ? 0 : GetLastError());
	app.foregroundHook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr,
										onForegroundChanged, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);

	if (app.menuOwnerHwnd) {
		RegisterHotKey(app.menuOwnerHwnd, HOTKEY_CLICKTHROUGH_ID, MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, 'P');
		settings_ui::ensureRegisteredPeekHotkey(app, app.settings.hideHotkeyModifiers, app.settings.hideHotkeyVirtualKey);
		settings_ui::resumeNoteKey(app);
	}
	if (app.settings.screenshotConflictOnUpgrade) {
		showTrayBalloon(app,
			app.settings.isEnglish ? L"Screenshot Shortcut Needs Re-Selection" : L"请重新选择截图避让快捷键",
			app.settings.isEnglish
				? L"The screenshot key conflicted with your Hide Mode shortcut. Hide Mode was kept; open Settings → System to choose another screenshot key."
				: L"升级检测到截图避让快捷键与隐藏桌宠冲突，已先保留隐藏桌宠键，请在「设置 → 系统」重选截图避让键。");
	}

	boot::mark("first_frame.begin");
	app.lastTickTime = nowSeconds();
	// A sign-in launch can go straight to idle without a single mouse packet.
	// Seed the same sleep clock used after resume so the dream window is reachable.
	app.input.lastMouseMoveTime = std::max(0.001, app.lastTickTime);
	app.lastScreenshotPollTime = app.lastTickTime - 1.0;
	updateScreenshotAvoidance(app, app.lastTickTime);
	if (!app.shielded()) {
		ShowWindow(app.hwnd, SW_SHOWNOACTIVATE);
		settings_ui::showOpeningGreeting(app);
	} else if (app.startupNotifyPid) {
		// Restart is complete even when presentation is deferred until the snip ends.
		signalStartupEvent(app.startupNotifyPid);
		app.startupNotifyPid = 0;
	}
	tickAndRender(app);
	app.nextFrameTime = nowSeconds() + FRAME_INTERVAL;
	bool renderTimerReady = SetTimer(app.hwnd, TIMER_RENDER, 16, nullptr) != 0;

	updateMeetingAudioPolling(app);
	auto audioOwner = new AudioRef(app.audio);
	app.audioThread = CreateThread(nullptr, 0, pollMeetingAudioThread, audioOwner, 0, nullptr);
	if (!app.audioThread) delete audioOwner;

	MSG msg = {};
	int exitCode = 0;
	bool running = true;
	boot::mark(app.shielded() ? "loop.hidden" : app.ulwFailures ? "loop.render_failed" :
		IsWindowVisible(app.hwnd) ? "loop.visible" : "loop.no_window");
	while (running) {
		collectStartup(app);
		double now = nowSeconds();
		// In the outer pump the next frame is our clock. The 16 ms timer
		// keeps menus, native dialogs and window drags animating while
		// they own the thread. Park it ONLY during an idle kernel wait,
		// and restore it before even PeekMessage can dispatch sent messages.
		const bool urgent = app.screenshotAvoidance.isAvoiding() || app.prefixWatch ||
				app.pendingNoteKeyUntil > 0 || app.shortcutGuard.isWaitingForRelease() ||
				app.pendingMenuAfterAlt || app.inContextMenu;
		const double maxWait = app.screenshotAvoidance.isAvoiding() ? 0.05 : 0.25;
		double due = std::min({now + maxWait, app.nextFrameTime, app.nextHousekeepingTime, app.nextMeetingUpdateTime});
		if (app.settings.hideInScreenshots && app.isVisible && !app.hiddenByFullscreen &&
				!app.screensAsleep && !app.sessionSuspended && !urgent) {
			due = std::min(due, app.lastScreenshotPollTime + .28);
			if (!app.captureExclusionConfirmed && app.captureRetries < 3 && app.nextCaptureRetry > now)
				due = std::min(due, app.nextCaptureRetry);
		}
		if (!app.desk.delivery.path.empty() && app.desk.drag < 0 && !app.sessionSuspended &&
				!app.screensAsleep && !app.shielded() && !urgent)
			due = std::min(due, app.desk.delivery.check);
		const double waitSec = due - now;
		if (waitSec > 0.0) {
			if (renderTimerReady && !urgent && waitSec > 0.019 && KillTimer(app.hwnd, TIMER_RENDER))
				renderTimerReady = false;
			MsgWaitForMultipleObjectsEx(app.hostProcess ? 1 : 0, app.hostProcess ? &app.hostProcess : nullptr,
										static_cast<DWORD>(std::ceil(waitSec * 1000.0)), QS_ALLINPUT, MWMO_INPUTAVAILABLE);
		}
		// Retry a failed re-arm on the following pass. The outer pump still renders.
		if (!renderTimerReady) renderTimerReady = SetTimer(app.hwnd, TIMER_RENDER, 16, nullptr) != 0;
		double drainUntil = nowSeconds() + 0.010;
		while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
			if (msg.message == WM_QUIT) {
				running = false;
				exitCode = (int)msg.wParam;
				break;
			}
			if (settings_ui::handleSettingsShortcutMessage(app, msg)) continue;
			if (app.settingsWnd && (msg.hwnd == app.settingsWnd || IsChild(app.settingsWnd, msg.hwnd))
				&& (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN) && msg.wParam == VK_TAB
				&& IsDialogMessageW(app.settingsWnd, &msg)) {
				settings_view::reveal(app, GetFocus());
				continue;
			}
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
			if (nowSeconds() > drainUntil) break;
		}
		if (!running) break;
		renderIfDue(app); // Includes screenshot preparation and overlay checks.
		housekeeping(app);
	}

	AcquireSRWLockExclusive(&app.audio->audioThreadMu);
	app.audio->audioThreadStop.store(true);
	ReleaseSRWLockExclusive(&app.audio->audioThreadMu);
	WakeAllConditionVariable(&app.audio->audioThreadCv);
	if (app.audioThread) {
		WaitForSingleObject(app.audioThread, 500);
		CloseHandle(app.audioThread);
		app.audioThread = nullptr;
	}
	app.keySound.shutdown();

	CatSettings::saveStatsToRegistry(app.statsDay, app.input.totalKeystrokesToday, app.physics.totalPetSessions);
	app.wall.dispose();app.notePanel.close();
	g_app = nullptr;
	app.desk.stop();
	CatRenderer::cleanupGdiplusCaches();
	Gdiplus::GdiplusShutdown(gdipToken);
	if (SUCCEEDED(comHr)) CoUninitialize();
	if (app.hostProcess) CloseHandle(app.hostProcess);
	if (hMutex) CloseHandle(hMutex);
	if (hSessionMutex) CloseHandle(hSessionMutex);
	if (app.restartRequested) {
		wchar_t path[32768] = {};
		DWORD length = GetModuleFileNameW(nullptr, path, (DWORD)std::size(path));
		if (length > 0 && length < std::size(path)) launchProcessArgs(path, app.launchArguments);
	}
	return exitCode;
}
