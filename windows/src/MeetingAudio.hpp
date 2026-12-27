#pragma once

#include <mmdeviceapi.h>
#include <endpointvolume.h>

#if __has_include(<audiopolicy.h>)
#include <audiopolicy.h>
#else
enum AudioSessionState { AudioSessionStateInactive, AudioSessionStateActive, AudioSessionStateExpired };
struct IAudioSessionEvents;
struct IAudioSessionEnumerator;

struct IAudioSessionControl : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetState(AudioSessionState*) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetDisplayName(LPWSTR*) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetDisplayName(LPCWSTR, LPCGUID) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetIconPath(LPWSTR*) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetIconPath(LPCWSTR, LPCGUID) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetGroupingParam(GUID*) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetGroupingParam(LPCGUID, LPCGUID) = 0;
  virtual HRESULT STDMETHODCALLTYPE RegisterAudioSessionNotification(IAudioSessionEvents*) = 0;
  virtual HRESULT STDMETHODCALLTYPE UnregisterAudioSessionNotification(IAudioSessionEvents*) = 0;
};

struct IAudioSessionControl2 : IAudioSessionControl {
  virtual HRESULT STDMETHODCALLTYPE GetSessionIdentifier(LPWSTR*) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetSessionInstanceIdentifier(LPWSTR*) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetProcessId(DWORD*) = 0;
  virtual HRESULT STDMETHODCALLTYPE IsSystemSoundsSession() = 0;
  virtual HRESULT STDMETHODCALLTYPE SetDuckingPreference(BOOL) = 0;
};

struct IAudioSessionEnumerator : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetCount(int*) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetSession(int, IAudioSessionControl**) = 0;
};

struct ISimpleAudioVolume : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE SetMasterVolume(float, LPCGUID) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetMasterVolume(float*) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetMute(BOOL, LPCGUID) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetMute(BOOL*) = 0;
};

struct IAudioSessionManager : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetAudioSessionControl(LPCGUID, DWORD, IAudioSessionControl**) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetSimpleAudioVolume(LPCGUID, DWORD, ISimpleAudioVolume**) = 0;
};

struct IAudioSessionManager2 : IAudioSessionManager {
  virtual HRESULT STDMETHODCALLTYPE GetSessionEnumerator(IAudioSessionEnumerator**) = 0;
};
#endif

#if defined(__MINGW32__) && !defined(__IAudioMeterInformation_INTERFACE_DEFINED__)
struct IAudioMeterInformation : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetPeakValue(float*) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetMeteringChannelCount(UINT*) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetChannelsPeakValues(UINT, float*) = 0;
  virtual HRESULT STDMETHODCALLTYPE QueryHardwareSupport(DWORD*) = 0;
};
#endif

namespace meeting_audio {

struct Sample {
  bool playing = false;
  bool sessionActive = false;
  bool accessDenied = false;
  bool unavailable = false;
};

namespace detail {
template<class T>
class ComPtr {
public:
  ComPtr() = default;
  ComPtr(const ComPtr&) = delete;
  ComPtr& operator=(const ComPtr&) = delete;
  ~ComPtr() { if (ptr_) ptr_->Release(); }

