#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "WindowsScreenshotAvoidance.hpp"

namespace windows_shortcut {

using Chord = windows_screenshot::Chord;

constexpr UINT kAllowedMods = windows_screenshot::kAllowedMods;
constexpr UINT kRequiredComboMods = windows_screenshot::kRequiredComboMods;

inline constexpr Chord kDefaultPeekChord{ VK_OEM_3, MOD_CONTROL };
inline constexpr Chord kDefaultScreenshotChord{ 'A', MOD_CONTROL | MOD_SHIFT };
inline constexpr Chord kClickThroughChord{ 'P', MOD_CONTROL | MOD_ALT | MOD_SHIFT };

inline UINT normalizePhysicalVirtualKey(UINT vk, UINT scanCode, bool isExtended) {
  if (!isExtended && (scanCode & 0xFFu) == 0x29u) {
    return VK_OEM_3;
  }
  return vk;
}

inline Chord normalizedChord(Chord c) {
  c.mods &= kAllowedMods;
  if (c.vk == 0 || c.vk > 254) return { 0, 0 };
  return c;
}

inline bool isValidPeekChord(Chord c) {
  c = normalizedChord(c);
  if (c.vk == 0 || c.vk == VK_ESCAPE || windows_screenshot::isModifierVirtualKey(c.vk)) return false;
  return (c.mods & kRequiredComboMods) != 0;
}

inline bool isValidScreenshotChord(Chord c) {
  return normalizedChord(c).isValid();
}

inline bool chordsEqual(Chord a, Chord b) {
  a = normalizedChord(a);
  b = normalizedChord(b);
  return a.vk != 0 && a.vk == b.vk && a.mods == b.mods;
}

enum class ConflictKind {
  None,
  UsedByHideMode,
  UsedByScreenshot,
  UsedByClickThrough
};

inline ConflictKind checkScreenshotConflict(Chord candidate, Chord activeHideChord) {
  candidate = normalizedChord(candidate);
  if (!candidate.isValid()) return ConflictKind::None;
  if (chordsEqual(candidate, kClickThroughChord)) return ConflictKind::UsedByClickThrough;
  if (isValidPeekChord(activeHideChord) && chordsEqual(candidate, activeHideChord)) {
    return ConflictKind::UsedByHideMode;
  }
  return ConflictKind::None;
}

inline ConflictKind checkPeekConflict(Chord candidate, Chord activeScreenshotChord) {
  candidate = normalizedChord(candidate);
  if (!isValidPeekChord(candidate)) return ConflictKind::None;
  if (chordsEqual(candidate, kClickThroughChord)) return ConflictKind::UsedByClickThrough;
  if (windows_screenshot::builtInWindowsCaptureKind(candidate.vk, candidate.mods) ||
      (isValidScreenshotChord(activeScreenshotChord) && chordsEqual(candidate, activeScreenshotChord))) {
    return ConflictKind::UsedByScreenshot;
  }
  return ConflictKind::None;
}

inline const wchar_t* conflictMessage(ConflictKind kind, bool english) {
  switch (kind) {
    case ConflictKind::UsedByHideMode:
      return english ? L"Already used for Side Rest. Previous settings kept."
             : L"该组合已用于侧趴模式，已保留原有设置。";
    case ConflictKind::UsedByScreenshot:
      return english ? L"Already used for Screenshot Avoidance. Previous settings kept."
             : L"该组合已用于截图避让，已保留原有设置。";
    case ConflictKind::UsedByClickThrough:
      return english ? L"Already used for Click-Through (Ctrl+Alt+Shift+P)."
             : L"该组合已用于鼠标穿透（Ctrl+Alt+Shift+P）。";
    default:
      return L"";
  }
}

struct StartupResolution {
  Chord hideChord = kDefaultPeekChord;
  Chord screenshotChord = kDefaultScreenshotChord;
  bool screenshotConflictOnUpgrade = false;
  bool appliedDefaultScreenshot = false;
};

inline StartupResolution resolveStartupShortcuts(Chord loadedHide,
                        Chord loadedScreenshot,
                        bool screenshotConfiguredInRegistry) {
  StartupResolution out;
  out.hideChord = isValidPeekChord(loadedHide) && checkPeekConflict(loadedHide, {}) == ConflictKind::None
    ? normalizedChord(loadedHide)
    : kDefaultPeekChord;

  Chord ss = normalizedChord(loadedScreenshot);
  if (ss.isEmpty()) {
    if (!screenshotConfiguredInRegistry) {
      ss = kDefaultScreenshotChord;
      out.appliedDefaultScreenshot = true;
    }
  } else if (!isValidScreenshotChord(ss) || chordsEqual(ss, kClickThroughChord)) {
    ss = screenshotConfiguredInRegistry ? Chord{ 0, 0 } : kDefaultScreenshotChord;
    out.appliedDefaultScreenshot = !screenshotConfiguredInRegistry;
  }

  if (ss.isValid() && chordsEqual(out.hideChord, ss)) {
    out.screenshotChord = { 0, 0 };
    out.screenshotConflictOnUpgrade = true;
  } else {
    out.screenshotChord = ss;
  }
  return out;
}

inline std::wstring formatShortcutCaption(Chord chord, bool english, bool forPeek) {
  chord = normalizedChord(chord);
  if (!chord.vk) {
    if (forPeek) return english ? L"Not set" : L"未设置";
    return english ? L"Not set (click to record)" : L"未设置（点击录制）";
  }
  return windows_screenshot::formatChordCaption(chord, english);
}

struct ManualKeyOption {
  UINT vk;
  const wchar_t* labelZh;
  const wchar_t* labelEn;
};

inline const std::vector<ManualKeyOption>& manualKeyOptions() {
  static const std::vector<ManualKeyOption> kOptions = {
    { VK_OEM_3,    L"·（Esc下方）", L"` (Below Esc)" },
    { VK_SNAPSHOT, L"PrtScn",       L"PrtScn" },
    { 'A', L"A", L"A" }, { 'B', L"B", L"B" }, { 'C', L"C", L"C" }, { 'D', L"D", L"D" },
    { 'E', L"E", L"E" }, { 'F', L"F", L"F" }, { 'G', L"G", L"G" }, { 'H', L"H", L"H" },
    { 'I', L"I", L"I" }, { 'J', L"J", L"J" }, { 'K', L"K", L"K" }, { 'L', L"L", L"L" },
    { 'M', L"M", L"M" }, { 'N', L"N", L"N" }, { 'O', L"O", L"O" }, { 'P', L"P", L"P" },
    { 'Q', L"Q", L"Q" }, { 'R', L"R", L"R" }, { 'S', L"S", L"S" }, { 'T', L"T", L"T" },
    { 'U', L"U", L"U" }, { 'V', L"V", L"V" }, { 'W', L"W", L"W" }, { 'X', L"X", L"X" },
    { 'Y', L"Y", L"Y" }, { 'Z', L"Z", L"Z" },
    { '0', L"0", L"0" }, { '1', L"1", L"1" }, { '2', L"2", L"2" }, { '3', L"3", L"3" },
    { '4', L"4", L"4" }, { '5', L"5", L"5" }, { '6', L"6", L"6" }, { '7', L"7", L"7" },
    { '8', L"8", L"8" }, { '9', L"9", L"9" },
    { VK_F1,  L"F1",  L"F1" },  { VK_F2,  L"F2",  L"F2" },  { VK_F3,  L"F3",  L"F3" },
    { VK_F4,  L"F4",  L"F4" },  { VK_F5,  L"F5",  L"F5" },  { VK_F6,  L"F6",  L"F6" },
    { VK_F7,  L"F7",  L"F7" },  { VK_F8,  L"F8",  L"F8" },  { VK_F9,  L"F9",  L"F9" },
    { VK_F10, L"F10", L"F10" }, { VK_F11, L"F11", L"F11" }, { VK_F12, L"F12", L"F12" },
    { VK_F13, L"F13", L"F13" }, { VK_F13+1, L"F14", L"F14" }, { VK_F15, L"F15", L"F15" },
    { VK_INSERT, L"Insert", L"Insert" },
    { VK_HOME,   L"Home",   L"Home" },
    { VK_END,    L"End",    L"End" },
    { VK_PRIOR,  L"PageUp", L"PageUp" },
    { VK_NEXT,   L"PageDown", L"PageDown" },
    { VK_PAUSE,  L"Pause",  L"Pause" },
    { VK_SCROLL, L"ScrollLock", L"ScrollLock" }
  };
  return kOptions;
}

inline int findManualKeyIndex(UINT vk) {
  const auto& opts = manualKeyOptions();
  for (size_t i = 0; i < opts.size(); ++i) {
    if (opts[i].vk == vk) return static_cast<int>(i);
  }
  return -1;
}

class CaptureGuard {
public:
  enum class State {
    Idle,
    RecordingPeek,
    RecordingScreenshot,
    WaitingForRelease
  };

