#include "../src/sequence_recorder.hpp"
#include <cassert>
#include <iostream>
#include <tuple>
using namespace keyflow;
Profile playable(SequenceMacro macro) { Profile p; p.mode=1; p.activeMacro=0; p.macros.push_back(std::move(macro)); return p; }
int main() {
    SequenceRecorder recorder; recorder.begin(1000);
    assert(!recorder.record('Z',true,999));
    recorder.record(0xA2,true,1005); recorder.record('A',true,1017); recorder.record('B',true,1025);
    assert(!recorder.record('A',true,1030));
    recorder.record('A',false,1061); recorder.record(0xA2,false,1090); recorder.record('B',false,1110);
    auto recorded=recorder.finish("Recorded \"flow\"",1500); assert(!recorder.active() && recorded.steps.size()==3);
    assert(recorded.steps[0].vk==0xA2 && recorded.steps[0].delay==0 && recorded.steps[0].hold==85);
    assert(recorded.steps[1].delay==12 && recorded.steps[1].hold==44);
    assert(recorded.steps[2].delay==8 && recorded.steps[2].hold==85 && macroDuration(recorded)==105);
    auto p=playable(recorded); assert(validate(p).empty());
    Scheduler scheduler; scheduler.startSequence(p,0);
    std::vector<std::tuple<Time,int,bool>> trace;
    for(Time now=0;now<=105;++now) { scheduler.tick(now); for(auto e:scheduler.drain()) trace.emplace_back(now,e.vk,e.down); }
    const std::vector<std::tuple<Time,int,bool>> expected={{0,0xA2,true},{12,'A',true},{20,'B',true},{56,'A',false},{85,0xA2,false},{105,'B',false}};
    assert(trace==expected && !scheduler.active() && scheduler.completedLoops()==1 && scheduler.count()==3);
    // Manual and recorded macros use exactly the same timeline representation.
    SequenceMacro manual; manual.name="Manual"; manual.steps=recorded.steps;
    p.macros.push_back(manual); p.activeMacro=1; scheduler.startSequence(p,0); trace.clear();
    for(Time now=0;now<=105;++now) { scheduler.tick(now); for(auto e:scheduler.drain()) trace.emplace_back(now,e.vk,e.down); }
    assert(trace==expected && p.macros[0].name==recorded.name && p.macros[1].name=="Manual");
    // Shared modifier holds remain owned until every overlapping chord releases.
    SequenceMacro chords; chords.steps={{'A',Ctrl,20,0},{'B',Ctrl,40,0}}; p=playable(chords);
    scheduler.startSequence(p,0); scheduler.tick(0); auto e=scheduler.drain(); assert(e.size()==3);
    scheduler.tick(20); e=scheduler.drain(); assert(e.size()==1 && e[0].vk=='A' && !e[0].down);
    scheduler.tick(40); e=scheduler.drain(); assert(e.size()==2 && e[1].vk==0xA2 && !e[1].down && !scheduler.active());
    chords.steps={{'A',0,200,0},{'B',0,30,100}}; p=playable(chords);
    scheduler.startSequence(p,0); scheduler.tick(0); scheduler.drain(); scheduler.pause(10);
    assert(scheduler.drain().size()==1 && scheduler.nextDue()==Never);
    scheduler.resume(1010); scheduler.tick(1099); assert(scheduler.drain().empty());
    scheduler.tick(1100); e=scheduler.drain(); assert(e.size()==1 && e[0].vk=='B');
    scheduler.tick(1130); assert(scheduler.drain().size()==1 && !scheduler.active());
    // A late scheduler wake shifts future intervals instead of a catch-up burst.
    chords.steps={{'A',0,20,0},{'B',0,20,100},{'C',0,20,100}}; p=playable(chords);
    scheduler.startSequence(p,0); scheduler.tick(0); scheduler.drain(); scheduler.tick(10000); e=scheduler.drain();
    assert(e.size()==2 && !e[0].down && e[1].vk=='B' && scheduler.nextDue()==10020);
    scheduler.stop(); assert(scheduler.drain().size()==1);
    // Stop-shortcut modifiers and autorepeat never become extra recorded keys.
    recorder.begin(0); recorder.record('A',true,1); recorder.record('A',false,20);
    recorder.record(0xA2,true,30); recorder.record(0xA0,true,31);
    recorded=recorder.finish("Stop",40,DefaultEmergency); assert(recorded.steps.size()==1);
    recorder.begin(0,2); recorder.record('A',true,1); recorder.record('A',false,1); recorder.record('A',true,1);
    assert(!recorder.needsStop()); recorder.record('A',false,2); assert(recorder.needsStop());
    recorded=recorder.finish("Fast",3); assert(recorded.steps[0].hold==1 && recorded.steps[1].delay==1 && validate(playable(recorded)).empty());
    recorder.begin(0); recorder.record('C',true,1); recorder.cancel(); assert(!recorder.active() && recorder.count()==0);
    // Existing after-release delays convert to identical press-start times.
    Document doc; std::string error;
    assert(parse("KEYFLOW 3\nPROFILE \"Older\"\nMODE 1\nGAP 500\nLOOPS 3\nSTEP 65 0 30 100\nSTEP 66 0 50 200\nEND\n",doc,error));
    const auto* migrated=selectedMacro(doc.profiles[0]); assert(migrated && migrated->steps[1].delay==130 && migrated->gap==700);
    scheduler.startSequence(doc.profiles[0],0); std::vector<Time> starts;
    for(Time now=0;now<=2000;++now) { scheduler.tick(now); for(auto event:scheduler.drain()) if(event.vk=='A' && event.down) starts.push_back(now); }
    assert((starts==std::vector<Time>{0,880,1760}) && !scheduler.active());
    doc.profiles[0]=playable(manual); doc.profiles[0].macros.push_back(recorded); doc.profiles[0].activeMacro=1;
    auto saved=serialize(doc); Document decoded; assert(parse(saved,decoded,error) && serialize(decoded)==saved);
    assert(decoded.profiles[0].macros.size()==2 && decoded.profiles[0].activeMacro==1);
    auto corrupt=saved; auto pos=corrupt.find("PRESS "); assert(pos!=std::string::npos); corrupt.insert(pos,"MACRO \"Nested\" 0 1\n");
    assert(!parse(corrupt,decoded,error) && serialize(decoded)==saved);
    assert(!parse("KEYFLOW 3\nPROFILE \"Overflow\"\nSTEP 65 0 2147483647 3600000\nEND\n",decoded,error));
    manual.steps={{'A',0,100,0},{'A',0,20,10}}; assert(!validate(playable(manual)).empty());
    std::cout<<"PASS sequence macros: exact recording timing, overlapping holds, manual parity, independent macros, loops, pause/stop, legacy migration and transactional persistence\n";
}
