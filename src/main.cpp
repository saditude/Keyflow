#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <dwmapi.h>
#include <gdiplus.h>
#include <oleacc.h>
#include <shellapi.h>
#include <memory>
#include <stdexcept>
#include <cwctype>
#include <cwchar>
#include "engine.hpp"
#include "motion.hpp"
#include "frame_clock.hpp"
#include "profile_menu_model.hpp"
#include "input_feedback.hpp"
#include "paint_buffer.hpp"
#include "sequence_recorder.hpp"
#include <cmath>
#include <chrono>

using namespace Gdiplus;
using namespace keyflow;
namespace {
constexpr int Width = 1280, Height = 900;
constexpr int CompactWidth=380,CompactHeight=392;
bool compactView=false,interactiveSizing=false;
#include "window_geometry.hpp"
constexpr UINT CaptureDone = WM_APP + 11;
constexpr UINT QueryBuild = WM_APP + 24;
constexpr UINT RefreshFeedback = WM_APP + 25;
constexpr UINT RecordingFull = WM_APP + 26;
constexpr LRESULT BuildId = 10010; // Internal revision; product version stays 1.0.
const Color Bg(255, 14, 18, 26), Surface(255, 22, 28, 39), Field(255, 31, 39, 53),
    Border(255, 46, 57, 75), Text(255, 236, 240, 249), Muted(255, 145, 158, 181),
    Violet(255, 164, 143, 255), VioletDark(255, 60, 49, 98), Green(255, 129, 230, 180), Red(255, 255, 139, 153);
HINSTANCE instance;
HWND window, editInterval, editHold, editGap, editLoops, profileCombo;
HWND editMouseGap, editMouseLimit, editMouseDelay, pickTip = nullptr;
HWND editPointX,editPointY,editMoveTime,editClickRate;
HWND editClickHours,editClickMinutes,editClickSeconds,editClickMilliseconds,editClickOffset;
HWND optionsTooltip;
MouseSettings editMouse;
bool mouseAdvancedOptions=false;
MouseStep editMouseStep;
MouseRecorder mouseRecorder;
int selectedMouseStep=-1,mouseStepScroll=0;
bool pickForMouseMacro=false;
bool pickingPoint = false; ULONGLONG pickDeadline = 0;
HFONT editFont = nullptr;
int editFontHeight=0;
HBRUSH fieldBrush = nullptr, surfaceBrush = nullptr;
std::unique_ptr<Engine> engine;
std::unique_ptr<FrameClock> frameClock;
std::map<std::pair<int,bool>, std::unique_ptr<Font>> fontCache;
std::unique_ptr<FontFamily> fontFamily;
double frameNow = 0;
float uiOpacity = 1;
bool systemMotion = true;
Tween entrance(1), contentFade(1), overlayFade(0), toastFade(0), tabPosition(32), clickPulse(0);
std::map<int,Tween> tweens;
int lastCaptureType = 1;
std::uint64_t lastMouseCount = 0;

Document document;
InputFeedback inputFeedback;
SequenceRecorder recorder;
bool macroEditorOpen=false;
std::uint64_t recordingGeneration=0;
bool recordingLimitPosted=false;
int macroListScroll=0;
Snapshot state;
float scale = 1, offsetX = 0, offsetY = 0;
int selectedKey = 'A', selectedStep = -1, listScroll = 0, hoverId = 0, pressedId = 0;
unsigned editMods = 0;
Hotkey editHotkey;
bool loadingEditor = false, editorDirty = false, closing = false, timerActive = false;
bool editHoldForever=false;
PaintBuffer mainPaintBuffer;
HDWP layoutBatch=nullptr;
void layout();
void setCompactView(bool compact);
void selectCompactSection(int section);
void paintCaption(Graphics& g);
void drawCompactUI(Graphics& g);
void layoutCaptionButtons();
void createCaptionButtons(HWND parent);
void resetCaptionButtons();
void invalidateWindowControls();
void showWindowMenu(POINT point);
std::wstring playbackStatusText() {
    if(!state.active) return L"Ready";
    if(!state.paused) return L"Running";
    if(state.pauseReason==PauseReason::OwnTarget) return L"Paused · inside Keyflow";
    if(state.pauseReason==PauseReason::Activation) return L"Waiting for release";
    return L"Paused in editor";
}
bool hotkeysReady = true, emergencyReady = true, saveFailed = false;
std::wstring configPath, notice, startupWarning;
ULONGLONG noticeUntil = 0;
bool noticeError = false;
enum Action { TabRepeat = 1, TabSequence, ToggleGlobal, StartStop, CaptureKey, Apply, Remove,
    ModCtrl, ModAlt, ModShift, ModWin, CapturePerKey, ClearPerKey, NewProfile, MoreMenu,
    ListUp, ListDown, AddAnother, StopAll, ResetHotkey,
    TabMouse, MouseLeft, MouseRight, MouseMiddle, MouseSingle, MouseDouble,
    MouseCurrent, MouseFixed, PickMousePoint, MousePreset1, MousePreset5, MousePreset10, MousePreset25, ToggleEmergency, RecordMacro, NewManualMacro, BackToMacros, RenameMacro, CancelRecording,
    SettingsMenu,TabMouseMacro,SavePoint,ChoosePoint,NewMouseMacro,RecordMouseMacro,SelectMouseMacro,RenameMouseMacro,DeleteMouseMacro,AddMouseStep,SaveMouseStep,RemoveMouseStep,PickMacroPoint,MouseStepClick,MouseStepMove,MouseStepLeft,MouseStepRight,MouseStepMiddle,MouseStepSingle,MouseStepDouble,HoldKeyOption,CompactToggle,CompactSection0,CompactSection1,CompactSection2,CompactSection3,MouseTimingInterval,MouseTimingCps,MouseRandomOffset,MouseAdvanced,CaptureMacroHotkey,ClearMacroHotkey };
struct Hit { RectF rect; int id; int value; };
std::vector<Hit> hits;
struct KeyCap { int vk; std::wstring label; RectF rect; };
std::vector<KeyCap> keyboard;
struct Capture { int target = 0; Hotkey key; bool found = false; HHOOK hook = nullptr; std::vector<int> swallowed; int macroIndex=-1; } capture;
Profile& profile() { return document.profiles[document.active]; }
bool hasSequence() { return selectedMacro(profile())!=nullptr; }
SequenceMacro& sequence() { return *selectedMacro(profile()); }
bool setMacroHotkey(int index,Hotkey key);
void toggleMacroShortcut(int index);
void finishRecording(Hotkey trigger={});
void cancelRecording();
void finishMouseRecording();
void cancelMouseRecording();
bool recordingActive() { return recorder.active() || mouseRecorder.active(); }
bool hasMouseMacro() { return profile().activeMouseMacro>=0 && profile().activeMouseMacro<static_cast<int>(profile().mouseMacros.size()); }
MouseMacro& mouseSequence() { return profile().mouseMacros[profile().activeMouseMacro]; }
void loadMouseMacroEditor();
bool applyMouseMacroEditor(bool announce);
bool saveMouseMacroOptions();
void drawSettingsGear(Graphics& g);
void showSettings();
std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (!n) return L"Invalid UTF-8";
    std::wstring out(n, L'\0'); MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), out.data(), n); return out;
}
std::string utf8(const std::wstring& s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    std::string out(n, '\0'); WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), n, nullptr, nullptr); return out;
}
std::wstring keyName(int vk) {
    if (vk == 0x10D) return L"Num Enter";
    if (vk >= VK_F1 && vk <= VK_F24) return L"F" + std::to_wstring(vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return L"Num " + std::to_wstring(vk - VK_NUMPAD0);
    switch (vk) {
    case VK_SPACE:return L"Space"; case VK_RETURN:return L"Enter"; case VK_ESCAPE:return L"Esc";
    case VK_LCONTROL:return L"Left Ctrl"; case VK_RCONTROL:return L"Right Ctrl";
    case VK_LSHIFT:return L"Left Shift"; case VK_RSHIFT:return L"Right Shift";
    case VK_LMENU:return L"Left Alt"; case VK_RMENU:return L"Right Alt";
    case VK_LWIN:return L"Left Win"; case VK_RWIN:return L"Right Win";
    case VK_PAUSE:return L"Pause"; case VK_SNAPSHOT:return L"Print Screen";
    case VK_DIVIDE:return L"Num /"; case VK_MULTIPLY:return L"Num *";
    case VK_SUBTRACT:return L"Num -"; case VK_ADD:return L"Num +"; case VK_DECIMAL:return L"Num .";
    case VK_VOLUME_MUTE:return L"Mute"; case VK_VOLUME_DOWN:return L"Volume down"; case VK_VOLUME_UP:return L"Volume up";
    case VK_MEDIA_NEXT_TRACK:return L"Next track"; case VK_MEDIA_PREV_TRACK:return L"Previous track";
    case VK_MEDIA_PLAY_PAUSE:return L"Play / pause"; case VK_MEDIA_STOP:return L"Media stop";
    }
    UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC_EX); LONG value = static_cast<LONG>((scan & 0xFF) << 16);
    if ((scan >> 8) == 0xE0) value |= 1 << 24;
    wchar_t name[80]{}; if (GetKeyNameTextW(value, name, 80)) return name;
    return L"Key " + std::to_wstring(vk);
}
std::wstring hotkeyName(Hotkey h) {
    if (!h.vk) return L"Not assigned";
    std::wstring name;
    if (h.mods & Ctrl) name += L"Ctrl + "; if (h.mods & Alt) name += L"Alt + ";
    if (h.mods & Shift) name += L"Shift + "; if (h.mods & Win) name += L"Win + ";
    return name + keyName(h.vk);
}
std::wstring chordName(int vk, unsigned mods) { return hotkeyName({mods, vk}); }
int repeatIndex(int vk) {
    const auto& rules = profile().repeats;
    for (size_t i = 0; i < rules.size(); ++i) if (rules[i].vk == vk) return static_cast<int>(i);
    return -1;
}
double motionNow() {
    LARGE_INTEGER tick, frequency; QueryPerformanceCounter(&tick); QueryPerformanceFrequency(&frequency);
    return static_cast<double>(tick.QuadPart) / frequency.QuadPart;
}
bool motionAllowed() { return document.animations && systemMotion && !interactiveSizing; }
float feedbackAmount(int key) { return document.reactive ? inputFeedback.value(key,frameNow,motionAllowed()) : 0; }
float tweenValue(const Tween& tween) { return motionAllowed() ? tween.value(frameNow) : tween.target(); }
float animated(int id, float target, double duration = .16) {
    auto& tween = tweens[id];
    if (motionAllowed()) tween.to(target, frameNow, duration); else tween.snap(target);
    return tween.value(frameNow);
}
Color mix(Color a, Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    auto blend=[t](int x,int y){ return static_cast<BYTE>(x+(y-x)*t); };
    return Color(blend(a.GetA(),b.GetA()),blend(a.GetR(),b.GetR()),blend(a.GetG(),b.GetG()),blend(a.GetB(),b.GetB()));
}
Color alpha(Color c) { return Color(static_cast<BYTE>(c.GetA()*std::clamp(uiOpacity,0.0f,1.0f)),c.GetR(),c.GetG(),c.GetB()); }
void updateControlVisibility();
void loadMouseEditor();
bool applyMouseEditor(bool announce);
void cancelPointPick(bool restore = true);
void updateFrameDriver() {
    if (!frameClock) return;
    bool moving = entrance.active(frameNow) || contentFade.active(frameNow) || overlayFade.active(frameNow) || toastFade.active(frameNow) || tabPosition.active(frameNow) || clickPulse.active(frameNow) || (document.reactive && inputFeedback.active(frameNow));
    for (const auto& item : tweens) moving = moving || item.second.active(frameNow);
    bool liveMouse = !compactView && profile().mouse.interval<=10000 && profile().mode == 2 && state.active && !state.paused;
    frameClock->enable(!interactiveSizing && motionAllowed() && IsWindowVisible(window) && !IsIconic(window) && (moving || liveMouse));
    updateControlVisibility();
}
void redraw() { InvalidateRect(window, nullptr, FALSE); invalidateWindowControls(); }
void toast(const std::wstring& text, bool error = false) {
    notice = text; noticeError = error; noticeUntil = GetTickCount64() + 7000; toastFade.restart(0,1,motionNow(),.18); SetTimer(window,6,7000,nullptr); redraw();
}
#include "input_events.hpp"
bool readFile(const std::wstring& path, std::string& data) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{}; bool ok = GetFileSizeEx(h, &size) && size.QuadPart >= 0 && size.QuadPart <= static_cast<LONGLONG>(MaxConfigBytes);
    if (ok) { data.resize(static_cast<size_t>(size.QuadPart)); DWORD got = 0; ok = ReadFile(h, data.data(), static_cast<DWORD>(data.size()), &got, nullptr) && got == data.size(); }
    CloseHandle(h); return ok;
}
bool atomicWrite(const std::wstring& path, const std::string& data) {
    const auto temp = path + L".tmp";
    HANDLE h = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0; bool ok = WriteFile(h, data.data(), static_cast<DWORD>(data.size()), &written, nullptr) && written == data.size();
    if (ok) ok = FlushFileBuffers(h) != FALSE; CloseHandle(h);
    if (ok) ok = MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
    if (!ok) DeleteFileW(temp.c_str()); return ok;
}
void save() {
    bool ok = atomicWrite(configPath, serialize(document)); saveFailed = !ok;
    if (!ok) toast(L"Could not save settings. Use Export in the profile menu to keep a copy.", true);
}
void load() {
    PWSTR local = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &local))) throw std::runtime_error("Windows could not locate your settings folder.");
    std::wstring folder = std::wstring(local) + L"\\Keyflow"; CoTaskMemFree(local);
    if (!CreateDirectoryW(folder.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) throw std::runtime_error("Windows could not create the Keyflow settings folder.");
    configPath = folder + L"\\profiles.kfp";
    if (GetFileAttributesW(configPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
        std::string data, error;
        bool loaded = readFile(configPath, data) && parse(data, document, error);
        if (loaded && data.rfind("KEYFLOW 9",0)!=0) {
            auto backup = configPath + L".pre-v9-backup.kfp";
            if (GetFileAttributesW(backup.c_str())==INVALID_FILE_ATTRIBUTES && !CopyFileW(configPath.c_str(),backup.c_str(),TRUE))
                throw std::runtime_error("Could not back up earlier settings before upgrading.");
        }
        if (!loaded) {
            // Preserve damaged settings before creating defaults.
            auto backup = configPath + L".recovery-" + std::to_wstring(GetTickCount64());
            if (!CopyFileW(configPath.c_str(), backup.c_str(), TRUE)) throw std::runtime_error("Settings are unreadable and could not be backed up. Move profiles.kfp out of LocalAppData\\Keyflow and reopen.");
            startupWarning = L"Could not load previous settings. A recovery copy was preserved; defaults are open.";
        }
    }
}
struct ContinuousShortcut { int id,action; };
std::vector<ContinuousShortcut> continuousShortcuts;
bool continuousShortcutsPrepared=false;
void clearContinuousShortcuts() {
    for(const auto& binding:continuousShortcuts) UnregisterHotKey(window,binding.id);
    continuousShortcuts.clear();continuousShortcutsPrepared=false;
}
bool prepareContinuousShortcuts(const Profile& p) {
    if(continuousShortcutsPrepared) return true;
    unsigned heldMods=0;
    auto account=[&](int vk,unsigned mods) {
        heldMods|=mods;
        if(vk==VK_CONTROL || vk==VK_LCONTROL || vk==VK_RCONTROL)heldMods|=Ctrl;
        if(vk==VK_SHIFT || vk==VK_LSHIFT || vk==VK_RSHIFT)heldMods|=Shift;
        if(vk==VK_MENU || vk==VK_LMENU || vk==VK_RMENU)heldMods|=Alt;
        if(vk==VK_LWIN || vk==VK_RWIN)heldMods|=Win;
    };
    if(p.mode==0) {for(const auto& r:p.repeats)if(r.enabled && r.holdForever)account(r.vk,r.mods);}
    else if(p.mode==1 && selectedMacro(p)) {for(const auto& step:selectedMacro(p)->steps)account(step.vk,step.mods);}
    if(!heldMods) return true;
    auto add=[&](Hotkey key,int action,bool required) {
        if(!key.vk) return true;
        std::vector<unsigned> seen{key.mods};
        for(unsigned subset=1;subset<=15;++subset) {
            if(subset&~heldMods) continue;unsigned mods=key.mods|subset;
            if(std::find(seen.begin(),seen.end(),mods)!=seen.end()) continue;seen.push_back(mods);
            int id=500+static_cast<int>(continuousShortcuts.size());
            if(RegisterHotKey(window,id,mods|MOD_NOREPEAT,key.vk)) continuousShortcuts.push_back({id,action});
            else if(required) return false;
        }
        return true;
    };
    if(!add(document.emergency,2,true)) {
        clearContinuousShortcuts();toast(L"The emergency shortcut is unavailable with a held modifier. Remap it before starting these keys.",true);return false;
    }
    add(p.toggle,1,false);
    for(size_t i=0;i<p.repeats.size();++i) add(p.repeats[i].hotkey,100+static_cast<int>(i),false);
    for(size_t i=0;i<p.macros.size();++i) add(p.macros[i].hotkey,300+static_cast<int>(i),false);
    continuousShortcutsPrepared=true;return true;
}
void unregisterHotkeys() {
    clearContinuousShortcuts();
    UnregisterHotKey(window, 1); UnregisterHotKey(window, 2); UnregisterHotKey(window,3);
    for (int i = 0; i < 200; ++i) UnregisterHotKey(window, 100 + i);
    for(int i=0;i<100;++i)UnregisterHotKey(window,300+i);
}
bool registerHotkeys(const Profile& p) {
    unregisterHotkeys(); bool ok = true;
    emergencyReady = RegisterHotKey(window, 2, document.emergency.mods | MOD_NOREPEAT, document.emergency.vk) != FALSE;
    if (!RegisterHotKey(window, 1, p.toggle.mods | MOD_NOREPEAT, p.toggle.vk)) ok = false;
    for (size_t i = 0; !recordingActive() && i < p.repeats.size(); ++i) {
        auto h = p.repeats[i].hotkey;
        if (h.vk && !RegisterHotKey(window, 100 + static_cast<int>(i), h.mods | MOD_NOREPEAT, h.vk)) ok = false;
    }
    for(size_t i=0;!recordingActive() && i<p.macros.size();++i) {
        auto h=p.macros[i].hotkey;if(h.vk && !RegisterHotKey(window,300+static_cast<int>(i),h.mods|MOD_NOREPEAT,h.vk))ok=false;
    }
    hotkeysReady = ok;
    if (!ok) toast(L"A toggle hotkey is in use by another app. Choose a different shortcut before starting.", true);
    else if (!emergencyReady) toast(L"Emergency stop ("+hotkeyName(document.emergency)+L") is in use. Remap it, or use the toggle and Stop button.", true);
    return ok;
}
bool commitProfile(const Profile& next) {
    Document candidate=document; candidate.profiles[candidate.active]=next;
    auto error = validateEmergency(candidate,document.emergency);
    if (!error.empty()) { toast(wide(error), true); return false; }
    Profile old = profile();
    if (!registerHotkeys(next)) { registerHotkeys(old); toast(L"That hotkey is unavailable. Your previous shortcut was kept.", true); return false; }
    profile() = next; save(); return true;
}
void syncTimer() {
    state = engine->snapshot();
    if(!state.active) clearContinuousShortcuts();
    if (state.active && !timerActive) { SetTimer(window, 1, 200, nullptr); timerActive = true; }
    else if (!state.active && timerActive) { KillTimer(window, 1); timerActive = false; }
    if(!IsIconic(window)) redraw();
}
void stop() { if(engine) { engine->stop(); syncTimer(); } }
bool commitEmergency(Hotkey key) {
    auto error=validateEmergency(document,key);
    if(!error.empty()) { toast(wide(error),true); return false; }
    stop(); Hotkey previous=document.emergency; document.emergency=key;
    bool registered=registerHotkeys(profile());
    if(!registered || !emergencyReady) {
        document.emergency=previous; registerHotkeys(profile());
        toast(L"That emergency stop shortcut is unavailable. Your previous binding was kept.",true); return false;
    }
    save(); redraw(); return true;
}
int number(HWND edit, bool& ok, int min, int max) {
    wchar_t data[40]{}; GetWindowTextW(edit, data, 40);
    wchar_t* end = nullptr; long v = wcstol(data, &end, 10);
    if (!data[0] || !end || *end || v < min || v > max) { ok = false; return min; }
    return static_cast<int>(v);
}
void setNumber(HWND edit, int n) { SetWindowTextW(edit, std::to_wstring(n).c_str()); }
void loadEditor() {
    if(profile().mode == 2) { loadMouseEditor(); return; }
    if(profile().mode == 3) { loadMouseMacroEditor(); return; }
    loadingEditor = true; editMods = 0; editHotkey = {}; editHoldForever=false;
    int first = profile().mode ? 0 : 100, hold = 20;
    if (!profile().mode) {
        int i = repeatIndex(selectedKey);
        if (i >= 0) { auto r = profile().repeats[i]; first = r.interval; hold = r.hold; editMods = r.mods; editHotkey = r.hotkey; editHoldForever=r.holdForever; }
    } else if (hasSequence() && selectedStep >= 0 && selectedStep < static_cast<int>(sequence().steps.size())) {
        auto s = sequence().steps[selectedStep]; selectedKey = s.vk; first = s.delay; hold = s.hold; editMods = s.mods;
    } else hold = 30;
    setNumber(editInterval, first); setNumber(editHold, hold);
    setNumber(editGap, hasSequence() ? sequence().gap : 500); setNumber(editLoops, hasSequence() ? sequence().loops : 1);
    loadingEditor = false; editorDirty = false; redraw();
}
void refreshProfiles() {
    macroEditorOpen=false;
    SetWindowTextW(profileCombo,wide(profile().name).c_str());
    InvalidateRect(profileCombo,nullptr,FALSE);
}
bool saveSequenceOptions() {
    if(profile().mode==3) return saveMouseMacroOptions();
    if(!hasSequence() || !macroEditorOpen) return true;
    bool ok = true; int gap = number(editGap, ok, 0, 7200000), loops = number(editLoops, ok, 0, 1000000);
    if (!ok) { toast(L"Cycle gap: 0–7,200,000 ms. Loops: 0–1,000,000 (0 means forever).", true); return false; }
    sequence().gap = gap; sequence().loops = loops; save(); return true;
}
bool applyEditor(bool announce = true) {
    if(profile().mode==1 && !hasSequence()) { toast(L"Record a macro or create one manually first.",true); return false; }
    if (profile().mode == 2) return applyMouseEditor(announce);
    if (profile().mode == 3) return applyMouseMacroEditor(announce);
    if (state.active) stop();
    bool ok = true; int first = number(editInterval, ok, profile().mode ? 0 : 10, profile().mode ? 7200000 : 3600000);
    int hold = number(editHold, ok, 1, 3600000);
    if(!profile().mode && editHoldForever) ok=true;
    if (!ok || (!profile().mode && !editHoldForever && hold >= first)) { toast(L"Use a repeat interval of at least 10 ms and a shorter hold. Time before a press may be zero.", true); return false; }
    Profile next = profile(); int nextSelected=selectedStep;
    if (!next.mode) {
        int i = repeatIndex(selectedKey);
        Repeat rule{selectedKey, editMods, first, hold, true, editHotkey,editHoldForever};
        if (i >= 0) { rule.enabled = next.repeats[i].enabled; next.repeats[i] = rule; }
        else next.repeats.push_back(rule);
    } else {
        Step step{selectedKey, editMods, hold, first};
        if (selectedStep >= 0 && selectedStep < static_cast<int>(selectedMacro(next)->steps.size())) selectedMacro(next)->steps[selectedStep] = step;
        else { selectedMacro(next)->steps.push_back(step); nextSelected = static_cast<int>(selectedMacro(next)->steps.size()) - 1; }
    }
    if (!commitProfile(next)) return false;
    selectedStep=nextSelected; editorDirty = false;
    if (profile().mode) listScroll = std::max(0, selectedStep - 3);
    else listScroll = std::max(0, repeatIndex(selectedKey) - 3);
    if (announce && !saveFailed) toast(profile().mode ? L"Sequence step saved." : L"Repeat rule saved.");
    redraw(); return true;
}
void start(Hotkey trigger = {}) {
    if(recorder.active()) { finishRecording(trigger); return; }
    if(mouseRecorder.active()) { finishMouseRecording(); return; }
    if(engine) state=engine->snapshot();
    if (state.active) { stop(); return; }
    if(!profile().modeEnabled) { toast(L"Enable a section first."); return; }
    if (editorDirty && !applyEditor(false)) return;
    if ((profile().mode == 1 || profile().mode==3) && !saveSequenceOptions()) return;
    if (profile().mode == 2 && profile().mouse.fixed) {
        POINT point{profile().mouse.x,profile().mouse.y};
        if (!MonitorFromPoint(point,MONITOR_DEFAULTTONULL)) { toast(L"The fixed point is outside your current displays. Pick a new location.",true); return; }
    }
    if(profile().mode==3) {
        if(!hasMouseMacro() || mouseSequence().steps.empty()) { toast(L"Create or record a mouse macro first.",true); return; }
        for(const auto& step:mouseSequence().steps) { POINT p{step.x,step.y}; if(!MonitorFromPoint(p,MONITOR_DEFAULTTONULL)) { toast(L"A mouse macro point is outside your current displays. Edit that point first.",true); return; } }
    }
    if (!registerHotkeys(profile())) return;
    if ((!profile().mode && std::none_of(profile().repeats.begin(), profile().repeats.end(), [](const Repeat& r) { return r.enabled; })) || (profile().mode == 1 && (!hasSequence() || sequence().steps.empty()))) {
        toast(L"Add a repeat rule, or choose a non-empty saved macro first.", true); return;
    }
    if(!prepareContinuousShortcuts(profile())) return;
    engine->start(profile(), trigger); syncTimer();
}
bool stashEditor() { return !editorDirty || applyEditor(false); }

GraphicsPath* rounded(RectF r, float radius) {
    auto* p = new GraphicsPath(); float d = radius * 2;
    p->AddArc(r.X, r.Y, d, d, 180, 90); p->AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p->AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90); p->AddArc(r.X, r.GetBottom() - d, d, d, 90, 90); p->CloseFigure(); return p;
}
void box(Graphics& g, RectF r, Color fill, Color stroke = Color(0, 0, 0, 0), float radius = 10) {
    auto path = std::unique_ptr<GraphicsPath>(rounded(r, radius)); SolidBrush brush(alpha(fill)); g.FillPath(&brush, path.get());
    if (stroke.GetA()) { Pen pen(alpha(stroke), 1); g.DrawPath(&pen, path.get()); }
}
void text(Graphics& g, const std::wstring& value, float x, float y, float w, float h, float size = 13, Color color = Text, bool bold = false, bool center = false) {
    if(!fontFamily) fontFamily = std::make_unique<FontFamily>(L"Segoe UI");
    auto key = std::make_pair(static_cast<int>(size*10),bold);
    auto& font = fontCache[key];
    if(!font) font = std::make_unique<Font>(fontFamily.get(),size,bold ? FontStyleBold : FontStyleRegular,UnitPixel);
    StringFormat format; format.SetLineAlignment(StringAlignmentCenter); format.SetAlignment(center ? StringAlignmentCenter : StringAlignmentNear);
    format.SetTrimming(StringTrimmingEllipsisCharacter); format.SetFormatFlags(StringFormatFlagsNoWrap);
    SolidBrush brush(alpha(color)); g.DrawString(value.c_str(), static_cast<INT>(value.size()), font.get(), RectF(x,y,w,h), &format, &brush);
}
void hit(RectF r, int id, int value = 0) { hits.push_back({r,id,value}); }
void button(Graphics& g, RectF r, const std::wstring& name, int id, bool primary = false, int value = 0, bool enabled = true) {
    float hover = animated(id,hoverId == id && enabled ? 1.0f : 0.0f);
    float press = animated(30000+id,pressedId == id && enabled ? 1.0f : 0.0f,.09);
    r=RectF(r.X+press,r.Y+press,r.Width-press*2,r.Height-press*2);
    Color fill = mix(primary ? Violet : Field,primary ? Color(255,186,169,255) : Color(255,42,52,70),hover);
    box(g, r, fill, primary ? Color(0,0,0,0) : Border, 9);
    text(g, name, r.X + 8, r.Y, r.Width - 16, r.Height, 13, enabled ? (primary ? Bg : Text) : Muted, true, true);
    if (enabled) hit(r,id,value);
}
void inputBox(Graphics& g, RectF rect, HWND edit, int id) {
    box(g,rect,Field,mix(Border,Violet,animated(41000+id,GetFocus()==edit ? 1.0f : 0.0f)),8);
}
#include "ui_mouse.hpp"
#include "ui_profiles.hpp"
#include "ui_macros.hpp"
#include "ui_mouse_macros.hpp"

