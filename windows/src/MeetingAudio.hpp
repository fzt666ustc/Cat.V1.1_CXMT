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

#ifndef AUDCLNT_S_NO_SINGLE_PROCESS
#define AUDCLNT_S_NO_SINGLE_PROCESS ((HRESULT)0x0889000dL)
#endif

namespace meeting_audio {

struct Sample {
    bool playing = false;
    bool sessionActive = false;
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

// Official Windows Core Audio interface IIDs:
//   IID_IAudioSessionManager2 = {77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F}
//   IID_IAudioSessionControl2 = {BFB7FF88-7239-4FC9-8FA2-07C950BE9C6D}
//   IID_ISimpleAudioVolume    = {87CE5498-68D6-44E5-9215-6DA47EF883D8}
//   IID_IAudioMeterInformation= {C02216F6-8C67-4B5B-9D00-D008E73E0064}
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
                                    bool catHoldingAudio, bool& denied) {
    AudioSessionState state = AudioSessionStateInactive;
    if (FAILED(session.GetState(&state)) || state != AudioSessionStateActive) {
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
    if (hr == E_ACCESSDENIED) {
        // Elevated/protected external process: cannot be Cat's own process.
    } else if (FAILED(hr)) {
        return SessionStatus::Ignored;
    } else if (pid == 0 && hr != AUDCLNT_S_NO_SINGLE_PROCESS) {
        // Broker / AppContainer session with unknown PID: only safe to attribute externally
        // while Cat itself does not have waveOut open.
        if (catHoldingAudio) return SessionStatus::Ignored;
    }

    ComPtr<ISimpleAudioVolume> volume;
    if (SUCCEEDED(session.QueryInterface(sessionVolumeId, volume.address())) && volume &&
        isMuted(*volume, &ISimpleAudioVolume::GetMasterVolume)) {
        return SessionStatus::Ignored;
    }

    // Tier 1: Per-session software peak meter
    ComPtr<IAudioMeterInformation> meter;
    hr = session.QueryInterface(sessionMeterId, meter.address());
    denied |= (hr == E_ACCESSDENIED);
    if (SUCCEEDED(hr) && meter) {
        UINT channels = 0;
        float peak = 0.0f;
        if (SUCCEEDED(meter->GetMeteringChannelCount(&channels)) && channels > 0 &&
            SUCCEEDED(meter->GetPeakValue(&peak)) && peak > 0.0001f) {
            return SessionStatus::ActiveAudible;
        }
    }

    // Tier 2: Endpoint peak meter fallback (covers hardware-offloaded streams, DirectSound,
    // UWP/AppContainer, and multi-process sessions when Cat itself isn't outputting audio)
    queryEndpointMeter(device, epMeter);
    if (!catHoldingAudio && epMeter.supported && epMeter.peak > 0.0001f) {
        return SessionStatus::ActiveAudible;
    }

    // A started stream without a usable peak can extend an existing meeting's
    // silence grace period. Starting a meeting requires measured playback.
    return SessionStatus::ActiveSilent;
}

inline bool inspectDevice(IMMDevice& device, DWORD ownPid, bool catHoldingAudio,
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

        const SessionStatus status = inspectSession(*session, device, epMeter, ownPid, catHoldingAudio, denied);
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

/// Inspect existing render sessions across all active output devices (speakers, USB/3.5mm/Bluetooth headsets).
/// Excludes Cat's own PID and Windows system sounds.
inline Sample sampleExternalPlayback(bool catHoldingAudio = false) {
    using namespace detail;
    ComPtr<IMMDeviceEnumerator> enumerator;
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                  __uuidof(IMMDeviceEnumerator), enumerator.address());
    if (FAILED(hr) || !enumerator) return {false, false, hr == E_ACCESSDENIED};

    ComPtr<IMMDeviceCollection> devices;
    hr = enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, devices.out());
    if (FAILED(hr) || !devices) return {false, false, hr == E_ACCESSDENIED};

    UINT deviceCount = 0;
    hr = devices->GetCount(&deviceCount);
    if (FAILED(hr)) return {false, false, hr == E_ACCESSDENIED};

    const DWORD ownPid = GetCurrentProcessId();
    bool denied = false;
    bool anySessionActive = false;
    for (UINT deviceIndex = 0; deviceIndex < deviceCount; ++deviceIndex) {
        ComPtr<IMMDevice> device;
        if (FAILED(devices->Item(deviceIndex, device.out())) || !device) continue;
        if (inspectDevice(*device, ownPid, catHoldingAudio, anySessionActive, denied)) {
            return {true, true, false};
        }
    }
    return {false, anySessionActive, denied};
}
} // namespace meeting_audio
