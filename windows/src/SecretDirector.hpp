#pragma once

#include "../../shared/CatSecrets.h"
#include <string>

// The monotonic render clock drives idle windows and poses. Only an actual
// draw opportunity consults the separate, persistent wall-clock history.
class SecretDirector {
  static constexpr int caught = 30;
  std::string skinId;
  double lastTick = -1, lastBusy = -1, wait = 0;
  double started = 0, releasing = -1;
  bool awakeTried = false, sleepTried = false;
  CsRound round{};

  void stop() {
    id = -1;
    releasing = -1;
    skinId.clear();
  }

public:
  int id = -1;
  float elapsed = 0, gain = 1, side = 1;

  bool running() const { return id >= 0; }

  void pause() {
    stop();
    lastBusy = lastTick = -1;
  }

  template<class Roll, class Draw>
  void tick(double now, const std::string& skin, bool busy, bool pointing,
            bool sleeping, bool awake, float watching, Roll roll, Draw draw) {
    if ((lastTick >= 0 && (now < lastTick || now - lastTick > 0.85)) ||
        (running() && skinId != skin)) pause();
    lastTick = now;
    if (busy || pointing || lastBusy < 0) {
      lastBusy = now;
      wait = 0;
      awakeTried = sleepTried = false;
      round = {};
    }

    if (running()) {
      if (releasing < 0 && (busy || pointing)) {
        if (!busy && id == caught && now - started >= 2.84) {
          // When spotted mid-peek, skip the hold and finish the retreat.
          if (now - started < 3.87) started = now - 3.87;
        } else {
          releasing = now;
        }
      }
      if (releasing >= 0) {
        // Hold the last displayed pose during the blend back to live input.
        const double t = (now - releasing) / (cs_sleep(id) ? 0.34 : 0.285);
        if (t >= 1) stop();
        else gain = static_cast<float>(1 - t*t*(3 - 2*t));
      } else if (now - started >= cs_duration(id)) {
        stop();
      } else {
        elapsed = static_cast<float>(now - started);
      }
      // An extra awake gesture must not move the original 88 s sleep
      // opportunity or spend a new wait roll in the same rest.
      if (!running() && (!awakeTried || round.baselineStarted)) { lastBusy = now; wait = 0; }
      return;
    }

    if (busy || pointing || (awakeTried && sleepTried)) return;
    if (wait == 0) wait = 20 + roll() * 13;
    const double idle = now - lastBusy;
    if (idle < wait) return;
    if (sleeping && !sleepTried && idle >= 88) sleepTried = true;
    else if (!sleeping && awake && !awakeTried && idle < 34) awakeTried = true;
    else return;

    id = draw(sleeping, round);
    if (round.baselineStarted || sleeping) awakeTried = sleepTried = true;
    if (!running()) return;
    started = now;
    skinId = skin;
    elapsed = 0;
    gain = 1;
    side = watching > 0 ? -1.0f : 1.0f;
  }
};
