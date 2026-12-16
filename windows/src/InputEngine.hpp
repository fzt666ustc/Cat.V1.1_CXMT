#pragma once
#define NOMINMAX
#include <windows.h>
#include <unordered_set>
#include <vector>
#include <deque>
#include <functional>
#include <algorithm>
#include <string>
#include <cwctype>
#include "KeyMap.hpp"

inline double nowSeconds() {
  static const LARGE_INTEGER freq = [] { LARGE_INTEGER f{}; QueryPerformanceFrequency(&f); return f; }();
  static const LARGE_INTEGER start = [] { LARGE_INTEGER c{}; QueryPerformanceCounter(&c); return c; }();
  LARGE_INTEGER cur{};
  QueryPerformanceCounter(&cur);
  return freq.QuadPart > 0 ? static_cast<double>(cur.QuadPart - start.QuadPart) / static_cast<double>(freq.QuadPart) : 0.0;
}

class InputEngine {
public:
  std::unordered_set<PhysicalKey> activeKeys;
  std::vector<PhysicalKey> pressedOrder;

  bool leftMouseDown = false;
  bool rightMouseDown = false;
  bool otherMouseDown = false;
  double lastMouseMoveTime = 0.0;
  double lastMouseClickTime = 0.0;
  double lastMouseWheelTime = 0.0;
  double lastKeyActivityTime = 0.0;

  POINT lastCursorPos = { 0, 0 };
  Pt mouseVelocity = { 0.0f, 0.0f };
  float rawDeltaAccumX = 0.0f;
  float rawDeltaAccumY = 0.0f;

  int totalKeystrokesToday = 0;
  bool isRawInputRegistered = false;
  std::function<void(PhysicalKey)> onKeyDown;
  std::function<void(PhysicalKey)> onKeyUp;
  std::function<void(int, bool)> onMouseClick;
  std::function<void(short, UINT)> onMouseWheel;
  std::function<void(UINT, UINT)> onRawVKeyDown;
  std::function<void(UINT, UINT)> onRawVKeyUp;

  bool registerRawInput(HWND hwnd) {
    RAWINPUTDEVICE rid[2] = {};
    rid[0].usUsagePage = 0x01;
    rid[0].usUsage = 0x06;
    rid[0].dwFlags = RIDEV_INPUTSINK;
    rid[0].hwndTarget = hwnd;
    rid[1].usUsagePage = 0x01;
    rid[1].usUsage = 0x02;
    rid[1].dwFlags = RIDEV_INPUTSINK;
    rid[1].hwndTarget = hwnd;
    isRawInputRegistered = RegisterRawInputDevices(rid, ARRAYSIZE(rid), sizeof(RAWINPUTDEVICE)) != FALSE;
    GetCursorPos(&lastCursorPos);
    return isRawInputRegistered;
  }

  void resetAllState() {
    while (!activeKeys.empty()) setKeyState(*activeKeys.begin(), false);
    if (leftMouseDown) updateMouseButton(0, false);
    if (rightMouseDown) updateMouseButton(1, false);
    if (otherMouseDown) updateMouseButton(2, false);
    prtScnDown_ = false;
    rawDeltaAccumX = 0.0f;
    rawDeltaAccumY = 0.0f;
    mouseVelocity = { 0.0f, 0.0f };
    GetCursorPos(&lastCursorPos);
  }

  static bool isMouseButtonsSwapped() {
    return GetSystemMetrics(SM_SWAPBUTTON) != 0;
  }

