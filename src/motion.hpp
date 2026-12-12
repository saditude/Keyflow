#pragma once
#include <algorithm>
#include <cmath>

namespace keyflow {
class Tween {
    double start_ = 0, duration_ = .18;
    float from_ = 0, target_ = 0;
public:
    explicit Tween(float value = 0) : from_(value), target_(value) {}
    float target() const { return target_; }
    float value(double now) const {
        double t = duration_ <= 0 ? 1 : std::clamp((now - start_) / duration_, 0.0, 1.0);
        double eased = 1 - std::pow(1 - t, 3);
        return static_cast<float>(from_ + (target_ - from_) * eased);
    }
    bool active(double now) const { return std::abs(target_ - from_) > .0001f && now < start_ + duration_; }
    void snap(float value) { from_ = target_ = value; duration_ = 0; }
    void to(float target, double now, double duration = .18) {
        if (target == target_) return;
        from_ = value(now); target_ = target; start_ = now; duration_ = duration;
    }
    void restart(float from, float target, double now, double duration) {
        from_ = from; target_ = target; start_ = now; duration_ = duration;
    }
};
} // namespace keyflow