void buildKeyboard() {
    constexpr float pitch = 36, x = 44;
    auto add = [&](int vk, const wchar_t* label, float units, float row, float width = 1, float height = 1) {
        keyboard.push_back({vk,label,RectF(x + units * pitch,310 + row * 42,width * pitch - 4,height * 42 - 6)});
    };
    keyboard.push_back({VK_ESCAPE,L"Esc",RectF(x,258,32,36)});
    for (int i = 0; i < 12; ++i) keyboard.push_back({VK_F1+i,L"F"+std::to_wstring(i+1),RectF(x + 72 + i*36 + (i/4)*18,258,32,36)});
    const int row0[] = {VK_OEM_3,'1','2','3','4','5','6','7','8','9','0',VK_OEM_MINUS,VK_OEM_PLUS};
    const wchar_t* labels0[] = {L"`",L"1",L"2",L"3",L"4",L"5",L"6",L"7",L"8",L"9",L"0",L"-",L"="};
    for (int i=0;i<13;++i) add(row0[i],labels0[i],static_cast<float>(i),0);
    add(VK_BACK,L"Back",13,0,2);
    add(VK_TAB,L"Tab",0,1,1.5f);
    const wchar_t* q = L"QWERTYUIOP";
    for (int i=0;i<10;++i) { wchar_t label[]{q[i],0}; add(q[i],label,1.5f+i,1); }
    add(VK_OEM_4,L"[",11.5f,1); add(VK_OEM_6,L"]",12.5f,1); add(VK_OEM_5,L"\\",13.5f,1,1.5f);
    add(VK_CAPITAL,L"Caps",0,2,1.75f);
    const wchar_t* a = L"ASDFGHJKL";
    for (int i=0;i<9;++i) { wchar_t label[]{a[i],0}; add(a[i],label,1.75f+i,2); }
    add(VK_OEM_1,L";",10.75f,2); add(VK_OEM_7,L"'",11.75f,2); add(VK_RETURN,L"Enter",12.75f,2,2.25f);
    add(VK_LSHIFT,L"Shift",0,3,2.25f);
    const wchar_t* z = L"ZXCVBNM";
    for (int i=0;i<7;++i) { wchar_t label[]{z[i],0}; add(z[i],label,2.25f+i,3); }
    add(VK_OEM_COMMA,L",",9.25f,3); add(VK_OEM_PERIOD,L".",10.25f,3); add(VK_OEM_2,L"/",11.25f,3); add(VK_RSHIFT,L"Shift",12.25f,3,2.75f);
    add(VK_LCONTROL,L"Ctrl",0,4,1.25f); add(VK_LWIN,L"Win",1.25f,4,1.25f); add(VK_LMENU,L"Alt",2.5f,4,1.25f);
    add(VK_SPACE,L"Space",3.75f,4,6.25f); add(VK_RMENU,L"Alt",10,4,1.25f); add(VK_RWIN,L"Win",11.25f,4,1.25f);
    add(VK_APPS,L"Menu",12.5f,4,1.25f); add(VK_RCONTROL,L"Ctrl",13.75f,4,1.25f);
    auto extra = [&](int vk,const wchar_t* label,float xx,float yy,float ww=32,float hh=36) { keyboard.push_back({vk,label,RectF(xx,yy,ww,hh)}); };
    extra(VK_SNAPSHOT,L"PrtSc",604,258); extra(VK_SCROLL,L"ScrLk",640,258); extra(VK_PAUSE,L"Pause",676,258);
    extra(VK_INSERT,L"Ins",604,310); extra(VK_HOME,L"Home",640,310); extra(VK_PRIOR,L"PgUp",676,310);
    extra(VK_DELETE,L"Del",604,352); extra(VK_END,L"End",640,352); extra(VK_NEXT,L"PgDn",676,352);
    extra(VK_UP,L"↑",640,436); extra(VK_LEFT,L"←",604,478); extra(VK_DOWN,L"↓",640,478); extra(VK_RIGHT,L"→",676,478);
    extra(VK_NUMLOCK,L"Num",728,310); extra(VK_DIVIDE,L"/",764,310); extra(VK_MULTIPLY,L"*",800,310); extra(VK_SUBTRACT,L"-",836,310);
    for (int row=0;row<3;++row) for (int col=0;col<3;++col) { int n=7-row*3+col; auto label=std::to_wstring(n); extra(VK_NUMPAD0+n,label.c_str(),728+col*36.0f,352+row*42.0f); }
    extra(VK_ADD,L"+",836,352,32,78); extra(0x10D,L"Enter",836,436,32,78);
    extra(VK_NUMPAD0,L"0",728,478,68); extra(VK_DECIMAL,L".",800,478);
}

