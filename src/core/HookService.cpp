// Hook service managing low-level hooks and message loop.
#include "HookService.h"

#include <chrono>
#include <vector>

#include "../IntelliSense.h"
#include "../WinUtils.h"

namespace {
std::string KeyNameFromVk(DWORD vkCode) {
    switch (vkCode) {
        case VK_F1: return "F1";
        case VK_F2: return "F2";
        case VK_F3: return "F3";
        case VK_F4: return "F4";
        case VK_F5: return "F5";
        case VK_F6: return "F6";
        case VK_F7: return "F7";
        case VK_F8: return "F8";
        case VK_F9: return "F9";
        case VK_F10: return "F10";
        case VK_F11: return "F11";
        case VK_F12: return "F12";
        case VK_RETURN: return "Enter";
        case VK_ESCAPE: return "Esc";
        case VK_TAB: return "Tab";
        case VK_SPACE: return "Space";
        case VK_BACK: return "Backspace";
        case VK_DELETE: return "Delete";
        case VK_INSERT: return "Insert";
        case VK_HOME: return "Home";
        case VK_END: return "End";
        case VK_PRIOR: return "PageUp";
        case VK_NEXT: return "PageDown";
        case VK_LEFT: return "Left";
        case VK_RIGHT: return "Right";
        case VK_UP: return "Up";
        case VK_DOWN: return "Down";
        default:
            break;
    }
    if ((vkCode >= 'A' && vkCode <= 'Z') || (vkCode >= '0' && vkCode <= '9')) {
        return std::string(1, static_cast<char>(vkCode));
    }
    return "VK" + std::to_string(vkCode);
}

std::string BuildKeyCombo(DWORD vkCode, DWORD modifiers) {
    std::vector<std::string> parts;
    if (modifiers & EW_MOD_CTRL) parts.emplace_back("Ctrl");
    if (modifiers & EW_MOD_ALT) parts.emplace_back("Alt");
    if (modifiers & EW_MOD_SHIFT) parts.emplace_back("Shift");
    if (modifiers & EW_MOD_WIN) parts.emplace_back("Win");
    parts.emplace_back(KeyNameFromVk(vkCode));

    std::string combo;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) combo += "+";
        combo += parts[i];
    }
    return combo;
}
} // namespace

HookService::HookService()
    : running_(false),
      workerThreadId_(0),
      focusTimerId_(0) {}

HookService::~HookService() {
    Stop();
}

void HookService::Start(RawEventCallback callback) {
    if (running_) {
        return;
    }
    callback_ = std::move(callback);
    running_ = true;
    worker_ = std::thread(&HookService::Worker, this);
}

void HookService::Stop() {
    if (!running_) {
        return;
    }
    running_ = false;
    IntelliSense::UninstallHook();
    if (workerThreadId_ != 0) {
        PostThreadMessage(workerThreadId_, WM_QUIT, 0, 0);
    }
    if (worker_.joinable()) {
        if (GetCurrentThreadId() == workerThreadId_) {
            worker_.detach();
        } else {
            worker_.join();
        }
    }
}

bool HookService::IsRunning() const {
    return running_;
}

void HookService::Worker() {
    workerThreadId_ = GetCurrentThreadId();

    MSG bootstrap;
    PeekMessage(&bootstrap, nullptr, WM_USER, WM_USER, PM_NOREMOVE);

    IntelliSense::InstallHook(workerThreadId_);
    focusTimerId_ = SetTimer(nullptr, 1, 200, nullptr);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_QUIT) {
            break;
        }
        if (msg.message == WM_TIMER && msg.wParam == focusTimerId_) {
            EmitWindowFocusIfChanged();
            continue;
        }
        DispatchMessageToCallback(msg);
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    if (focusTimerId_ != 0) {
        KillTimer(nullptr, focusTimerId_);
        focusTimerId_ = 0;
    }
    IntelliSense::UninstallHook();
}

void HookService::DispatchMessageToCallback(const MSG& msg) {
    if (!callback_) {
        return;
    }

    if (msg.message == WM_USERMOUSEEVENT) {
        RawEvent evt;
        evt.tsMs = NowMs();
        POINT pt{};
        if (GetCursorPos(&pt)) {
            evt.x = pt.x;
            evt.y = pt.y;
        }
        switch (msg.wParam) {
            case WM_LBUTTONDBLCLK:
                evt.type = RawEventType::MouseDoubleClick;
                break;
            case WM_DRAGGING:
                evt.type = RawEventType::MouseDrag;
                break;
            case WM_LBUTTONUP:
                evt.type = RawEventType::MouseClick;
                break;
            case WM_MOUSEWHEEL:
                evt.type = RawEventType::MouseWheel;
                evt.delta = static_cast<int>(msg.lParam);
                break;
            default:
                return;
        }
        callback_(evt);
        return;
    }

    if (msg.message == WM_USERKEYBOARDEVENT) {
        RawEvent evt;
        evt.tsMs = NowMs();
        evt.type = RawEventType::KeyboardShortcut;
        evt.keyCombo = BuildKeyCombo(static_cast<DWORD>(msg.wParam), static_cast<DWORD>(msg.lParam));
        if (evt.keyCombo.empty()) {
            return;
        }
        callback_(evt);
        return;
    }
}

void HookService::EmitWindowFocusIfChanged() {
    if (!callback_) {
        return;
    }

    std::string title;
    std::string process;
    std::string icon;
    if (!WinUtils::GetActiveWindowInfo(title, process, icon)) {
        return;
    }

    if (process == lastFocusedProcess_ && title == lastFocusedTitle_) {
        return;
    }

    lastFocusedProcess_ = process;
    lastFocusedTitle_ = title;

    RawEvent evt;
    evt.type = RawEventType::WindowFocus;
    evt.tsMs = NowMs();
    evt.process = process;
    evt.windowTitle = title;
    evt.icon = icon;
    callback_(evt);
}

std::int64_t HookService::NowMs() {
    const auto now = std::chrono::time_point_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now());
    return static_cast<std::int64_t>(now.time_since_epoch().count());
}
