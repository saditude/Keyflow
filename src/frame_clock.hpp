#pragma once
#include <windows.h>
#include <atomic>
#include <thread>
#include <stdexcept>

namespace keyflow {
constexpr UINT AnimationFrame = WM_APP + 12;
// A process-local one-shot timer requests frames only while they are needed.
// It never changes the system-wide timer period and coalesces queued frames.
class FrameClock {
    HWND window_;
    HANDLE wake_ = nullptr, timer_ = nullptr;
    std::thread thread_;
    std::atomic<bool> enabled_{false}, quitting_{false}, pending_{false};
    void run() {
        HANDLE waits[]{wake_, timer_};
        while (!quitting_) {
            if (!enabled_) { WaitForSingleObject(wake_, INFINITE); continue; }
            LARGE_INTEGER delay; delay.QuadPart = -166667; // ~60 frame requests/s
            if (SetWaitableTimer(timer_, &delay, 0, nullptr, nullptr, FALSE)) WaitForMultipleObjects(2, waits, FALSE, INFINITE);
            else WaitForSingleObject(wake_, 17);
            if (enabled_ && !quitting_ && !pending_.exchange(true)) {
                if (!PostMessageW(window_, AnimationFrame, 0, 0)) pending_ = false;
            }
        }
    }
public:
    explicit FrameClock(HWND window) : window_(window) {
        wake_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        timer_ = CreateWaitableTimerExW(nullptr, nullptr, 0x2, TIMER_ALL_ACCESS);
        if (!timer_) timer_ = CreateWaitableTimerW(nullptr, FALSE, nullptr);
        if (!wake_ || !timer_) {
            if (wake_) CloseHandle(wake_); if (timer_) CloseHandle(timer_);
            throw std::runtime_error("Unable to create animation timer.");
        }
        thread_ = std::thread([this] { run(); });
    }
    ~FrameClock() {
        quitting_ = true; SetEvent(wake_); if (thread_.joinable()) thread_.join();
        CloseHandle(timer_); CloseHandle(wake_);
    }
    void enable(bool enabled) { if (enabled_.exchange(enabled) != enabled) SetEvent(wake_); }
    void acknowledge() { pending_ = false; }
};
} // namespace keyflow
