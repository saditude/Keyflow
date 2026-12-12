#pragma once

void loadMouseMacroEditor() {
    loadingEditor=true; editMouseStep=MouseStep{};
    if(hasMouseMacro() && selectedMouseStep>=0 && selectedMouseStep<static_cast<int>(mouseSequence().steps.size())) editMouseStep=mouseSequence().steps[selectedMouseStep];
    else if(profile().mouse.hasFixedPoint) { editMouseStep.x=profile().mouse.x; editMouseStep.y=profile().mouse.y; }
    setNumber(editPointX,editMouseStep.x); setNumber(editPointY,editMouseStep.y);
    setNumber(editInterval,editMouseStep.delay); setNumber(editHold,editMouseStep.hold); setNumber(editMoveTime,editMouseStep.moveMs); setNumber(editMouseGap,editMouseStep.pairGap);
    setNumber(editGap,hasMouseMacro() ? mouseSequence().gap : 500); setNumber(editLoops,hasMouseMacro() ? mouseSequence().loops : 1); setNumber(editMouseDelay,hasMouseMacro() ? mouseSequence().delaySeconds : 2);
    loadingEditor=false; editorDirty=false; redraw();
}
bool saveMouseMacroOptions() {
    if(!hasMouseMacro() || mouseRecorder.active()) return true;
    bool ok=true; int gap=number(editGap,ok,0,7200000),loops=number(editLoops,ok,0,1000000),delay=number(editMouseDelay,ok,0,60);
    if(!ok) { toast(L"Cycle gap: 0–7,200,000 ms. Loops: 0–1,000,000. Start delay: 0–60 seconds.",true); return false; }
    mouseSequence().gap=gap; mouseSequence().loops=loops; mouseSequence().delaySeconds=delay; save(); return true;
}
bool applyMouseMacroEditor(bool announce) {
    if(!hasMouseMacro()) { toast(L"Create or record a mouse macro first.",true); return false; }
    stop(); bool ok=true; auto step=editMouseStep;
    step.x=number(editPointX,ok,-100000,100000); step.y=number(editPointY,ok,-100000,100000);
    step.delay=number(editInterval,ok,0,7200000); step.hold=number(editHold,ok,1,3600000); step.moveMs=number(editMoveTime,ok,0,60000); step.pairGap=number(editMouseGap,ok,1,1000);
    if(!ok) { toast(L"Enter valid coordinates and timings. Movement can be zero for an instant move.",true); return false; }
    Profile next=profile(); auto& macro=next.mouseMacros[next.activeMouseMacro]; int index=selectedMouseStep;
    if(index>=0 && index<static_cast<int>(macro.steps.size())) macro.steps[index]=step;
    else { macro.steps.push_back(step); index=static_cast<int>(macro.steps.size())-1; }
    if(!commitProfile(next)) return false;
    selectedMouseStep=index; editMouseStep=step; mouseStepScroll=std::max(0,index-3); editorDirty=false;
    if(announce && !saveFailed) toast(L"Mouse macro step saved."); redraw(); return true;
}
void drawMouseMacroUI(Graphics& g) {
    box(g,RectF(28,208,874,280),Surface,Border,14);
    button(g,RectF(48,225,422,36),hasMouseMacro() ? wide(mouseSequence().name)+L"  ▾" : L"Choose a saved mouse macro",SelectMouseMacro,false,0,!recordingActive());
    button(g,RectF(487,225,132,36),L"+ New",NewMouseMacro,false,0,!recordingActive());
    button(g,RectF(633,225,249,36),mouseRecorder.active() ? L"■ Stop & save" : L"● Record clicks",RecordMouseMacro,true);
    if(mouseRecorder.active()) {
        text(g,L"Capture your click path.",78,312,770,48,33,Text,true,true);
        text(g,std::to_wstring(mouseRecorder.count())+L" clicks captured  ·  "+hotkeyName(profile().toggle)+L" stops and saves",78,369,770,32,15,Violet,false,true);
        text(g,L"Click in another app. Each click saves its location, hold and wait.",60,414,806,28,12,Muted,false,true);
        button(g,RectF(693,447,188,27),L"Cancel recording",CancelRecording);
    } else if(hasMouseMacro() && !mouseSequence().steps.empty()) {
        const auto& steps=mouseSequence().steps; int minX=steps[0].x,maxX=minX,minY=steps[0].y,maxY=minY;
        for(const auto& s:steps) { minX=std::min(minX,s.x); maxX=std::max(maxX,s.x); minY=std::min(minY,s.y); maxY=std::max(maxY,s.y); }
        auto position=[&](const MouseStep& s) { return PointF(108+(s.x-minX)/static_cast<float>(std::max(1,maxX-minX))*710,312+(s.y-minY)/static_cast<float>(std::max(1,maxY-minY))*102); };
        Pen route(alpha(Color(255,69,62,103)),2); route.SetStartCap(LineCapRound); route.SetEndCap(LineCapRound);
        int visible=std::min(32,static_cast<int>(steps.size()));
        for(int i=1;i<visible;++i) { auto a=position(steps[i-1]),b=position(steps[i]); g.DrawLine(&route,a.X,a.Y,b.X,b.Y); }
        for(int i=0;i<visible;++i) { auto p=position(steps[i]); SolidBrush fill(alpha(i==selectedMouseStep ? Violet : VioletDark)); g.FillEllipse(&fill,p.X-16,p.Y-16,32.0f,32.0f); text(g,std::to_wstring(i+1),p.X-16,p.Y-16,32,32,12,i==selectedMouseStep ? Bg : Text,true,true); hit(RectF(p.X-19,p.Y-19,38,38),10000+i,i); }
        text(g,L"PATH PREVIEW  ·  "+std::to_wstring(steps.size())+L" steps  ·  positions fit to view",48,451,615,24,10,Muted,true);
        button(g,RectF(691,447,90,27),L"Rename",RenameMouseMacro);
        button(g,RectF(793,447,89,27),L"Delete",DeleteMouseMacro);
    } else {
        text(g,L"Build a path. Set the pace.",66,310,797,46,32,Text,true,true);
        text(g,L"Save clicks and moves as a sequence, or record clicks in another app.",60,369,806,30,13,Muted,false,true);
        text(g,L"Every point, wait and movement is editable.",60,414,806,28,13,Violet,false,true);
    }
    box(g,RectF(28,504,874,322),Surface,Border,14);
    text(g,L"Sequence steps",48,520,430,32,20,Text,true);
    button(g,RectF(697,519,185,34),L"+ Add a step",AddMouseStep,false,0,hasMouseMacro() && !recordingActive());
    if(hasMouseMacro() && !mouseRecorder.active()) {
        int count=static_cast<int>(mouseSequence().steps.size()); mouseStepScroll=std::clamp(mouseStepScroll,0,std::max(0,count-4));
        for(int row=0;row<4 && row+mouseStepScroll<count;++row) {
            int i=row+mouseStepScroll; const auto& s=mouseSequence().steps[i]; float y=565+row*41.0f;
            RectF r(44,y,840,35); if(i==selectedMouseStep) box(g,r,VioletDark,Color(0,0,0,0),7); hit(r,10000+i,i);
            text(g,std::to_wstring(i+1),58,y,32,35,12,Muted,true);
            static const wchar_t* buttons[]{L"Left",L"Right",L"Middle"};
            text(g,s.kind ? L"Move only" : std::wstring(buttons[s.button])+(s.type ? L" double click" : L" click"),102,y,216,35,13,Text,true);
            text(g,std::to_wstring(s.x)+L", "+std::to_wstring(s.y),325,y,190,35,12,Muted);
            text(g,L"Wait "+std::to_wstring(s.delay)+L" ms  ·  Move "+std::to_wstring(s.moveMs)+L" ms",520,y,240,35,11,Muted);
            button(g,RectF(773,y+3,28,28),L"↑",11000+i,false,i,i>0); button(g,RectF(807,y+3,28,28),L"↓",12000+i,false,i,i+1<count);
            button(g,RectF(841,y+3,28,28),L"×",13000+i,false,i);
        }
        text(g,L"Waits begin after the previous action. Movement uses a smooth ease.",49,733,830,24,11,Muted);
        text(g,L"Cycle gap",49,769,95,31,12,Muted); inputBox(g,RectF(140,764,144,42),editGap,22); fieldPreview(g,editGap,150,773,103); text(g,L"ms",259,768,23,32,10,Muted);
        text(g,L"Loops",324,769,62,31,12,Muted); inputBox(g,RectF(381,764,111,42),editLoops,23); fieldPreview(g,editLoops,391,773,78);
        text(g,L"Start delay",546,769,95,31,12,Muted); inputBox(g,RectF(637,764,123,42),editMouseDelay,27); fieldPreview(g,editMouseDelay,647,773,89); text(g,L"s",739,768,20,32,10,Muted);
        text(g,L"0 loops = ∞",779,771,103,31,10,Muted);
    }
    box(g,RectF(930,208,322,618),Surface,Border,14);
    text(g,L"MOUSE STEP",953,221,276,24,11,Muted,true);
    if(!hasMouseMacro() || mouseRecorder.active()) { text(g,L"Create or select a macro",953,287,276,29,17,Text,true); text(g,L"Its editable steps appear here.",953,330,276,26,12,Muted); return; }
    segment(g,RectF(953,258,134,34),L"Click",MouseStepClick,editMouseStep.kind==0); segment(g,RectF(1095,258,134,34),L"Move only",MouseStepMove,editMouseStep.kind==1);
    const wchar_t* labels[]{L"X position",L"Y position",L"Wait before (ms)",L"Hold (ms)",L"Move time (ms)",L"Pair gap (ms)"};
    HWND controls[]{editPointX,editPointY,editInterval,editHold,editMoveTime,editMouseGap};
    for(int i=0;i<6;++i) { float x=i%2 ? 1099.0f : 953.0f,y=306+(i/2)*84.0f; text(g,labels[i],x,y,131,24,11,Muted,true); inputBox(g,RectF(x,y+24,131,45),controls[i],28+i); fieldPreview(g,controls[i],x+12,y+36,105); }
    segment(g,RectF(953,562,87,30),L"Left",MouseStepLeft,editMouseStep.button==0); segment(g,RectF(1048,562,87,30),L"Right",MouseStepRight,editMouseStep.button==1); segment(g,RectF(1143,562,87,30),L"Middle",MouseStepMiddle,editMouseStep.button==2);
    segment(g,RectF(953,604,134,30),L"Single",MouseStepSingle,editMouseStep.type==0); segment(g,RectF(1095,604,134,30),L"Double",MouseStepDouble,editMouseStep.type==1);
    button(g,RectF(953,648,276,32),L"Pick location  ·  3 seconds",PickMacroPoint);
    button(g,RectF(953,690,276,32),L"Saved points…",ChoosePoint);
    button(g,RectF(953,742,276,42),selectedMouseStep<0 ? L"Add step" : L"Save step",SaveMouseStep,true);
    button(g,RectF(953,793,276,24),L"Save as named point…",SavePoint);
}
