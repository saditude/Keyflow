#include "../src/core.hpp"
#include "../src/motion.hpp"
#include "../src/playback_policy.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
#include <set>
using namespace keyflow;

int main() {
    MouseScheduler s; MouseSettings m; m.delaySeconds=0; m.limit=3;
    std::vector<std::pair<Time,MouseEvent>> trace;
    s.start(m,0);
    for(Time t=0;t<=210;++t) { s.tick(t); for(auto e:s.drain()) trace.push_back({t,e}); }
    assert(!s.active() && s.count()==3 && s.completed()==3 && trace.size()==6);
    assert(trace[0].first==0 && trace[1].first==10 && trace[2].first==100 && trace[5].first==210);
    for(size_t i=0;i<trace.size();++i) assert(trace[i].second.kind==(i%2 ? MouseEvent::Up : MouseEvent::Down));
    // Two double-click actions produce four complete physical clicks.
    m.type=1; m.button=1; m.interval=200; m.limit=2;
    s.start(m,0); trace.clear();
    for(Time t=0;t<=270;++t) { s.tick(t); for(auto e:s.drain()) trace.push_back({t,e}); }
    assert(!s.active() && s.count()==4 && s.completed()==2 && trace.size()==8);
    const Time times[]{0,10,60,70,200,210,260,270};
    for(size_t i=0;i<trace.size();++i) assert(trace[i].first==times[i] && trace[i].second.button==1);
    // Multi-monitor negative coordinates remain signed, with move before down.
    m.fixed=true; m.x=-1430; m.y=250; m.button=2; m.type=0; m.limit=0;
    s.start(m,0); s.tick(0); auto events=s.drain();
    assert(events.size()==2 && events[0].kind==MouseEvent::Move && events[0].x==-1430 && events[0].y==250 && events[1].kind==MouseEvent::Down);
    s.stop(); events=s.drain(); assert(events.size()==1 && events[0].kind==MouseEvent::Up && events[0].button==2);
    // The start countdown is preserved while the editor owns focus.
    m.fixed=false; m.delaySeconds=2;
    s.start(m,100); s.pause(150); assert(s.paused() && s.untilAction(5000)==1950);
    s.tick(10000); assert(s.drain().empty()); s.resume(5150); s.tick(7099); assert(s.drain().empty());
    s.tick(7100); assert(s.drain().size()==1 && s.holding());
    s.pause(7101); events=s.drain(); assert(events.size()==1 && events[0].kind==MouseEvent::Up);
    s.resume(8000); s.tick(8000); assert(s.drain().size()==1); s.stop(); s.drain();
    // A system stall yields an up, never a catch-up burst of clicks.
    m.delaySeconds=0; m.interval=100; s.start(m,0); s.tick(0); s.drain(); s.tick(10000);
    events=s.drain(); assert(events.size()==1 && events[0].kind==MouseEvent::Up && s.nextDue()==10100);
    s.stop(); s.drain();
    // Stress ownership across starts, partial pairs, pauses, and cancelled runs.
    std::mt19937 rng(24680); std::set<int> held; Time now=0;
    for(int i=0;i<50000;++i) {
        now+=rng()%80;
        switch(rng()%8) {
        case 0: s.stop(); break;
        case 1: m.button=rng()%3; m.type=rng()%2; m.interval=200; m.limit=rng()%5; s.start(m,now); break;
        case 2: s.pause(now); break;
        case 3: s.resume(now); break;
        default:s.tick(now);break;
        }
        for(auto e:s.drain()) {
            if(e.kind==MouseEvent::Down) assert(held.insert(e.button).second);
            else if(e.kind==MouseEvent::Up) assert(held.erase(e.button)==1);
        }
        assert(held.size()<=1);
        if(!s.active() || s.paused()) assert(held.empty());
    }
    s.stop(); for(auto e:s.drain()) if(e.kind==MouseEvent::Up) assert(held.erase(e.button)==1); assert(held.empty());
    // Invalid timing and forged imported settings are rejected transactionally.
    m=MouseSettings{}; m.type=1; m.interval=70; assert(!validateMouse(m).empty());
    m=MouseSettings{}; m.button=3; assert(!validateMouse(m).empty());
    m=MouseSettings{}; m.delaySeconds=61; assert(!validateMouse(m).empty());
    Document doc; doc.animations=false; doc.profiles[0].mode=2; doc.profiles[0].mouse.fixed=true; doc.profiles[0].mouse.x=-1700;
    auto saved=serialize(doc); assert(saved.rfind("KEYFLOW 9\n",0)==0);
    Document decoded; std::string error; assert(parse(saved,decoded,error) && serialize(decoded)==saved);
    assert(!decoded.animations && decoded.profiles[0].mouse.x==-1700);
    assert(!parse("KEYFLOW 2\nPROFILE \"bad\"\nMOUSE 0 0 100 10 50 0 2 0 0 2\nEND\n",decoded,error));
    assert(serialize(decoded)==saved);
    assert(parse("KEYFLOW 1\nACTIVE 0\nPROFILE \"Legacy\"\nGLOBAL 0 117\nMODE 0\nREPEAT 65 0 100 20 1 0 0\nEND\n",decoded,error));
    assert(decoded.profiles[0].repeats.size()==1 && decoded.profiles[0].mouse.interval==100 && decoded.animations);
    // Easing is continuous, bounded, monotonic, retargetable, and finite.
    Tween t; t.to(1,0,.2); float previous=0;
    for(int i=0;i<=200;++i) { float v=t.value(i/1000.0); assert(v>=previous && v<=1); previous=v; }
    assert(!t.active(.2) && std::abs(t.value(.2)-1)<.0001f);
    t.restart(0,1,1,.2); float middle=t.value(1.1); t.to(0,1.1,.2); assert(std::abs(t.value(1.1)-middle)<.0001f);
    assert(t.value(1.31)==0 && !t.active(1.31)); t.snap(1); assert(t.value(10)==1 && !t.active(10));
    // Decimal rates, explicit units, long waits, and instant taps retain their
    // meaning when saved and when run without the full-size editor.
    MouseSettings rate;assert(setMouseTiming(rate,12.5,ClickCPS).empty() && rate.interval==80);
    assert(setMouseTiming(rate,1.5,ClickMinutes).empty() && rate.interval==90000);
    assert(setMouseTiming(rate,1.5,ClickHours).empty() && rate.interval==5400000);
    assert(setMouseTiming(rate,168,ClickHours).empty() && rate.interval==MaxMouseInterval);
    assert(!setMouseTiming(rate,169,ClickHours).empty() && !setMouseTiming(rate,0,ClickCPS).empty());
    assert(!setMouseTiming(rate,1001,ClickCPS).empty() && !setMouseTiming(rate,std::numeric_limits<double>::infinity(),ClickSeconds).empty());
    assert(setMouseTiming(rate,1000,ClickCPS).empty() && rate.interval==1 && rate.hold==0 && validateMouse(rate).empty());
    rate.delaySeconds=0;rate.limit=3;s.start(rate,0);
    for(Time time=0;time<3;++time) {s.tick(time);events=s.drain();assert(events.size()==2 && events[0].kind==MouseEvent::Down && events[1].kind==MouseEvent::Up && !s.holding());}
    assert(!s.active() && s.count()==3 && s.completed()==3);
    rate.limit=0;assert(setMouseTiming(rate,750,ClickCPS).empty());s.start(rate,0);
    for(Time time=0;time<1000;++time) {s.tick(time);s.drain();}assert(s.count()==750);s.stop();s.drain();
    rate.type=1;rate.limit=2;assert(setMouseTiming(rate,1000,ClickCPS).empty() && rate.interval==2 && rate.pairGap==1 && validateMouse(rate).empty());
    s.start(rate,0);for(Time time=0;time<4;++time) {s.tick(time);events=s.drain();assert(events.size()==2 && !s.holding());}assert(s.count()==4 && s.completed()==2 && !s.active());
    assert(setMouseTiming(rate,2.5,ClickCPS).empty());doc.profiles[0].mouse=rate;auto rateData=serialize(doc);assert(parse(rateData,decoded,error));
    assert(decoded.profiles[0].mouse.timingUnit==ClickCPS && mouseTimingQuantity(decoded.profiles[0].mouse)==2.5 && decoded.profiles[0].mouse.interval==800 && serialize(decoded)==rateData);
    // Simple duration fields and ordinary fixed-decimal display do not expose
    // converted hour fractions or scientific notation.
    auto parts=splitMouseInterval(5400100);assert(parts.hours==1 && parts.minutes==30 && parts.seconds==0 && parts.milliseconds==100);
    std::int64_t combined=0;assert(joinMouseInterval(parts,combined) && combined==5400100);
    assert(joinMouseInterval({0,0,0,1000},combined) && combined==1000);
    assert(!joinMouseInterval({0,0,0,0},combined) && !joinMouseInterval({169,0,0,0},combined));
    assert(plainMouseNumber(12.5)=="12.5" && plainMouseNumber(100)=="100" && plainMouseNumber(100.0/3600000)=="0.000027778");
    assert(plainMouseNumber(1000.0/MaxMouseInterval).find_first_of("eE")==std::string::npos && mouseIntervalLabel(5400000)=="1 h 30 min");
    MouseSettings varied;varied.hold=0;varied.delaySeconds=0;varied.limit=128;varied.randomOffset=true;varied.randomOffsetMs=40;
    auto collect=[&](std::uint64_t seed) {
        MouseScheduler run;std::vector<Time> times;run.start(varied,0,seed);bool down=false;
        while(run.active()) {auto due=run.nextDue();run.tick(due);for(auto event:run.drain()) {if(event.kind==MouseEvent::Down){assert(!down);down=true;times.push_back(due);}else if(event.kind==MouseEvent::Up){assert(down);down=false;}}}
        assert(!down && times.size()==static_cast<std::size_t>(varied.limit)*(varied.type ? 2 : 1));return times;
    };
    auto variedTimes=collect(1234);assert(variedTimes==collect(1234) && variedTimes!=collect(4321));std::set<Time> gaps;
    for(std::size_t i=1;i<variedTimes.size();++i) {auto gap=variedTimes[i]-variedTimes[i-1];assert(gap>=60 && gap<=140);gaps.insert(gap);}assert(gaps.size()>1);
    varied.randomOffset=false;variedTimes=collect(1234);for(std::size_t i=1;i<variedTimes.size();++i)assert(variedTimes[i]-variedTimes[i-1]==100);
    varied.randomOffset=true;varied.type=1;assert(setMouseTiming(varied,1000,ClickCPS).empty());collect(1234); // clamps offset to fit both clicks
    doc.profiles[0].mouse=varied;auto variedData=serialize(doc);assert(parse(variedData,decoded,error) && decoded.profiles[0].mouse.randomOffset && decoded.profiles[0].mouse.randomOffsetMs==40 && serialize(decoded)==variedData);
    auto legacy7=variedData;legacy7.replace(0,9,"KEYFLOW 7");auto randomLine=legacy7.find("MOUSE_RANDOM ");legacy7.erase(randomLine,legacy7.find('\n',randomLine)-randomLine+1);
    assert(parse(legacy7,decoded,error) && !decoded.profiles[0].mouse.randomOffset && decoded.profiles[0].mouse.interval==2);
    auto corrupt=variedData;randomLine=corrupt.find("MOUSE_RANDOM ");corrupt.replace(randomLine,corrupt.find('\n',randomLine)-randomLine,"MOUSE_RANDOM 2 40");assert(!parse(corrupt,decoded,error));
    // Compact mouse playback depends on the actual destination; keyboard and
    // full-editor playback retain focus protection.
    assert(pauseReasonFor(2,true,true,false,false)==PauseReason::None);
    assert(pauseReasonFor(3,true,true,false,false)==PauseReason::None);
    assert(pauseReasonFor(2,true,false,true,false)==PauseReason::OwnTarget);
    assert(pauseReasonFor(2,true,true,true,true)==PauseReason::OwnTarget);
    assert(pauseReasonFor(2,false,true,false,false)==PauseReason::Editor);
    assert(pauseReasonFor(0,true,true,false,false)==PauseReason::Editor);
    assert(pauseReasonFor(1,true,true,false,false)==PauseReason::Editor);
    assert(pauseReasonFor(2,true,false,false,true)==PauseReason::Activation);
    std::cout<<"PASS: single/double clicks, finite runs, fixed points, delay/pause, balanced stops, 50,000 randomized mouse operations, profile v1/v2 migration, smooth easing\n";
}
