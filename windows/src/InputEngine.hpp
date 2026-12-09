#pragma once
#define NOMINMAX
#include <windows.h>
#include <unordered_set>
#include <vector>
#include <deque>
#include <functional>
#include <algorithm>
#include <chrono>
#include <string>
#include <cwctype>
#include "KeyMap.hpp"

/// High-precision monotonic clock in seconds.
inline double nowSeconds() {
    static const auto start = std::chrono::steady_clock::now();
    auto cur = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(cur - start).count();
}

/// Hardware-level full-state keyboard & mouse engine via Windows Raw Input API (RIDEV_INPUTSINK).
/// Captures true N-key rollover make/break scancodes across typing (any IME) and games!
class InputEngine {
public:
    std::unordered_set<PhysicalKey> activeKeys;
    std::vector<PhysicalKey> pressedOrder;

    bool leftMouseDown = false;
    bool rightMouseDown = false;
    bool otherMouseDown = false;
    double lastMouseMoveTime = 0.0;
    double lastMouseClickTime = 0.0;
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
    /// Passive raw virtual-key + modifier mask observer (for screenshot shortcut detection without swallowing keys).
    std::function<void(UINT, UINT)> onRawVKeyDown;

    bool registerRawInput(HWND hwnd) {
        RAWINPUTDEVICE rid[2] = {};
        // Keyboard (Generic Desktop 0x01, Usage 0x06)
        rid[0].usUsagePage = 0x01;
        rid[0].usUsage = 0x06;
        rid[0].dwFlags = RIDEV_INPUTSINK;
        rid[0].hwndTarget = hwnd;
        // Mouse (Generic Desktop 0x01, Usage 0x02)
        rid[1].usUsagePage = 0x01;
        rid[1].usUsage = 0x02;
        rid[1].dwFlags = RIDEV_INPUTSINK;
        rid[1].hwndTarget = hwnd;
        isRawInputRegistered = RegisterRawInputDevices(rid, ARRAYSIZE(rid), sizeof(RAWINPUTDEVICE)) != FALSE;
        GetCursorPos(&lastCursorPos);
        return isRawInputRegistered;
    }

    /// Drops every held key / mouse button and re-syncs the cursor. Called after Win+L unlock,
    /// sleep/resume and display changes: the key-up events for Win+L (and anything held while the
    /// secure desktop was up) never reach us, so stale state would otherwise pin the cat's paws.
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
        // Gaming mice can post 1000–8000 WM_INPUT/s: avoid a heap allocation per message.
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
            // Ignore synthetic overrun / pause prefix
            if (kb.MakeCode == 0 && kb.VKey == 0xFF) return;
            const bool isBreak = (kb.Flags & RI_KEY_BREAK) != 0;
            PhysicalKey key = mapRawInputKey(kb.MakeCode, kb.Flags, kb.VKey);
            if (key == PhysicalKey::None) {
                if (kb.VKey == VK_SNAPSHOT) {
                    if (!isBreak && !prtScnDown_) {
                        prtScnDown_ = true;
                        if (onRawVKeyDown) onRawVKeyDown(VK_SNAPSHOT, currentModifierMask());
                    } else if (isBreak) {
                        prtScnDown_ = false;
                    }
                } else if (!isBreak && kb.VKey != 0 && kb.VKey < 255 && onRawVKeyDown) {
                    onRawVKeyDown(kb.VKey, currentModifierMask());
                }
                return;
            }

            const bool wasDown = activeKeys.count(key) > 0;
            setKeyState(key, !isBreak);
            if (!isBreak && !wasDown && onRawVKeyDown) {
                onRawVKeyDown(kb.VKey, currentModifierMask());
            }
        } else if (raw->header.dwType == RIM_TYPEMOUSE) {
            const RAWMOUSE& m = raw->data.mouse;
            double now = nowSeconds();
            if ((m.usFlags & MOUSE_MOVE_ABSOLUTE) == 0 && (m.lLastX != 0 || m.lLastY != 0)) {
                rawDeltaAccumX += (float)m.lLastX;
                rawDeltaAccumY += (float)m.lLastY;
                lastMouseMoveTime = now;
            }
            bool swapped = isMouseButtonsSwapped();
            int primaryBtn = swapped ? 1 : 0;
            int secondaryBtn = swapped ? 0 : 1;
            if (m.usButtonFlags & RI_MOUSE_LEFT_BUTTON_DOWN)   updateMouseButton(primaryBtn, true);
            if (m.usButtonFlags & RI_MOUSE_LEFT_BUTTON_UP)     updateMouseButton(primaryBtn, false);
            if (m.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_DOWN)  updateMouseButton(secondaryBtn, true);
            if (m.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_UP)    updateMouseButton(secondaryBtn, false);
            if (m.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_DOWN) updateMouseButton(2, true);
            if (m.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_UP)   updateMouseButton(2, false);
            if (m.usButtonFlags & RI_MOUSE_WHEEL)              lastMouseMoveTime = now;
        }
    }

    /// Called at 60Hz from main loop to compute smooth cursor velocity (works in desktop & locked-cursor games!).
    void pollMouse(float dt) {
        POINT cur = lastCursorPos;
        GetCursorPos(&cur);
        float dx = (float)(cur.x - lastCursorPos.x);
        float dy = (float)(cur.y - lastCursorPos.y);
        lastCursorPos = cur;

        // If cursor is locked by a game (dx==0, dy==0), fall back to raw mouse hardware deltas!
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

        const double now = nowSeconds();
        while (!recentKeyTimes_.empty() && now - recentKeyTimes_.front() > 10.0) {
            recentKeyTimes_.pop_front();
        }
    }

    int currentKPM() const {
        return (int)recentKeyTimes_.size() * 6;
    }

private:
    std::deque<double> recentKeyTimes_;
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
