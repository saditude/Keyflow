#pragma once

void drawMacroHotkeyControls(Graphics& g,float y) {
    if(!hasSequence())return;
    auto key=sequence().hotkey;
    button(g,RectF(953,y,236,36),key.vk ? L"Macro hotkey: "+hotkeyName(key) : L"Macro hotkey · optional",CaptureMacroHotkey,false,0,!recordingActive());
    button(g,RectF(1195,y,34,36),L"×",ClearMacroHotkey,false,0,key.vk && !recordingActive());
}

void drawMacroLibrary(Graphics& g) {
    box(g,RectF(28,552,874,274),Surface,Border,14);
    text(g,L"Saved macros",48,568,480,32,20,Text,true);
    text(g,std::to_wstring(profile().macros.size())+L" / 100   ·   Click a macro to edit",548,568,326,32,12,Muted);
    Pen line(alpha(Border),1); g.DrawLine(&line,48,613,882,613);
    int count=static_cast<int>(profile().macros.size());
    if(!count) {
        text(g,L"Record your first macro",65,651,790,34,23,Text,true,true);
        text(g,L"Capture your keys and timing, or build the same sequence manually.",55,695,805,30,13,Muted,false,true);
    } else {
        macroListScroll=std::clamp(macroListScroll,0,std::max(0,count-4));
        for(int row=0;row<4 && macroListScroll+row<count;++row) {
            int i=macroListScroll+row; const auto& macro=profile().macros[i]; float y=625+row*43.0f;
            RectF r(44,y,840,37); if(i==profile().activeMacro) box(g,r,Color(255,37,37,61),Color(0,0,0,0),7);
            if(!recorder.active()) hit(r,8000+i,i);
            text(g,wide(macro.name),58,y,355,37,13,Text,true);
            text(g,std::to_wstring(macro.steps.size())+L" presses  ·  "+std::to_wstring(macroDuration(macro))+L" ms",420,y,261,18,10,Muted);
            text(g,macro.hotkey.vk ? hotkeyName(macro.hotkey) : L"No hotkey",420,y+18,261,18,10,macro.hotkey.vk ? Violet : Muted);
            button(g,RectF(691,y+3,65,31),L"Edit",8000+i,false,i,!recorder.active());
            button(g,RectF(765,y+3,62,31),L"Play",8200+i,false,i,!recorder.active() && !macro.steps.empty());
            button(g,RectF(837,y+3,31,31),L"×",8400+i,false,i,!recorder.active());
        }
        if(count>4) text(g,std::to_wstring(macroListScroll+1)+L"–"+std::to_wstring(std::min(count,macroListScroll+4))+L" of "+std::to_wstring(count)+L"  ·  Scroll for more",50,799,790,20,10,Muted);
    }
    box(g,RectF(930,208,322,618),Surface,Border,14);
    text(g,L"SEQUENCE MACROS",953,221,276,24,11,Muted,true);
    text(g,recorder.active() ? L"Recording your flow" : L"Your keys, in order.",953,256,276,36,23,Text,true);
    button(g,RectF(953,306,276,44),recorder.active() ? L"■   Stop & save recording" : L"●   Record a new macro",RecordMacro,true);
    button(g,RectF(953,364,276,36),L"+   Create manually",NewManualMacro,false,0,!recorder.active());
    if(recorder.active()) {
        Time elapsed=static_cast<Time>(GetTickCount64())-recorder.started();
        text(g,std::to_wstring(recorder.count())+L" presses captured",954,431,275,32,18,Violet,true);
        text(g,std::to_wstring(std::max<Time>(0,elapsed))+L" ms elapsed",954,471,275,26,13,Muted);
        text(g,L"Type in this window or another app.",954,526,275,26,12,Text);
        text(g,hotkeyName(profile().toggle)+L" stops and saves.",954,561,275,26,12,Muted);
        text(g,L"Control shortcut keys are excluded.",954,595,275,26,11,Muted);
        button(g,RectF(953,713,276,36),L"Cancel recording",CancelRecording);
    } else {
        text(g,L"Record → type your keys → stop & save.",954,430,275,29,12,Text);
        text(g,L"Each recording becomes its own macro.",954,468,275,26,12,Muted);
        text(g,L"Edit keys, holds and milliseconds",954,502,275,26,12,Muted);
        text(g,L"before each press in its editor.",954,528,275,26,12,Muted);
        if(hasSequence()) {
            text(g,L"SELECTED MACRO",954,590,275,24,11,Muted,true);
            text(g,wide(sequence().name),954,618,275,30,17,Text,true);
            button(g,RectF(953,663,276,36),L"Open macro editor",8000+profile().activeMacro,false,profile().activeMacro);
            button(g,RectF(953,713,276,36),L"Rename selected macro",RenameMacro);
            drawMacroHotkeyControls(g,766);
        }
    }
}

void drawAssignedOverlay(Graphics& g,RectF r,float amount) {
    if(amount<.001f) return;
    auto clip=std::unique_ptr<GraphicsPath>(rounded(r,5)); auto saved=g.Save(); g.SetClip(clip.get(),CombineModeIntersect);
    SolidBrush shade(alpha(Color(static_cast<BYTE>(105*amount),14,18,26))); g.FillRectangle(&shade,r);
    Pen stripe(alpha(Color(static_cast<BYTE>(48*amount),145,143,181)),1.1f);
    for(float x=r.X-r.Height;x<r.GetRight();x+=8) g.DrawLine(&stripe,x,r.GetBottom(),x+r.Height,r.Y);
    g.Restore(saved);
}
