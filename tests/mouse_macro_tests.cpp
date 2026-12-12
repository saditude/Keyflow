#include "../src/core.hpp"
#include <cassert>
#include <iostream>
#include <random>
#include <set>
using namespace keyflow;
int main() {
    MouseMacro macro; macro.delaySeconds=0; macro.steps={{0,100,200,0,0,20,10,0,50}};
    MouseMacroScheduler scheduler; scheduler.start(macro,0,0,0); scheduler.tick(9); assert(scheduler.drain().empty());
    scheduler.tick(10); auto events=scheduler.drain(); assert(events.size()==2 && events[0].kind==MouseEvent::Move && events[0].x==100 && events[1].kind==MouseEvent::Down);
    scheduler.tick(30); events=scheduler.drain(); assert(events.size()==1 && events[0].kind==MouseEvent::Up && !scheduler.active() && scheduler.count()==1 && scheduler.completed()==1);
    // Move-only steps interpolate with an ease and never press a mouse button.
    macro.steps={{1,100,-100,0,0,10,0,100,50}}; scheduler.start(macro,0,0,0); scheduler.tick(0); assert(scheduler.drain().empty());
    scheduler.tick(25); events=scheduler.drain(); assert(events.size()==1 && events[0].x==16 && events[0].y==-16);
    scheduler.tick(100); events=scheduler.drain(); assert(events.size()==1 && events[0].x==100 && events[0].y==-100 && scheduler.count()==0 && scheduler.completed()==1 && !scheduler.active());
    // Double click phases, wait after completion, loops, and a bounded late tick.
    macro.gap=50; macro.loops=2; macro.steps={{0,1,2,1,1,10,0,0,20},{0,3,4,2,0,10,30,0,20}};
    scheduler.start(macro,0,0,0); scheduler.tick(0); assert(scheduler.drain().size()==2);
    scheduler.tick(10); assert(scheduler.drain().size()==1); scheduler.tick(30); assert(scheduler.drain().size()==1); scheduler.tick(40); assert(scheduler.drain().size()==1 && scheduler.nextDue()==70);
    scheduler.tick(10000); events=scheduler.drain(); assert(events.size()==2 && scheduler.count()==3 && scheduler.nextDue()==10010);
    scheduler.tick(10010); scheduler.drain(); assert(scheduler.nextDue()==10060);
    scheduler.tick(10060); assert(scheduler.drain().empty()); scheduler.tick(10060); assert(scheduler.drain().size()==2);
    scheduler.stop(); assert(scheduler.drain().size()==1 && !scheduler.active());
    // Pausing releases an in-flight click and does not replay that down.
    macro.loops=1; scheduler.start(macro,0,0,0); scheduler.tick(0); scheduler.drain(); scheduler.pause(5);
    events=scheduler.drain(); assert(events.size()==1 && events[0].kind==MouseEvent::Up && scheduler.paused());
    scheduler.tick(10000); assert(scheduler.drain().empty()); scheduler.resume(10000); scheduler.tick(10029); assert(scheduler.drain().empty()); scheduler.tick(10030);
    events=scheduler.drain(); assert(events.size()==2 && events[1].button==2 && scheduler.count()==2); scheduler.stop(); scheduler.drain();
    MouseRecorder recorder; recorder.begin(100);
    assert(recorder.record(0,true,-400,80,110)); assert(!recorder.record(1,true,3,4,115));
    assert(recorder.record(0,false,-400,80,140)); assert(recorder.record(2,true,800,400,190)); assert(recorder.record(2,false,800,400,240));
    auto recording=recorder.finish("Recorded path",250); assert(recording.steps.size()==2 && recording.steps[0].delay==0 && recording.steps[0].hold==30 && recording.steps[0].x==-400 && recording.steps[1].delay==50 && recording.steps[1].hold==50 && !recorder.active());
    recorder.begin(0); for(int i=0;i<500;++i) { assert(recorder.record(0,true,i,i,i*20)); assert(recorder.record(0,false,i,i,i*20+10)); } assert(recorder.full() && !recorder.record(0,true,0,0,10001)); recorder.cancel();
    Document document; assert(!document.tray); document.tray=true; auto& profile=document.profiles[0]; profile.mode=3;
    profile.mouseMacros={recording,macro}; profile.activeMouseMacro=1; profile.points={{"Left screen",-400,80},{"Origin",0,0}};
    profile.mouse.fixed=false; profile.mouse.hasFixedPoint=true; profile.mouse.x=-400; profile.mouse.y=80;
    auto data=serialize(document); Document decoded; std::string error;
    assert(data.rfind("KEYFLOW 5\n",0)==0 && parse(data,decoded,error) && serialize(decoded)==data && decoded.tray && decoded.profiles[0].mouse.hasFixedPoint);
    auto prior=serialize(decoded);
    assert(!parse("KEYFLOW 5\nTRAY 2\nPROFILE \"a\"\nEND\n",decoded,error));
    assert(!parse("KEYFLOW 5\nPROFILE \"a\"\nMOUSE_MACRO \"x\" 1 1 0\nMOUSE_STEP 0 100001 1 0 0 10 0 0 50\nEND_MOUSE_MACRO\nEND\n",decoded,error));
    assert(!parse("KEYFLOW 5\nPROFILE \"a\"\nMOUSE_MACRO \"x\" 1 1 0\nEND\n",decoded,error));
    assert(serialize(decoded)==prior);
    assert(parse("KEYFLOW 4\nPROFILE \"Old\"\nMOUSE 0 0 100 10 50 0 0 -120 50 2\nEND\n",decoded,error));
    assert(!decoded.tray && decoded.profiles[0].mouse.hasFixedPoint && decoded.profiles[0].mouse.x==-120);
    std::mt19937 random(817); std::set<int> held; std::int64_t clock=0;
    auto check=[&] { for(const auto& event:scheduler.drain()) { if(event.kind==MouseEvent::Down) assert(held.insert(event.button).second); if(event.kind==MouseEvent::Up) assert(held.erase(event.button)==1); } if(!scheduler.active()) assert(held.empty()); };
    macro.loops=0; macro.steps.push_back({1,-200,90,0,0,10,10,100,50});
    for(int i=0;i<20000;++i) { clock+=random()%100; switch(random()%10) { case 0:scheduler.start(macro,clock,1,1);break; case 1:scheduler.stop();break; case 2:scheduler.pause(clock);break; case 3:scheduler.resume(clock);break; default:scheduler.tick(clock);break; } check(); }
    scheduler.stop(); check(); assert(held.empty());
    std::cout<<"PASS mouse macros: eased movement, click phases, deadlines, loops, pause/stop releases, click recording, named points, tray preferences, format-5 round trip, old data migration and 20,000 randomized operations\n";
}
