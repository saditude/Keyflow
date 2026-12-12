#pragma once
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mutex>
#include <thread>
#include <stdexcept>
#include "core.hpp"
#include "playback_policy.hpp"

namespace keyflow {
constexpr UINT EngineError = WM_APP + 10;
struct Snapshot {
    bool active = false, paused = false;
    int activeKeys = 0, loops = 0;
    std::uint64_t count = 0;
    std::vector<int> keys;
    std::uint64_t mouseClicks = 0, mouseActions = 0;
    std::int64_t mouseWait = 0;
    bool mouseHolding = false;
    PauseReason pauseReason=PauseReason::None;
};
class Engine {
    HWND window_; HANDLE wake_, timer_; std::thread thread_; std::mutex mutex_;
    Scheduler scheduler_; MouseScheduler mouse_; MouseMacroScheduler mouseMacro_; bool quitting_ = false, failure_ = false; int mode_ = 0;
    std::vector<int> gate_;
    bool compact_=false;PauseReason pauseReason_=PauseReason::None;
    static Time clockNow() {
        static const LARGE_INTEGER frequency = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f; }();
        LARGE_INTEGER ticks; QueryPerformanceCounter(&ticks);
        return ticks.QuadPart / frequency.QuadPart * 1000 + ticks.QuadPart % frequency.QuadPart * 1000 / frequency.QuadPart;
    }
    static std::vector<int> activationGate(Hotkey trigger) {
        std::vector<int> keys{VK_CONTROL, VK_MENU, VK_SHIFT, VK_LWIN, VK_RWIN, VK_LBUTTON, VK_RBUTTON, VK_MBUTTON};
        if (trigger.vk) keys.push_back(trigger.vk);
        return keys;
    }
    bool deliver(std::vector<KeyEvent> events) {
        if (events.empty()) return true;
        std::vector<INPUT> inputs(events.size());
        DWORD thread = GetWindowThreadProcessId(GetForegroundWindow(), nullptr);
        HKL layout = GetKeyboardLayout(thread);
        for (size_t i = 0; i < events.size(); ++i) {
            int vk = events[i].vk == 0x10D ? VK_RETURN : events[i].vk;
            auto scan = MapVirtualKeyExW(vk, MAPVK_VK_TO_VSC_EX, layout);
            auto& input = inputs[i]; input.type = INPUT_KEYBOARD;
            input.ki.dwExtraInfo = GeneratedInputTag; // Identifies Keyflow events for diagnostics.
            // Pause's E1 prefix and multimedia keys use virtual-key events.
            if (scan && (scan >> 8) != 0xE1 && vk != VK_PAUSE) {
                input.ki.wScan = static_cast<WORD>(scan & 0xFF);
                input.ki.dwFlags = KEYEVENTF_SCANCODE;
                if ((scan >> 8) == 0xE0 || events[i].vk == 0x10D) input.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
            } else input.ki.wVk = static_cast<WORD>(vk);
            if (!events[i].down) input.ki.dwFlags |= KEYEVENTF_KEYUP;
        }
        UINT inserted = SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
        if (inserted == inputs.size()) return true;
        // A partial batch is possible: attempt key-up for EVERY event in that
        // batch, even those the scheduler has already marked released.
        for (auto& input : inputs) input.ki.dwFlags |= KEYEVENTF_KEYUP;
        SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
        return false;
    }
    bool deliverMouse(const std::vector<MouseEvent>& events) {
        if (events.empty()) return true;
        std::vector<INPUT> inputs;
        const DWORD down[]{MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_MIDDLEDOWN};
        const DWORD up[]{MOUSEEVENTF_LEFTUP, MOUSEEVENTF_RIGHTUP, MOUSEEVENTF_MIDDLEUP};
        for (const auto& event : events) {
            INPUT input{}; input.type = INPUT_MOUSE; input.mi.dwExtraInfo = GeneratedInputTag;
            if (event.kind == MouseEvent::Move) {
                auto left = GetSystemMetrics(SM_XVIRTUALSCREEN), top = GetSystemMetrics(SM_YVIRTUALSCREEN);
                auto width = std::max(2, GetSystemMetrics(SM_CXVIRTUALSCREEN)), height = std::max(2, GetSystemMetrics(SM_CYVIRTUALSCREEN));
                input.mi.dx = static_cast<LONG>(std::clamp<std::int64_t>((static_cast<std::int64_t>(event.x) - left) * 65535 / (width - 1), 0, 65535));
                input.mi.dy = static_cast<LONG>(std::clamp<std::int64_t>((static_cast<std::int64_t>(event.y) - top) * 65535 / (height - 1), 0, 65535));
                input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;
            } else input.mi.dwFlags = event.kind == MouseEvent::Down ? down[event.button] : up[event.button];
            inputs.push_back(input);
        }
        if (SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT)) == inputs.size()) return true;
        // Do not replay motion or downs after partial insertion; release only.
        for (int button = 0; button < 3; ++button) {
            if (std::any_of(events.begin(), events.end(), [button](const MouseEvent& e) { return e.kind != MouseEvent::Move && e.button == button; })) {
                INPUT release{}; release.type = INPUT_MOUSE; release.mi.dwFlags = up[button]; release.mi.dwExtraInfo = GeneratedInputTag;
                SendInput(1, &release, sizeof(INPUT));
            }
        }
        return false;
    }
    void flush() {
        bool keysOk = deliver(scheduler_.drain());
        bool mouseOk = deliverMouse(mouse_.drain());
        bool macroOk = deliverMouse(mouseMacro_.drain());
        if (keysOk && mouseOk && macroOk) return;
        scheduler_.stop(); mouse_.stop(); mouseMacro_.stop(); deliver(scheduler_.drain()); deliverMouse(mouse_.drain()); deliverMouse(mouseMacro_.drain());
        if (!failure_) { failure_ = true; PostMessageW(window_, EngineError, 0, 0); }
    }
    void run() {
        HANDLE handles[] = {wake_, timer_};
        for (;;) {
            DWORD timeout = INFINITE; bool useTimer = false;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                if (quitting_) break;
                Time now = clockNow();
                if (scheduler_.active() || mouse_.active() || mouseMacro_.active()) {
                    DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
                    bool ownForeground=pid==GetCurrentProcessId(),ownTarget=false;
                    if(mouse_.active() || mouseMacro_.active()) {
                        POINT point{};
                        if(mouseMacro_.active()) { point={mouseMacro_.targetX(),mouseMacro_.targetY()}; }
                        else if(mouse_.settings().fixed) point={mouse_.settings().x,mouse_.settings().y};
                        else GetCursorPos(&point);
                        DWORD targetPid=0;GetWindowThreadProcessId(WindowFromPoint(point),&targetPid);ownTarget=targetPid==GetCurrentProcessId();
                    }
                    bool waiting = false;
                    for (int key : gate_) if (GetAsyncKeyState(key) & 0x8000) waiting = true;
                    pauseReason_=pauseReasonFor(mode_,compact_,ownForeground,ownTarget,waiting);
                    if (pauseReason_!=PauseReason::None) { scheduler_.pause(now); mouse_.pause(now); mouseMacro_.pause(now); }
                    else {
                        gate_.clear(); scheduler_.resume(now); mouse_.resume(now); mouseMacro_.resume(now);
                        if(mouseMacro_.needsOrigin() && mouseMacro_.nextDue()<=now) { POINT cursor{}; GetCursorPos(&cursor); mouseMacro_.setCursorPosition(cursor.x,cursor.y); }
                        scheduler_.tick(now); mouse_.tick(now); mouseMacro_.tick(now);
                    }
                    flush();
                    if (scheduler_.active() || mouse_.active() || mouseMacro_.active()) {
                        Time due = std::min({scheduler_.nextDue(), mouse_.nextDue(), mouseMacro_.nextDue()});
                        // A low-frequency foreground check protects the editor
                        // even when a repeat interval is several minutes long.
                        Time wait = due == Never ? 100 : std::max<Time>(1, std::min<Time>(100, due - now));
                        LARGE_INTEGER relative; relative.QuadPart = -wait * 10000;
                        useTimer = SetWaitableTimer(timer_, &relative, 0, nullptr, nullptr, FALSE) != FALSE;
                        timeout = static_cast<DWORD>(wait);
                    }
                }
            }
            if (useTimer) WaitForMultipleObjects(2, handles, FALSE, INFINITE);
            else WaitForSingleObject(wake_, timeout);
        }
    }
