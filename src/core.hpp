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
};
struct Step { int vk = 0; unsigned mods = 0; int hold = 30, delay = 100; };
struct Profile {
    std::string name = "Default";
    Hotkey toggle{0, 0x75}; // F6
    int mode = 0, gap = 500, loops = 0;
    std::vector<Repeat> repeats;
    std::vector<Step> steps;
    MouseSettings mouse;
};
struct Document {
    int active = 0;
    std::vector<Profile> profiles{Profile{}};
    bool animations = true, reactive = true;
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
    if (p.mode < 0 || p.mode > 2 || p.gap < 0 || p.gap > 3600000 || p.loops < 0 || p.loops > 1000000) return "Invalid playback settings.";
    auto mouseError = validateMouse(p.mouse); if (!mouseError.empty()) return mouseError;
    if (p.repeats.size() > 200 || p.steps.size() > 500) return "A profile supports up to 200 repeat keys and 500 sequence steps.";
    if (!validHotkey(emergency)) return "Choose a valid emergency stop hotkey. F12 is reserved by Windows.";
    std::vector<Hotkey> hotkeys{p.toggle, emergency};
    if (p.toggle == emergency) return "The toggle hotkey conflicts with the emergency stop shortcut.";
    std::vector<int> used;
    for (const auto& r : p.repeats) {
        if (!validKey(r.vk) || r.mods > 15 || r.interval < 10 || r.interval > 3600000 || r.hold < 1 || r.hold >= r.interval) return "Repeat interval must be 10 to 3,600,000 ms, with a shorter hold of at least 1 ms.";
        if (std::find(used.begin(), used.end(), r.vk) != used.end()) return "Each keyboard key can have only one repeat rule.";
        used.push_back(r.vk);
        if (!validHotkey(r.hotkey, true)) return "Choose a valid per-key hotkey (F12 is reserved by Windows).";
        if (r.hotkey.vk) {
            if (std::find(hotkeys.begin(), hotkeys.end(), r.hotkey) != hotkeys.end()) return "Two actions cannot share the same hotkey.";
            hotkeys.push_back(r.hotkey);
        }
    }
    auto conflicts = [&](int vk, unsigned mods) {
        auto keys = chord(vk, mods);
        for (auto h : hotkeys) if (std::find(keys.begin(), keys.end(), h.vk) != keys.end()) return true;
        return false;
    };
    for (const auto& r : p.repeats) if (conflicts(r.vk, r.mods)) return "An output key is also used as a control hotkey. Remap that hotkey first.";
    for (const auto& s : p.steps) {
        if (!validKey(s.vk) || s.mods > 15 || s.hold < 1 || s.hold > 3600000 || s.delay < 0 || s.delay > 3600000) return "Step hold must be 1 to 3,600,000 ms; delay must be 0 to 3,600,000 ms.";
        if (conflicts(s.vk, s.mods)) return "A sequence output key is also used as a control hotkey. Remap that hotkey first.";
    }
    return {};
}
inline std::string validateEmergency(const Document& doc, Hotkey emergency) {
    if (!validHotkey(emergency)) return "Choose a valid emergency stop hotkey. F12 is reserved by Windows.";
    for (const auto& p : doc.profiles) {
        auto error = validate(p, emergency);
        if (!error.empty()) return "Profile \"" + p.name + "\": " + error;
    }
    return {};
}

