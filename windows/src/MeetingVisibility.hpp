#pragma once

class MeetingVisibility {
public:
    enum class Change { None, Tuck, Restore };

    Change update(double now, bool enabled, bool headphonesOn, bool canTuck) {
        if (!headphonesOn) {
            headphonesSince_ = -1.0;
            manuallyChanged_ = false;
            return releaseAutoTuck();
        }
        if (headphonesSince_ < 0.0) headphonesSince_ = now;

        if (!enabled) return releaseAutoTuck();
        if (canTuck && !autoTucked_ && !manuallyChanged_ &&
            now - headphonesSince_ >= tuckDelay) {
            autoTucked_ = true;
            return Change::Tuck;
        }
        return Change::None;
    }

    void manualChange() {
        autoTucked_ = false;
        manuallyChanged_ = headphonesSince_ >= 0.0;
    }

    void resume(double now) {
        if (headphonesSince_ >= 0.0) headphonesSince_ = now;
    }

private:
    static constexpr double tuckDelay = 5.0;

    Change releaseAutoTuck() {
        const bool wasTucked = autoTucked_;
        autoTucked_ = false;
        return wasTucked ? Change::Restore : Change::None;
    }

    double headphonesSince_ = -1.0;
    bool autoTucked_ = false;
    bool manuallyChanged_ = false;
};
