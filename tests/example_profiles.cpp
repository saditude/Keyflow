#include "../src/core.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    assert(argc == 5);
    for (int i = 1; i < argc; ++i) {
        std::ifstream file(argv[i], std::ios::binary);
        assert(file.good());
        std::string data{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        keyflow::Document doc;
        std::string error;
        assert(keyflow::parse(data, doc, error));
        assert(doc.profiles.size() == 1);
        assert(keyflow::validate(doc.profiles[0]).empty());
        const auto& p = doc.profiles[0];
        if (i == 1) {
            assert(p.mode == 0 && p.repeats.size() == 3);
            assert(p.repeats[0].interval == 100 && p.repeats[1].interval == 1000 && p.repeats[2].interval == 500);
        } else if (i == 2) {
            const auto* macro=keyflow::selectedMacro(p);
            assert(p.mode==1 && macro && macro->steps.size()==2 && macro->loops==3 && macro->gap==700 && macro->steps[1].delay==130);
            keyflow::Scheduler scheduler;
            scheduler.startSequence(p, 0);
            for (keyflow::Time t = 0; t < 5000 && scheduler.active(); ++t) {
                scheduler.tick(t);
                scheduler.drain();
            }
            assert(!scheduler.active() && scheduler.count() == 6 && scheduler.completedLoops() == 3);
        } else if(i==3) {
            assert(p.mode == 2 && p.mouse.limit == 10 && p.mouse.delaySeconds == 2);
            keyflow::MouseScheduler scheduler; scheduler.start(p.mouse,0);
            for(keyflow::Time t=0;t<5000 && scheduler.active();++t) { scheduler.tick(t); scheduler.drain(); }
            assert(!scheduler.active() && scheduler.count()==10 && scheduler.completed()==10);
        } else {
            assert(p.mode==3 && p.points.size()==2 && p.mouseMacros.size()==1 && p.activeMouseMacro==0);
            keyflow::MouseMacroScheduler scheduler; scheduler.start(p.mouseMacros[0],0,0,0);
            for(keyflow::Time t=0;t<5000 && scheduler.active();++t) { scheduler.tick(t); scheduler.drain(); }
            assert(!scheduler.active() && scheduler.count()==2 && scheduler.completed()==3);
        }
    }
    std::cout << "PASS: four sample profiles parse; finite keyboard, autoclicker and mouse-path examples complete\n";
}