  static constexpr double kReleaseSettleSec = 0.08;

  State state() const { return state_; }
  bool isRecording() const { return state_ == State::RecordingPeek || state_ == State::RecordingScreenshot; }
  bool isRecordingPeek() const { return state_ == State::RecordingPeek; }
  bool isRecordingScreenshot() const { return state_ == State::RecordingScreenshot; }
  bool isWaitingForRelease() const { return state_ == State::WaitingForRelease; }
  bool isActionsSuspended() const { return state_ != State::Idle; }
  UINT trackedMainKey() const { return trackedVk_; }

  void beginRecordingPeek() {
    state_ = State::RecordingPeek;
    trackedVk_ = 0;
    releasedAt_ = -1.0;
  }

  void beginRecordingScreenshot() {
    state_ = State::RecordingScreenshot;
    trackedVk_ = 0;
    releasedAt_ = -1.0;
  }

  void enterWaitRelease(UINT capturedVk) {
    state_ = State::WaitingForRelease;
    trackedVk_ = capturedVk;
    releasedAt_ = -1.0;
  }

  void forceIdle() {
    state_ = State::Idle;
    trackedVk_ = 0;
    releasedAt_ = -1.0;
  }

  bool pollRelease(double now, bool mainKeyDown, UINT heldModifiers) {
    if (state_ != State::WaitingForRelease) return false;
    if (!mainKeyDown && (heldModifiers & kAllowedMods) == 0) {
      if (releasedAt_ < 0.0) {
        releasedAt_ = now;
      }
      if (now - releasedAt_ >= kReleaseSettleSec) {
        forceIdle();
        return true;
      }
    } else {
      releasedAt_ = -1.0;
    }
    return false;
  }

private:
  State state_ = State::Idle;
  UINT trackedVk_ = 0;
  double releasedAt_ = -1.0;
};

} // namespace windows_shortcut