  T* operator->() const { return ptr_; }
  T& operator*() const { return *ptr_; }
  explicit operator bool() const { return ptr_ != nullptr; }
  T** out() { return &ptr_; }
  void** address() { return reinterpret_cast<void**>(&ptr_); }

private:
  T* ptr_ = nullptr;
};

inline constexpr GUID sessionManagerId = {0x77aa99a0, 0x1bd6, 0x484f, {0x8b, 0xc7, 0x2c, 0x65, 0x4c, 0x9a, 0x9b, 0x6f}};
inline constexpr GUID sessionControlId = {0xbfb7ff88, 0x7239, 0x4fc9, {0x8f, 0xa2, 0x07, 0xc9, 0x50, 0xbe, 0x9c, 0x6d}};
inline constexpr GUID sessionVolumeId  = {0x87ce5498, 0x68d6, 0x44e5, {0x92, 0x15, 0x6d, 0xa4, 0x7e, 0xf8, 0x83, 0xd8}};
inline constexpr GUID sessionMeterId   = {0xc02216f6, 0x8c67, 0x4b5b, {0x9d, 0x00, 0xd0, 0x08, 0xe7, 0x3e, 0x00, 0x64}};

#if __has_include(<audiopolicy.h>)
constexpr bool guidEquals(const GUID& a, const GUID& b) {
  for (int i = 0; i < 8; ++i) {
    if (a.Data4[i] != b.Data4[i]) return false;
  }
  return a.Data1 == b.Data1 && a.Data2 == b.Data2 && a.Data3 == b.Data3;
}
static_assert(guidEquals(sessionManagerId, __uuidof(IAudioSessionManager2)), "IID_IAudioSessionManager2 mismatch");
static_assert(guidEquals(sessionControlId, __uuidof(IAudioSessionControl2)), "IID_IAudioSessionControl2 mismatch");
static_assert(guidEquals(sessionVolumeId, __uuidof(ISimpleAudioVolume)), "IID_ISimpleAudioVolume mismatch");
#endif

template<class Volume>
bool isMuted(Volume& volume, HRESULT (STDMETHODCALLTYPE Volume::*getLevel)(float*)) {
  BOOL mute = FALSE;
  float level = 1.0f;
  return (SUCCEEDED(volume.GetMute(&mute)) && mute) ||
     (SUCCEEDED((volume.*getLevel)(&level)) && level <= 0.0001f);
}

struct EndpointMeterState {
  bool queried = false;
  bool supported = false;
  float peak = 0.0f;
};

inline void queryEndpointMeter(IMMDevice& device, EndpointMeterState& state) {
  if (state.queried) return;
  state.queried = true;
  ComPtr<IAudioMeterInformation> epMeter;
  if (SUCCEEDED(device.Activate(sessionMeterId, CLSCTX_ALL, nullptr, epMeter.address())) && epMeter) {
    UINT channels = 0;
    float peak = 0.0f;
    if (SUCCEEDED(epMeter->GetMeteringChannelCount(&channels)) && channels > 0 &&
      SUCCEEDED(epMeter->GetPeakValue(&peak))) {
      state.supported = true;
      state.peak = peak;
    }
  }
}

enum class SessionStatus { Ignored, ActiveSilent, ActiveAudible };

inline SessionStatus inspectSession(IAudioSessionControl& session, IMMDevice& device,
                  EndpointMeterState& epMeter, DWORD ownPid,
                  bool& denied) {
  AudioSessionState state = AudioSessionStateInactive;
  const HRESULT stateResult = session.GetState(&state);
  denied |= (stateResult == E_ACCESSDENIED);
  if (FAILED(stateResult) || state != AudioSessionStateActive) {
    return SessionStatus::Ignored;
  }

  ComPtr<IAudioSessionControl2> control;
  HRESULT hr = session.QueryInterface(sessionControlId, control.address());
  denied |= (hr == E_ACCESSDENIED);
  if (FAILED(hr) || !control || control->IsSystemSoundsSession() == S_OK) {
    return SessionStatus::Ignored;
  }

  DWORD pid = 0;
  hr = control->GetProcessId(&pid);
  if (pid != 0 && pid == ownPid) {
    return SessionStatus::Ignored;
  }
  // Some managed sessions deny PID lookup but still report a playback level.
  if (FAILED(hr) && hr != E_ACCESSDENIED) return SessionStatus::Ignored;

  ComPtr<ISimpleAudioVolume> volume;
  if (SUCCEEDED(session.QueryInterface(sessionVolumeId, volume.address())) && volume &&
    isMuted(*volume, &ISimpleAudioVolume::GetMasterVolume)) {
    return SessionStatus::Ignored;
  }

  ComPtr<IAudioMeterInformation> meter;
  hr = session.QueryInterface(sessionMeterId, meter.address());
  denied |= (hr == E_ACCESSDENIED);
  if (SUCCEEDED(hr) && meter) {
    UINT channels = 0;
    float peak = 0.0f;
    hr = meter->GetMeteringChannelCount(&channels);
    if (SUCCEEDED(hr) && channels > 0) {
      hr = meter->GetPeakValue(&peak);
      // A working per-session meter knows which application is silent.
      // The endpoint also mixes system sounds and unrelated sessions.
      if (SUCCEEDED(hr) && peak >= 0 && peak <= 1)
        return peak > 0.0001f ? SessionStatus::ActiveAudible : SessionStatus::ActiveSilent;
    }
    denied |= (hr == E_ACCESSDENIED);
  }

  queryEndpointMeter(device, epMeter);
  if (epMeter.supported && epMeter.peak > 0.0001f) {
    return SessionStatus::ActiveAudible;
  }

  return SessionStatus::ActiveSilent;
}

inline bool inspectDevice(IMMDevice& device, DWORD ownPid,
             bool& anySessionActive, bool& denied) {
  ComPtr<IAudioEndpointVolume> volume;
  if (SUCCEEDED(device.Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                 volume.address())) && volume &&
    isMuted(*volume, &IAudioEndpointVolume::GetMasterVolumeLevelScalar)) {
    return false;
  }

