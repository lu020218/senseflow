// Hook service managing low-level hooks and message loop.
#ifndef HOOK_SERVICE_H
#define HOOK_SERVICE_H

#include <atomic>
#include <functional>
#include <string>
#include <thread>
#include <windows.h>

#include "../model/Event.h"

class HookService {
public:
    using RawEventCallback = std::function<void(const RawEvent&)>;

    HookService();
    ~HookService();

    void Start(RawEventCallback callback);
    void Stop();
    bool IsRunning() const;

private:
    void Worker();
    void DispatchMessageToCallback(const MSG& msg);
    void EmitWindowFocusIfChanged();
    static std::int64_t NowMs();

    std::thread worker_;
    std::atomic<bool> running_;
    DWORD workerThreadId_;
    UINT_PTR focusTimerId_;
    std::string lastFocusedProcess_;
    std::string lastFocusedTitle_;
    RawEventCallback callback_;
};

#endif // HOOK_SERVICE_H
