#pragma once
#include "core.hpp"

namespace keyflow {
class SequenceRecorder {
    struct Press { int vk; Time start, end=0; bool released=false; };
    std::vector<Press> presses_;
    std::map<int,std::size_t> held_;
    bool active_=false, overflow_=false;
    std::size_t limit_=500;
    Time started_=0;
    static unsigned modifier(int vk) {
        if(vk==0x10 || vk==0xA0 || vk==0xA1) return Shift;
        if(vk==0x11 || vk==0xA2 || vk==0xA3) return Ctrl;
        if(vk==0x12 || vk==0xA4 || vk==0xA5) return Alt;
        if(vk==0x5B || vk==0x5C) return Win;
        return 0;
    }
public:
    void begin(Time now,std::size_t limit=500) { cancel(); active_=true; started_=now; limit_=std::min<std::size_t>(500,limit); presses_.reserve(limit_); }
    void cancel() { active_=false; overflow_=false; presses_.clear(); held_.clear(); }
    bool active() const { return active_; }
    std::size_t count() const { return presses_.size(); }
    bool needsStop() const { return overflow_ || (presses_.size()>=limit_ && held_.empty()); }
    Time started() const { return started_; }
    bool record(int vk,bool down,Time now) {
        if(!active_ || !validKey(vk) || now<started_) return false;
        auto found=held_.find(vk);
        if(down) {
            if(found!=held_.end()) return false; // Ignore hardware auto-repeat.
            if(presses_.size()>=limit_) { overflow_=true; return false; }
            held_[vk]=presses_.size(); presses_.push_back({vk,now,0,false}); return true;
        }
        if(found==held_.end()) return false;
        auto& press=presses_[found->second]; press.end=std::max(press.start,now); press.released=true; held_.erase(found); return true;
    }
    SequenceMacro finish(const std::string& name,Time now,Hotkey stopTrigger={}) {
        SequenceMacro result; result.name=name;
        std::size_t afterLastKey=0;
        for(std::size_t i=0;i<presses_.size();++i) if(!isModifier(presses_[i].vk)) afterLastKey=i+1;
        Time previous=0; std::map<int,Time> earliest;
        for(std::size_t i=0;i<presses_.size();++i) {
            const auto& press=presses_[i];
            // The trailing modifiers used solely to press Stop are controls,
            // rather than part of the recorded macro.
            if(stopTrigger.vk && i>=afterLastKey && (modifier(press.vk)&stopTrigger.mods)) continue;
            Time onset=std::max(press.start,earliest[press.vk]);
            if(result.steps.empty()) previous=onset;
            onset=std::max(onset,previous);
            int wait=static_cast<int>(std::min<Time>(7200000,onset-previous));
            int hold=static_cast<int>(std::clamp<Time>((press.released ? press.end : now)-press.start,1,3600000));
            result.steps.push_back({press.vk,0,hold,wait}); previous=onset; earliest[press.vk]=onset+hold;
        }
        cancel(); return result;
    }
};
}
