#pragma once

#include "../../shared/KeySound.hpp"

#include <windows.h>
#include <mmsystem.h>

#include <atomic>
#include <vector>

class KeySoundPlayer {
public:
  ~KeySoundPlayer() { shutdown(); }

  void configure(int profile, int volume) {
    SrwGuard lock(cfgMutex_);
    bank_.setProfile(keysound::profileFromInt(profile));
    gain_ = keysound::volumeGain(volume);
    if (bank_.profile() == keysound::Profile::Off || gain_ <= 0.0f) mixer_.clearVoices();
  }

  void setMeetingMuted(bool muted) {
    if (meetingMuted_.exchange(muted) == muted) return;
    if (muted) {
      pause();
      WakeAllConditionVariable(&wake_);
      return;
    }
    float target = 0.0f, gain = 0.0f;
    {
      SrwGuard lock(cfgMutex_);
      target = (purrMode_ == keysound::PurrMode::Off) ? 0.0f : lastPurrTarget_;
      gain = (purrMode_ == keysound::PurrMode::Off) ? 0.0f : purrGain_;
    }
    mixer_.setPurr(target, gain);
    if (target > 1e-4f && gain > 1e-5f) wakeAudio();
    else WakeAllConditionVariable(&wake_);
  }

  bool isHoldingDevice() const {
    return holdingDevice_.load(std::memory_order_relaxed);
  }

  void pause() {
    {
      SrwGuard lock(cfgMutex_);
      lastPurrTarget_ = 0;
      mixer_.silence();
    }
    SrwGuard lock(threadMutex_);
    hasPreviewRelease_ = false;
  }

  void configurePurr(int mode, int volume) {
    float target, gain;
    {
      SrwGuard lock(cfgMutex_);
      purrMode_ = keysound::purrModeFromInt(mode);
      purrGain_ = keysound::volumeGain(volume);
      if (purrMode_ == keysound::PurrMode::Off) lastPurrTarget_ = 0.0f;
      target = (purrMode_ == keysound::PurrMode::Off) ? 0.0f : lastPurrTarget_;
      gain = (purrMode_ == keysound::PurrMode::Off) ? 0.0f : purrGain_;
    }
    if (meetingMuted_) return;
    mixer_.setPurr(target, gain);
    if (target > 1e-4f && gain > 1e-5f) wakeAudio();
  }

  void updatePurrMood(float petIntensity, float sleepiness, float lieIntensity,
            float angerIntensity, float dizzyIntensity, float scruffDizzyIntensity) {
    float target, gain;
    {
      SrwGuard lock(cfgMutex_);
      target = keysound::purrTargetLevel(purrMode_, petIntensity, sleepiness, lieIntensity,
                       angerIntensity, dizzyIntensity, scruffDizzyIntensity);
      lastPurrTarget_ = target;
      gain = purrGain_;
    }
    if (meetingMuted_) return;
    mixer_.setPurr(target, gain);
    if (target > 1e-4f && gain > 1e-5f) wakeAudio();
  }

  void previewPurr() {
    if (meetingMuted_) return;
    float gain;
    {
      SrwGuard lock(cfgMutex_);
      if (purrMode_ == keysound::PurrMode::Off) return;
      gain = purrGain_;
    }
    if (gain <= 1e-5f) return;
    mixer_.triggerPurrPreview(gain);
    wakeAudio();
  }

  void keyDown(bool wide) { play(true, wide); }
  void keyUp(bool wide) { play(false, wide); }

  void preview() {
    if (meetingMuted_) return;
    play(true, false);
    {
      SrwGuard lock(threadMutex_);
      hasPreviewRelease_ = true;
      previewReleaseAtMs_ = GetTickCount64() + 90;
    }
    wakeAudio();
  }

  void shutdown() {
    HANDLE h = nullptr;
    {
      SrwGuard lock(threadMutex_);
      stop_ = true;
      hasPreviewRelease_ = false;
      h = thread_;
      thread_ = nullptr;
    }
    WakeAllConditionVariable(&wake_);
    if (h) {
      WaitForSingleObject(h, INFINITE);
      CloseHandle(h);
    }
  }

private:
  struct SrwGuard {
    SRWLOCK& m;
    explicit SrwGuard(SRWLOCK& mu) : m(mu) { AcquireSRWLockExclusive(&m); }
    ~SrwGuard() { ReleaseSRWLockExclusive(&m); }
  };

  static constexpr int kChunk = 480;    // 10 ms at 48 kHz
  static constexpr int kBuffers = 3;

  static DWORD WINAPI threadEntry(LPVOID param) {
    static_cast<KeySoundPlayer*>(param)->run();
    return 0;
  }

  void wakeAudio() {
    {
      SrwGuard lock(threadMutex_);
      if (stop_) return;
      if (!thread_) thread_ = CreateThread(nullptr, 0, threadEntry, this, 0, nullptr);
    }
    WakeAllConditionVariable(&wake_);
  }

  void triggerPendingPreviewReleaseIfDue() {
    bool due = false;
    {
      SrwGuard lock(threadMutex_);
      if (hasPreviewRelease_ && GetTickCount64() >= previewReleaseAtMs_) {
        hasPreviewRelease_ = false;
        due = true;
      }
    }
    if (due) play(false, false);
  }