void drawKeyboardUI(Graphics& g) {
    box(g,RectF(28,208,874,328),Surface,Border,14);
    text(g,L"CHOOSE A KEY",45,219,200,22,11,Muted,true);
    text(g,L"Click a key, then save its settings on the right.",300,218,580,23,12,Muted,false,false);
    for (const auto& k : keyboard) {
        bool configured = !profile().mode ? repeatIndex(k.vk)>=0 : std::any_of(profile().macros.begin(),profile().macros.end(),[&](const SequenceMacro& macro) {
            if(macroEditorOpen && hasSequence() && &macro!=selectedMacro(profile())) return false;
            return std::any_of(macro.steps.begin(),macro.steps.end(),[&](const Step& step) { auto keys=chord(step.vk,step.mods); return std::find(keys.begin(),keys.end(),k.vk)!=keys.end(); });
        });
        bool active = std::find(state.keys.begin(),state.keys.end(),k.vk)!=state.keys.end();
        bool selected = k.vk==selectedKey && (!profile().mode || macroEditorOpen);
        Color fill = mix(Field,VioletDark,animated(11000+k.vk,configured ? 1.0f : 0.0f,.2));
        fill = mix(fill,Color(255,60,67,91),animated(1000+k.vk,hoverId==1000+k.vk ? 1.0f : 0.0f));
        float physical=feedbackAmount(k.vk);
        fill=mix(fill,Color(255,103,83,167),physical*.8f);
        Color stroke=mix(active ? Green : Border,Violet,animated(10000+k.vk,selected ? 1.0f : 0.0f));
        box(g,k.rect,fill,mix(stroke,Violet,physical),5);
        drawAssignedOverlay(g,k.rect,animated(52000+k.vk,configured && !selected ? 1.0f : 0.0f,.18)*(1-physical*.85f));
        text(g,k.label,k.rect.X+1,k.rect.Y,k.rect.Width-2,k.rect.Height,k.label.size()>4 ? 9.0f : 11.0f,mix(configured ? Text : Muted,Text,physical),selected,true);
        if (configured) { SolidBrush b(alpha(active ? Green : Violet)); g.FillEllipse(&b,k.rect.GetRight()-7,k.rect.Y+3,3.0f,3.0f); }
        hit(k.rect,1000+k.vk,k.vk);
    }
    if(profile().mode==1 && (!macroEditorOpen || !hasSequence() || recorder.active())) { drawMacroLibrary(g); return; }
    box(g,RectF(28,552,874,274),Surface,Border,14);
    text(g,profile().mode ? wide(sequence().name) : L"Repeat rules",profile().mode ? 146.0f : 48.0f,568,profile().mode ? 308.0f : 240.0f,32,19,Text,true);
    int count=profile().mode ? static_cast<int>(sequence().steps.size()) : static_cast<int>(profile().repeats.size());
    if (profile().mode) {
        button(g,RectF(48,568,84,30),L"‹  Macros",BackToMacros); hit(RectF(142,568,310,30),RenameMacro);
        inputBox(g,RectF(553,568,115,32),editGap,22); inputBox(g,RectF(731,568,84,32),editLoops,23);
        fieldPreview(g,editGap,559,573,72); fieldPreview(g,editLoops,737,573,72);
        text(g,L"Cycle gap",473,568,90,30,11,Muted); text(g,L"ms",638,568,28,30,11,Muted);
        text(g,L"Loops",684,568,46,30,11,Muted); text(g,L"0 = ∞",821,568,60,30,11,Muted);
    } else text(g,L"Each enabled key repeats on its own clock.",370,568,505,30,12,Muted);
    Pen line(alpha(Border),1); g.DrawLine(&line,48,613,882,613);
    if (!count) {
        text(g,profile().mode ? L"Build your first sequence" : L"Give a key a rhythm",65,651,790,34,23,Text,true,true);
        text(g,profile().mode ? L"Pick a key, set its hold and delay, then add a step. Repeat in any order." : L"Pick any key above. Set an interval and hold duration, then click Add repeat key.",55,695,805,30,13,Muted,false,true);
    } else {
        listScroll=std::clamp(listScroll,0,std::max(0,count-4));
        for (int row=0;row<4 && listScroll+row<count;++row) {
            int i=listScroll+row; float y=625+row*43.0f; bool selected=false; std::wstring title,detail;
            if (profile().mode) { const auto& s=sequence().steps[i]; selected=i==selectedStep; title=std::to_wstring(i+1)+L".   "+chordName(s.vk,s.mods); detail=L"Wait "+std::to_wstring(s.delay)+L" ms  →  press  ·  hold "+std::to_wstring(s.hold)+L" ms"; }
            else { const auto& r=profile().repeats[i]; selected=r.vk==selectedKey; title=chordName(r.vk,r.mods); detail=r.holdForever ? L"Held until stopped" : L"Every "+std::to_wstring(r.interval)+L" ms   ·   Hold "+std::to_wstring(r.hold)+L" ms"; if(r.hotkey.vk) detail+=L"   ·   "+hotkeyName(r.hotkey); }
            RectF r(44,y,840,37); if(selected) box(g,r,Color(255,37,37,61),Color(0,0,0,0),7);
            hit(r,2000+i,i);
            if (!profile().mode) {
                const auto& rule=profile().repeats[i]; box(g,RectF(56,y+10,17,17),rule.enabled ? VioletDark : Bg,rule.enabled ? Violet : Border,5);
                if(rule.enabled) text(g,L"✓",56,y+8,17,20,11,Violet,true,true);
                hit(RectF(49,y,37,37),3000+i,i);
            }
            text(g,title,profile().mode ? 57.0f : 89.0f,y,275,37,13,Text,true);
            text(g,detail,360,y,profile().mode ? 360.0f : 454.0f,37,12,Muted);
            if(profile().mode) {
                button(g,RectF(746,y+3,34,31),L"↑",4000+i,false,i,i>0);
                button(g,RectF(786,y+3,34,31),L"↓",5000+i,false,i,i<count-1);
            }
            button(g,RectF(837,y+3,31,31),L"×",6000+i,false,i);
        }
        if(count>4) {
            text(g,std::to_wstring(listScroll+1)+L"–"+std::to_wstring(std::min(count,listScroll+4))+L" of "+std::to_wstring(count)+L"  ·  Scroll for more",50,799,670,20,10,Muted);
            hit(RectF(28,615,874,211),7000);
        }
    }
    box(g,RectF(930,208,322,618),Surface,Border,14);
    text(g,L"KEY SETTINGS",953,221,200,24,11,Muted,true);
    text(g,keyName(selectedKey),953,257,175,44,27,Text,true);
    button(g,RectF(1140,263,89,33),L"Capture",CaptureKey);
    text(g,profile().mode ? (selectedStep>=0 ? L"Editing step "+std::to_wstring(selectedStep+1) : L"Add this key to your sequence.") : (repeatIndex(selectedKey)>=0 ? L"This key has a saved repeat rule." : L"Set up a new repeat rule."),954,304,275,26,12,Muted);
    text(g,profile().mode ? L"Time before this press" : L"Repeat every",954,347,265,24,13,Text,true);
    inputBox(g,RectF(952,379,278,46),editInterval,20); text(g,profile().mode==0 && editHoldForever ? L"" : L"ms",1182,381,35,42,13,Muted);
    text(g,L"Hold key for",954,447,265,24,13,Text,true);
    inputBox(g,RectF(952,479,278,46),editHold,21); text(g,profile().mode==0 && editHoldForever ? L"" : L"ms",1182,481,35,42,13,Muted);
    text(g,L"Modifiers",954,546,265,24,13,Text,true);
    const wchar_t* names[]={L"Ctrl",L"Alt",L"Shift",L"Win"}; const unsigned flags[]={Ctrl,Alt,Shift,Win};
    for(int i=0;i<4;++i) {
        RectF r(953+i*71.0f,578,64,33); bool on=(editMods&flags[i])!=0;
        box(g,r,on ? VioletDark : Field,on ? Violet : Border,7);
        text(g,names[i],r.X,r.Y,r.Width,r.Height,12,on ? Violet : Muted,true,true); hit(r,ModCtrl+i);
    }
    if(!profile().mode) {
        box(g,RectF(954,637,18,18),editHoldForever ? VioletDark : Bg,editHoldForever ? Violet : Border,4);
        if(editHoldForever) text(g,L"✓",954,635,18,20,12,Violet,true,true);
        text(g,L"Hold key until stopped",984,630,245,30,12,Text,true); hit(RectF(953,630,276,30),HoldKeyOption);
        button(g,RectF(953,668,236,36),editHotkey.vk ? L"Key toggle: "+hotkeyName(editHotkey) : L"Key toggle · optional",CapturePerKey);
        button(g,RectF(1195,668,34,36),L"×",ClearPerKey);
    } else {
        text(g,L"Time is measured between press starts.",954,633,275,24,11,Muted);
        drawMacroHotkeyControls(g,668);
    }
    button(g,RectF(953,731,276,42),profile().mode ? (selectedStep>=0 ? L"Save step changes" : L"+   Add sequence step") : (repeatIndex(selectedKey)>=0 ? L"Save key changes" : L"+   Add repeat key"),Apply,true);
    button(g,RectF(953,785,276,27),profile().mode ? (selectedStep>=0 ? L"+  Add another step" : L"Ready to add a step") : (repeatIndex(selectedKey)>=0 ? L"Remove this key" : L"Interval minimum: 10 ms"),profile().mode ? AddAnother : Remove,false,0,profile().mode ? selectedStep>=0 : repeatIndex(selectedKey)>=0);
    bool sustained=profile().mode==0 && editHoldForever;
    text(g,sustained ? L"Not used" : fieldText(editInterval),966,390,202,25,15,sustained ? Muted : Text);
    text(g,sustained ? L"Until stopped" : fieldText(editHold),966,490,202,25,15,sustained ? Muted : Text);
}

