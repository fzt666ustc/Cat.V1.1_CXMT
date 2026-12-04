#pragma once

#include <mmdeviceapi.h>
#include <endpointvolume.h>

#if __has_include(<audiopolicy.h>)
#include <audiopolicy.h>
#else
// The lightweight MinGW SDK used for cross-building lacks the audio-session
// declarations. These are the Windows Core Audio COM interfaces used below.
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
    bool accessDenied = false;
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

inline constexpr GUID sessionManagerId = {0xf4b1a599, 0x7266, 0x4319, {0xa8, 0xca, 0xe7, 0x0a, 0xcb, 0x11, 0xe8, 0xcd}};
inline constexpr GUID sessionControlId = {0xbfb7ff88, 0x7239, 0x4fc9, {0x8f, 0xa2, 0x07, 0xc9, 0x50, 0xbe, 0x9c, 0x6d}};
inline constexpr GUID sessionVolumeId = {0x87ce5498, 0x68d6, 0x44e5, {0x92, 0x15, 0x6d, 0xa4, 0x7e, 0xf8, 0x83, 0xd8}};
inline constexpr GUID sessionMeterId = {0xc02216f6, 0x8c67, 0x4b5b, {0x9d, 0x00, 0xd0, 0x08, 0xe7, 0x3e, 0x00, 0x64}};

template<class Volume>
bool isMuted(Volume& volume, HRESULT (STDMETHODCALLTYPE Volume::*getLevel)(float*)) {
    BOOL mute = FALSE;
    float level = 1;
    return (SUCCEEDED(volume.GetMute(&mute)) && mute) ||
           (SUCCEEDED((volume.*getLevel)(&level)) && level <= 0.001f);
}

inline bool isExternalPlayback(IAudioSessionControl& session, DWORD ownPid, bool& denied) {
    AudioSessionState state = AudioSessionStateInactive;
    if (FAILED(session.GetState(&state)) || state != AudioSessionStateActive) return false;

    ComPtr<IAudioSessionControl2> control;
    HRESULT hr = session.QueryInterface(sessionControlId, control.address());
    denied |= hr == E_ACCESSDENIED;
    if (FAILED(hr) || !control || control->IsSystemSoundsSession() == S_OK) return false;

    DWORD pid = 0;
    // S_OK proves this is a single-process session. Multi-process sessions cannot
    // tell us whether Cat contributed to the signal, so leave them out.
    hr = control->GetProcessId(&pid);
    denied |= hr == E_ACCESSDENIED;
    if (hr != S_OK || pid == 0 || pid == ownPid) return false;

    ComPtr<ISimpleAudioVolume> volume;
    if (SUCCEEDED(session.QueryInterface(sessionVolumeId, volume.address())) && volume &&
        isMuted(*volume, &ISimpleAudioVolume::GetMasterVolume)) return false;

    ComPtr<IAudioMeterInformation> meter;
    hr = session.QueryInterface(sessionMeterId, meter.address());
    denied |= hr == E_ACCESSDENIED;
    if (FAILED(hr) || !meter) return false;

    float peak = 0;
    hr = meter->GetPeakValue(&peak);
    denied |= hr == E_ACCESSDENIED;
    return SUCCEEDED(hr) && peak > 0.0001f;
}
} // namespace detail

/// Inspect existing render sessions only. Do not open a capture stream or use
/// a combined endpoint peak, which could include Cat's own keys or purring.
inline Sample sampleExternalPlayback() {
    using namespace detail;
    ComPtr<IMMDeviceEnumerator> enumerator;
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                  __uuidof(IMMDeviceEnumerator), enumerator.address());
    if (FAILED(hr) || !enumerator) return {false, hr == E_ACCESSDENIED};

    ComPtr<IMMDeviceCollection> devices;
    hr = enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, devices.out());
    if (FAILED(hr) || !devices) return {false, hr == E_ACCESSDENIED};

    UINT deviceCount = 0;
    hr = devices->GetCount(&deviceCount);
    if (FAILED(hr)) return {false, hr == E_ACCESSDENIED};

    const DWORD ownPid = GetCurrentProcessId();
    bool denied = false;
    for (UINT deviceIndex = 0; deviceIndex < deviceCount; ++deviceIndex) {
        ComPtr<IMMDevice> device;
        if (FAILED(devices->Item(deviceIndex, device.out())) || !device) continue;

        ComPtr<IAudioEndpointVolume> volume;
        if (SUCCEEDED(device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_INPROC_SERVER, nullptr,
                                       volume.address())) && volume &&
            isMuted(*volume, &IAudioEndpointVolume::GetMasterVolumeLevelScalar)) continue;

        ComPtr<IAudioSessionManager2> manager;
        hr = device->Activate(sessionManagerId, CLSCTX_INPROC_SERVER, nullptr, manager.address());
        denied |= hr == E_ACCESSDENIED;
        if (FAILED(hr) || !manager) continue;

        ComPtr<IAudioSessionEnumerator> sessions;
        hr = manager->GetSessionEnumerator(sessions.out());
        denied |= hr == E_ACCESSDENIED;
        if (FAILED(hr) || !sessions) continue;

        int count = 0;
        hr = sessions->GetCount(&count);
        denied |= hr == E_ACCESSDENIED;
        if (FAILED(hr)) continue;
        for (int index = 0; index < count; ++index) {
            ComPtr<IAudioSessionControl> session;
            hr = sessions->GetSession(index, session.out());
            denied |= hr == E_ACCESSDENIED;
            if (SUCCEEDED(hr) && session && isExternalPlayback(*session, ownPid, denied)) {
                return {true, false};
            }
        }
    }
    return {false, denied};
}
} // namespace meeting_audio
