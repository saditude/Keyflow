#pragma once
#include <algorithm>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "mouse.hpp"
#include "mouse_macro.hpp"

namespace keyflow {
using Time = std::int64_t;
constexpr Time Never = std::numeric_limits<Time>::max();
constexpr std::size_t MaxConfigBytes = 16 * 1024 * 1024;
constexpr unsigned Alt = 1, Ctrl = 2, Shift = 4, Win = 8;
struct Hotkey { unsigned mods = 0; int vk = 0; };
constexpr Hotkey DefaultEmergency{Ctrl | Shift, 0x79}; // Ctrl+Shift+F10
constexpr std::uintptr_t GeneratedInputTag = 0x4B464C57;
inline bool operator==(Hotkey a, Hotkey b) { return a.mods == b.mods && a.vk == b.vk; }
struct Repeat {
    int vk = 0; unsigned mods = 0; int interval = 100, hold = 20;
    bool enabled = true; Hotkey hotkey;
    bool holdForever = false;
};
// delay is the wait before this press, measured from the previous press start.
struct Step { int vk = 0; unsigned mods = 0; int hold = 30, delay = 0; };
struct SequenceMacro {
    std::string name = "Macro 1";
    int gap = 500, loops = 1;
    std::vector<Step> steps;
    Hotkey hotkey{};
};
inline Time macroDuration(const SequenceMacro& macro) {
    Time onset = 0, end = 0;
    for (const auto& step : macro.steps) { onset += step.delay; end = std::max(end,onset+step.hold); }
    return end;
}
inline SequenceMacro legacyMacro(std::string name,const std::vector<Step>& steps,int gap,int loops) {
    SequenceMacro result; result.name=std::move(name); result.gap=gap; result.loops=loops;
    Time before=0;
    for (auto step:steps) { int after=step.delay; step.delay=static_cast<int>(std::clamp<Time>(before,-1,7200001)); result.steps.push_back(step); before=static_cast<Time>(step.hold)+after; }
    if (!steps.empty()) result.gap+=steps.back().delay;
    return result;
}
struct Profile {
    std::string name = "Default";
    Hotkey toggle{0, 0x75}; // F6
    int mode = 0, activeMacro = -1;
    std::vector<Repeat> repeats;
    std::vector<SequenceMacro> macros;
    MouseSettings mouse;
    std::vector<SavedPoint> points;
    std::vector<MouseMacro> mouseMacros;
    int activeMouseMacro=-1;
    bool modeEnabled=true;
};
inline SequenceMacro* selectedMacro(Profile& p) {
    return p.activeMacro>=0 && p.activeMacro<static_cast<int>(p.macros.size()) ? &p.macros[p.activeMacro] : nullptr;
}
inline const SequenceMacro* selectedMacro(const Profile& p) {
    return p.activeMacro>=0 && p.activeMacro<static_cast<int>(p.macros.size()) ? &p.macros[p.activeMacro] : nullptr;
}
enum class MacroShortcutAction { Ignore, Start, Stop };
inline MacroShortcutAction macroShortcutAction(const Profile& p,int index,bool running) {
    if(index<0 || index>=static_cast<int>(p.macros.size()) || !p.macros[index].hotkey.vk || p.macros[index].steps.empty()) return MacroShortcutAction::Ignore;
    return running && p.mode==1 && p.activeMacro==index ? MacroShortcutAction::Stop : MacroShortcutAction::Start;
}
struct Document {
    int active = 0;
    std::vector<Profile> profiles{Profile{}};
    bool animations = true, reactive = true, tray = false;
    bool compact=false;
    Hotkey emergency = DefaultEmergency;
};
struct KeyEvent { int vk; bool down; };
inline bool validKey(int vk) { return (vk >= 8 && vk <= 254) || vk == 0x10D; } // Distinct numpad Enter
inline bool isModifier(int vk) { return vk == 0x10 || vk == 0x11 || vk == 0x12 || (vk >= 0xA0 && vk <= 0xA5) || vk == 0x5B || vk == 0x5C; }
inline std::vector<int> chord(int vk, unsigned mods) {
    std::vector<int> keys;
    if (mods & Ctrl) keys.push_back(0xA2);
    if (mods & Alt) keys.push_back(0xA4);
    if (mods & Shift) keys.push_back(0xA0);
    if (mods & Win) keys.push_back(0x5B);
    if (std::find(keys.begin(), keys.end(), vk) == keys.end()) keys.push_back(vk);
    return keys;
}
inline bool validHotkey(Hotkey h, bool optional = false) {
    return (optional && h.vk == 0 && h.mods == 0) ||
        (h.vk >= 8 && h.vk <= 254 && !isModifier(h.vk) && h.vk != 0x7B && h.mods <= 15);
}
inline std::string validate(const Profile& p, Hotkey emergency = DefaultEmergency) {
    if (p.name.empty() || p.name.size() > 120 || p.name.find_first_of("\r\n\0", 0, 3) != std::string::npos) return "Profile names must contain 1 to 120 bytes and no line breaks.";
    if (!validHotkey(p.toggle)) return "Choose a valid toggle hotkey. F12 is reserved by Windows; choose F1 to F11 or F13 to F24.";
    if (p.mode < 0 || p.mode > 3 || p.macros.size()>100 || (p.macros.empty() ? p.activeMacro!=-1 : (p.activeMacro<0 || p.activeMacro>=static_cast<int>(p.macros.size())))) return "Invalid playback settings.";
    auto mouseError = validateMouse(p.mouse); if (!mouseError.empty()) return mouseError;
    if(p.points.size()>100 || p.mouseMacros.size()>100 || (p.mouseMacros.empty() ? p.activeMouseMacro!=-1 : (p.activeMouseMacro<0 || p.activeMouseMacro>=static_cast<int>(p.mouseMacros.size())))) return "Invalid saved points or active mouse macro.";
    for(const auto& point:p.points) if(point.name.empty() || point.name.size()>120 || point.name.find_first_of("\r\n\0",0,3)!=std::string::npos || !validPoint(point.x,point.y)) return "Choose a valid saved point name and location.";
    for(const auto& macro:p.mouseMacros) { auto error=validateMouseMacro(macro); if(!error.empty()) return error; }
    if (p.repeats.size() > 200) return "A profile supports up to 200 repeat keys.";
    if (!validHotkey(emergency)) return "Choose a valid emergency stop hotkey. F12 is reserved by Windows.";
    std::vector<Hotkey> hotkeys{p.toggle, emergency};
    if (p.toggle == emergency) return "The toggle hotkey conflicts with the emergency stop shortcut.";
    std::vector<int> used;
    for (const auto& r : p.repeats) {
        if (!validKey(r.vk) || r.mods > 15 || r.interval < 10 || r.interval > 3600000 || r.hold < 1 || r.hold>3600000 || (!r.holdForever && r.hold >= r.interval)) return "Repeat interval must be 10 to 3,600,000 ms, with a shorter hold of at least 1 ms. Hold key stays down until stopped.";
        if (std::find(used.begin(), used.end(), r.vk) != used.end()) return "Each keyboard key can have only one repeat rule.";
        used.push_back(r.vk);
        if (!validHotkey(r.hotkey, true)) return "Choose a valid per-key hotkey (F12 is reserved by Windows).";
        if (r.hotkey.vk) {
            if (std::find(hotkeys.begin(), hotkeys.end(), r.hotkey) != hotkeys.end()) return "Two actions cannot share the same hotkey.";
            hotkeys.push_back(r.hotkey);
        }
    }
    for(const auto& macro:p.macros) {
        if(!validHotkey(macro.hotkey,true)) return "Choose a valid optional macro hotkey. F12 is reserved by Windows.";
        if(macro.hotkey.vk) {
            if(std::find(hotkeys.begin(),hotkeys.end(),macro.hotkey)!=hotkeys.end()) return "Two actions cannot share the same hotkey.";
            hotkeys.push_back(macro.hotkey);
        }
    }
    auto conflicts = [&](int vk, unsigned mods) {
        auto keys = chord(vk, mods);
        for (auto h : hotkeys) if (std::find(keys.begin(), keys.end(), h.vk) != keys.end()) return true;
        return false;
    };
    for (const auto& r : p.repeats) if (conflicts(r.vk, r.mods)) return "An output key is also used as a control hotkey. Remap that hotkey first.";
    for (const auto& macro : p.macros) {
        if (macro.name.empty() || macro.name.size()>120 || macro.name.find_first_of("\r\n\0",0,3)!=std::string::npos) return "Macro names must contain 1 to 120 bytes and no line breaks.";
        if (macro.steps.size()>500 || macro.gap<0 || macro.gap>7200000 || macro.loops<0 || macro.loops>1000000) return "A macro supports 500 presses, a 0–7,200,000 ms cycle gap and 0–1,000,000 loops.";
        Time onset=0; std::map<int,Time> heldUntil;
        for (const auto& step : macro.steps) {
            if (!validKey(step.vk) || step.mods>15 || step.hold<1 || step.hold>3600000 || step.delay<0 || step.delay>7200000) return "Hold: 1–3,600,000 ms. Time before a press: 0–7,200,000 ms.";
            if (conflicts(step.vk,step.mods)) return "A macro output key is used by a control shortcut. Remap the shortcut or edit that press.";
            onset+=step.delay;
            if (heldUntil[step.vk]>onset) return "The same key is pressed again before its previous hold ends. Shorten the hold or increase the time before the next press.";
            heldUntil[step.vk]=onset+step.hold;
        }
    }
    return {};
}
inline std::string validateEmergency(const Document& doc, Hotkey emergency) {
    if (!validHotkey(emergency)) return "Choose a valid emergency stop hotkey. F12 is reserved by Windows.";
    std::size_t presses=0;
    for (const auto& p : doc.profiles) {
        for (const auto& macro:p.macros) presses+=macro.steps.size();
        for (const auto& macro:p.mouseMacros) presses+=macro.steps.size();
        if (presses>50000) return "At most 50,000 macro presses can be saved across profiles.";
        auto error = validate(p, emergency);
        if (!error.empty()) return "Profile \"" + p.name + "\": " + error;
    }
    return {};
}

// Deterministic scheduler: no platform calls, clock, sleeping, or input hooks.
// The owner supplies a monotonic millisecond clock and delivers returned events.
class Scheduler {
    struct Running { Repeat rule; bool holding = false; Time due = 0; Time nextPress = 0; };
    struct HeldStep { Step step; Time due; };
    std::map<int, Running> running_;
    std::map<int, int> references_;
    std::vector<Step> sequence_;
    std::vector<HeldStep> heldSteps_;
    bool sequenceActive_ = false, paused_ = false;
    int position_ = 0, completed_ = 0, loopLimit_ = 0, gap_ = 0;
    Time sequenceDue_ = Never, remaining_ = 0;
    std::uint64_t count_ = 0;
    std::vector<KeyEvent> output_;
    void acquire(int vk, unsigned mods) {
        for (int key : chord(vk, mods)) if (references_[key]++ == 0) output_.push_back({key, true});
        ++count_;
    }
    void release(int vk, unsigned mods) {
        auto keys = chord(vk, mods);
        for (auto it = keys.rbegin(); it != keys.rend(); ++it) {
            auto ref = references_.find(*it);
            if (ref != references_.end() && --ref->second == 0) { output_.push_back({*it, false}); references_.erase(ref); }
        }
    }
    void completeLoop(Time now) {
        if (!sequenceActive_ || position_!=static_cast<int>(sequence_.size()) || !heldSteps_.empty()) return;
        ++completed_;
        if (loopLimit_ && completed_>=loopLimit_) { sequenceActive_=false; sequenceDue_=Never; return; }
        position_=0; sequenceDue_=now+gap_+sequence_[0].delay;
    }
public:
    bool active() const { return sequenceActive_ || !running_.empty(); }
    bool paused() const { return paused_; }
    bool repeating(int vk) const { return running_.count(vk) != 0; }
    int activeKeys() const { return static_cast<int>(running_.size()); }
    int completedLoops() const { return completed_; }
    std::uint64_t count() const { return count_; }
    std::vector<KeyEvent> drain() { std::vector<KeyEvent> out; out.swap(output_); return out; }
    void stop() {
        for (const auto& item : references_) if (!isModifier(item.first)) output_.push_back({item.first, false});
        for (const auto& item : references_) if (isModifier(item.first)) output_.push_back({item.first, false});
        references_.clear(); running_.clear(); sequence_.clear(); heldSteps_.clear();
        sequenceActive_=paused_=false; sequenceDue_=Never; remaining_=0;
    }
    void startRepeats(const std::vector<Repeat>& rules, Time now) {
        stop(); count_=0; completed_=0;
        for (const auto& r : rules) if (r.enabled) running_[r.vk]={r,false,now,now};
    }
    void toggleRepeat(const Repeat& r, Time now) {
        if (sequenceActive_) stop();
        auto it=running_.find(r.vk);
        if (it!=running_.end()) { if(it->second.holding) release(r.vk,r.mods); running_.erase(it); }
        else { if(!active()) { count_=0; paused_=false; } running_[r.vk]={r,false,now,now}; }
    }
    void startSequence(const Profile& p, Time now) {
        stop(); count_=0; completed_=0; position_=0;
        const auto* macro=selectedMacro(p); if(!macro || macro->steps.empty()) return;
        sequence_=macro->steps; gap_=macro->gap; loopLimit_=macro->loops;
        sequenceActive_=true; sequenceDue_=now+sequence_[0].delay;
    }
    void pause(Time now) {
        if(paused_) return;
        for(auto& item:running_) if(item.second.holding) { release(item.first,item.second.rule.mods); item.second.holding=false; }
        for(const auto& held:heldSteps_) release(held.step.vk,held.step.mods);
        heldSteps_.clear(); completeLoop(now);
        remaining_=sequenceDue_==Never ? 0 : std::max<Time>(0,sequenceDue_-now);
        paused_=true;
    }
    void resume(Time now) {
        if(!paused_) return;
        for(auto& item:running_) item.second.due=item.second.nextPress=now;
        if(sequenceActive_) sequenceDue_=now+remaining_;
        paused_=false;
    }
    void tick(Time now) {
        if(paused_) return;
        for(auto& item:running_) {
            auto& r=item.second; if(r.due>now) continue;
            if(r.holding) {
                release(r.rule.vk,r.rule.mods); r.holding=false;
                if(r.nextPress<=now) r.nextPress+=((now-r.nextPress)/r.rule.interval+1)*r.rule.interval;
                r.due=r.nextPress;
            } else { acquire(r.rule.vk,r.rule.mods); r.holding=true; r.nextPress=now+r.rule.interval; r.due=r.rule.holdForever ? Never : now+r.rule.hold; }
        }
        for(auto it=heldSteps_.begin();it!=heldSteps_.end();) {
            if(it->due<=now) { release(it->step.vk,it->step.mods); it=heldSteps_.erase(it); } else ++it;
        }
        completeLoop(now);
        // Only simultaneous (zero-wait) presses share a tick. A late positive
        // interval shifts forward, avoiding a burst of overdue key presses.
        while(sequenceActive_ && position_<static_cast<int>(sequence_.size()) && sequenceDue_<=now) {
            auto step=sequence_[position_++]; acquire(step.vk,step.mods); heldSteps_.push_back({step,now+step.hold});
            sequenceDue_=position_<static_cast<int>(sequence_.size()) ? now+sequence_[position_].delay : Never;
        }
    }
    Time nextDue() const {
        if(paused_) return Never;
        Time due=sequenceActive_ ? sequenceDue_ : Never;
        for(const auto& held:heldSteps_) due=std::min(due,held.due);
        for(const auto& item:running_) due=std::min(due,item.second.due);
        return due;
    }
};

inline std::string serialize(const Document& doc) {
    std::ostringstream s; s<<"KEYFLOW 9\nACTIVE "<<doc.active<<"\nCOMPACT "<<doc.compact<<"\nANIMATIONS "<<doc.animations
        <<"\nTRAY "<<doc.tray<<"\nFEEDBACK "<<doc.reactive<<"\nEMERGENCY "<<doc.emergency.mods<<' '<<doc.emergency.vk<<'\n';
    for(const auto& p:doc.profiles) {
        s<<"PROFILE "<<std::quoted(p.name)<<"\nGLOBAL "<<p.toggle.mods<<' '<<p.toggle.vk<<"\nMODE "<<p.mode<<"\nMODE_ENABLED "<<p.modeEnabled<<"\nACTIVE_MACRO "<<p.activeMacro<<'\n';
        const auto& m=p.mouse;
        s<<"MOUSE "<<m.button<<' '<<m.type<<' '<<m.interval<<' '<<m.hold<<' '<<m.pairGap<<' '<<m.limit<<' '<<m.fixed<<' '<<m.x<<' '<<m.y<<' '<<m.delaySeconds<<'\n';
        s<<"MOUSE_TIMING "<<m.timingUnit<<' '<<std::setprecision(17)<<mouseTimingQuantity(m)<<'\n';
        s<<"MOUSE_RANDOM "<<m.randomOffset<<' '<<m.randomOffsetMs<<'\n';
        s<<"FIXED_SAVED "<<m.hasFixedPoint<<"\nACTIVE_MOUSE_MACRO "<<p.activeMouseMacro<<'\n';
        for(const auto& point:p.points) s<<"POINT "<<std::quoted(point.name)<<' '<<point.x<<' '<<point.y<<'\n';
        for(const auto& macro:p.mouseMacros) {
            s<<"MOUSE_MACRO "<<std::quoted(macro.name)<<' '<<macro.gap<<' '<<macro.loops<<' '<<macro.delaySeconds<<'\n';
            for(const auto& step:macro.steps) s<<"MOUSE_STEP "<<step.kind<<' '<<step.x<<' '<<step.y<<' '<<step.button<<' '<<step.type<<' '<<step.hold<<' '<<step.delay<<' '<<step.moveMs<<' '<<step.pairGap<<'\n';
            s<<"END_MOUSE_MACRO\n";
        }
        for(const auto& r:p.repeats) s<<"REPEAT "<<r.vk<<' '<<r.mods<<' '<<r.interval<<' '<<r.hold<<' '<<r.enabled<<' '<<r.hotkey.mods<<' '<<r.hotkey.vk<<' '<<r.holdForever<<'\n';
        for(const auto& macro:p.macros) {
            s<<"MACRO "<<std::quoted(macro.name)<<' '<<macro.gap<<' '<<macro.loops<<' '<<macro.hotkey.mods<<' '<<macro.hotkey.vk<<'\n';
            for(const auto& step:macro.steps) s<<"PRESS "<<step.vk<<' '<<step.mods<<' '<<step.hold<<' '<<step.delay<<'\n';
            s<<"END_MACRO\n";
        }
        s<<"END\n";
    }
    return s.str();
}
inline bool parse(const std::string& text,Document& destination,std::string& error) {
    if(text.size()>MaxConfigBytes) { error="Profile file exceeds 16 MB."; return false; }
    Document doc; doc.profiles.clear(); Profile current; SequenceMacro currentMacro; MouseMacro currentMouseMacro;
    std::vector<Step> legacySteps; int legacyGap=500,legacyLoops=0;
    bool inside=false,inMouseMacro=false,sawTray=false,sawCompact=false,inMacro=false,header=false,sawActive=false,sawAnimations=false,sawFeedback=false,sawEmergency=false,sawMacroActive=false;
    std::size_t presses=0;
    int version=0,lineNumber=0; std::istringstream input(text); std::string line;
    auto fail=[&](const std::string& reason) { error="Line "+std::to_string(lineNumber)+": "+reason; return false; };
    while(std::getline(input,line)) {
        ++lineNumber; std::istringstream s(line); std::string tag; if(!(s>>tag)) continue;
        if(!header) { if(tag!="KEYFLOW" || !(s>>version) || version<1 || version>9) return fail("Unsupported Keyflow profile format."); header=true; }
        else if(tag=="ACTIVE" && !inside && !sawActive) { if(!(s>>doc.active)) return fail("Invalid active profile."); sawActive=true; }
        else if(version>=6 && tag=="COMPACT" && !inside && !sawCompact) { int n; if(!(s>>n) || n<0 || n>1) return fail("Invalid compact view setting."); doc.compact=n!=0; sawCompact=true; }
        else if(version>=5 && tag=="TRAY" && !inside && !sawTray) { int n; if(!(s>>n) || n<0 || n>1) return fail("Invalid tray setting."); doc.tray=n!=0; sawTray=true; }
        else if(tag=="ANIMATIONS" && !inside && !sawAnimations) { int n; if(!(s>>n) || n<0 || n>1) return fail("Invalid animation setting."); doc.animations=n!=0; sawAnimations=true; }
        else if(version>=3 && tag=="FEEDBACK" && !inside && !sawFeedback) { int n; if(!(s>>n) || n<0 || n>1) return fail("Invalid input feedback setting."); doc.reactive=n!=0; sawFeedback=true; }
        else if(version>=3 && tag=="EMERGENCY" && !inside && !sawEmergency) { if(!(s>>doc.emergency.mods>>doc.emergency.vk)) return fail("Invalid emergency shortcut."); sawEmergency=true; }
        else if(tag=="PROFILE" && !inside) {
            current=Profile{}; legacySteps.clear(); legacyGap=500; legacyLoops=0; sawMacroActive=false;
            if(!(s>>std::quoted(current.name))) return fail("Missing profile name.");
            inside=true;
        }
        else if(tag=="END" && inside && !inMacro && !inMouseMacro) {
            if(version<4 && (!legacySteps.empty() || current.mode==1)) {
                current.macros.push_back(legacyMacro("Imported sequence",legacySteps,legacyGap,legacyLoops)); current.activeMacro=0;
            }
            doc.profiles.push_back(current); inside=false;
            if(doc.profiles.size()>100) return fail("At most 100 profiles are supported.");
        }
        else if(inside && !inMacro && !inMouseMacro && tag=="GLOBAL") { if(!(s>>current.toggle.mods>>current.toggle.vk)) return fail("Invalid toggle shortcut."); }
        else if(inside && !inMacro && !inMouseMacro && tag=="MODE") { if(!(s>>current.mode)) return fail("Invalid mode."); }
        else if(inside && !inMacro && !inMouseMacro && version>=6 && tag=="MODE_ENABLED") { int n; if(!(s>>n) || n<0 || n>1) return fail("Invalid section switch."); current.modeEnabled=n!=0; }
        else if(inside && !inMacro && !inMouseMacro && version<4 && tag=="GAP") { if(!(s>>legacyGap) || legacyGap<0 || legacyGap>3600000) return fail("Invalid cycle gap."); }
        else if(inside && !inMacro && !inMouseMacro && version<4 && tag=="LOOPS") { if(!(s>>legacyLoops) || legacyLoops<0 || legacyLoops>1000000) return fail("Invalid loop count."); }
        else if(inside && !inMacro && !inMouseMacro && version>=4 && tag=="ACTIVE_MACRO") { if(!(s>>current.activeMacro)) return fail("Invalid active macro."); sawMacroActive=true; }
        else if(inside && !inMacro && !inMouseMacro && version>=4 && tag=="MACRO") {
            currentMacro=SequenceMacro{}; if(!(s>>std::quoted(currentMacro.name)>>currentMacro.gap>>currentMacro.loops)) return fail("Invalid macro."); inMacro=true;
            if(version>=9 && !(s>>currentMacro.hotkey.mods>>currentMacro.hotkey.vk)) return fail("Invalid macro hotkey.");
        }
        else if(inside && inMacro && !inMouseMacro && tag=="END_MACRO") {
            current.macros.push_back(currentMacro); if(!sawMacroActive && current.activeMacro==-1) current.activeMacro=0; inMacro=false;
            if(current.macros.size()>100) return fail("At most 100 macros per profile are supported.");
        }
        else if(inside && inMacro && !inMouseMacro && tag=="PRESS") {
            Step step; if(!(s>>step.vk>>step.mods>>step.hold>>step.delay)) return fail("Invalid macro press.");
            if(++presses>50000) return fail("At most 50,000 macro presses are supported across profiles.");
            currentMacro.steps.push_back(step); if(currentMacro.steps.size()>500) return fail("A macro supports at most 500 presses.");
        }
        else if(inside && !inMacro && !inMouseMacro && version>=5 && tag=="FIXED_SAVED") {
            int n; if(!(s>>n) || n<0 || n>1) return fail("Invalid fixed point state."); current.mouse.hasFixedPoint=n!=0;
        }
        else if(inside && !inMacro && !inMouseMacro && version>=5 && tag=="ACTIVE_MOUSE_MACRO") { if(!(s>>current.activeMouseMacro)) return fail("Invalid active mouse macro."); }
        else if(inside && !inMacro && !inMouseMacro && version>=5 && tag=="POINT") {
            SavedPoint point; if(!(s>>std::quoted(point.name)>>point.x>>point.y)) return fail("Invalid saved point."); current.points.push_back(point); if(current.points.size()>100) return fail("At most 100 saved points per profile.");
        }
        else if(inside && !inMacro && !inMouseMacro && version>=5 && tag=="MOUSE_MACRO") {
            currentMouseMacro=MouseMacro{}; if(!(s>>std::quoted(currentMouseMacro.name)>>currentMouseMacro.gap>>currentMouseMacro.loops>>currentMouseMacro.delaySeconds)) return fail("Invalid mouse macro."); inMouseMacro=true;
        }
        else if(inside && inMouseMacro && tag=="MOUSE_STEP") {
            MouseStep step; if(!(s>>step.kind>>step.x>>step.y>>step.button>>step.type>>step.hold>>step.delay>>step.moveMs>>step.pairGap)) return fail("Invalid mouse step.");
            currentMouseMacro.steps.push_back(step); if(currentMouseMacro.steps.size()>500 || ++presses>50000) return fail("Too many saved macro steps.");
        }
        else if(inside && inMouseMacro && tag=="END_MOUSE_MACRO") {
            current.mouseMacros.push_back(currentMouseMacro); if(current.mouseMacros.size()>100) return fail("At most 100 mouse macros per profile."); inMouseMacro=false;
        }
        else if(inside && !inMacro && !inMouseMacro && version>=8 && tag=="MOUSE_RANDOM") {
            int enabled;if(!(s>>enabled>>current.mouse.randomOffsetMs) || enabled<0 || enabled>1) return fail("Invalid random offset.");current.mouse.randomOffset=enabled!=0;
        }
        else if(inside && !inMacro && !inMouseMacro && version>=7 && tag=="MOUSE_TIMING") {
            if(!(s>>current.mouse.timingUnit>>current.mouse.timingValue)) return fail("Invalid mouse rate or interval units.");
        }
        else if(inside && !inMacro && !inMouseMacro && tag=="MOUSE") {
            auto& m=current.mouse; int fixed;
            if(!(s>>m.button>>m.type>>m.interval>>m.hold>>m.pairGap>>m.limit>>fixed>>m.x>>m.y>>m.delaySeconds) || fixed<0 || fixed>1) return fail("Invalid mouse settings.");
            m.fixed=fixed!=0; if(version<7) {m.timingUnit=ClickMilliseconds;m.timingValue=static_cast<double>(m.interval);} if(version<5) m.hasFixedPoint=true;
        }
        else if(inside && !inMacro && !inMouseMacro && tag=="REPEAT") {
            Repeat r; int enabled;
            if(!(s>>r.vk>>r.mods>>r.interval>>r.hold>>enabled>>r.hotkey.mods>>r.hotkey.vk) || enabled<0 || enabled>1) return fail("Invalid repeat rule.");
            if(version>=6) { int n; if(!(s>>n) || n<0 || n>1) return fail("Invalid hold key option."); r.holdForever=n!=0; }
            r.enabled=enabled!=0; current.repeats.push_back(r); if(current.repeats.size()>200) return fail("Too many repeat keys.");
        }
        else if(inside && !inMacro && !inMouseMacro && version<4 && tag=="STEP") {
            Step step; if(!(s>>step.vk>>step.mods>>step.hold>>step.delay) || step.hold<1 || step.hold>3600000 || step.delay<0 || step.delay>3600000) return fail("Invalid legacy step.");
            if(++presses>50000) return fail("At most 50,000 macro presses are supported across profiles.");
            legacySteps.push_back(step); if(legacySteps.size()>500) return fail("Too many steps.");
        }
        else return fail("Unknown or misplaced setting.");
        s>>std::ws; if(!s.eof()) return fail("Unexpected trailing data.");
    }
    if(!header || inside || inMacro || inMouseMacro || doc.profiles.empty() || doc.active<0 || doc.active>=static_cast<int>(doc.profiles.size())) return fail("Incomplete profile file or invalid active profile.");
    auto reason=validateEmergency(doc,doc.emergency); if(!reason.empty()) return fail(reason);
    destination=std::move(doc); error.clear(); return true;
}
} // namespace keyflow