void draw(Graphics& g) {
    hits.clear(); uiOpacity=tweenValue(entrance); g.Clear(Bg); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    g.TranslateTransform(offsetX, offsetY); g.ScaleTransform(scale,scale);
    box(g,RectF(30,32,44,44),Violet,Color(0,0,0,0),12); text(g,L"K",30,30,44,46,28,Bg,true,true);
    text(g,L"Keyflow",90,26,260,41,29,Text,true); text(g,profile().modeEnabled ? L"Your keys. Your timing." : L"Section disabled · choose a tab to enable",92,68,440,23,13,Muted);
    Color status = recordingActive() ? Red : state.active ? (state.paused ? Violet : Green) : Muted;
    box(g,RectF(553,42,174,34),Surface,Border,17);
    SolidBrush dot(status); g.FillEllipse(&dot,566,55,8,8);
    text(g,recordingActive() ? L"Recording" : state.active ? playbackStatusText() : L"Ready when you are",582,42,136,34,12,status,true);
    button(g,RectF(978,40,70,36),L"+ New",NewProfile,false,0,!recordingActive());
    drawProfileActions(g); drawSettingsGear(g);
    box(g,RectF(28,116,652,50),Surface,Border,12);
    tabPosition.to(32+profile().mode*160.0f,frameNow,.24);
    box(g,RectF(tweenValue(tabPosition),120,160,42),VioletDark,Color(0,0,0,0),9);
    const wchar_t* tabs[]{L"Repeat keys",L"Sequence macro",L"Autoclicker",L"Mouse macro"};
    const int tabIds[]{TabRepeat,TabSequence,TabMouse,TabMouseMacro};
    for(int i=0;i<4;++i) { text(g,tabs[i],34+i*160.0f,120,156,42,13,profile().mode==i ? Text : Muted,true,true); hit(RectF(32+i*160.0f,120,160,42),tabIds[i]); }
    button(g,RectF(700,116,202,50),L"Toggle:  " + hotkeyName(profile().toggle),ToggleGlobal,false,0,!recordingActive());
    button(g,RectF(930,116,322,50),recordingActive() ? L"■   Stop & save recording" : state.active ? L"■   Stop all" : L"▶   Start " + std::wstring(profile().mode==3 ? L"mouse macro" : (profile().mode==2 ? L"clicking" : (profile().mode==1 ? L"sequence" : L"repeat keys"))),StartStop,!state.active);
    button(g,RectF(930,174,322,26),L"Emergency stop:  "+hotkeyName(document.emergency),ToggleEmergency,false,0,!recordingActive());
    text(g,L"Shortcuts available in ⚙ options",700,172,202,22,10,Muted);
    uiOpacity = tweenValue(entrance)*tweenValue(contentFade);
    if(profile().mode==2) drawMouseUI(g); else if(profile().mode==3) drawMouseMacroUI(g); else drawKeyboardUI(g);
    uiOpacity = tweenValue(entrance);
    float noticeAlpha = tweenValue(toastFade);
    if(!notice.empty() && noticeAlpha>.001f) { uiOpacity=tweenValue(entrance)*noticeAlpha; text(g,notice,31,840,1218,31,12,noticeError ? Red : Green); }
    if(noticeAlpha<.999f) {
        uiOpacity=tweenValue(entrance)*(1-noticeAlpha);
        text(g,L"Stop all: "+hotkeyName(document.emergency)+L"   ·   Playback pauses while you edit this window.",31,840,880,31,12,Muted);
        text(g,std::to_wstring(state.count)+(profile().mode>=2 ? L" clicks   ·   " : L" presses   ·   ")+(saveFailed ? L"Save failed" : L"Auto-saved"),915,840,336,31,12,saveFailed ? Red : Muted,false,false);
    }
    uiOpacity=tweenValue(entrance);
    // Stand-ins occupy the same bounds while native controls fade into view.
    if(!IsWindowVisible(profileCombo)) {
        paintProfileSelectorFace(g,RectF(754,42,210,34),wide(profile().name),0,0,false,false);
    }
    if(tweenValue(overlayFade)>.001f) {
        uiOpacity=tweenValue(overlayFade);
        SolidBrush shade(alpha(Color(215,8,11,18))); g.FillRectangle(&shade,0,0,Width,Height);
        box(g,RectF(380,300,520,240),Surface,Border,18);
        text(g,lastCaptureType==1 ? L"Press a keyboard key" : lastCaptureType==5 ? L"Set macro hotkey" : (lastCaptureType==4 ? L"Set emergency stop shortcut" : L"Press your new hotkey"),402,327,476,48,25,Text,true,true);
        text(g,lastCaptureType==1 ? L"Include F13–F24, media keys, or keys not shown above." : L"Use a function key, or a key with Ctrl, Alt, Shift, or Win.",399,391,482,31,13,Muted,false,true);
        text(g,L"Release the key to finish. Press Esc to cancel.",399,438,482,34,13,Violet,false,true);
        text(g,L"Windows reserves F12 for debugging.",399,490,482,24,11,Muted,false,true);
    }
}

