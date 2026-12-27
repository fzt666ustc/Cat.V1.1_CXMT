#pragma once
#include <algorithm>
#include <cmath>

class MeetingAudioTimeline {
public:
  void update(double now, bool externalOutput) {
    update(now, externalOutput, externalOutput);
  }

  void update(double now, bool audibleOutput, bool sessionActive) {
    // Never turn the time spent sleeping or waiting on a device into
    // evidence of uninterrupted speech. Normal samples are 250 ms apart.
    if (!std::isfinite(now) || now < 0) { *this = {}; return; }
    if (lastSampleAt_ >= 0) {
      const double gap = now - lastSampleAt_;
      if (gap < 0 || gap >= sessionEndDelay) *this = {};
      else if (gap > activationDelay) {
        outputSince_ = -1;
        activeDuration_ = 0;
        if (meetingActive() && silenceSince_ < 0) silenceSince_ = lastSampleAt_;
        lastOutputAt_ = -1;
      }
    }
    if (audibleOutput) sessionActive = true;

    const double curEndDelay = (meetingActive() && sessionActive) ? sessionEndDelay : endDelay;
    if (silenceSince_ >= 0 && now - silenceSince_ >= curEndDelay) {
      *this = {};
    }
    if (audibleOutput) {
      const bool prevWasOutput = (lastSampleAt_ >= 0 && lastOutputAt_ == lastSampleAt_);
      const double step = lastSampleAt_ < 0 ? 0.0
        : prevWasOutput ? std::max(0.0, now - lastSampleAt_)
                : std::clamp(now - lastSampleAt_, 0.0, 0.25);
      silenceSince_ = -1;
      lastOutputAt_ = now;
      if (outputSince_ < 0) {
        outputSince_ = now;
        activeDuration_ = 0.0;
      } else {
        activeDuration_ += step;
      }
      if (!meetingActive() && now - outputSince_ >= activationDelay &&
        activeDuration_ >= minActiveForMeeting) {
        meetingSince_ = now;
      }
    } else {
      if (meetingActive() && silenceSince_ < 0) silenceSince_ = now;
      const double curPauseGrace = (meetingActive() && sessionActive) ? sessionPauseGrace : pauseGrace;
      if (outputSince_ >= 0 && lastOutputAt_ >= 0 &&
        now - lastOutputAt_ >= curPauseGrace) {
        outputSince_ = -1;
        activeDuration_ = 0.0;
      }
    }
    lastSampleAt_ = now;
  }

  bool meetingActive() const { return meetingSince_ >= 0; }
  bool headphonesOn() const { return meetingActive() && outputSince_ >= 0; }
  bool shouldAutoTuck(double now) const {
    // The headphone grace period avoids flicker. It must not by itself
    // cause a new change in pose after a short notification has finished.
    return headphonesOn() && lastOutputAt_ == lastSampleAt_ &&
       now - outputSince_ >= tuckDelay &&
       activeDuration_ >= minActiveForTuck;
  }
  bool overtime(double now) const { return headphonesOn() && now - meetingSince_ >= overtimeDelay; }

private:
  static constexpr double activationDelay = 1.5;
  static constexpr double minActiveForMeeting = 1.0;
  static constexpr double tuckDelay = 3.0;
  static constexpr double minActiveForTuck = 2.0;
  static constexpr double pauseGrace = 1.5;
  static constexpr double sessionPauseGrace = 12.0;
  static constexpr double endDelay = 10.0;
  static constexpr double sessionEndDelay = 30.0;
  static constexpr double overtimeDelay = 3600.0;

  double outputSince_ = -1;
  double lastOutputAt_ = -1;
  double lastSampleAt_ = -1;
  double activeDuration_ = 0.0;
  double meetingSince_ = -1;
  double silenceSince_ = -1;
};

class MeetingVisibility {
public:
  enum class Change { None, Tuck, Restore };

  Change update(bool enabled, bool meetingActive, bool shouldAutoTuck, bool tucked, bool canChange) {
    if (!meetingActive) manuallyChanged_ = false;
    if ((!enabled || !meetingActive) && state_ == State::AutoTucked) state_ = State::PendingRestore;

    if (!canChange) return Change::None;
    if (state_ == State::PendingRestore) {
      if (enabled && meetingActive && shouldAutoTuck && !manuallyChanged_) {
        state_ = State::AutoTucked;
        return tucked ? Change::None : Change::Tuck;
      }
      state_ = State::Idle;
      return tucked ? Change::Restore : Change::None;
    }
    if (enabled && shouldAutoTuck && !tucked && state_ == State::Idle && !manuallyChanged_) {
      state_ = State::AutoTucked;
      return Change::Tuck;
    }
    return Change::None;
  }

  void manualChange(bool meetingActive) {
    state_ = State::Idle;
    manuallyChanged_ = meetingActive;
  }

private:
  enum class State { Idle, AutoTucked, PendingRestore };
  State state_ = State::Idle;
  bool manuallyChanged_ = false;
};
