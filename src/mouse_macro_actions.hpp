#pragma once

std::string nextMouseMacroName(const wchar_t* prefix) {
    for(int i=1;i<=1000;++i) { auto name=utf8(std::wstring(prefix)+L" "+std::to_wstring(i)); if(std::none_of(profile().mouseMacros.begin(),profile().mouseMacros.end(),[&](const MouseMacro& macro) { return macro.name==name; })) return name; }
    return "New mouse macro";
}
void openMouseMacro(int index) {
    if(recordingActive() || index<0 || index>=static_cast<int>(profile().mouseMacros.size()) || !stashEditor() || !saveMouseMacroOptions()) return;
    stop(); profile().activeMouseMacro=index; selectedMouseStep=-1; mouseStepScroll=0; loadEditor(); layout(); save();
}
void createMouseMacro() {
    if(recordingActive() || !stashEditor() || !saveMouseMacroOptions()) return;
    if(profile().mouseMacros.size()>=100) { toast(L"This profile already has 100 mouse macros.",true); return; }
    stop(); MouseMacro macro; macro.name=nextMouseMacroName(L"Mouse macro"); profile().mouseMacros.push_back(macro); profile().activeMouseMacro=static_cast<int>(profile().mouseMacros.size())-1;
    selectedMouseStep=-1; mouseStepScroll=0; editorDirty=false; loadEditor(); layout(); save();
}
void finishMouseRecording() {
    if(!mouseRecorder.active()) return;
    auto macro=mouseRecorder.finish(nextMouseMacroName(L"Mouse recording"),static_cast<Time>(GetTickCount64()));
    KillTimer(window,8); EnableWindow(profileCombo,TRUE); SetWindowTextW(window,L"Keyflow 1.0 — Keyboard & Mouse Autoclicker");
    if(!macro.steps.empty()) {
        Profile next=profile(); next.mouseMacros.push_back(macro); next.activeMouseMacro=static_cast<int>(next.mouseMacros.size())-1;
        if(commitProfile(next)) { selectedMouseStep=0; mouseStepScroll=0; toast(L"Mouse recording saved. Edit every location and timing in its sequence."); }
    } else toast(L"No clicks were recorded.");
    registerHotkeys(profile()); refreshInputRegistration(); loadEditor(); layout();
}
void cancelMouseRecording() {
    if(!mouseRecorder.active()) return;
    mouseRecorder.cancel(); KillTimer(window,8); EnableWindow(profileCombo,TRUE); SetWindowTextW(window,L"Keyflow 1.0 — Keyboard & Mouse Autoclicker");
    registerHotkeys(profile()); refreshInputRegistration(); loadEditor(); layout(); toast(L"Mouse recording cancelled.");
}
void beginMouseRecording() {
    if(recordingActive() || !stashEditor() || !saveMouseMacroOptions()) return;
    if(profile().mouseMacros.size()>=100) { toast(L"This profile already has 100 mouse macros.",true); return; }
    std::size_t used=0; for(const auto& p:document.profiles) { for(const auto& m:p.macros) used+=m.steps.size(); for(const auto& m:p.mouseMacros) used+=m.steps.size(); }
    if(used>=50000) { toast(L"Delete unused macro steps before making another recording.",true); return; }
    stop(); ++recordingGeneration; recordingLimitPosted=false; mouseRecorder.begin(static_cast<Time>(GetTickCount64()),50000-used);
    if(!registerHotkeys(profile()) || !emergencyReady) { mouseRecorder.cancel(); registerHotkeys(profile()); toast(L"Remap the unavailable toggle or emergency shortcut before recording.",true); return; }
    refreshInputRegistration();
    if(!rawInputReady) { mouseRecorder.cancel(); registerHotkeys(profile()); toast(L"Windows could not start mouse recording.",true); return; }
    SetTimer(window,8,100,nullptr); EnableWindow(profileCombo,FALSE); SetFocus(window); SetWindowTextW(window,L"Keyflow 1.0 — Recording clicks · use your toggle to stop & save");
    loadEditor(); layout(); toast(L"Click in another app. Use your toggle to stop and save.");
}
void saveNamedPoint() {
    if(profile().points.size()>=100) { toast(L"This profile already has 100 saved points.",true); return; }
    bool ok=true; int x=profile().mode==3 ? number(editPointX,ok,-100000,100000) : editMouse.x,y=profile().mode==3 ? number(editPointY,ok,-100000,100000) : editMouse.y;
    if(!ok || (profile().mode==2 && !editMouse.hasFixedPoint)) { toast(L"Pick a location before saving a named point.",true); return; }
    std::string name; if(askName(L"Save fixed point",L"Point "+std::to_wstring(profile().points.size()+1),name)) {
        profile().points.push_back({name,x,y}); save(); toast(L"Point saved: "+wide(name)+L".");
    }
}
void chooseSavedPoint() {
    if(profile().points.empty()) { toast(L"Save a named point first. Pick a location, then Save point."); return; }
    std::vector<ProfileMenuRow> rows;
    for(size_t i=0;i<profile().points.size();++i) { const auto& p=profile().points[i]; ProfileMenuRow row; row.label=wide(p.name)+L"  ·  "+std::to_wstring(p.x)+L", "+std::to_wstring(p.y); row.command=100+static_cast<unsigned>(i); row.width=340; rows.push_back(row); }
    ProfileMenuRow divider; divider.separator=true; rows.push_back(divider);
    ProfileMenuRow remove; remove.label=L"Delete a saved point…"; remove.command=1; remove.danger=true; remove.width=340; rows.push_back(remove);
    int choice=trackProfileMenu(rows,1252,728,true,ProfilePopupKind::Points);
    if(choice==1) {
        rows.resize(profile().points.size()); choice=trackProfileMenu(rows,1252,728,true,ProfilePopupKind::Points)-100;
        if(choice>=0 && choice<static_cast<int>(profile().points.size())) { profile().points.erase(profile().points.begin()+choice); save(); toast(L"Saved point removed. Macro steps keep their own locations."); }
        return;
    }
    choice-=100; if(choice<0 || choice>=static_cast<int>(profile().points.size())) return;
    const auto& p=profile().points[choice];
    if(profile().mode==3) { setNumber(editPointX,p.x); setNumber(editPointY,p.y); editMouseStep.x=p.x; editMouseStep.y=p.y; editorDirty=true; redraw(); }
    else { editMouse.x=p.x; editMouse.y=p.y; editMouse.fixed=editMouse.hasFixedPoint=true; editorDirty=true; applyMouseEditor(false); }
}
bool mouseMacroAction(int id,int value) {
    if(id>=10000 && id<10500) {
        if(!hasMouseMacro() || value<0 || value>=static_cast<int>(mouseSequence().steps.size()) || !stashEditor() || !saveMouseMacroOptions()) return true;
        stop(); selectedMouseStep=value; loadEditor(); return true;
    }
    if(id>=11000 && id<13500) {
        if(!hasMouseMacro() || value<0 || value>=static_cast<int>(mouseSequence().steps.size()) || !stashEditor()) return true;
        stop(); auto& steps=mouseSequence().steps;
        if(id>=13000) { steps.erase(steps.begin()+value); selectedMouseStep=-1; }
        else { int to=value+(id>=12000 ? 1 : -1); if(to>=0 && to<static_cast<int>(steps.size())) { std::swap(steps[value],steps[to]); selectedMouseStep=to; } }
        save(); loadEditor(); return true;
    }
    switch(id) {
    case SavePoint: saveNamedPoint(); break;
    case ChoosePoint: stop(); chooseSavedPoint(); break;
    case NewMouseMacro: createMouseMacro(); break;
    case RecordMouseMacro: beginMouseRecording(); break;
    case SelectMouseMacro: {
        std::vector<ProfileMenuRow> rows; for(size_t i=0;i<profile().mouseMacros.size();++i) { ProfileMenuRow row; row.label=wide(profile().mouseMacros[i].name); row.command=100+static_cast<unsigned>(i); row.checked=static_cast<int>(i)==profile().activeMouseMacro; row.width=350; rows.push_back(row); }
        if(rows.empty()) toast(L"Create a mouse macro or record clicks first."); else openMouseMacro(trackProfileMenu(rows,48,269,false,ProfilePopupKind::MouseMacros)-100); break;
    }
    case RenameMouseMacro: { if(!hasMouseMacro()) break; std::string name; if(askName(L"Rename mouse macro",wide(mouseSequence().name),name)) { mouseSequence().name=name; save(); redraw(); } break; }
    case DeleteMouseMacro:
        if(hasMouseMacro() && MessageBoxW(window,L"Delete this mouse macro and its steps?",L"Delete mouse macro",MB_YESNO|MB_ICONQUESTION)==IDYES) { stop(); profile().mouseMacros.erase(profile().mouseMacros.begin()+profile().activeMouseMacro); profile().activeMouseMacro=profile().mouseMacros.empty() ? -1 : 0; selectedMouseStep=-1; editorDirty=false; loadEditor(); layout(); save(); } break;
    case AddMouseStep: if(!stashEditor() || !saveMouseMacroOptions()) break; stop(); selectedMouseStep=-1; loadEditor(); break;
    case SaveMouseStep: if(applyMouseMacroEditor(true)) saveMouseMacroOptions(); break;
    case RemoveMouseStep: if(hasMouseMacro() && selectedMouseStep>=0) { stop(); mouseSequence().steps.erase(mouseSequence().steps.begin()+selectedMouseStep); selectedMouseStep=-1; editorDirty=false; save(); loadEditor(); } break;
    case PickMacroPoint: pickForMouseMacro=true; beginPointPick(); break;
    case MouseStepClick: case MouseStepMove: stop(); editMouseStep.kind=id==MouseStepMove; editorDirty=true; redraw(); break;
    case MouseStepLeft: case MouseStepRight: case MouseStepMiddle: stop(); editMouseStep.button=id-MouseStepLeft; editorDirty=true; redraw(); break;
    case MouseStepSingle: case MouseStepDouble: stop(); editMouseStep.type=id==MouseStepDouble; editorDirty=true; redraw(); break;
    default:return false;
    }
    return true;
}