void moveControl(HWND control,float x,float y,float w,float h) {
    int px=static_cast<int>(offsetX+x*scale),py=static_cast<int>(offsetY+y*scale),pw=static_cast<int>(w*scale),ph=static_cast<int>(h*scale);
    if(layoutBatch) layoutBatch=DeferWindowPos(layoutBatch,control,nullptr,px,py,pw,ph,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOREDRAW);
    else SetWindowPos(control,nullptr,px,py,pw,ph,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOREDRAW);
}
void updateControlVisibility() {
    bool clearOverlay = !capture.target && !interactiveSizing && !compactView && tweenValue(overlayFade)<.001f;
    bool headerReady = clearOverlay && tweenValue(entrance)>.995f;
    bool bodyReady = headerReady && tweenValue(contentFade)>.995f;
    auto show=[](HWND h,bool visible) {
        bool styledVisible=h && (GetWindowLongPtrW(h,GWL_STYLE)&WS_VISIBLE)!=0;
        if(h && styledVisible!=visible) ShowWindow(h,visible ? SW_SHOW : SW_HIDE);
    };
    show(profileCombo,headerReady);
    bool editing=profile().mode==3 ? (hasMouseMacro() && !recordingActive()) : (profile().mode!=1 || (macroEditorOpen && hasSequence() && !recorder.active()));
    show(editInterval,bodyReady && editing && profile().mode!=2 && (profile().mode!=0 || !editHoldForever));
    bool mouseEditor=bodyReady && profile().mode==2;
    show(editClickRate,mouseEditor && editMouse.timingUnit==ClickCPS);
    for(auto h:{editClickHours,editClickMinutes,editClickSeconds,editClickMilliseconds})show(h,mouseEditor && editMouse.timingUnit!=ClickCPS);
    show(editClickOffset,mouseEditor);EnableWindow(editClickOffset,editMouse.randomOffset);
    show(editHold,bodyReady && editing && (profile().mode!=0 || !editHoldForever) && (profile().mode!=2 || mouseAdvancedOptions));
    show(editGap,bodyReady && ((profile().mode==1 && macroEditorOpen && hasSequence()) || (profile().mode==3 && hasMouseMacro())) && !recordingActive()); show(editLoops,bodyReady && ((profile().mode==1 && macroEditorOpen && hasSequence()) || (profile().mode==3 && hasMouseMacro())) && !recordingActive());
    for(auto h:{editMouseGap,editMouseDelay}) show(h,bodyReady && ((profile().mode==2 && mouseAdvancedOptions) || (profile().mode==3 && hasMouseMacro() && !recordingActive())));
    show(editMouseLimit,mouseEditor && mouseAdvancedOptions);
    for(auto h:{editPointX,editPointY,editMoveTime}) show(h,bodyReady && profile().mode==3 && hasMouseMacro() && !recordingActive());
}
void layout() {
    RECT r; GetClientRect(window,&r); int title=captionHeight(window);
    scale=std::max(.1f,std::min((r.right-r.left)/static_cast<float>(canvasWidth()),std::max(1L,r.bottom-r.top-title)/static_cast<float>(canvasHeight())));
    offsetX=((r.right-r.left)-canvasWidth()*scale)/2; offsetY=title+((r.bottom-r.top-title)-canvasHeight()*scale)/2;
    if(interactiveSizing) { updateControlVisibility(); return; }
    layoutCaptionButtons();
    if(compactView) { updateControlVisibility(); redraw(); return; }
    layoutBatch=BeginDeferWindowPos(20);
    int fontHeight=std::max(1,static_cast<int>(15*scale));
    if(!editFont || editFontHeight!=fontHeight) {
        HFONT next=CreateFontW(-fontHeight,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        if(next) { HFONT old=editFont; editFont=next; editFontHeight=fontHeight;
            for(auto h:{editInterval,editHold,editGap,editLoops,profileCombo,editMouseGap,editMouseLimit,editMouseDelay,editPointX,editPointY,editMoveTime,editClickRate,editClickHours,editClickMinutes,editClickSeconds,editClickMilliseconds,editClickOffset}) SendMessageW(h,WM_SETFONT,reinterpret_cast<WPARAM>(editFont),FALSE);
            if(old) DeleteObject(old);
        }
    }
    if(profile().mode==2) {
        // Queue each HWND once. Re-queuing shared edits left them at stale
        // coordinates on Windows while the canvas drew the new positions.
        moveControl(editClickRate,965,505,252,25);
        HWND durations[]{editClickHours,editClickMinutes,editClickSeconds,editClickMilliseconds};
        for(int i=0;i<4;++i) {auto r=mouseIntervalRect(i);moveControl(durations[i],r.X+9,r.Y+8,r.Width-18,25);}
        moveControl(editClickOffset,1120,557,73,24);
        HWND options[]{editHold,editMouseGap,editMouseLimit,editMouseDelay};
        for(int i=0;i<4;++i) {auto r=mouseAdvancedRect(i);moveControl(options[i],r.X+12,r.Y+8,r.Width-24,25);}
    } else if(profile().mode!=3) {
        moveControl(editInterval,966,390,202,25);moveControl(editHold,966,490,202,25);
        moveControl(editGap,559,573,72,25);moveControl(editLoops,737,573,72,25);
    }
    moveControl(profileCombo,754,42,210,34);
    if(optionsTooltip) {
        TOOLINFOW tool{sizeof(tool)}; tool.hwnd=window; tool.uId=1;
        tool.rect={static_cast<LONG>(offsetX+1200*scale),static_cast<LONG>(offsetY+40*scale),static_cast<LONG>(offsetX+1252*scale),static_cast<LONG>(offsetY+76*scale)};
        SendMessageW(optionsTooltip,TTM_NEWTOOLRECTW,0,reinterpret_cast<LPARAM>(&tool));
    }
    if(profile().mode==3) {
        moveControl(editPointX,965,342,105,25); moveControl(editPointY,1111,342,104,25);
        moveControl(editInterval,965,426,105,25); moveControl(editHold,1111,426,104,25);
        moveControl(editMoveTime,965,510,105,25); moveControl(editMouseGap,1111,510,104,25);
        moveControl(editGap,150,773,103,25); moveControl(editLoops,391,773,78,25); moveControl(editMouseDelay,647,773,89,25);
    }
    if(layoutBatch) EndDeferWindowPos(layoutBatch); layoutBatch=nullptr;
    updateControlVisibility();
    RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_NOERASE);
}
LRESULT CALLBACK editProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR,DWORD_PTR) {
    if(msg==WM_SETFOCUS || msg==WM_KILLFOCUS) redraw();
    if(msg==WM_KEYDOWN && w==VK_ESCAPE) { stop(); SetFocus(window); return 0; }
    if(msg==WM_KEYDOWN && w==VK_RETURN) {
        if(hwnd==editGap || hwnd==editLoops) saveSequenceOptions(); else applyEditor();
        SetFocus(window); return 0;
    }
    return DefSubclassProc(hwnd,msg,w,l);
}
bool dispatchEditorReturn(const MSG& message) {
    if(message.message!=WM_KEYDOWN || message.wParam!=VK_RETURN)return false;
    DWORD_PTR data=0;if(!GetWindowSubclass(message.hwnd,editProc,1,&data))return false;
    SendMessageW(message.hwnd,message.message,message.wParam,message.lParam);return true;
}
LRESULT CALLBACK captureHook(int code,WPARAM w,LPARAM l) {
    if(code<0 || !capture.target) return CallNextHookEx(capture.hook,code,w,l);
    const auto* k=reinterpret_cast<KBDLLHOOKSTRUCT*>(l);
    if(k->flags & LLKHF_INJECTED) return CallNextHookEx(capture.hook,code,w,l);
    bool down=w==WM_KEYDOWN || w==WM_SYSKEYDOWN;
    int vk=static_cast<int>(k->vkCode);
    if(capture.target==1 && vk==VK_RETURN && (k->flags&LLKHF_EXTENDED)) vk=0x10D;
    if(down) {
        if(std::find(capture.swallowed.begin(),capture.swallowed.end(),vk)==capture.swallowed.end()) capture.swallowed.push_back(vk);
        if(!capture.found && (capture.target==1 || !isModifier(vk))) {
            capture.key={0,vk};
            if(capture.target!=1) {
                // Swallowed modifiers do not update Windows' async key state.
                for(int held : capture.swallowed) {
                    if(held==VK_CONTROL || held==VK_LCONTROL || held==VK_RCONTROL) capture.key.mods|=Ctrl;
                    if(held==VK_MENU || held==VK_LMENU || held==VK_RMENU) capture.key.mods|=Alt;
                    if(held==VK_SHIFT || held==VK_LSHIFT || held==VK_RSHIFT) capture.key.mods|=Shift;
                    if(held==VK_LWIN || held==VK_RWIN) capture.key.mods|=Win;
                }
                if(GetAsyncKeyState(VK_CONTROL)&0x8000) capture.key.mods|=Ctrl;
                if(GetAsyncKeyState(VK_MENU)&0x8000) capture.key.mods|=Alt;
                if(GetAsyncKeyState(VK_SHIFT)&0x8000) capture.key.mods|=Shift;
                if((GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN))&0x8000) capture.key.mods|=Win;
            }
            capture.found=true;
        }
        return 1;
    }
    auto it=std::find(capture.swallowed.begin(),capture.swallowed.end(),vk);
    bool swallowed=it!=capture.swallowed.end();
    if(swallowed) capture.swallowed.erase(it);
    if(capture.found && capture.swallowed.empty()) PostMessageW(window,CaptureDone,0,0);
    return swallowed ? 1 : CallNextHookEx(capture.hook,code,w,l);
}
void cancelCapture() {
    if(capture.hook) UnhookWindowsHookEx(capture.hook); capture=Capture{};
    overlayFade.to(0,motionNow(),.16);
    KillTimer(window,3); registerHotkeys(profile()); layout();
}
void beginCapture(int target) {
    if(recordingActive()) return;
    if(target==5 && !hasSequence())return;
    stop(); unregisterHotkeys(); capture=Capture{}; capture.target=target;
    if(target==5)capture.macroIndex=profile().activeMacro;
    capture.hook=SetWindowsHookExW(WH_KEYBOARD_LL,captureHook,instance,0);
    if(!capture.hook) { capture=Capture{}; registerHotkeys(profile()); toast(L"Could not capture keyboard input. Try choosing a key on the keyboard above.",true); return; }
    lastCaptureType=target; overlayFade.to(1,motionNow(),.2);
    SetTimer(window,3,15000,nullptr); SetFocus(window); layout();
}
void finishCapture() {
    int target=capture.target,index=capture.macroIndex; auto key=capture.key; cancelCapture();
    if(key.vk==VK_ESCAPE) { toast(L"Key capture cancelled."); return; }
    if(target==1) {
        if(profile().mode==1 && macroEditorOpen && hasSequence()) { selectedKey=key.vk; editorDirty=true; redraw(); return; }
        if(!stashEditor()) return; selectedKey=key.vk; selectedStep=-1; loadEditor(); return;
    }
    if(!validHotkey(key)) { toast(L"Choose a key other than F12, with optional modifiers.",true); return; }
    if(target==2) { Profile next=profile(); next.toggle=key; if(commitProfile(next)) toast(L"Toggle shortcut changed to "+hotkeyName(key)+L"."); }
    else if(target==4) { if(commitEmergency(key)) toast(L"Emergency stop changed to "+hotkeyName(key)+L" for all profiles."); }
    else if(target==5) {if(setMacroHotkey(index,key))toast(L"Macro hotkey saved: "+hotkeyName(key)+L". Press it again to stop that macro.");}
    else { editHotkey=key; editorDirty=true; toast(L"Hotkey selected. Save the key settings to apply it."); }
}

