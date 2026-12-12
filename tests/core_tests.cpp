#include "../src/core.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <set>
using namespace keyflow;
int main() {
    Scheduler s;
    Repeat a{65, 0, 100, 20, true, {}};
    Repeat b{66, 0, 250, 40, true, {}};
    s.startRepeats({a, b}, 0); s.tick(0);
    auto e = s.drain(); assert(e.size() == 2 && e[0].down && e[1].down);
    s.tick(20); e = s.drain(); assert(e.size() == 1 && e[0].vk == 65 && !e[0].down);
    s.tick(40); e = s.drain(); assert(e.size() == 1 && e[0].vk == 66 && !e[0].down);
    s.tick(100); e = s.drain(); assert(e.size() == 1 && e[0].vk == 65 && e[0].down);
    s.tick(120); s.drain(); s.tick(200); s.drain(); s.tick(220); s.drain();
    s.tick(250); e = s.drain(); assert(e.size() == 1 && e[0].vk == 66 && e[0].down);
    s.stop(); e = s.drain(); assert(e.size() == 1 && !e[0].down && !s.active());
    // Stalled scheduling never floods the destination with overdue presses.
    s.startRepeats({a}, 0); s.tick(0); s.drain(); s.tick(10000); e = s.drain();
    assert(e.size() == 1 && !e[0].down && s.nextDue() == 10100);
    // Concurrent chords retain shared modifiers until the last owner releases.
    a.mods = b.mods = Ctrl; s.startRepeats({a, b}, 0); s.tick(0); e = s.drain();
    assert(e.size() == 3 && e[0].vk == 0xA2);
    s.tick(20); e = s.drain(); assert(e.size() == 1 && e[0].vk == 65);
    s.tick(40); e = s.drain(); assert(e.size() == 2 && e[1].vk == 0xA2 && !e[1].down);
    s.stop(); s.drain();
    // A finite sequence respects step holds, after-delays, and cycle gaps.
    Profile p; p.mode=1; p.activeMacro=0; p.macros={legacyMacro("Test",{{65,0,10,20},{66,Shift,10,30}},100,2)};
    s.startSequence(p, 0); s.tick(0); assert(s.drain().size() == 1);
    s.tick(10); assert(s.drain().size() == 1 && s.nextDue() == 30);
    s.tick(30); assert(s.drain().size() == 2); s.tick(40); assert(s.drain().size() == 2 && s.nextDue() == 170);
    s.tick(170); s.drain(); s.tick(180); s.drain(); s.tick(200); s.drain(); s.tick(210); s.drain();
    assert(!s.active() && s.count() == 4 && s.completedLoops() == 2);
    // Pausing releases held keys, and elapsed wall time does not emit input.
    a.mods = 0; s.startRepeats({a}, 0); s.tick(0); s.drain(); s.pause(5);
    e = s.drain(); assert(e.size() == 1 && !e[0].down && s.nextDue() == Never);
    s.tick(10000); assert(s.drain().empty()); s.resume(10000); s.tick(10000); assert(s.drain().size() == 1);
    s.stop(); assert(s.drain().size() == 1);
    // One per-key toggle does not stop a different active repeat.
    s.toggleRepeat(a, 0); s.toggleRepeat(b, 0); assert(s.activeKeys() == 2);
    s.tick(0); s.drain(); s.toggleRepeat(a, 1); assert(!s.repeating(65) && s.repeating(66));
    e = s.drain(); assert(e.size() == 1 && !e[0].down); s.stop(); s.drain();
    // Profiles round-trip exactly, including Unicode and quoted names.
    Document doc; doc.profiles[0].name = "Tyler \"test\" \xE2\x98\x85";
    doc.profiles[0].repeats = {a, b}; doc.profiles.push_back(p); doc.active = 1;
    auto saved = serialize(doc); Document loaded; std::string error;
    assert(parse(saved, loaded, error) && serialize(loaded) == saved);
    const auto original = serialize(loaded);
    assert(!parse("KEYFLOW 99\n", loaded, error) && serialize(loaded) == original);
    assert(!parse("KEYFLOW 1\nPROFILE \"a\"\nREPEAT 65 0 10 10 1 0 0\nEND\n", loaded, error));
    assert(!parse("KEYFLOW 1\nPROFILE \"a\"\nSTEP 65 0 10 0 oops\nEND\n", loaded, error));
    assert(!parse("KEYFLOW 1\nACTIVE -1\nPROFILE \"a\"\nEND\n", loaded, error));
    Profile conflict; conflict.repeats = {{0x75, 0, 100, 20, true, {}}}; assert(!validate(conflict).empty());
    conflict = Profile{}; conflict.toggle = {0, 0x7B}; assert(!validate(conflict).empty());
    conflict = Profile{}; conflict.repeats = {a, b}; conflict.repeats[0].hotkey = {0, 0x76}; conflict.repeats[1].hotkey = {0, 0x76}; assert(!validate(conflict).empty());
    // Long runs maintain exact independent press counts under a regular clock.
    a.mods = b.mods = 0; s.startRepeats({a, b}, 0);
    for (Time t = 0; t < 100000; ++t) { s.tick(t); s.drain(); }
    assert(s.count() == 1400); s.stop(); s.drain();
    // Exercise ownership invariants across mixed starts, toggles, stops, pauses,
    // delayed ticks, and simultaneous chords. Every emitted down gets one up.
    std::mt19937 rng(123456); std::set<int> held; Time clock=0;
    p.macros[0].steps={{65,Ctrl,200,0},{66,Ctrl,100,5},{67,Shift,300,7}}; p.macros[0].loops=0;
    auto checkEvents=[&] {
        for(auto ev:s.drain()) {
            if(ev.down) assert(held.insert(ev.vk).second);
            else assert(held.erase(ev.vk)==1);
        }
    };
    for(int i=0;i<50000;++i) {
        clock+=rng()%100;
        switch(rng()%12) {
        case 0:s.stop();break;
        case 1:s.startRepeats({a,b},clock);break;
        case 2:s.startSequence(p,clock);break;
        case 3:s.pause(clock);break;
        case 4:s.resume(clock);break;
        case 5:s.toggleRepeat(a,clock);break;
        case 6:s.toggleRepeat(b,clock);break;
        default:s.tick(clock);break;
        }
        checkEvents();
        if(!s.active()) assert(held.empty());
    }
    s.stop(); checkEvents(); assert(held.empty());
    // Long numeric strings and truncated input never mutate a loaded document.
    assert(!parse("KEYFLOW 1\nPROFILE \"a\"\nREPEAT 65 0 9999999999999999999999999 20 1 0 0\nEND\n",loaded,error));
    assert(!parse("KEYFLOW 1\nPROFILE \"a\"\nGLOBAL 0 269\nEND\n",loaded,error));
    assert(!parse(std::string(MaxConfigBytes+1,'x'),loaded,error));
    assert(serialize(loaded)==original);
    // Sustained keys send a single down, sleep until paused/stopped, and share
    // modifier ownership with repeating rules without extra ups or downs.
    Repeat sustained{'H',Ctrl,100,20,true,{},true};
    s.startRepeats({sustained},0);s.tick(0);e=s.drain();assert(e.size()==2 && e[0].down && e[1].down && s.nextDue()==Never);
    s.tick(10000000);assert(s.drain().empty() && s.active() && s.count()==1);
    s.pause(10000001);e=s.drain();assert(e.size()==2 && !e[0].down && !e[1].down);
    s.resume(10000002);s.tick(10000002);assert(s.drain().size()==2 && s.count()==2);
    s.toggleRepeat(sustained,10000003);e=s.drain();assert(e.size()==2 && !e[0].down && !e[1].down && !s.active());
    Repeat tapping{'J',Ctrl,100,20,true,{}};
    s.startRepeats({sustained,tapping},0);s.tick(0);e=s.drain();assert(e.size()==3);
    s.tick(20);e=s.drain();assert(e.size()==1 && e[0].vk=='J' && !e[0].down);
    s.toggleRepeat(sustained,21);e=s.drain();assert(e.size()==2 && !e[0].down && !e[1].down);
    s.stop();assert(s.drain().empty());
    Document heldDoc;heldDoc.compact=true;heldDoc.profiles[0].modeEnabled=false;heldDoc.profiles[0].repeats={sustained};
    auto heldData=serialize(heldDoc);Document heldDecoded;assert(parse(heldData,heldDecoded,error) && serialize(heldDecoded)==heldData && heldDecoded.compact && !heldDecoded.profiles[0].modeEnabled && heldDecoded.profiles[0].repeats[0].holdForever);
    assert(parse("KEYFLOW 5\nPROFILE \"Legacy\"\nREPEAT 65 0 100 20 1 0 0\nEND\n",heldDecoded,error));
    assert(!heldDecoded.compact && heldDecoded.profiles[0].modeEnabled && !heldDecoded.profiles[0].repeats[0].holdForever);
    std::cout << "PASS: independent timing, holds/releases, missed deadlines, shared modifiers, sequence loops, pause/resume, per-key toggles, profile round-trip, corrupt input, hotkey conflicts, 100-second run, 50,000 randomized scheduler operations\n";
}
