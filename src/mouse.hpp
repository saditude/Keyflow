#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace keyflow {
enum MouseTimingUnit { ClickMilliseconds,ClickSeconds,ClickMinutes,ClickHours,ClickCPS };
constexpr std::int64_t MaxMouseInterval=7LL*24*60*60*1000;
struct MouseSettings {
    int button = 0, type = 0, hold = 10, pairGap = 50;
    std::int64_t interval = 100;
    int limit = 0;
    bool fixed = false;
    int x = 0, y = 0, delaySeconds = 2;
    bool hasFixedPoint = false;
    int timingUnit=ClickMilliseconds;
    double timingValue=100;
};
inline double mouseMilliseconds(double value,int unit,int type) {
    const double factors[]{1,1000,60000,3600000};
    return unit==ClickCPS ? (type ? 2000.0 : 1000.0)/value : value*factors[unit];
}
inline bool mouseIntervalFor(double value,int unit,int type,std::int64_t& interval) {
    if(!std::isfinite(value) || value<=0 || unit<ClickMilliseconds || unit>ClickCPS || type<0 || type>1) return false;
    double milliseconds=mouseMilliseconds(value,unit,type);
    if(!std::isfinite(milliseconds) || milliseconds<(type ? 2 : 1) || milliseconds>MaxMouseInterval) return false;
    interval=static_cast<std::int64_t>(std::llround(milliseconds));return true;
}
inline double mouseTimingQuantity(const MouseSettings& m) {
    std::int64_t saved=0;
    if(mouseIntervalFor(m.timingValue,m.timingUnit,m.type,saved) && saved==m.interval) return m.timingValue;
    const double factors[]{1,1000,60000,3600000};int unit=std::clamp(m.timingUnit,0,4);
    return unit==ClickCPS ? (m.type ? 2000.0 : 1000.0)/std::max<std::int64_t>(1,m.interval) : m.interval/factors[unit];
}
inline double mouseExactInterval(const MouseSettings& m) {
    std::int64_t rounded=0;
    return mouseIntervalFor(m.timingValue,m.timingUnit,m.type,rounded) && rounded==m.interval ? mouseMilliseconds(m.timingValue,m.timingUnit,m.type) : static_cast<double>(m.interval);
}
inline std::string setMouseTiming(MouseSettings& m,double value,int unit,bool fit=true) {
    std::int64_t interval=0;
    if(!mouseIntervalFor(value,unit,m.type,interval)) return "Enter a positive finite rate or interval. Timing supports 1 ms to 7 days.";
    if(unit==ClickCPS && value>1000) return "Custom CPS supports up to 1,000 physical clicks per second; actual timing depends on Windows.";
    m.interval=interval;m.timingUnit=unit;m.timingValue=value;
    if(fit) {
        if(m.type) { m.pairGap=static_cast<int>(std::clamp<std::int64_t>(m.pairGap,1,std::max<std::int64_t>(1,interval-1)));m.hold=static_cast<int>(std::min<std::int64_t>(m.hold,std::max<std::int64_t>(0,(interval-m.pairGap-1)/2))); }
        else m.hold=static_cast<int>(std::min<std::int64_t>(m.hold,interval-1));
    }
    return {};
}
inline std::string validateMouse(const MouseSettings& m) {
    if (m.button < 0 || m.button > 2 || m.type < 0 || m.type > 1) return "Choose a valid mouse button and click type.";
    if (m.interval < 1 || m.interval > MaxMouseInterval || m.hold < 0 || m.hold>3600000 || m.hold >= m.interval) return "Click interval must be 1 ms to 7 days, with a shorter hold; 0 ms hold sends an instant tap.";
    if(m.timingUnit<ClickMilliseconds || m.timingUnit>ClickCPS || !std::isfinite(m.timingValue) || m.timingValue<=0) return "Choose a valid timing unit and positive quantity.";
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
    long double nextCycle_=0,preciseInterval_=100;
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
        nextCycle_+=preciseInterval_;due_=static_cast<Clock>(std::ceil(nextCycle_-1e-6L));
        if(due_<=now) {nextCycle_=now+preciseInterval_;due_=static_cast<Clock>(std::ceil(nextCycle_-1e-6L));}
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
        active_ = true; due_ = now + settings.delaySeconds * 1000LL;nextCycle_=due_;preciseInterval_=mouseExactInterval(settings);
    }
    void pause(Clock now) {
        if (!active_ || paused_) return;
        remaining_ = phase_ == Ready ? std::max<Clock>(0, due_ - now) : 0;
        release(); phase_ = Ready; paused_ = true;
    }
    void resume(Clock now) { if (paused_) { due_ = now + remaining_;nextCycle_=due_; paused_ = false; } }
    void tick(Clock now) {
        if (!active_ || paused_ || due_ > now) return;
        switch (phase_) {
        case Ready:
            cycleStart_ = now; press();
            if(!settings_.hold) { release();if(settings_.type) { phase_=SecondDown;due_=now+settings_.pairGap; }else finish(now); }
            else { phase_=ReleaseFirst;due_=now+settings_.hold; } break;
        case ReleaseFirst:
            release();
            if (settings_.type) { phase_ = SecondDown; due_ = now + settings_.pairGap; }
            else finish(now);
            break;
        case SecondDown: press();if(!settings_.hold) {release();finish(now);}else {phase_=ReleaseSecond;due_=now+settings_.hold;} break;
        case ReleaseSecond: release(); finish(now); break;
        }
    }
};
} // namespace keyflow