struct NameDialog { HWND hwnd=nullptr,edit=nullptr; HFONT font=nullptr; std::wstring result,initial; bool accepted=false; };
LRESULT CALLBACK nameProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l) {
    auto* d=reinterpret_cast<NameDialog*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if(msg==WM_CREATE) {
        d=static_cast<NameDialog*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams); d->hwnd=hwnd; SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(d));
        CreateWindowW(L"STATIC",L"Name",WS_CHILD|WS_VISIBLE,22,19,330,24,hwnd,nullptr,instance,nullptr);
        d->edit=CreateWindowExW(0,L"EDIT",d->initial.c_str(),WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,28,56,338,25,hwnd,reinterpret_cast<HMENU>(10),instance,nullptr);
        CreateWindowW(L"BUTTON",L"Save",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,210,108,162,35,hwnd,reinterpret_cast<HMENU>(IDOK),instance,nullptr);
        CreateWindowW(L"BUTTON",L"Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,104,108,96,35,hwnd,reinterpret_cast<HMENU>(IDCANCEL),instance,nullptr);
        d->font=CreateFontW(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        for(HWND child=GetWindow(hwnd,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)) SendMessageW(child,WM_SETFONT,reinterpret_cast<WPARAM>(d->font),TRUE);
        SendMessageW(d->edit,EM_SETLIMITTEXT,60,0); SendMessageW(d->edit,EM_SETSEL,0,-1); return 0;
    }
    if(msg==WM_PAINT) {
        PAINTSTRUCT ps; HDC dc=BeginPaint(hwnd,&ps);
        { Graphics g(dc); g.Clear(Surface); g.SetSmoothingMode(SmoothingModeAntiAlias);
          box(g,RectF(22,51,350,35),Field,GetFocus()==d->edit ? Violet : Border,7); }
        EndPaint(hwnd,&ps); return 0;
    }
    if(msg==WM_DRAWITEM) {
        auto* item=reinterpret_cast<DRAWITEMSTRUCT*>(l);
        if(item->CtlType==ODT_BUTTON) {
            Graphics g(item->hDC); g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
            RectF r(0,0,static_cast<float>(item->rcItem.right-item->rcItem.left),static_cast<float>(item->rcItem.bottom-item->rcItem.top));
            g.Clear(Surface); bool primary=item->CtlID==IDOK,down=(item->itemState&ODS_SELECTED)!=0;
            Color fill=primary ? (down ? Color(255,145,124,235) : Violet) : (down ? Color(255,42,52,70) : Field);
            box(g,RectF(.5f,.5f,r.Width-1,r.Height-1),fill,(item->itemState&ODS_FOCUS) ? Violet : (primary ? Violet : Border),7);
            text(g,primary ? L"Save" : L"Cancel",0,0,r.Width,r.Height,13,primary ? Bg : Text,true,true); return TRUE;
        }
    }
    if(msg==WM_DESTROY && d && d->font) { DeleteObject(d->font); d->font=nullptr; }
    if(msg==WM_COMMAND && LOWORD(w)==IDOK) {
        wchar_t value[128]{}; GetWindowTextW(d->edit,value,128); d->result=value;
        while(!d->result.empty() && iswspace(d->result.back())) d->result.pop_back();
        while(!d->result.empty() && iswspace(d->result.front())) d->result.erase(d->result.begin());
        if(d->result.empty() || utf8(d->result).size()>120) { MessageBeep(MB_ICONWARNING); return 0; }
        d->accepted=true; DestroyWindow(hwnd); return 0;
    }
    if((msg==WM_COMMAND && LOWORD(w)==IDCANCEL) || msg==WM_CLOSE) { DestroyWindow(hwnd); return 0; }
    if(msg==WM_CTLCOLORSTATIC || msg==WM_CTLCOLOREDIT) {
        SetTextColor(reinterpret_cast<HDC>(w),RGB(236,240,249));
        SetBkColor(reinterpret_cast<HDC>(w),msg==WM_CTLCOLOREDIT ? RGB(31,39,53) : RGB(22,28,39));
        return reinterpret_cast<LRESULT>(msg==WM_CTLCOLOREDIT ? fieldBrush : surfaceBrush);
    }
    return DefWindowProcW(hwnd,msg,w,l);
}
bool askName(const std::wstring& title,const std::wstring& initial,std::string& name) {
    stop(); NameDialog d; d.initial=initial; RECT r; GetWindowRect(window,&r);
    HWND dialog=CreateWindowExW(WS_EX_DLGMODALFRAME,L"Keyflow.Name",title.c_str(),WS_POPUP|WS_CAPTION|WS_SYSMENU|WS_CLIPCHILDREN,r.left+(r.right-r.left-410)/2,r.top+(r.bottom-r.top-205)/2,410,205,window,nullptr,instance,&d);
    if(!dialog) return false;
    BOOL dark=TRUE; DwmSetWindowAttribute(dialog,20,&dark,sizeof(dark));
    EnableWindow(window,FALSE); ShowWindow(dialog,SW_SHOW); SetFocus(d.edit);
    MSG m; while(IsWindow(dialog) && GetMessageW(&m,nullptr,0,0)>0) {
        if(m.message==WM_KEYDOWN && m.wParam==VK_ESCAPE) { DestroyWindow(dialog); continue; }
        if(m.message==WM_KEYDOWN && m.wParam==VK_RETURN) { SendMessageW(dialog,WM_COMMAND,IDOK,0); continue; }
        if(!IsDialogMessageW(dialog,&m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    }
    EnableWindow(window,TRUE); SetForegroundWindow(window); if(d.accepted) name=utf8(d.result); return d.accepted;
}
#include "macro_actions.hpp"
#include "mouse_macro_actions.hpp"

void newProfile(bool duplicate=false) {
    if(!stashEditor() || !saveSequenceOptions()) return; stop();
    if(document.profiles.size()>=100) { toast(L"Maximum of 100 profiles reached.",true); return; }
    std::string name;
    if(!askName(duplicate ? L"Duplicate profile" : L"New profile",duplicate ? wide(profile().name)+L" copy" : L"New profile",name)) return;
    Profile p=duplicate ? profile() : Profile{}; p.name=name;
    if(!duplicate && p.toggle==document.emergency) p.toggle={0,VK_F7};
    document.profiles.push_back(p); document.active=static_cast<int>(document.profiles.size())-1;
    state=Snapshot{}; contentFade.restart(0,1,motionNow(),.2); updateControlVisibility(); selectedStep=-1; listScroll=0; refreshProfiles(); registerHotkeys(profile()); loadEditor(); layout(); save();
}
void exportProfile() {
    if(!stashEditor()) return; stop();
    wchar_t path[MAX_PATH]=L"Keyflow-profile.kfp";
    OPENFILENAMEW ofn{sizeof(ofn)}; ofn.hwndOwner=window; ofn.lpstrFilter=L"Keyflow profile (*.kfp)\0*.kfp\0\0"; ofn.lpstrFile=path; ofn.nMaxFile=MAX_PATH; ofn.lpstrDefExt=L"kfp"; ofn.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;
    if(GetSaveFileNameW(&ofn)) { Document out; out.profiles={profile()}; out.emergency=document.emergency; out.reactive=document.reactive; out.animations=document.animations; bool ok=atomicWrite(path,serialize(out)); toast(ok ? L"Profile exported." : L"Could not export this profile.",!ok); }
}
void importProfile() {
    if(!stashEditor()) return; stop();
    wchar_t path[MAX_PATH]{}; OPENFILENAMEW ofn{sizeof(ofn)}; ofn.hwndOwner=window; ofn.lpstrFilter=L"Keyflow profile (*.kfp)\0*.kfp\0\0"; ofn.lpstrFile=path; ofn.nMaxFile=MAX_PATH; ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
    if(!GetOpenFileNameW(&ofn)) return;
    std::string data,error; Document imported;
    if(!readFile(path,data) || !parse(data,imported,error)) { toast(L"Import failed: "+wide(error.empty() ? "File could not be read." : error),true); return; }
    if(document.profiles.size()+imported.profiles.size()>100) { toast(L"Import would exceed the maximum of 100 profiles.",true); return; }
    for(const auto& candidate:imported.profiles) {
        auto reason=validate(candidate,document.emergency);
        if(!reason.empty()) { toast(L"Import conflicts with your emergency stop: "+wide(reason)+L" Change that binding before importing.",true); return; }
    }
    int index=static_cast<int>(document.profiles.size());
    Document next=document; next.profiles.insert(next.profiles.end(),imported.profiles.begin(),imported.profiles.end()); next.active=index+imported.active;
    auto reason=validateEmergency(next,next.emergency); if(!reason.empty()) { toast(wide(reason),true); return; }
    document=std::move(next);
    state=Snapshot{}; contentFade.restart(0,1,motionNow(),.2); updateControlVisibility(); selectedStep=-1; listScroll=0; refreshProfiles(); registerHotkeys(profile()); loadEditor(); layout(); save(); toast(L"Profile imported. Playback is stopped.");
}
void showMenu() {
    if(recordingActive()) return;
    if(capture.target || pickingPoint || profilePopupOpen) return;
    std::vector<ProfileMenuRow> rows;
    auto add=[&](UINT id,const wchar_t* label,bool checked=false,bool danger=false) {
        ProfileMenuRow row; row.command=id; row.label=label; row.checked=checked; row.danger=danger; rows.push_back(std::move(row));
    };
    auto separator=[&] { ProfileMenuRow row; row.separator=true; rows.push_back(std::move(row)); };
    add(1,L"Rename profile…"); add(2,L"Duplicate profile…"); add(3,L"Delete profile…",false,true);
    separator(); add(4,L"Import profile…"); add(5,L"Export profile…");

    int choice=trackProfileMenu(rows,1186,82,true);
    if(choice==1) { if(!stashEditor()) return; std::string name; if(askName(L"Rename profile",wide(profile().name),name)) { profile().name=name; refreshProfiles(); save(); } }
    if(choice==2) newProfile(true);
    if(choice==3) {
        if(MessageBoxW(window,L"Delete the current profile and its saved rules?",L"Delete profile",MB_YESNO|MB_ICONQUESTION)!=IDYES) return;
        stop(); document.profiles.erase(document.profiles.begin()+document.active);
        if(document.profiles.empty()) { Profile fresh; if(fresh.toggle==document.emergency) fresh.toggle={0,VK_F7}; document.profiles.push_back(fresh); }
        document.active=0; state=Snapshot{}; contentFade.restart(0,1,motionNow(),.2); updateControlVisibility(); selectedStep=-1; listScroll=0; refreshProfiles(); registerHotkeys(profile()); loadEditor(); layout(); save();
    }
    if(choice==4) importProfile(); if(choice==5) exportProfile();

}

void showHelp() {
    MessageBoxW(window,
        L"KEYFLOW 1.0  •  Keyboard and mouse automation\nMacro hotkeys build 10\n\n"
        L"REPEAT KEYS\nClick a keyboard key, set its repeat interval and hold duration, then Add / Save. Each enabled key runs independently. Check Hold key until stopped for continuous holding. Optional per-key hotkeys toggle individual rules.\n\n"
        L"SEQUENCE MACROS\nRecord a new macro, type your keys, then Stop & save. Create manually opens the same editor. Edit keys, holds, modifiers and milliseconds between press starts; overlapping holds are preserved. Cycle gap follows the final release; Loops = 0 repeats forever. Each macro can have an optional hotkey: click Macro hotkey in its editor or the selected-macro panel. The shortcut starts that macro, or stops it if already running; another macro replaces the current session. Clear with the adjacent ×. Bindings belong to the active profile and work minimized/in the tray. They are suspended during recording/capture and must not conflict with other shortcuts or output keys.\n\n"
        L"AUTOCLICKER\nChoose the button and Single or Double. Click interval has separate Hours, Minutes, Seconds and Milliseconds fields; they add together. Custom CPS is a separate option. Switching options does not convert the numbers you entered. Optional Random offset adds or subtracts up to the selected milliseconds each interval, bounded by the click duration. More options reveals hold, double-click gap, action limit and start delay. Hold = 0 sends an instant tap; zero actions repeats until stopped. Save applies everything in compact view too. Fixed mode remembers the last point; Pick location replaces it.\n\n"
        L"MOUSE MACROS\nRecord clicks in another app or create a macro manually. Edit each point, button, wait, hold and movement time. Move-only steps reposition the pointer without clicking. Waits follow the previous completed action, and movement uses a smooth ease. Loops = 0 repeats forever.\n\n"
        L"CONTROLS\nOpen the gear (Alt+S) for Change toggle or Change emergency stop. Defaults: F6 toggles playback; Ctrl+Shift+F10 stops everything. The emergency shortcut applies to every profile. F12 is reserved by Windows. Capture selects physical keys, including F13–F24 and media keys. The laptop Fn key is usually handled by hardware and cannot be captured.\n\n"
        L"LIVE FEEDBACK\nPhysical keys and mouse buttons light up while Keyflow is visible. Turn Live input feedback off in the gear options. Outside explicit recording, only current press states are held in memory.\n\n"
        L"Keyboard output goes to the focused app and pauses in Keyflow. Full-size mouse editing also pauses playback. In compact view, mouse playback continues while Keyflow has focus if its click target is outside the app; targeting any Keyflow window pauses it. Activation keys must be released before playback begins. Minimize normally to keep playing. Tray mode is OFF by default. Enable Minimize & close to system tray in the gear options; right-click the tray icon for Show, Stop all or Exit. Exit releases held keys.\n\n"
        L"WINDOW & MENUS\nOne themed title bar has a centered logo and a slim mirrored arrow beside Minimize. The arrow opens compact view: Start/Stop, status and four animated exclusive section switches. Selecting a section does not start output. Drag an edge or corner to resize in fixed proportions. Idle submenus stay open if you switch apps and close if you click elsewhere inside Keyflow. During playback they also close when switching apps.\n\n"
        L"Profiles save automatically to %LOCALAPPDATA%\\Keyflow\\profiles.kfp. Import / Export makes portable copies.\n\n"
        L"Timing is best effort under Windows scheduling. Some games ignore synthetic input. If the target runs as administrator, Keyflow needs the same privilege level. No network access or background installation.\n\n"
        L"Built for Windows 10 / 11, x64.",L"Keyflow • Help",MB_OK|MB_ICONINFORMATION);
}
#include "ui_settings.hpp"

void showProfileSwitcher() {
    if(recordingActive()) return;
    if(capture.target || pickingPoint || profilePopupOpen) return;
    std::vector<ProfileMenuRow> rows; rows.reserve(document.profiles.size());
    for(size_t i=0;i<document.profiles.size();++i) {
        ProfileMenuRow row; row.label=wide(document.profiles[i].name); row.command=100+static_cast<UINT>(i);
        row.checked=static_cast<int>(i)==document.active; row.width=230; rows.push_back(std::move(row));
    }
    int next=trackProfileMenu(rows,754,82)-100;
    if(next<0 || next>=static_cast<int>(document.profiles.size()) || next==document.active) return;
    if(!stashEditor()) return;
    stop(); state=Snapshot{}; contentFade.restart(0,1,motionNow(),.2); updateControlVisibility();
    document.active=next; selectedStep=-1; listScroll=0; refreshProfiles(); registerHotkeys(profile()); loadEditor(); layout(); save();
}

void action(int id,int value) {
    if(mouseRecorder.active()) {
        if(id==RecordMouseMacro || id==StartStop || id==StopAll) finishMouseRecording();
        if(id==CancelRecording) cancelMouseRecording();
        return;
    }
    if(recorder.active()) {
        if(id==RecordMacro || id==StartStop || id==StopAll) finishRecording();
        if(id==CancelRecording) cancelRecording();
        return;
    }
    if(id>=8000 && id<8100) { openMacro(value); return; }
    if(id>=8200 && id<8300) { openMacro(value); start(); return; }
    if(id>=8400 && id<8500) { deleteMacro(value); return; }
    if(capture.target) return;
    if(pickingPoint) { cancelPointPick(); toast(L"Point selection cancelled."); return; }
    if(mouseMacroAction(id,value)) return;
    if(id==MouseTimingInterval || id==MouseTimingCps) {changeMouseTimingMode(id==MouseTimingCps);return;}
    if(id==MouseRandomOffset) {stop();editMouse.randomOffset=!editMouse.randomOffset;editorDirty=true;updateControlVisibility();redraw();return;}
    if(id==MouseAdvanced) {mouseAdvancedOptions=!mouseAdvancedOptions;layout();redraw();return;}
    if(id>=MouseLeft && id<=MousePreset25) { mouseAction(id); return; }
    if(id>=1000 && id<2000) {
        if(profile().mode==1 && !macroEditorOpen) { toast(L"Open a saved macro or create one first."); return; }
        if(profile().mode==1) { stop(); selectedKey=value; editorDirty=true; redraw(); return; }
        if(!stashEditor()) return; stop(); selectedKey=value; selectedStep=-1; loadEditor(); return;
    }
    if(id>=2000 && id<2500) {
        if(!stashEditor()) return; stop();
        if(profile().mode) selectedStep=value; else selectedKey=profile().repeats[value].vk;
        loadEditor(); return;
    }
    if(id>=3000 && id<3500) { stop(); profile().repeats[value].enabled=!profile().repeats[value].enabled; save(); redraw(); return; }
    if(id>=4000 && id<5500) {
        if(!stashEditor()) return; stop(); int dest=value+(id>=5000 ? 1 : -1);
        Profile next=profile(); auto& steps=selectedMacro(next)->steps; std::swap(steps[value],steps[dest]);
        if(!commitProfile(next)) return; selectedStep=dest; listScroll=std::clamp(dest-2,0,std::max(0,static_cast<int>(sequence().steps.size())-4));
        save(); loadEditor(); return;
    }
    if(id>=6000 && id<6500) {
        stop(); if(profile().mode) { Profile next=profile(); auto& steps=selectedMacro(next)->steps; steps.erase(steps.begin()+value); if(!commitProfile(next)) return; selectedStep=-1; }
        else profile().repeats.erase(profile().repeats.begin()+value);
        registerHotkeys(profile()); save(); loadEditor(); return;
    }
    switch(id) {
    case TabRepeat: case TabSequence: case TabMouse: case TabMouseMacro: {
        int mode=id==TabMouseMacro ? 3 : (id==TabMouse ? 2 : (id==TabSequence ? 1 : 0));
        if(profile().mode==mode && profile().modeEnabled) return;
        if(!stashEditor()) return; if((profile().mode==1 || profile().mode==3) && !saveSequenceOptions()) return; stop();
        macroEditorOpen=false; profile().mode=mode; profile().modeEnabled=true; state=Snapshot{}; selectedStep=-1; listScroll=0;
        contentFade.restart(0,1,motionNow(),.2); updateControlVisibility(); loadEditor(); layout(); save(); break;
    }
    case HoldKeyOption: stop(); editHoldForever=!editHoldForever; editorDirty=true; updateControlVisibility(); redraw(); break;
    case CompactToggle: setCompactView(!compactView); break;
    case CompactSection0: case CompactSection1: case CompactSection2: case CompactSection3: selectCompactSection(id-CompactSection0); break;
    case RecordMacro: beginRecording(); break;
    case NewManualMacro: createManualMacro(); break;
    case BackToMacros:
        if(!stashEditor() || !saveSequenceOptions()) return;
        macroEditorOpen=false; selectedStep=-1; listScroll=0; loadEditor(); layout(); break;
    case RenameMacro: renameMacro(); break;
    case ToggleGlobal: case ToggleEmergency: case SettingsMenu: showSettings(); break;

    case StartStop: start(); break;
    case CaptureKey: beginCapture(1); break;
    case CapturePerKey: beginCapture(3); break;
    case ClearPerKey: editHotkey={}; editorDirty=true; redraw(); break;
    case CaptureMacroHotkey: if(hasSequence() && stashEditor() && saveSequenceOptions())beginCapture(5);break;
    case ClearMacroHotkey: if(hasSequence() && setMacroHotkey(profile().activeMacro,{}))toast(L"Macro hotkey removed.");break;
    case ModCtrl: case ModAlt: case ModShift: case ModWin: {
        stop(); const unsigned flags[]={Ctrl,Alt,Shift,Win}; editMods^=flags[id-ModCtrl]; editorDirty=true; redraw(); break; }
    case Apply: applyEditor(); break;
    case Remove: { stop(); int i=repeatIndex(selectedKey); if(i>=0) { profile().repeats.erase(profile().repeats.begin()+i); registerHotkeys(profile()); save(); loadEditor(); } break; }
    case AddAnother: if(!stashEditor()) return; selectedStep=-1; editorDirty=false; redraw(); break;
    case NewProfile: newProfile(); break;
    case MoreMenu: showMenu(); break;
    case StopAll: stop(); break;
    }
}
#include "ui_window.hpp"

void paintWindowFrame(HWND hwnd,HDC target) {
    RECT bounds{}; GetClientRect(hwnd,&bounds); if(bounds.right<=0 || bounds.bottom<=0 || IsIconic(hwnd)) return;
    HDC dc=mainPaintBuffer.begin(target,bounds.right,bounds.bottom); if(!dc) dc=target;
    frameNow=motionNow();
    { Graphics g(dc); if(compactView) drawCompactUI(g); else draw(g); paintCaption(g); g.Flush(FlushIntentionSync); }
    if(dc!=target) mainPaintBuffer.blit(target,0,0,bounds.right,bounds.bottom);
}
void beginSteadyResize(HWND hwnd) {
    interactiveSizing=true; if(optionsTooltip) SendMessageW(optionsTooltip,TTM_POP,0,0); cancelProfilePopup(); resetProfileHover(); resetCaptionButtons(); updateControlVisibility(); layoutCaptionButtons();
    auto bounds=mainWindowBounds(hwnd); auto maximum=proportionalWindowSize(bounds,bounds.maximum);
    HDC dc=GetDC(hwnd); mainPaintBuffer.begin(dc,maximum.cx-bounds.frame.cx,maximum.cy-bounds.frame.cy+captionHeight(hwnd)); ReleaseDC(hwnd,dc);
    updateFrameDriver(); RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW|RDW_NOERASE);
}
void endSteadyResize(HWND hwnd) {
    interactiveSizing=false; layout(); updateFrameDriver(); RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW|RDW_NOERASE);
}
Hit* findHit(float x,float y) {
    for(auto it=hits.rbegin();it!=hits.rend();++it) if(it->id!=7000 && it->rect.Contains(x,y)) return &*it;
    return nullptr;
}
LRESULT CALLBACK wndProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l) {
    if(taskbarCreated && msg==taskbarCreated) {
        trayPresent=trayModern=false;
        if(document.tray && !addTrayIcon() && trayHidden) restoreFromTray(); return 0;
    }
    switch(msg) {
    case WM_CREATE: {
        window=hwnd; taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
        auto edit=[&](int id) { HWND h=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL|ES_NUMBER,0,0,20,20,hwnd,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),instance,nullptr); SendMessageW(h,EM_SETLIMITTEXT,7,0); SetWindowSubclass(h,editProc,1,0); return h; };
        editInterval=edit(20); editHold=edit(21); editGap=edit(22); editLoops=edit(23);
        editMouseGap=edit(25); editMouseLimit=edit(26); editMouseDelay=edit(27);
        editPointX=edit(28); editPointY=edit(29); editMoveTime=edit(30);editClickRate=edit(31);
        editClickHours=edit(32);editClickMinutes=edit(33);editClickSeconds=edit(34);editClickMilliseconds=edit(35);editClickOffset=edit(36);
        for(auto h:{editClickMilliseconds,editClickOffset})SendMessageW(h,EM_SETLIMITTEXT,9,0);
        SetWindowLongPtrW(editClickRate,GWL_STYLE,GetWindowLongPtrW(editClickRate,GWL_STYLE)&~ES_NUMBER);SendMessageW(editClickRate,EM_SETLIMITTEXT,24,0);
        for(auto h:{editPointX,editPointY}) SetWindowLongPtrW(h,GWL_STYLE,GetWindowLongPtrW(h,GWL_STYLE)&~ES_NUMBER);
        profileCombo=createProfileSelector(hwnd);
        optionsTooltip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP,0,0,0,0,hwnd,nullptr,instance,nullptr);
        if(optionsTooltip) { TOOLINFOW tool{sizeof(tool)}; tool.uFlags=TTF_SUBCLASS; tool.hwnd=hwnd; tool.uId=1; tool.lpszText=const_cast<wchar_t*>(L"Options (Alt+S)"); SendMessageW(optionsTooltip,TTM_ADDTOOLW,0,reinterpret_cast<LPARAM>(&tool)); }
        createCaptionButtons(hwnd); refreshProfiles(); loadEditor();
        SetWindowPos(hwnd,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE); layout(); return 0;
    }
    case WM_SIZE:
        if(w==SIZE_MINIMIZED) { if(document.tray && !pickingPoint) hideToTray(); refreshInputRegistration(); updateFrameDriver(); return 0; }
        cancelProfilePopup(); if(editInterval) { layout(); updateFrameDriver(); }
        refreshInputRegistration(); RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW|RDW_NOERASE); return 0;
    case WM_ENTERSIZEMOVE:beginSteadyResize(hwnd);return 0;
    case WM_EXITSIZEMOVE:endSteadyResize(hwnd);return 0;
    case WM_NCCALCSIZE:return 0;
    case WM_NCPAINT:return 0;
    case WM_NCACTIVATE:return TRUE;
    case WM_NCHITTEST:return windowHitTest(hwnd,l);
    case WM_NCLBUTTONDBLCLK:if(w==HTCAPTION) return 0;break;
    case WM_NCRBUTTONUP:if(w==HTCAPTION) { POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};showWindowMenu(p);return 0; }break;
    case WM_SYSKEYDOWN:if(w==VK_SPACE) { RECT r{};GetWindowRect(hwnd,&r);showWindowMenu({r.left+8,r.top+captionHeight(hwnd)});return 0; }break;
    case WM_SHOWWINDOW: if(w) trayHidden=false; PostMessageW(hwnd,RefreshFeedback,0,0); break;
    case RefreshFeedback: refreshInputRegistration(); return 0;
    case WM_INPUT: receiveFeedback(reinterpret_cast<HRAWINPUT>(l)); return DefWindowProcW(hwnd,msg,w,l);
    case WM_INPUT_DEVICE_CHANGE: inputFeedback.clear(); redraw(); return 0;
    case WM_MOVE: cancelProfilePopup(); return 0;
    case WM_SIZING: constrainSizing(hwnd,*reinterpret_cast<RECT*>(l),static_cast<UINT>(w)); return TRUE;
    case WM_WINDOWPOSCHANGING: constrainWindowPosition(hwnd,*reinterpret_cast<WINDOWPOS*>(l)); return 0;
    case WM_GETMINMAXINFO: {
        auto* m=reinterpret_cast<MINMAXINFO*>(l); auto bounds=mainWindowBounds(hwnd);
        auto minimum=proportionalWindowSize(bounds,bounds.minimum),maximum=proportionalWindowSize(bounds,bounds.maximum);
        m->ptMinTrackSize={minimum.cx,minimum.cy}; m->ptMaxTrackSize={maximum.cx,maximum.cy}; return 0;
    }
    case WM_DPICHANGED: {
        cancelProfilePopup(); windowDpiOverride=LOWORD(w); auto r=*reinterpret_cast<RECT*>(l);
        auto bounds=mainWindowBounds(hwnd,&r,windowDpiOverride);
        auto size=proportionalWindowSize(bounds,std::max(1L,r.right-r.left-bounds.frame.cx)/static_cast<double>(canvasWidth()));
        SetWindowPos(hwnd,nullptr,r.left,r.top,size.cx,size.cy,SWP_NOZORDER|SWP_NOACTIVATE); windowDpiOverride=0; return 0;
    }
    case WM_SYSCOMMAND:
        if((w&0xFFF0)==SC_MAXIMIZE) return 0;
        if((w&0xFFF0)==SC_MINIMIZE && document.tray && !pickingPoint) { hideToTray(); return 0; }
        break;
    case TrayCallback: {
        UINT event=trayModern ? LOWORD(l) : static_cast<UINT>(l);
        if(event==NIN_SELECT || event==NIN_KEYSELECT || event==WM_LBUTTONDBLCLK || (!trayModern && event==WM_LBUTTONUP)) restoreFromTray();
        else if(event==WM_CONTEXTMENU || (!trayModern && event==WM_RBUTTONUP)) { POINT p{}; GetCursorPos(&p); showTrayMenu(p); }
        return 0;
    }
    case TrayRestore: restoreFromTray(); return 0;
    case TrayExit: exitRequested=true; SendMessageW(hwnd,WM_CLOSE,0,0); return 0;
    case WM_ERASEBKGND: return 1;
    case QueryBuild: return BuildId;
    case WM_PAINT: {
        PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);paintWindowFrame(hwnd,dc);EndPaint(hwnd,&ps);updateFrameDriver();return 0;
    }
    case WM_PRINTCLIENT:paintWindowFrame(hwnd,reinterpret_cast<HDC>(w));return 0;
    case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC: SetTextColor(reinterpret_cast<HDC>(w),RGB(236,240,249)); SetBkColor(reinterpret_cast<HDC>(w),RGB(31,39,53)); return reinterpret_cast<LRESULT>(fieldBrush);
    case WM_CTLCOLORLISTBOX: SetTextColor(reinterpret_cast<HDC>(w),RGB(236,240,249)); SetBkColor(reinterpret_cast<HDC>(w),RGB(31,39,53)); return reinterpret_cast<LRESULT>(fieldBrush);
    case WM_MOUSEMOVE: {
        float x=(GET_X_LPARAM(l)-offsetX)/scale,y=(GET_Y_LPARAM(l)-offsetY)/scale; auto* h=findHit(x,y); int id=h ? h->id : 0;
        if(hoverId!=id) { hoverId=id; redraw(); TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,hwnd,0}; TrackMouseEvent(&t); }
        SetCursor(LoadCursorW(nullptr,h ? IDC_HAND : IDC_ARROW)); return 0;
    }
    case WM_MOUSELEAVE: hoverId=0; redraw(); return 0;
    case WM_CANCELMODE: resetProfileHover(); return 0;
    case WM_LBUTTONDOWN: {
        SetFocus(hwnd); float x=(GET_X_LPARAM(l)-offsetX)/scale,y=(GET_Y_LPARAM(l)-offsetY)/scale;
        auto* h=findHit(x,y); if(h) { int id=h->id,value=h->value; pressedId=id; SetCapture(hwnd); action(id,value); redraw(); } return 0;
    }
    case WM_LBUTTONUP: pressedId=0; if(GetCapture()==hwnd) ReleaseCapture(); redraw(); return 0;
    case WM_CAPTURECHANGED: pressedId=0; redraw(); return 0;
    case WM_MOUSEWHEEL: {
        if(profile().mode==3) { mouseStepScroll=std::clamp(mouseStepScroll-(GET_WHEEL_DELTA_WPARAM(w)>0 ? 1 : -1),0,std::max(0,hasMouseMacro() ? static_cast<int>(mouseSequence().steps.size())-4 : 0)); redraw(); return 0; }
        if(profile().mode==2) return 0;
        POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; ScreenToClient(hwnd,&p);
        float x=(p.x-offsetX)/scale,y=(p.y-offsetY)/scale;
        if(profile().mode==1 && !macroEditorOpen && RectF(28,552,874,274).Contains(x,y)) { macroListScroll=std::clamp(macroListScroll-(GET_WHEEL_DELTA_WPARAM(w)>0 ? 1 : -1),0,std::max(0,static_cast<int>(profile().macros.size())-4)); redraw(); return 0; }
        if(RectF(28,552,874,274).Contains(x,y)) { int count=profile().mode ? static_cast<int>(sequence().steps.size()) : static_cast<int>(profile().repeats.size()); listScroll=std::clamp(listScroll-(GET_WHEEL_DELTA_WPARAM(w)>0 ? 1 : -1),0,std::max(0,count-4)); redraw(); } return 0;
    }
    case WM_COMMAND: {
        int id=LOWORD(w),event=HIWORD(w);
        if(event==BN_CLICKED && id>=80 && id<=88) {
            if(id==80) setCompactView(!compactView);else if(id==81) SendMessageW(hwnd,WM_SYSCOMMAND,SC_MINIMIZE,0);else if(id==83) PostMessageW(hwnd,WM_CLOSE,0,0);else if(id==84) start();else if(id>=85) selectCompactSection(id-85);
            return 0;
        }
        if(!loadingEditor && (id==20 || id==21 || (id>=25 && id<=36)) && event==EN_CHANGE) { editorDirty=true; if(engine && state.active) stop();redraw(); }
        if(!loadingEditor && (id==22 || id==23) && event==EN_KILLFOCUS) { if(engine && state.active) stop(); saveSequenceOptions(); }
        if(id==24 && event==BN_CLICKED && engine) showProfileSwitcher();
        return 0;
    }
    case WM_HOTKEY:
        {bool continuousVariant=false;
        for(const auto& binding:continuousShortcuts) if(w==static_cast<WPARAM>(binding.id)) { w=static_cast<WPARAM>(binding.action);continuousVariant=true;break; }
        if(mouseRecorder.active()) { if(w==1 || w==2) finishMouseRecording(); return 0; }
        if(recorder.active()) { if(w==1) finishRecording(profile().toggle); else if(w==2) finishRecording(document.emergency); return 0; }
        if(w>=300 && w<300+profile().macros.size() && !capture.target) {
            auto key=profile().macros[w-300].hotkey;
            if(key.vk==HIWORD(l) && (continuousVariant || key.mods==(LOWORD(l)&15)))toggleMacroShortcut(static_cast<int>(w-300));return 0;
        }
        if(!engine || capture.target) return 0;
        if(w==3 && pickingPoint) { cancelPointPick(); toast(L"Point selection cancelled."); }
        else if(w==2) { if(recorder.active()) finishRecording(document.emergency); if(pickingPoint) cancelPointPick(); stop(); toast(L"All input stopped."); }
        else if(w==1) { if(pickingPoint) cancelPointPick(); else start(profile().toggle); }
        else if(w>=100 && w<100+profile().repeats.size()) {
            if(!stashEditor()) return 0;
            auto rule=profile().repeats[w-100];
            if(profile().mode || !profile().modeEnabled) { toast(L"Enable Repeat keys to use an individual key toggle.",true); return 0; }
            if(!rule.enabled) { toast(L"Enable this repeat rule before using its toggle.",true); return 0; }
            if(!prepareContinuousShortcuts(profile())) return 0;
            engine->toggle(rule,rule.hotkey); syncTimer();
        }
        return 0;}
    case AnimationFrame:
        if(frameClock) frameClock->acknowledge();
        if(engine && state.active) {
            state=engine->snapshot();
            if(state.mouseClicks>lastMouseCount) clickPulse.restart(1,0,motionNow(),.28);
            lastMouseCount=state.mouseClicks;
        }
        InvalidateRect(profileCombo,nullptr,FALSE); redraw(); return 0;
    case WM_SETTINGCHANGE:
        { BOOL enabled=TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0); systemMotion=enabled!=FALSE; redraw(); return 0; }
    case WM_TIMER:
        if(w==1 && engine) syncTimer();
        if(w==6) { KillTimer(hwnd,6); toastFade.to(0,motionNow(),.22); redraw(); }
        if(w==7) tickPointPick();
        if(w==8 && mouseRecorder.active()) { if(static_cast<Time>(GetTickCount64())-mouseRecorder.started()>=3600000 || mouseRecorder.full()) finishMouseRecording(); else if(IsWindowVisible(hwnd)) redraw(); }
        if(w==8 && recorder.active()) {
            if(static_cast<Time>(GetTickCount64())-recorder.started()>=3600000 || recorder.needsStop()) finishRecording();
            else if(!IsIconic(hwnd)) redraw();
        }
        if(w==3) { cancelCapture(); toast(L"Capture timed out. Click Capture to try again."); }
        return 0;
    case WM_ACTIVATEAPP: profileAppActive=w!=FALSE; if(!profileAppActive) { resetProfileHover(); resetCaptionButtons(); } if(engine) engine->wake(); return 0;
    case WM_ACTIVATE:
        if(LOWORD(w)==WA_INACTIVE) { resetProfileHover(); resetCaptionButtons(); }
        if(capture.target && LOWORD(w)==WA_INACTIVE) cancelCapture();
        if(engine) engine->wake(); return 0;
    case WM_KEYDOWN: if(w==VK_ESCAPE) { if(capture.target) cancelCapture(); else if(engine) stop(); } return 0;
    case CaptureDone: if(capture.target) finishCapture(); return 0;
    case RecordingFull: if(mouseRecorder.active()) finishMouseRecording(); else if(recorder.active() && w==recordingGeneration) finishRecording(); return 0;
    case EngineError:
        syncTimer(); toast(L"Windows blocked generated input. Check the target app's privilege level or input restrictions.",true); return 0;
    case WM_QUERYENDSESSION: if(mouseRecorder.active()) finishMouseRecording(); if(recorder.active()) finishRecording(); if(engine) stop(); save(); return TRUE;
    case WM_CLOSE:
        if(document.tray && !exitRequested && !closing) { if(pickingPoint) cancelPointPick(false); hideToTray(); return 0; }
        if(closing) return 0; closing=true;
        cancelProfilePopup();
        if(recorder.active()) finishRecording(); if(mouseRecorder.active()) finishMouseRecording();
        if(capture.target) cancelCapture(); if(pickingPoint) cancelPointPick(false); stop();
        // Last saved rules are retained if an unfinished editor value is invalid.
        if(editorDirty) applyEditor(false);
        save(); unregisterHotkeys(); removeTrayIcon(); frameClock.reset(); engine.reset(); DestroyWindow(hwnd); return 0;
    case WM_DESTROY: removeTrayIcon(); refreshInputRegistration(true); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,msg,w,l);
}
}