  void handleRawInput(LPARAM lParam) {
    UINT size = 0;
    if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER)) != 0 || size == 0) {
      return;
    }
    alignas(8) BYTE stackBuf[256];
    std::vector<BYTE> heapBuf;
    BYTE* data = stackBuf;
    if (size > sizeof(stackBuf)) {
      heapBuf.resize(size);
      data = heapBuf.data();
    }
    if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, data, &size, sizeof(RAWINPUTHEADER)) != size) {
      return;
    }

    const RAWINPUT* raw = reinterpret_cast<const RAWINPUT*>(data);
    if (raw->header.dwType == RIM_TYPEKEYBOARD) {
      const RAWKEYBOARD& kb = raw->data.keyboard;
      if (kb.MakeCode == 0 && kb.VKey == 0xFF) return;
      const bool isBreak = (kb.Flags & RI_KEY_BREAK) != 0;
      const bool isE0 = (kb.Flags & RI_KEY_E0) != 0;
      const UINT normalizedVk = (!isE0 && (kb.MakeCode & 0xFFu) == 0x29u) ? VK_OEM_3 : kb.VKey;
      PhysicalKey key = mapRawInputKey(kb.MakeCode, kb.Flags, kb.VKey);
      if (key == PhysicalKey::None) {
        if (normalizedVk == VK_SNAPSHOT) {
          if (!isBreak && !prtScnDown_) {
            prtScnDown_ = true;
            if (onRawVKeyDown) onRawVKeyDown(VK_SNAPSHOT, currentModifierMask());
          } else if (isBreak) {
            prtScnDown_ = false;
            if (onRawVKeyUp) onRawVKeyUp(VK_SNAPSHOT, currentModifierMask());
          }
        } else if (normalizedVk != 0 && normalizedVk < 255) {
          if (!isBreak && onRawVKeyDown) onRawVKeyDown(normalizedVk, currentModifierMask());
          else if (isBreak && onRawVKeyUp) onRawVKeyUp(normalizedVk, currentModifierMask());
        }
        return;
      }

      const bool wasDown = activeKeys.count(key) > 0;
      // Hide before animations, sound and stats for this keystroke.
      if (!isBreak && !wasDown && onRawVKeyDown) {
        onRawVKeyDown(normalizedVk, currentModifierMask());
      }
      setKeyState(key, !isBreak);
      if (isBreak && onRawVKeyUp) {
        onRawVKeyUp(normalizedVk, currentModifierMask());
      }
    } else if (raw->header.dwType == RIM_TYPEMOUSE) {
      const RAWMOUSE& m = raw->data.mouse;
      double now = nowSeconds();
      if ((m.usFlags & MOUSE_MOVE_ABSOLUTE) == 0 && (m.lLastX != 0 || m.lLastY != 0)) {
        rawDeltaAccumX += (float)m.lLastX;
        rawDeltaAccumY += (float)m.lLastY;
        lastMouseMoveTime = now;
      }
      if (m.usButtonFlags & (RI_MOUSE_LEFT_BUTTON_DOWN | RI_MOUSE_LEFT_BUTTON_UP |
                             RI_MOUSE_RIGHT_BUTTON_DOWN | RI_MOUSE_RIGHT_BUTTON_UP)) {
        bool swapped = isMouseButtonsSwapped();
        int primaryBtn = swapped ? 1 : 0;
        int secondaryBtn = swapped ? 0 : 1;
        if (m.usButtonFlags & RI_MOUSE_LEFT_BUTTON_DOWN)   updateMouseButton(primaryBtn, true);
        if (m.usButtonFlags & RI_MOUSE_LEFT_BUTTON_UP)     updateMouseButton(primaryBtn, false);
        if (m.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_DOWN)  updateMouseButton(secondaryBtn, true);
        if (m.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_UP)    updateMouseButton(secondaryBtn, false);
      }
      if (m.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_DOWN) updateMouseButton(2, true);
      if (m.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_UP)   updateMouseButton(2, false);
      if (m.usButtonFlags & RI_MOUSE_WHEEL) {
        const short wheelDelta = static_cast<short>(m.usButtonData);
        if (wheelDelta != 0) {
          lastMouseMoveTime = now;
          lastMouseWheelTime = now;
          if (onMouseWheel) onMouseWheel(wheelDelta, currentModifierMask());
        }
      }
    }
  }

  void pollMouse(float dt) {
    POINT cur = lastCursorPos;
    GetCursorPos(&cur);
    float dx = (float)(cur.x - lastCursorPos.x);
    float dy = (float)(cur.y - lastCursorPos.y);
    lastCursorPos = cur;

    if (std::fabs(dx) < 0.5f && std::fabs(dy) < 0.5f && (std::fabs(rawDeltaAccumX) > 0.5f || std::fabs(rawDeltaAccumY) > 0.5f)) {
      dx = rawDeltaAccumX;
      dy = rawDeltaAccumY;
    }
    rawDeltaAccumX = 0.0f;
    rawDeltaAccumY = 0.0f;

    float dist = std::hypot(dx, dy);
    if (dist > 0.4f && dt > 0.001f) {
      lastMouseMoveTime = nowSeconds();
      mouseVelocity.x = dx / dt;
      mouseVelocity.y = dy / dt;
    } else {
      mouseVelocity.x *= 0.82f;
      mouseVelocity.y *= 0.82f;
    }

    ageKeys(nowSeconds());
  }

  void ageKeys(double now) const {
    while (!recentKeyTimes_.empty() && now - recentKeyTimes_.front() > 10.0) {
      recentKeyTimes_.pop_front();
    }
  }

  int currentKPM() const {
    if (!recentKeyTimes_.empty()) ageKeys(nowSeconds());
    return (int)recentKeyTimes_.size() * 6;
  }

private:
  mutable std::deque<double> recentKeyTimes_;
  bool prtScnDown_ = false;

  UINT currentModifierMask() const {
    UINT mods = 0;
    if (activeKeys.count(PhysicalKey::LeftControl) || activeKeys.count(PhysicalKey::RightControl) || (GetAsyncKeyState(VK_CONTROL) & 0x8000)) mods |= MOD_CONTROL;
    if (activeKeys.count(PhysicalKey::LeftOption) || activeKeys.count(PhysicalKey::RightOption) || (GetAsyncKeyState(VK_MENU) & 0x8000)) mods |= MOD_ALT;
    if (activeKeys.count(PhysicalKey::LeftShift) || activeKeys.count(PhysicalKey::RightShift) || (GetAsyncKeyState(VK_SHIFT) & 0x8000)) mods |= MOD_SHIFT;
    if (activeKeys.count(PhysicalKey::LeftCommand) || activeKeys.count(PhysicalKey::RightCommand) || (GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000)) mods |= MOD_WIN;
    return mods;
  }

  void setKeyState(PhysicalKey key, bool isDown) {
    if (isDown) {
      if (!activeKeys.insert(key).second) return;
      pressedOrder.push_back(key);
      double now = nowSeconds();
      lastKeyActivityTime = now;
      ageKeys(now);
      recentKeyTimes_.push_back(now);
      totalKeystrokesToday++;
      if (onKeyDown) onKeyDown(key);
    } else if (activeKeys.erase(key)) {
      pressedOrder.erase(std::remove(pressedOrder.begin(), pressedOrder.end(), key), pressedOrder.end());
      if (onKeyUp) onKeyUp(key);
    }
  }

  void updateMouseButton(int button, bool isDown) {
    bool prev = false;
    if (button == 0) { prev = leftMouseDown; leftMouseDown = isDown; }
    else if (button == 1) { prev = rightMouseDown; rightMouseDown = isDown; }
    else { prev = otherMouseDown; otherMouseDown = isDown; }

    if (prev != isDown) {
      double now = nowSeconds();
      lastMouseMoveTime = now;
      if (isDown) lastMouseClickTime = now;
      if (onMouseClick) onMouseClick(button, isDown);
    }
  }
};
