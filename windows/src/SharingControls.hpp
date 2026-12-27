#pragma once

#include <windows.h>
#include <uiautomationclient.h>
#include <wrl/client.h>

namespace shareprivacy {

// Keep native toolbar captions and UI Automation button names in sync.
// Never match the generic action that *starts* sharing.
inline constexpr const wchar_t* actions[] = {
  L"停止分享", L"结束共享", L"停止共享", L"暂停共享", L"继续共享", L"恢复共享",
  L"停止屏幕共享", L"结束屏幕共享", L"停止共享屏幕", L"结束共享屏幕",
  L"暂停屏幕共享", L"继续屏幕共享", L"恢复屏幕共享",
  L"停止共享窗口", L"结束共享窗口",
  L"Stop presenting", L"Stop Sharing", L"Stop Share", L"Stop Screen Sharing", L"Stop Sharing Screen",
  L"Pause Sharing", L"Pause Share", L"Pause Screen Sharing",
  L"Resume Sharing", L"Resume Share", L"Resume Screen Sharing"
};

// Owned by one background MTA thread. Destroy before CoUninitialize.
class Controls {
  template<class T> using Ptr = Microsoft::WRL::ComPtr<T>;
  Ptr<IUIAutomation2> client_;
  Ptr<IUIAutomationCondition> match_;
  ULONGLONG retryAt_ = 0;

  bool initialize() {
    // Bound each provider call. Never fall back to the older untimed interface.
    if (FAILED(CoCreateInstance(__uuidof(CUIAutomation8), nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(client_.GetAddressOf()))) || !client_ ||
        FAILED(client_->put_ConnectionTimeout(120)) ||
        FAILED(client_->put_TransactionTimeout(150))) return false;

    constexpr int count = sizeof(actions) / sizeof(actions[0]);
    Ptr<IUIAutomationCondition> names[count];
    IUIAutomationCondition* alternatives[count];
    for (int i = 0; i < count; ++i) {
      VARIANT value{};
      value.vt = VT_BSTR;
      value.bstrVal = SysAllocString(actions[i]);
      if (!value.bstrVal) return false;
      const HRESULT hr = client_->CreatePropertyConditionEx(
          UIA_NamePropertyId, value, PropertyConditionFlags_IgnoreCase, names[i].GetAddressOf());
      SysFreeString(value.bstrVal);
      if (FAILED(hr) || !names[i]) return false;
      alternatives[i] = names[i].Get();
    }

    VARIANT type{}, offscreen{};
    type.vt = VT_I4;
    type.lVal = UIA_ButtonControlTypeId;
    offscreen.vt = VT_BOOL;
    offscreen.boolVal = VARIANT_FALSE;
    Ptr<IUIAutomationCondition> button, visible, caption;
    if (FAILED(client_->CreatePropertyCondition(UIA_ControlTypePropertyId, type, button.GetAddressOf())) ||
        FAILED(client_->CreatePropertyCondition(UIA_IsOffscreenPropertyId, offscreen, visible.GetAddressOf())) ||
        FAILED(client_->CreateOrConditionFromNativeArray(alternatives, count, caption.GetAddressOf())) ||
        !button || !visible || !caption) return false;
    IUIAutomationCondition* required[] = {button.Get(), visible.Get(), caption.Get()};
    return SUCCEEDED(client_->CreateAndConditionFromNativeArray(required, 3, match_.GetAddressOf())) && match_;
  }

public:
  Controls() = default;
  Controls(const Controls&) = delete;
  Controls& operator=(const Controls&) = delete;

  // The caller has already restricted this HWND to a candidate meeting toolbar.
  bool hasStopButton(HWND bar) {
    DWORD pid = 0;
    if (!bar || bar == GetDesktopWindow() || bar == GetShellWindow() || !IsWindowVisible(bar) ||
        !GetWindowThreadProcessId(bar, &pid) || pid == GetCurrentProcessId()) return false;
    if (!match_) {
      const auto now = GetTickCount64();
      if (now < retryAt_) return false;
      retryAt_ = now + 30000;
      client_.Reset();
      if (!initialize()) { match_.Reset(); return false; }
    }
    Ptr<IUIAutomationElement> toolbar, found;
    return SUCCEEDED(client_->ElementFromHandle(bar, toolbar.GetAddressOf())) && toolbar &&
           SUCCEEDED(toolbar->FindFirst(TreeScope_Descendants, match_.Get(), found.GetAddressOf())) && found;
  }
};

} // namespace shareprivacy