// Deterministic scheduler: no platform calls, clock, sleeping, or input hooks.
// The owner supplies a monotonic millisecond clock and delivers returned events.
class Scheduler {
    struct Running { Repeat rule; bool holding = false; Time due = 0; Time nextPress = 0; };
    std::map<int, Running> running_;
    std::map<int, int> references_;
    std::vector<Step> sequence_;
    bool sequenceActive_ = false, sequenceHolding_ = false, paused_ = false;
    int position_ = 0, completed_ = 0, loopLimit_ = 0, gap_ = 0;
    Time sequenceDue_ = Never;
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
    void advanceSequence(Time now) {
        int delay = sequence_[position_].delay;
        sequenceHolding_ = false;
        if (++position_ == static_cast<int>(sequence_.size())) {
            position_ = 0; ++completed_;
            if (loopLimit_ && completed_ >= loopLimit_) { sequenceActive_ = false; sequenceDue_ = Never; return; }
            delay += gap_;
        }
        sequenceDue_ = now + delay;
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
        // Release non-modifiers before modifiers, including shared modifiers.
        for (const auto& item : references_) if (!isModifier(item.first)) output_.push_back({item.first, false});
        for (const auto& item : references_) if (isModifier(item.first)) output_.push_back({item.first, false});
        references_.clear(); running_.clear(); sequence_.clear();
        sequenceActive_ = sequenceHolding_ = paused_ = false; sequenceDue_ = Never;
    }
    void startRepeats(const std::vector<Repeat>& rules, Time now) {
        stop(); count_ = 0; completed_ = 0;
        for (const auto& r : rules) if (r.enabled) running_[r.vk] = {r, false, now, now};
    }
    void toggleRepeat(const Repeat& r, Time now) {
        if (sequenceActive_) stop();
        auto it = running_.find(r.vk);
        if (it != running_.end()) {
            if (it->second.holding) release(r.vk, r.mods);
            running_.erase(it);
        } else {
            if (!active()) { count_ = 0; paused_ = false; }
            running_[r.vk] = {r, false, now, now};
        }
    }
    void startSequence(const Profile& p, Time now) {
        stop(); count_ = 0; completed_ = 0; position_ = 0;
        sequence_ = p.steps; gap_ = p.gap; loopLimit_ = p.loops;
        sequenceActive_ = !sequence_.empty(); sequenceDue_ = sequenceActive_ ? now : Never;
    }
    void pause(Time now) {
        if (paused_) return;
        for (auto& item : running_) if (item.second.holding) { release(item.first, item.second.rule.mods); item.second.holding = false; }
        if (sequenceActive_ && sequenceHolding_) { release(sequence_[position_].vk, sequence_[position_].mods); advanceSequence(now); }
        paused_ = true;
    }
    void resume(Time now) {
        if (!paused_) return;
        for (auto& item : running_) item.second.due = item.second.nextPress = now;
        if (sequenceActive_) sequenceDue_ = now;
        paused_ = false;
    }
    void tick(Time now) {
        if (paused_) return;
        for (auto& item : running_) {
            auto& r = item.second;
            if (r.due > now) continue;
            if (r.holding) {
                release(r.rule.vk, r.rule.mods); r.holding = false;
                // Skip missed repetitions instead of issuing a catch-up burst.
                if (r.nextPress <= now) r.nextPress += ((now - r.nextPress) / r.rule.interval + 1) * r.rule.interval;
                r.due = r.nextPress;
            } else {
                acquire(r.rule.vk, r.rule.mods); r.holding = true;
                r.nextPress = now + r.rule.interval; r.due = now + r.rule.hold;
            }
        }
        if (sequenceActive_ && sequenceDue_ <= now) {
            auto s = sequence_[position_];
            if (sequenceHolding_) { release(s.vk, s.mods); advanceSequence(now); }
            else { acquire(s.vk, s.mods); sequenceHolding_ = true; sequenceDue_ = now + s.hold; }
        }
    }
    Time nextDue() const {
        if (paused_) return Never;
        Time due = sequenceActive_ ? sequenceDue_ : Never;
        for (const auto& item : running_) due = std::min(due, item.second.due);
        return due;
    }
};

