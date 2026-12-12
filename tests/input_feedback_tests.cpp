#include "../src/core.hpp"
#include "../src/input_feedback.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace keyflow;
int main() {
    InputFeedback feedback;
    assert(!feedback.set(0,true,0,true) && !feedback.set(400,true,0,true));
    assert(feedback.set('A',true,0,true) && feedback.held('A'));
    assert(!feedback.set('A',true,.01,true));
    assert(feedback.value('A',.06,true)==1 && !feedback.active(.06));
    assert(feedback.set('A',false,.07,true) && !feedback.held('A'));
    float previous=feedback.value('A',.07,true);
    for(int i=70;i<260;++i) { float value=feedback.value('A',i/1000.0,true); assert(value<=previous+.00001f && value>=0); previous=value; }
    assert(!feedback.active(.26) && feedback.value('A',.26,true)==0);
    feedback.set('B',true,1,true); feedback.set('B',false,1.001,true);
    assert(feedback.value('B',1.002,true)>.5f);
    feedback.set(1,true,2,true); feedback.set(2,true,2,true);
    assert(feedback.held(1) && feedback.held(2));
    feedback.set(1,false,2.01,true); assert(!feedback.held(1) && feedback.held(2));
    feedback.pulse(FeedbackWheel,2.02,true); assert(feedback.value(FeedbackWheel,2.03,true)>.5f);
    feedback.clear(); assert(!feedback.active(2.04) && !feedback.held(2));
    feedback.set(0x10D,true,3,false); assert(feedback.value(0x10D,3,false)==1 && !feedback.active(3));
    feedback.set(0x10D,false,3.01,false); assert(feedback.value(0x10D,3.01,false)==0 && !feedback.active(3.01));

    Document doc; doc.emergency={Ctrl|Alt,0x87}; doc.reactive=false;
    doc.profiles[0].toggle={Shift,0x86}; doc.profiles.push_back(Profile{});
    assert(validateEmergency(doc,doc.emergency).empty());
    assert(!validateEmergency(doc,doc.profiles[0].toggle).empty());
    assert(!validateEmergency(doc,doc.profiles[1].toggle).empty());
    doc.profiles[1].repeats={{'A',0,100,20,true,{Ctrl,0x85}}};
    assert(!validateEmergency(doc,{Ctrl,0x85}).empty());
    assert(!validateEmergency(doc,{0,'A'}).empty());
    assert(!validateEmergency(doc,{0,0x7B}).empty());
    std::string saved=serialize(doc),error; Document decoded;
    assert(saved.rfind("KEYFLOW 7\n",0)==0 && parse(saved,decoded,error));
    assert(decoded.emergency==doc.emergency && !decoded.reactive && serialize(decoded)==saved);
    std::string bad=saved; auto at=bad.find("EMERGENCY 3 135"); assert(at!=std::string::npos);
    bad.replace(at,15,"EMERGENCY 4 134");
    assert(!parse(bad,decoded,error) && serialize(decoded)==saved);
    assert(!parse("KEYFLOW 3\nFEEDBACK 2\nPROFILE \"bad\"\nEND\n",decoded,error));
    assert(parse("KEYFLOW 2\nANIMATIONS 0\nPROFILE \"Previous\"\nEND\n",decoded,error));
    assert(decoded.emergency==DefaultEmergency && decoded.reactive && !decoded.animations);
    assert(parse("KEYFLOW 1\nPROFILE \"Legacy\"\nEND\n",decoded,error));
    assert(decoded.emergency==DefaultEmergency && decoded.reactive);
    std::cout<<"PASS input feedback and shortcuts: brief taps, held keys/buttons, wheel, reduced motion, idle settling, all-profile conflicts, format 1/2/3 migration\n";
}
