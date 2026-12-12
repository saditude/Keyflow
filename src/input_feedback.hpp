#pragma once
#include <array>
#include <bitset>
#include "motion.hpp"

namespace keyflow {
constexpr int FeedbackWheel = 0x10E;
// Present input/animation state only: no typed text, input history or persistence.
class InputFeedback {
    std::bitset<272> held_;
    std::array<Tween,272> fades_;
public:
    bool set(int key,bool down,double now,bool motion) {
        if(key<=0 || key>=static_cast<int>(held_.size()) || held_[key]==down) return false;
        held_[key]=down;
        auto& fade=fades_[key];
        if(!motion) fade.snap(down ? 1.0f : 0.0f);
        else if(down) fade.to(1,now,.055);
        else fade.restart(std::max(fade.value(now),.72f),0,now,.18);
        return true;
    }
    void pulse(int key,double now,bool motion) {
        if(key<=0 || key>=static_cast<int>(held_.size())) return;
        held_[key]=false;
        fades_[key].restart(motion ? 1.0f : 0.0f,0,now,.18);
    }
    float value(int key,double now,bool motion) const {
        if(key<=0 || key>=static_cast<int>(held_.size())) return 0;
        return motion ? fades_[key].value(now) : (held_[key] ? 1.0f : 0.0f);
    }
    bool held(int key) const { return key>0 && key<static_cast<int>(held_.size()) && held_[key]; }
    bool active(double now) const { for(const auto& fade:fades_) if(fade.active(now)) return true; return false; }
    void clear() { held_.reset(); for(auto& fade:fades_) fade.snap(0); }
};
}