inline std::string serialize(const Document& doc) {
    std::ostringstream s; s << "KEYFLOW 3\nACTIVE " << doc.active << "\nANIMATIONS " << doc.animations
        << "\nFEEDBACK " << doc.reactive << "\nEMERGENCY " << doc.emergency.mods << ' ' << doc.emergency.vk << '\n';
    for (const auto& p : doc.profiles) {
        s << "PROFILE " << std::quoted(p.name) << "\nGLOBAL " << p.toggle.mods << ' ' << p.toggle.vk
          << "\nMODE " << p.mode << "\nGAP " << p.gap << "\nLOOPS " << p.loops << '\n';
        const auto& m = p.mouse;
        s << "MOUSE " << m.button << ' ' << m.type << ' ' << m.interval << ' ' << m.hold << ' ' << m.pairGap << ' ' << m.limit << ' ' << m.fixed << ' ' << m.x << ' ' << m.y << ' ' << m.delaySeconds << '\n';
        for (const auto& r : p.repeats) s << "REPEAT " << r.vk << ' ' << r.mods << ' ' << r.interval << ' ' << r.hold << ' ' << r.enabled << ' ' << r.hotkey.mods << ' ' << r.hotkey.vk << '\n';
        for (const auto& a : p.steps) s << "STEP " << a.vk << ' ' << a.mods << ' ' << a.hold << ' ' << a.delay << '\n';
        s << "END\n";
    }
    return s.str();
}
inline bool parse(const std::string& text, Document& destination, std::string& error) {
    if (text.size() > MaxConfigBytes) { error = "Profile file exceeds 16 MB."; return false; }
    Document doc; doc.profiles.clear(); Profile current; bool inside = false, sawHeader = false, sawActive = false, sawAnimations = false, sawFeedback = false, sawEmergency = false;
    int version = 0;
    std::istringstream input(text); std::string line; int lineNumber = 0;
    auto fail = [&](const std::string& reason) { error = "Line " + std::to_string(lineNumber) + ": " + reason; return false; };
    while (std::getline(input, line)) {
        ++lineNumber; std::istringstream s(line); std::string tag; if (!(s >> tag)) continue;
        if (!sawHeader) { if (tag != "KEYFLOW" || !(s >> version) || version < 1 || version > 3) return fail("Unsupported Keyflow profile format."); sawHeader = true; }
        else if (tag == "ACTIVE" && !inside && !sawActive) { if (!(s >> doc.active)) return fail("Invalid active profile."); sawActive = true; }
        else if (tag == "ANIMATIONS" && !inside && !sawAnimations) { int enabled; if (!(s >> enabled) || enabled < 0 || enabled > 1) return fail("Invalid animation setting."); doc.animations = enabled == 1; sawAnimations = true; }
        else if (version >= 3 && tag == "FEEDBACK" && !inside && !sawFeedback) { int enabled; if (!(s >> enabled) || enabled < 0 || enabled > 1) return fail("Invalid input feedback setting."); doc.reactive = enabled == 1; sawFeedback = true; }
        else if (version >= 3 && tag == "EMERGENCY" && !inside && !sawEmergency) { if (!(s >> doc.emergency.mods >> doc.emergency.vk)) return fail("Invalid emergency stop shortcut."); sawEmergency = true; }
        else if (tag == "PROFILE" && !inside) { current = Profile{}; if (!(s >> std::quoted(current.name))) return fail("Missing profile name."); inside = true; }
        else if (tag == "END" && inside) {
            doc.profiles.push_back(current); inside = false;
            if (doc.profiles.size() > 100) return fail("At most 100 profiles are supported.");
        }
        else if (inside && tag == "GLOBAL") { if (!(s >> current.toggle.mods >> current.toggle.vk)) return fail("Invalid toggle hotkey."); }
        else if (inside && tag == "MODE") { if (!(s >> current.mode)) return fail("Invalid mode."); }
        else if (inside && tag == "GAP") { if (!(s >> current.gap)) return fail("Invalid cycle gap."); }
        else if (inside && tag == "LOOPS") { if (!(s >> current.loops)) return fail("Invalid loop count."); }
        else if (inside && tag == "MOUSE") {
            auto& m = current.mouse; int fixed;
            if (!(s >> m.button >> m.type >> m.interval >> m.hold >> m.pairGap >> m.limit >> fixed >> m.x >> m.y >> m.delaySeconds) || fixed < 0 || fixed > 1) return fail("Invalid mouse settings.");
            m.fixed = fixed == 1;
        }
        else if (inside && tag == "REPEAT") {
            Repeat r; int enabled;
            if (!(s >> r.vk >> r.mods >> r.interval >> r.hold >> enabled >> r.hotkey.mods >> r.hotkey.vk) || enabled < 0 || enabled > 1) return fail("Invalid repeat rule.");
            r.enabled = enabled == 1; current.repeats.push_back(r);
            if (current.repeats.size() > 200) return fail("Too many repeat keys.");
        }
        else if (inside && tag == "STEP") { Step a; if (!(s >> a.vk >> a.mods >> a.hold >> a.delay)) return fail("Invalid step."); current.steps.push_back(a); if (current.steps.size() > 500) return fail("Too many steps."); }
        else return fail("Unknown or misplaced setting.");
        s >> std::ws; if (!s.eof()) return fail("Unexpected trailing data.");
    }
    if (!sawHeader || inside || doc.profiles.empty() || doc.active < 0 || doc.active >= static_cast<int>(doc.profiles.size())) return fail("Incomplete profile file or invalid active profile.");
    auto reason = validateEmergency(doc,doc.emergency); if (!reason.empty()) return fail(reason);
    destination = std::move(doc); error.clear(); return true;
}
} // namespace keyflow
