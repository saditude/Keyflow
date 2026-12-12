#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace keyflow {
struct MouseSettings {
    int button = 0, type = 0, interval = 100, hold = 10, pairGap = 50;
    int limit = 0;
    bool fixed = false;
    int x = 0, y = 0, delaySeconds = 2;
    bool hasFixedPoint = false;
};
inline std::string validateMouse(const MouseSettings& m) {
    if (m.button < 0 || m.button > 2 || m.type < 0 || m.type > 1) return "Choose a valid mouse button and click type.";
    if (m.interval < 10 || m.interval > 3600000 || m.hold < 1 || m.hold >= m.interval) return "Click interval must be 10–3,600,000 ms, with a shorter hold of at least 1 ms.";
    if (m.pairGap < 1 || m.pairGap > 1000) return "Double-click pair gap must be 1–1,000 ms.";
    if (m.type && 2 * m.hold + m.pairGap >= m.interval) return "A double-click pair needs an interval longer than two holds plus the pair gap.";
    if (m.limit < 0 || m.limit > 1000000 || m.delaySeconds < 0 || m.delaySeconds > 60) return "Actions must be 0–1,000,000; start delay must be 0–60 seconds.";
    if (m.x < -100000 || m.x > 100000 || m.y < -100000 || m.y > 100000) return "Target position is outside the supported coordinate range.";
    return {};
}
struct MouseEvent {
    enum Kind { Move, Down, Up } kind;
    int button = 0, x = 0, y = 0;
};
class MouseScheduler {
    using Clock = std::int64_t;
    static constexpr Clock Never = std::numeric_limits<Clock>::max();
    enum Phase { Ready, ReleaseFirst, SecondDown, ReleaseSecond } phase_ = Ready;
    MouseSettings settings_;
    bool active_ = false, paused_ = false, held_ = false;
    Clock due_ = Never, cycleStart_ = 0, remaining_ = 0;
    std::uint64_t clicks_ = 0, completed_ = 0;
    std::vector<MouseEvent> events_;
    void press() {
        if (settings_.fixed) events_.push_back({MouseEvent::Move, settings_.button, settings_.x, settings_.y});
        events_.push_back({MouseEvent::Down, settings_.button}); held_ = true; ++clicks_;
    }
    void release() { if (held_) events_.push_back({MouseEvent::Up, settings_.button}); held_ = false; }
    void finish(Clock now) {
        ++completed_; phase_ = Ready;
        if (settings_.limit && completed_ >= static_cast<std::uint64_t>(settings_.limit)) { active_ = false; due_ = Never; return; }
        due_ = cycleStart_ + settings_.interval;
        if (due_ <= now) due_ = now + settings_.interval;
    }
public:
    bool active() const { return active_; }
    bool paused() const { return paused_; }
    bool holding() const { return held_; }
    const MouseSettings& settings() const { return settings_; }
    std::uint64_t count() const { return clicks_; }
    std::uint64_t completed() const { return completed_; }
    Clock nextDue() const { return active_ && !paused_ ? due_ : Never; }
    Clock untilAction(Clock now) const {
        if (!active_) return 0;
        if (paused_) return remaining_;
        return std::max<Clock>(0, (phase_ == Ready ? due_ : cycleStart_ + settings_.interval) - now);
    }
    std::vector<MouseEvent> drain() { std::vector<MouseEvent> result; result.swap(events_); return result; }
    void stop() { release(); active_ = paused_ = false; phase_ = Ready; due_ = Never; remaining_ = 0; }
    void start(const MouseSettings& settings, Clock now) {
        stop(); settings_ = settings; clicks_ = completed_ = 0;
        active_ = true; due_ = now + settings.delaySeconds * 1000LL;
    }
    void pause(Clock now) {
        if (!active_ || paused_) return;
        remaining_ = phase_ == Ready ? std::max<Clock>(0, due_ - now) : 0;
        release(); phase_ = Ready; paused_ = true;
    }
    void resume(Clock now) { if (paused_) { due_ = now + remaining_; paused_ = false; } }
    void tick(Clock now) {
        if (!active_ || paused_ || due_ > now) return;
        switch (phase_) {
        case Ready: cycleStart_ = now; press(); phase_ = ReleaseFirst; due_ = now + settings_.hold; break;
        case ReleaseFirst:
            release();
            if (settings_.type) { phase_ = SecondDown; due_ = now + settings_.pairGap; }
            else finish(now);
            break;
        case SecondDown: press(); phase_ = ReleaseSecond; due_ = now + settings_.hold; break;
        case ReleaseSecond: release(); finish(now); break;
        }
    }
};
} // namespace keyflow