  void play(bool down, bool wide) {
    if (meetingMuted_) return;
    keysound::ClipPtr clip;
    float gain;
    {
      SrwGuard lock(cfgMutex_);
      if (bank_.profile() == keysound::Profile::Off) return;
      clip = bank_.pick(down, wide);
      gain = gain_;
    }
    if (!clip || gain <= 0.0f) return;
    mixer_.trigger(std::move(clip), gain);
    wakeAudio();
  }

  void sleepWaitMs(DWORD ms) {
    const ULONGLONG deadline = GetTickCount64() + ms;
    while (!stop_) {
      const ULONGLONG now = GetTickCount64();
      if (now >= deadline) break;
      SleepConditionVariableSRW(&wake_, &threadMutex_, static_cast<DWORD>(deadline - now), 0);
    }
  }

  void run() {
    HANDLE done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    std::vector<int16_t> pcm(static_cast<size_t>(kChunk) * kBuffers);
    WAVEHDR hdr[kBuffers] = {};
    for (;;) {
      {
        SrwGuard lock(threadMutex_);
        while (!(stop_ || (!meetingMuted_ && (!mixer_.idle() || hasPreviewRelease_)))) {
          SleepConditionVariableSRW(&wake_, &threadMutex_, INFINITE, 0);
        }
        if (stop_) break;
      }
      triggerPendingPreviewReleaseIfDue();
      WAVEFORMATEX fmt = {};
      fmt.wFormatTag = WAVE_FORMAT_PCM;
      fmt.nChannels = 1;
      fmt.nSamplesPerSec = keysound::kSampleRate;
      fmt.wBitsPerSample = 16;
      fmt.nBlockAlign = 2;
      fmt.nAvgBytesPerSec = keysound::kSampleRate * 2;
      HWAVEOUT wo = nullptr;
      holdingDevice_.store(true, std::memory_order_relaxed);
      if (!done || waveOutOpen(&wo, WAVE_MAPPER, &fmt, reinterpret_cast<DWORD_PTR>(done), 0,
                  CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        holdingDevice_.store(false, std::memory_order_relaxed);
        mixer_.clearVoices();
        SrwGuard lock(threadMutex_);
        hasPreviewRelease_ = false;
        sleepWaitMs(1500);
        if (stop_) break;
        continue;
      }
      bool prepOk = true;
      int preparedCount = 0;
      for (int i = 0; i < kBuffers; ++i) {
        hdr[i] = {};
        hdr[i].lpData = reinterpret_cast<LPSTR>(pcm.data() + static_cast<size_t>(i) * kChunk);
        hdr[i].dwBufferLength = kChunk * sizeof(int16_t);
        if (waveOutPrepareHeader(wo, &hdr[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
          prepOk = false;
          break;
        }
        ++preparedCount;
        hdr[i].dwFlags |= WHDR_DONE;  // all free to fill
      }
      int silentChunks = 0;
      bool stopping = false;
      bool writeFailed = !prepOk;
      while (!writeFailed && silentChunks < 150 && !stopping && !meetingMuted_) {
        triggerPendingPreviewReleaseIfDue();
        bool wrote = false;
        for (int i = 0; i < kBuffers; ++i) {
          if (!(hdr[i].dwFlags & WHDR_DONE)) continue;
          silentChunks = mixer_.idle() ? silentChunks + 1 : 0;
          mixer_.renderS16(pcm.data() + static_cast<size_t>(i) * kChunk, kChunk);
          hdr[i].dwFlags &= ~WHDR_DONE;
          if (waveOutWrite(wo, &hdr[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
            writeFailed = true;
            break;
          }
          wrote = true;
        }
        if (!writeFailed && !wrote) WaitForSingleObject(done, 50);
        SrwGuard lock(threadMutex_);
        stopping = stop_;
      }
      waveOutReset(wo);
      for (int i = 0; i < preparedCount; ++i) waveOutUnprepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
      waveOutClose(wo);
      holdingDevice_.store(false, std::memory_order_relaxed);
      if (writeFailed) {
        mixer_.clearVoices();
        SrwGuard lock(threadMutex_);
        hasPreviewRelease_ = false;
        sleepWaitMs(500);
        if (stop_) break;
      }
    }
    if (done) CloseHandle(done);
  }

  SRWLOCK cfgMutex_ = SRWLOCK_INIT;
  keysound::KeySoundBank bank_;
  float gain_ = 0.0f;
  keysound::PurrMode purrMode_ = keysound::PurrMode::Off;
  float purrGain_ = keysound::volumeGain(55);
  float lastPurrTarget_ = 0.0f;
  keysound::KeySoundMixer mixer_;

  SRWLOCK threadMutex_ = SRWLOCK_INIT;
  CONDITION_VARIABLE wake_ = CONDITION_VARIABLE_INIT;
  HANDLE thread_ = nullptr;
  bool stop_ = false;
  std::atomic<bool> meetingMuted_{false};
  std::atomic<bool> holdingDevice_{false};
  bool hasPreviewRelease_ = false;
  ULONGLONG previewReleaseAtMs_ = 0;
};
