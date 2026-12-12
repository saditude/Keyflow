#pragma once

bool setMacroHotkey(int index,Hotkey key) {
    if(recordingActive() || index<0 || index>=static_cast<int>(profile().macros.size()) || !stashEditor() || !saveSequenceOptions())return false;
    stop();Profile next=profile();next.macros[index].hotkey=key;
    if(!commitProfile(next))return false;redraw();return true;
}
void toggleMacroShortcut(int index) {
    if(recordingActive() || capture.target)return;
    if(pickingPoint) {cancelPointPick();toast(L"Point selection cancelled.");return;}
    if(engine)state=engine->snapshot();
    auto decision=macroShortcutAction(profile(),index,state.active);
    if(decision==MacroShortcutAction::Ignore) {
        if(index>=0 && index<static_cast<int>(profile().macros.size()) && profile().macros[index].hotkey.vk)toast(L"Add a press to this macro before using its hotkey.",true);
        return;
    }
    if(decision==MacroShortcutAction::Stop) {stop();return;}
    if(!stashEditor() || !saveSequenceOptions())return;
    stop();profile().mode=1;profile().modeEnabled=true;profile().activeMacro=index;macroEditorOpen=true;selectedStep=-1;listScroll=0;
    selectedKey=sequence().steps[0].vk;auto trigger=sequence().hotkey;
    contentFade.restart(0,1,motionNow(),.16);loadEditor();layout();save();
    if(engine)start(trigger);
}

std::string nextMacroName(const wchar_t* prefix) {
    for(int n=1;n<=1000;++n) {
        auto candidate=utf8(std::wstring(prefix)+L" "+std::to_wstring(n));
        if(std::none_of(profile().macros.begin(),profile().macros.end(),[&](const SequenceMacro& macro) { return macro.name==candidate; })) return candidate;
    }
    return "New macro";
}
void openMacro(int index) {
    if(recorder.active() || index<0 || index>=static_cast<int>(profile().macros.size())) return;
    if(!stashEditor() || !saveSequenceOptions()) return; stop();
    profile().activeMacro=index; macroEditorOpen=true; selectedStep=-1; listScroll=0;
    contentFade.restart(0,1,motionNow(),.16); loadEditor(); layout(); save();
}
void createManualMacro() {
    if(recorder.active() || !stashEditor() || !saveSequenceOptions()) return;
    if(profile().macros.size()>=100) { toast(L"This profile already has 100 macros.",true); return; }
    stop(); SequenceMacro macro; macro.name=nextMacroName(L"Macro");
    profile().macros.push_back(macro); profile().activeMacro=static_cast<int>(profile().macros.size())-1;
    macroEditorOpen=true; selectedStep=-1; listScroll=0; editorDirty=false; loadEditor(); layout(); save();
}
void beginRecording() {
    if(recorder.active() || !stashEditor() || !saveSequenceOptions()) return;
    if(profile().macros.size()>=100) { toast(L"This profile already has 100 macros.",true); return; }
    std::size_t used=0; for(const auto& p:document.profiles) { for(const auto& macro:p.macros) used+=macro.steps.size(); for(const auto& macro:p.mouseMacros) used+=macro.steps.size(); }
    if(used>=50000) { toast(L"The saved macro press limit has been reached. Delete an unused macro first.",true); return; }
    stop(); ++recordingGeneration; recordingLimitPosted=false;
    recorder.begin(static_cast<Time>(GetTickCount64()),std::min<std::size_t>(500,50000-used)); macroEditorOpen=false;
    if(!registerHotkeys(profile()) || !emergencyReady) {
        recorder.cancel(); registerHotkeys(profile()); toast(L"Remap the unavailable toggle or emergency shortcut before recording.",true); return;
    }
    refreshInputRegistration();
    if(!rawInputReady) { recorder.cancel(); registerHotkeys(profile()); toast(L"Windows could not start keyboard recording.",true); return; }
    SetTimer(window,8,100,nullptr); SetFocus(window); EnableWindow(profileCombo,FALSE);
    SetWindowTextW(window,L"Keyflow 1.0 — Recording · use your toggle to stop & save");
    loadEditor(); layout(); redraw();
}
void finishRecording(Hotkey trigger) {
    if(!recorder.active()) return;
    auto macro=recorder.finish(nextMacroName(L"Recording"),static_cast<Time>(GetTickCount64()),trigger);
    KillTimer(window,8); EnableWindow(profileCombo,TRUE);
    SetWindowTextW(window,L"Keyflow 1.0 — Keyboard & Mouse Autoclicker"); refreshInputRegistration();
    if(!macro.steps.empty()) {
        Profile next=profile(); next.macros.push_back(macro); next.activeMacro=static_cast<int>(next.macros.size())-1;
        Document candidate=document; candidate.profiles[candidate.active]=next;
        auto error=validateEmergency(candidate,document.emergency);
        if(error.empty()) {
            profile()=std::move(next); macroEditorOpen=true; selectedStep=0; selectedKey=sequence().steps[0].vk; listScroll=0;
            save(); toast(L"Recording saved as "+wide(macro.name)+L". Every press and timing can be edited.");
        } else toast(L"Recording could not be saved: "+wide(error),true);
    } else toast(L"No keys were recorded. Your saved macros are unchanged.");
    registerHotkeys(profile()); loadEditor(); layout(); redraw();
}
void cancelRecording() {
    if(!recorder.active()) return;
    recorder.cancel(); KillTimer(window,8); EnableWindow(profileCombo,TRUE);
    SetWindowTextW(window,L"Keyflow 1.0 — Keyboard & Mouse Autoclicker");
    registerHotkeys(profile()); refreshInputRegistration(); loadEditor(); layout(); toast(L"Recording cancelled.");
}
void renameMacro() {
    if(!hasSequence() || !stashEditor() || !saveSequenceOptions()) return;
    std::string name; if(askName(L"Rename macro",wide(sequence().name),name)) { sequence().name=name; save(); redraw(); }
}
void deleteMacro(int index) {
    if(index<0 || index>=static_cast<int>(profile().macros.size()) || recorder.active()) return;
    if(!stashEditor() || !saveSequenceOptions()) return; stop();
    if(MessageBoxW(window,(L"Delete "+wide(profile().macros[index].name)+L" and its saved presses?").c_str(),L"Delete macro",MB_YESNO|MB_ICONQUESTION)!=IDYES) return;
    Profile next=profile();next.macros.erase(next.macros.begin()+index);
    next.activeMacro=next.macros.empty() ? -1 : std::min(index,static_cast<int>(next.macros.size())-1);
    if(!commitProfile(next))return;
    macroEditorOpen=false; selectedStep=-1; loadEditor(); layout(); save();
}