int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int show) {
    instance=inst;
    auto setDpi=reinterpret_cast<BOOL(WINAPI*)(HANDLE)>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext"));
    if(setDpi) setDpi(reinterpret_cast<HANDLE>(-4)); else SetProcessDPIAware();
    HANDLE single=CreateMutexW(nullptr,FALSE,L"Local\\Keyflow.SingleInstance.v1");
    if(GetLastError()==ERROR_ALREADY_EXISTS) {
        HWND existing=FindWindowW(L"Keyflow.Main",nullptr);
        if(existing) { ShowWindow(existing,SW_RESTORE); SetForegroundWindow(existing); }
        DWORD_PTR runningBuild=0;
        bool sameBuild=existing && SendMessageTimeoutW(existing,QueryBuild,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,750,&runningBuild) && runningBuild==BuildId;
        if(!sameBuild) MessageBoxW(existing,
            L"Another Keyflow build is already open.\n\nExit Keyflow completely (use Exit Keyflow in its tray menu if enabled), then open this downloaded file again to use the updated interface and shortcut settings. Your saved profiles will stay in place.",
            L"Keyflow 1.0 — Close the older build",MB_OK|MB_ICONINFORMATION);
        if(single) CloseHandle(single); return 0;
    }
    ULONG_PTR gdip=0; GdiplusStartupInput input; if(GdiplusStartup(&gdip,&input,nullptr)!=Ok) return 1;
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED); INITCOMMONCONTROLSEX common{sizeof(common),ICC_STANDARD_CLASSES}; InitCommonControlsEx(&common);
    fieldBrush=CreateSolidBrush(RGB(31,39,53)); surfaceBrush=CreateSolidBrush(RGB(22,28,39));
    int result=0;
    try {
        load(); compactView=document.compact; buildKeyboard();
        BOOL enabled=TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0); systemMotion=enabled!=FALSE;
        frameNow=motionNow(); entrance.restart(0,1,frameNow,.28); tabPosition.snap(32+profile().mode*160.0f);
        WNDCLASSEXW nameClass{sizeof(nameClass)}; nameClass.lpfnWndProc=nameProc; nameClass.hInstance=inst; nameClass.lpszClassName=L"Keyflow.Name"; nameClass.hCursor=LoadCursorW(nullptr,IDC_ARROW); nameClass.hbrBackground=surfaceBrush; RegisterClassExW(&nameClass);
        WNDCLASSEXW tipClass{sizeof(tipClass)}; tipClass.lpfnWndProc=pickTipProc; tipClass.hInstance=inst; tipClass.lpszClassName=L"Keyflow.PickTip"; tipClass.hbrBackground=surfaceBrush; RegisterClassExW(&tipClass);
        WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc=wndProc; wc.hInstance=inst; wc.lpszClassName=L"Keyflow.Main"; wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1)); wc.hIconSm=wc.hIcon; RegisterClassExW(&wc);
        UINT dpi=96; auto getDpi=reinterpret_cast<UINT(WINAPI*)()>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForSystem")); if(getDpi) dpi=getDpi();
        float initial=std::min(dpi/96.0f,std::min((GetSystemMetrics(SM_CXSCREEN)-60)/static_cast<float>(Width+16),(GetSystemMetrics(SM_CYSCREEN)-90)/static_cast<float>(Height+40)));
        auto bounds=mainWindowBounds(nullptr,nullptr,dpi); auto initialSize=proportionalWindowSize(bounds,compactView ? dpi/96.0 : initial);
        HWND hwnd=CreateWindowExW(MainWindowExStyle,wc.lpszClassName,L"Keyflow 1.0 — Keyboard & Mouse Autoclicker",MainWindowStyle,std::max(0L,(GetSystemMetrics(SM_CXSCREEN)-initialSize.cx)/2),std::max(0L,(GetSystemMetrics(SM_CYSCREEN)-initialSize.cy)/2),initialSize.cx,initialSize.cy,nullptr,nullptr,inst,nullptr);
        if(!hwnd) throw std::runtime_error("Unable to create the application window.");
        int corners=2; DwmSetWindowAttribute(hwnd,33,&corners,sizeof(corners));
        BOOL dark=TRUE; DwmSetWindowAttribute(hwnd,20,&dark,sizeof(dark)); COLORREF caption=RGB(14,18,26); DwmSetWindowAttribute(hwnd,35,&caption,sizeof(caption));
        engine=std::make_unique<Engine>(hwnd); engine->setCompactView(compactView); frameClock=std::make_unique<FrameClock>(hwnd); registerHotkeys(profile());
        ShowWindow(hwnd,show); UpdateWindow(hwnd); refreshInputRegistration();
        if(document.tray && !addTrayIcon()) toast(L"Tray icon is unavailable. Keyflow will stay visible if minimizing fails.",true);
        if(!startupWarning.empty()) toast(startupWarning,true);
        MSG message; BOOL got;
        while((got=GetMessageW(&message,nullptr,0,0))>0) {
            if(message.message==WM_SYSKEYDOWN && (message.wParam=='P' || message.wParam=='M' || message.wParam=='S') && !capture.target) {
                if(message.wParam=='P') showProfileSwitcher(); else if(message.wParam=='S') showSettings(); else showMenu(); continue;
            }
            if(message.message==WM_KEYDOWN && message.wParam==VK_ESCAPE) { if(capture.target) cancelCapture(); else stop(); continue; }
            if(dispatchEditorReturn(message))continue;
            if(!IsDialogMessageW(hwnd,&message)) { TranslateMessage(&message); DispatchMessageW(&message); }
        }
        result=got==-1 ? 1 : static_cast<int>(message.wParam);
    } catch(const std::exception& e) {
        if(engine) { engine->stop(); engine.reset(); }
        MessageBoxW(nullptr,wide(e.what()).c_str(),L"Keyflow",MB_OK|MB_ICONERROR); result=1;
    }
    frameClock.reset(); fontCache.clear(); fontFamily.reset();
    mainPaintBuffer.reset();
    if(editFont) DeleteObject(editFont); DeleteObject(fieldBrush); DeleteObject(surfaceBrush);
    CoUninitialize(); GdiplusShutdown(gdip); if(single) CloseHandle(single); return result;
}