  ComPtr<IAudioSessionManager2> manager;
  HRESULT hr = device.Activate(sessionManagerId, CLSCTX_ALL, nullptr, manager.address());
  denied |= (hr == E_ACCESSDENIED);
  if (FAILED(hr) || !manager) return false;

  ComPtr<IAudioSessionEnumerator> sessions;
  hr = manager->GetSessionEnumerator(sessions.out());
  denied |= (hr == E_ACCESSDENIED);
  if (FAILED(hr) || !sessions) return false;

  int count = 0;
  hr = sessions->GetCount(&count);
  denied |= (hr == E_ACCESSDENIED);
  if (FAILED(hr)) return false;

  EndpointMeterState epMeter;
  for (int index = 0; index < count; ++index) {
    ComPtr<IAudioSessionControl> session;
    hr = sessions->GetSession(index, session.out());
    denied |= (hr == E_ACCESSDENIED);
    if (FAILED(hr) || !session) continue;

    const SessionStatus status = inspectSession(*session, device, epMeter, ownPid, denied);
    if (status == SessionStatus::ActiveAudible) {
      anySessionActive = true;
      return true;
    }
    if (status == SessionStatus::ActiveSilent) {
      anySessionActive = true;
    }
  }
  return false;
}
} // namespace detail

inline Sample sampleExternalPlayback() {
  using namespace detail;
  ComPtr<IMMDeviceEnumerator> enumerator;
  HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                 __uuidof(IMMDeviceEnumerator), enumerator.address());
  if (FAILED(hr) || !enumerator) return {false, false, hr == E_ACCESSDENIED, true};

  ComPtr<IMMDeviceCollection> devices;
  hr = enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, devices.out());
  if (FAILED(hr) || !devices) return {false, false, hr == E_ACCESSDENIED, true};

  UINT deviceCount = 0;
  hr = devices->GetCount(&deviceCount);
  if (FAILED(hr)) return {false, false, hr == E_ACCESSDENIED, true};

  const DWORD ownPid = GetCurrentProcessId();
  bool denied = false;
  bool anySessionActive = false;
  for (UINT deviceIndex = 0; deviceIndex < deviceCount; ++deviceIndex) {
    ComPtr<IMMDevice> device;
    hr = devices->Item(deviceIndex, device.out());
    denied |= (hr == E_ACCESSDENIED);
    if (FAILED(hr) || !device) continue;
    if (inspectDevice(*device, ownPid, anySessionActive, denied)) {
      return {true, true, false};
    }
  }
  return {false, anySessionActive, denied};
}
} // namespace meeting_audio