public:
    explicit Engine(HWND window) : window_(window) {
        wake_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        // High-resolution timer is process-local; no system timer-period change.
        timer_ = CreateWaitableTimerExW(nullptr, nullptr, 0x00000002, TIMER_ALL_ACCESS);
        if (!timer_) timer_ = CreateWaitableTimerW(nullptr, FALSE, nullptr);
        if (!wake_ || !timer_) { if (wake_) CloseHandle(wake_); if (timer_) CloseHandle(timer_); throw std::runtime_error("Unable to create scheduler timers."); }
        thread_ = std::thread([this] { run(); });
    }
    ~Engine() {
        { std::lock_guard<std::mutex> lock(mutex_); quitting_ = true; scheduler_.stop(); mouse_.stop(); mouseMacro_.stop(); flush(); }
        SetEvent(wake_); if (thread_.joinable()) thread_.join(); CloseHandle(timer_); CloseHandle(wake_);
    }
    void wake() { SetEvent(wake_); }
    void setCompactView(bool compact) { std::lock_guard<std::mutex> lock(mutex_); if(compact_!=compact) {compact_=compact;SetEvent(wake_);} }
    void stop() { std::lock_guard<std::mutex> lock(mutex_); scheduler_.stop(); mouse_.stop(); mouseMacro_.stop(); gate_.clear(); pauseReason_=PauseReason::None; flush(); SetEvent(wake_); }
    void start(const Profile& p, Hotkey trigger) {
        std::lock_guard<std::mutex> lock(mutex_); failure_ = false;
        Time now = clockNow();
        scheduler_.stop(); mouse_.stop(); mouseMacro_.stop();
        mode_ = p.mode;
        if(!p.modeEnabled) { flush(); SetEvent(wake_); return; }
        if (p.mode == 0) scheduler_.startRepeats(p.repeats, now);
        else if (p.mode == 1) scheduler_.startSequence(p, now);
        else if(p.mode==2) {LARGE_INTEGER seed{};QueryPerformanceCounter(&seed);mouse_.start(p.mouse,now,static_cast<std::uint64_t>(seed.QuadPart));}
        else if(p.activeMouseMacro>=0 && p.activeMouseMacro<static_cast<int>(p.mouseMacros.size())) { POINT cursor{}; GetCursorPos(&cursor); mouseMacro_.start(p.mouseMacros[p.activeMouseMacro],now,cursor.x,cursor.y); }
        gate_ = activationGate(trigger);
        flush(); SetEvent(wake_);
    }
    void toggle(const Repeat& r, Hotkey trigger) {
        std::lock_guard<std::mutex> lock(mutex_); failure_ = false;
        mouse_.stop(); mouseMacro_.stop();
        mode_ = 0;
        scheduler_.toggleRepeat(r, clockNow());
        gate_ = activationGate(trigger); flush(); SetEvent(wake_);
    }
    Snapshot snapshot() {
        std::lock_guard<std::mutex> lock(mutex_);
        bool mouseMode = mode_ >= 2;
        Snapshot s{scheduler_.active() || mouse_.active() || mouseMacro_.active(), mode_==3 ? mouseMacro_.paused() : (mouseMode ? mouse_.paused() : scheduler_.paused()), scheduler_.activeKeys(), mode_==3 ? mouseMacro_.completedLoops() : scheduler_.completedLoops(), scheduler_.count(), {}};
        s.pauseReason=s.paused ? pauseReason_ : PauseReason::None;
        s.mouseClicks = mouse_.count(); s.mouseActions = mouse_.completed(); s.mouseWait = mouse_.untilAction(clockNow()); s.mouseHolding = mouse_.holding();
        if(mode_==3) { s.mouseClicks=mouseMacro_.count(); s.mouseActions=mouseMacro_.completed(); s.mouseWait=mouseMacro_.untilAction(clockNow()); s.mouseHolding=mouseMacro_.holding(); }
        if (mouseMode) s.count = s.mouseClicks;
        for (int vk = 8; vk <= 0x10D; ++vk) if (scheduler_.repeating(vk)) s.keys.push_back(vk);
        return s;
    }
};
}
