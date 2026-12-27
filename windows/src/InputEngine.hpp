#pragma once
#define NOMINMAX
#include <windows.h>
#include <unordered_set>
#include <vector>
#include <deque>
#include <limits>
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
  DWORD registrationError = ERROR_SUCCESS;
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
    rid[0].dwFlags = RIDEV_INPUTSINK | RIDEV_DEVNOTIFY;
    rid[0].hwndTarget = hwnd;
    rid[1].usUsagePage = 0x01;
    rid[1].usUsage = 0x02;
    rid[1].dwFlags = RIDEV_INPUTSINK | RIDEV_DEVNOTIFY;
    rid[1].hwndTarget = hwnd;
    isRawInputRegistered = RegisterRawInputDevices(rid, ARRAYSIZE(rid), sizeof(RAWINPUTDEVICE)) != FALSE;
    registrationError = isRawInputRegistered ? ERROR_SUCCESS : GetLastError();
    GetCursorPos(&lastCursorPos);
    return isRawInputRegistered;
  }

  // Physical bookkeeping survives note entry and shortcut capture. A hold
  // that crossed a privacy boundary cannot reappear until its real break.
  bool presentationSuppressed() const {return suppressed_;}
  void quarantineHeld(){
    quarantined_=activeKeys;
    hiddenButtons_[0]=leftMouseDown;
    hiddenButtons_[1]=rightMouseDown;
    hiddenButtons_[2]=otherMouseDown;
  }
  void suppressPresentation(bool hidden){
    if(suppressed_==hidden)return;
    quarantineHeld();
    resetPointerMotion();
    suppressed_=hidden;
  }
  bool isolated() const {return suppressed_||!quarantined_.empty();}
  bool canPresent(PhysicalKey key) const {return !suppressed_&&!quarantined_.count(key);}
  bool presentingButton(int id) const {
    int index=std::min(2,std::max(0,id));
    return !suppressed_&&!hiddenButtons_[index]&&
      (index==0?leftMouseDown:index==1?rightMouseDown:otherMouseDown);
  }

  // Two keyboards (or the two Enter keys) can share a painted keycap.
  // Release only when its last physical source goes up or is unplugged.
  void removeDevice(HANDLE device) {
    std::unordered_set<PhysicalKey> removed;
    for(auto it=sources_.begin();it!=sources_.end();){
      if(it->device==device){if(it->key!=PhysicalKey::None)removed.insert(it->key);it=sources_.erase(it);}
      else ++it;
    }
    for(auto key:removed)if(!hasSource(key))setKeyState(key,false);
    for(int button=0;button<5;++button){
      if(buttonSources_[button].erase(device)&&buttonSources_[button].empty())
        updateMouseButton(button,false);
    }
  }

  void resetAllState() {
    sources_.clear();quarantined_.clear();
    for(auto& state:hiddenButtons_)state=false;
    for(auto& buttons:buttonSources_)buttons.clear();
    while (!activeKeys.empty()) setKeyState(*activeKeys.begin(), false);
    if (leftMouseDown) updateMouseButton(0, false);
    if (rightMouseDown) updateMouseButton(1, false);
    if (otherMouseDown) updateMouseButton(2, false);
    resetPointerMotion();
  }

  // Repositioning the overlay can jump the cursor to another coordinate
  // space. No device or button changed merely because the display did.
  void resetPointerMotion(){
    rawDeltaAccumX = rawDeltaAccumY = 0.0f;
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
      if (kb.MakeCode == 0xFF || kb.VKey >= 0xFF) return;
      const bool isBreak = (kb.Flags & RI_KEY_BREAK) != 0;
      const bool isE0 = (kb.Flags & RI_KEY_E0) != 0;
      if (isE0 && (kb.MakeCode==0x2A||kb.MakeCode==0x36)) return;
      // E1 Pause may have no break. Its prefix is not a Control press.
      if (kb.Flags & RI_KEY_E1 || kb.VKey==VK_PAUSE) {
        if(kb.VKey==VK_PAUSE){
          if(!isBreak && onRawVKeyDown) onRawVKeyDown(VK_PAUSE,currentModifierMask());
          if(isBreak && onRawVKeyUp) onRawVKeyUp(VK_PAUSE,currentModifierMask());
        }
        return;
      }
      UINT normalizedVk = (!isE0 && (kb.MakeCode & 0xFFu) == 0x29u) ? VK_OEM_3 : kb.VKey;
      PhysicalKey key = mapRawInputKey(kb.MakeCode, kb.Flags, kb.VKey);

      // Unpainted shortcuts (including Print Screen) can repeat and can
      // be held on two keyboards. Keep only currently depressed sources.
      // The input language or Num Lock can change before break. Pair
      // the break with the key that actually went down on this device.
      UINT scan=(kb.MakeCode?UINT(kb.MakeCode):0x20000u|normalizedVk)|(isE0?0x10000u:0u);
      if(!kb.MakeCode&&(key==PhysicalKey::LeftControl||key==PhysicalKey::RightControl||
                        key==PhysicalKey::LeftShift||key==PhysicalKey::RightShift||
                        key==PhysicalKey::LeftOption||key==PhysicalKey::RightOption))
        scan=0x40000u|UINT(key); // remote generic and sided modifiers
      auto match=std::find_if(sources_.begin(),sources_.end(),[&](const Source& src){
        return src.device==raw->header.hDevice&&src.scan==scan;
      });
      if(match==sources_.end()&&key==PhysicalKey::None&&!normalizedVk)return;
      if(isBreak){
        if(match!=sources_.end()){
          key=match->key;
          normalizedVk=match->vk;
          sources_.erase(match);
        }
        if(key!=PhysicalKey::None&&hasSource(key))return;
      }else{
        if(match!=sources_.end())return; // system repeat
        sources_.push_back({raw->header.hDevice,scan,key,normalizedVk});
      }
      if(key==PhysicalKey::None){
        if(!isBreak&&onRawVKeyDown)onRawVKeyDown(normalizedVk,currentModifierMask());
        if(isBreak&&onRawVKeyUp)onRawVKeyUp(normalizedVk,currentModifierMask());
        return;
      }
      const bool wasDown = activeKeys.count(key) > 0;
      // Hide before animations and stats for this keystroke.
      if (!isBreak && !wasDown && onRawVKeyDown) {
        onRawVKeyDown(normalizedVk, currentModifierMask());
      }
      setKeyState(key, !isBreak, wasDown&&!isBreak);
      if (isBreak && onRawVKeyUp) {
        onRawVKeyUp(normalizedVk, currentModifierMask());
      }
    } else if (raw->header.dwType == RIM_TYPEMOUSE) {
      const RAWMOUSE& m = raw->data.mouse;
      auto buttonEvent=[&](int button,bool down){
        auto& devices=buttonSources_[button];
        if(down)devices.insert(raw->header.hDevice);
        else devices.erase(raw->header.hDevice);
        updateMouseButton(button,!devices.empty());
      };
      double now = nowSeconds();
      if ((m.usFlags & MOUSE_MOVE_ABSOLUTE) == 0 && (m.lLastX != 0 || m.lLastY != 0)) {
        if(!suppressed_){
          rawDeltaAccumX += (float)m.lLastX;
          rawDeltaAccumY += (float)m.lLastY;
        }
        lastMouseMoveTime = now;
      }
      if (m.usButtonFlags & (RI_MOUSE_LEFT_BUTTON_DOWN | RI_MOUSE_LEFT_BUTTON_UP |
                             RI_MOUSE_RIGHT_BUTTON_DOWN | RI_MOUSE_RIGHT_BUTTON_UP)) {
        // Keep the original mapping through the last release of a drag.
        if(!leftMouseDown&&!rightMouseDown)swapDuringPress_=isMouseButtonsSwapped();
        bool swapped = swapDuringPress_;
        int primaryBtn = swapped ? 1 : 0;
        int secondaryBtn = swapped ? 0 : 1;
        if (m.usButtonFlags & RI_MOUSE_LEFT_BUTTON_DOWN)   buttonEvent(primaryBtn, true);
        if (m.usButtonFlags & RI_MOUSE_LEFT_BUTTON_UP)     buttonEvent(primaryBtn, false);
        if (m.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_DOWN)  buttonEvent(secondaryBtn, true);
        if (m.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_UP)    buttonEvent(secondaryBtn, false);
      }
      if (m.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_DOWN) buttonEvent(2, true);
      if (m.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_UP)   buttonEvent(2, false);
      if (m.usButtonFlags & RI_MOUSE_BUTTON_4_DOWN) buttonEvent(3,true);
      if (m.usButtonFlags & RI_MOUSE_BUTTON_4_UP) buttonEvent(3,false);
      if (m.usButtonFlags & RI_MOUSE_BUTTON_5_DOWN) buttonEvent(4,true);
      if (m.usButtonFlags & RI_MOUSE_BUTTON_5_UP) buttonEvent(4,false);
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
  struct Source { HANDLE device; UINT scan; PhysicalKey key; UINT vk; };
  std::vector<Source> sources_;
  bool suppressed_=false,hiddenButtons_[3]={};
  std::unordered_set<PhysicalKey> quarantined_;
  std::unordered_set<HANDLE> buttonSources_[5];
  bool hasSource(PhysicalKey key) const {
    return std::any_of(sources_.begin(),sources_.end(),[&](const Source& src){return src.key==key;});
  }
  mutable std::deque<double> recentKeyTimes_;
  bool swapDuringPress_ = false;

  UINT currentModifierMask() const {
    UINT mods = 0;
    if (activeKeys.count(PhysicalKey::LeftControl) || activeKeys.count(PhysicalKey::RightControl) || (GetAsyncKeyState(VK_CONTROL) & 0x8000)) mods |= MOD_CONTROL;
    if (activeKeys.count(PhysicalKey::LeftOption) || activeKeys.count(PhysicalKey::RightOption) || (GetAsyncKeyState(VK_MENU) & 0x8000)) mods |= MOD_ALT;
    if (activeKeys.count(PhysicalKey::LeftShift) || activeKeys.count(PhysicalKey::RightShift) || (GetAsyncKeyState(VK_SHIFT) & 0x8000)) mods |= MOD_SHIFT;
    if (activeKeys.count(PhysicalKey::LeftCommand) || activeKeys.count(PhysicalKey::RightCommand) || (GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000)) mods |= MOD_WIN;
    return mods;
  }

  void setKeyState(PhysicalKey key, bool isDown, bool secondSource=false) {
    if (isDown) {
      if (!activeKeys.insert(key).second) {
        if(!secondSource)return;
        pressedOrder.erase(std::remove(pressedOrder.begin(),pressedOrder.end(),key),pressedOrder.end());
      }
      if(suppressed_)quarantined_.insert(key);
      pressedOrder.push_back(key);
      double now = nowSeconds();
      lastKeyActivityTime = now;
      ageKeys(now);
      recentKeyTimes_.push_back(now);
      if(totalKeystrokesToday<std::numeric_limits<int>::max())++totalKeystrokesToday;
      if (onKeyDown) onKeyDown(key);
    } else if (activeKeys.erase(key)) {
      quarantined_.erase(key);
      pressedOrder.erase(std::remove(pressedOrder.begin(), pressedOrder.end(), key), pressedOrder.end());
      if (onKeyUp) onKeyUp(key);
    }
  }

  void updateMouseButton(int button, bool isDown) {
    bool prev = false;
    if (button == 0) { prev = leftMouseDown; leftMouseDown = isDown; }
    else if (button == 1) { prev = rightMouseDown; rightMouseDown = isDown; }
    else {
      prev=otherMouseDown;
      isDown=!buttonSources_[2].empty()||!buttonSources_[3].empty()||!buttonSources_[4].empty();
      otherMouseDown=isDown;
    }
    if(!isDown||suppressed_)hiddenButtons_[std::min(button,2)]=isDown;

    if (prev != isDown) {
      double now = nowSeconds();
      lastMouseMoveTime = now;
      if (isDown) lastMouseClickTime = now;
      if (onMouseClick) onMouseClick(button, isDown);
    }
  }
};
