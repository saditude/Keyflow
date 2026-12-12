#pragma once
#include "mouse.hpp"
#include <cmath>
#include <map>

namespace keyflow {
struct SavedPoint { std::string name; int x=0,y=0; };
struct MouseStep {
    int kind=0, x=0,y=0,button=0,type=0,hold=10,delay=250,moveMs=120,pairGap=50;
};
struct MouseMacro {
    std::string name="Mouse macro 1";
    int gap=500,loops=1,delaySeconds=2;
    std::vector<MouseStep> steps;
};
inline bool validPoint(int x,int y) { return x>=-100000 && x<=100000 && y>=-100000 && y<=100000; }
inline std::string validateMouseMacro(const MouseMacro& macro) {
    if(macro.name.empty() || macro.name.size()>120 || macro.name.find_first_of("\r\n\0",0,3)!=std::string::npos) return "Mouse macro names must contain 1 to 120 bytes and no line breaks.";
    if(macro.steps.size()>500 || macro.gap<0 || macro.gap>7200000 || macro.loops<0 || macro.loops>1000000 || macro.delaySeconds<0 || macro.delaySeconds>60) return "A mouse macro supports 500 steps, a 0–7,200,000 ms cycle gap, 0–1,000,000 loops and a 0–60 second start delay.";
    for(const auto& s:macro.steps) {
        if(s.kind<0 || s.kind>1 || !validPoint(s.x,s.y) || s.button<0 || s.button>2 || s.type<0 || s.type>1 || s.hold<1 || s.hold>3600000 || s.delay<0 || s.delay>7200000 || s.moveMs<0 || s.moveMs>60000 || s.pairGap<1 || s.pairGap>1000) return "Mouse steps need a valid point and button, a 1–3,600,000 ms hold, 0–7,200,000 ms wait, and 0–60,000 ms movement.";
    }
    return {};
}
// One bounded action per deadline; late wakeups never burst through old clicks.
class MouseMacroScheduler {
    using Clock=std::int64_t;
    static constexpr Clock Never=std::numeric_limits<Clock>::max();
    enum Phase { Waiting,Moving,ReleaseFirst,SecondDown,ReleaseSecond,LoopGap } phase_=Waiting;
    MouseMacro macro_;
    bool active_=false,paused_=false,held_=false;
    int index_=0,loops_=0,x_=0,y_=0,fromX_=0,fromY_=0,heldButton_=0;
    Clock due_=Never,remaining_=0,movementStart_=0;
    std::uint64_t clicks_=0,actions_=0;
    std::vector<MouseEvent> events_;
    void release() { if(held_) events_.push_back({MouseEvent::Up,heldButton_}); held_=false; }
    void finish(Clock now) {
        ++actions_; ++index_; phase_=Waiting;
        if(index_==static_cast<int>(macro_.steps.size())) {
            ++loops_;
            if(macro_.loops && loops_>=macro_.loops) { active_=false; due_=Never; return; }
            index_=0; phase_=LoopGap; due_=now+macro_.gap; return;
        }
        due_=now+macro_.steps[index_].delay;
    }
    void arrive(Clock now) {
        const auto& s=macro_.steps[index_]; x_=s.x; y_=s.y;
        events_.push_back({MouseEvent::Move,s.button,x_,y_});
        if(s.kind==1) { finish(now); return; }
        events_.push_back({MouseEvent::Down,s.button}); held_=true; heldButton_=s.button; ++clicks_;
        phase_=ReleaseFirst; due_=now+s.hold;
    }
public:
    bool active() const { return active_; }
    bool paused() const { return paused_; }
    bool holding() const { return held_; }
    bool needsOrigin() const { return active_ && phase_==Waiting; }
    void setCursorPosition(int x,int y) { x_=x; y_=y; }
    int completedLoops() const { return loops_; }
    std::uint64_t count() const { return clicks_; }
    std::uint64_t completed() const { return actions_; }
    int targetX() const { return active_ ? macro_.steps[index_].x : x_; }
    int targetY() const { return active_ ? macro_.steps[index_].y : y_; }
    Clock nextDue() const { return active_ && !paused_ ? due_ : Never; }
    Clock untilAction(Clock now) const { return active_ ? (paused_ ? remaining_ : std::max<Clock>(0,due_-now)) : 0; }
    std::vector<MouseEvent> drain() { std::vector<MouseEvent> result; result.swap(events_); return result; }
    void stop() { release(); active_=paused_=false; due_=Never; }
    void start(const MouseMacro& macro,Clock now,int x,int y) {
        stop(); macro_=macro; index_=loops_=0; clicks_=actions_=0; x_=x; y_=y; phase_=Waiting;
        active_=!macro.steps.empty(); due_=active_ ? now+macro.delaySeconds*1000LL+macro.steps[0].delay : Never;
    }
    void pause(Clock now) {
        if(!active_ || paused_) return;
        // A click already sent is completed on pause; never replay its down.
        if(held_ || phase_==SecondDown) { release(); finish(now); }
        else if(phase_==Moving) { phase_=Waiting; due_=now; }
        remaining_=std::max<Clock>(0,due_==Never ? 0 : due_-now); paused_=true;
    }
    void resume(Clock now) { if(paused_) { due_=active_ ? now+remaining_ : Never; paused_=false; } }
    void tick(Clock now) {
        if(!active_ || paused_ || due_>now) return;
        const auto& s=macro_.steps[index_];
        switch(phase_) {
        case LoopGap: phase_=Waiting; due_=now+s.delay; break;
        case Waiting:
            if(!s.moveMs) arrive(now);
            else { fromX_=x_; fromY_=y_; movementStart_=now; phase_=Moving; due_=now+std::min(16,s.moveMs); }
            break;
        case Moving: {
            double t=std::clamp((now-movementStart_)/static_cast<double>(s.moveMs),0.0,1.0),smooth=t*t*(3-2*t);
            x_=static_cast<int>(std::lround(fromX_+(s.x-fromX_)*smooth)); y_=static_cast<int>(std::lround(fromY_+(s.y-fromY_)*smooth));
            if(t>=1) arrive(now);
            else { events_.push_back({MouseEvent::Move,s.button,x_,y_}); due_=std::min(now+16,movementStart_+s.moveMs); }
            break;
        }
        case ReleaseFirst: release(); if(s.type) { phase_=SecondDown; due_=now+s.pairGap; } else finish(now); break;
        case SecondDown: events_.push_back({MouseEvent::Down,s.button}); held_=true; heldButton_=s.button; ++clicks_; phase_=ReleaseSecond; due_=now+s.hold; break;
        case ReleaseSecond: release(); finish(now); break;
        }
    }
};

// Records clicks and their locations, not a continuous pointer history.
class MouseRecorder {
    bool active_=false;
    std::int64_t started_=0,lastRelease_=0;
    std::vector<MouseStep> steps_;
    std::size_t capacity_=500;
    std::map<int,std::pair<std::int64_t,std::size_t>> held_;
public:
    bool active() const { return active_; }
    std::size_t count() const { return steps_.size(); }
    std::int64_t started() const { return started_; }
    bool full() const { return steps_.size()>=capacity_ && held_.empty(); }
    void begin(std::int64_t now,std::size_t capacity=500) { active_=true; capacity_=std::min<std::size_t>(500,capacity); started_=lastRelease_=now; steps_.clear(); held_.clear(); }
    void cancel() { active_=false; steps_.clear(); held_.clear(); }
    bool record(int button,bool down,int x,int y,std::int64_t now) {
        if(!active_ || button<0 || button>2 || !validPoint(x,y)) return false;
        if(down) {
            if(steps_.size()>=capacity_ || !held_.empty()) return false;
            MouseStep s; s.x=x; s.y=y; s.button=button; s.moveMs=0; s.delay=steps_.empty() ? 0 : static_cast<int>(std::clamp<std::int64_t>(now-lastRelease_,0,7200000));
            held_[button]={now,steps_.size()}; steps_.push_back(s); return true;
        }
        auto held=held_.find(button); if(held==held_.end()) return false;
        steps_[held->second.second].hold=static_cast<int>(std::clamp<std::int64_t>(now-held->second.first,1,3600000)); held_.erase(held); lastRelease_=now; return true;
    }
    MouseMacro finish(std::string name,std::int64_t now) {
        for(const auto& item:held_) steps_[item.second.second].hold=static_cast<int>(std::clamp<std::int64_t>(now-item.second.first,1,3600000));
        MouseMacro macro; macro.name=std::move(name); macro.steps=std::move(steps_); cancel(); return macro;
    }
};
}
