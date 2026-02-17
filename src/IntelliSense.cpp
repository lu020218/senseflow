#include <iostream>

#include "IntelliSense.h"

HHOOK IntelliSense::m_hMouseHook = nullptr;
HHOOK IntelliSense::m_hKeyboardHook = nullptr;
POINT IntelliSense::m_startPoint = {0, 0};
bool IntelliSense::m_isDragging = false;
DWORD IntelliSense::workerThreadId = 0;

IntelliSense::IntelliSense() = default;
IntelliSense::~IntelliSense() = default;

SceneInfo IntelliSense::GetSceneInfo() {
    SceneInfo sceneInfo;
    std::string processName, windowTitle, processIcon;
    WinUtils::GetActiveWindowInfo(windowTitle, processName, processIcon);

    sceneInfo.ProcessName = processName;
    sceneInfo.ProcessIcon = processIcon;
    return sceneInfo;
}

void IntelliSense::InstallHook(DWORD threadId) {
    workerThreadId = threadId;

    m_hMouseHook = SetWindowsHookEx(WH_MOUSE_LL, MouseProc, nullptr, 0);
    if (!m_hMouseHook) {
        std::cerr << "Failed to install mouse hook!" << std::endl;
        return;
    }

    m_hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, KeyboardProc, nullptr, 0);
    if (!m_hKeyboardHook) {
        std::cerr << "Failed to install keyboard hook!" << std::endl;
    }
}

void IntelliSense::UninstallHook() {
    if (m_hMouseHook) {
        UnhookWindowsHookEx(m_hMouseHook);
        m_hMouseHook = nullptr;
        std::cout << "Mouse hook uninstalled successfully." << std::endl;
    }
    if (m_hKeyboardHook) {
        UnhookWindowsHookEx(m_hKeyboardHook);
        m_hKeyboardHook = nullptr;
        std::cout << "Keyboard hook uninstalled successfully." << std::endl;
    }

    if (workerThreadId != 0 && GetCurrentThreadId() != workerThreadId) {
        PostThreadMessage(workerThreadId, WM_QUIT, 0, 0);
    }
}

LRESULT IntelliSense::MouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        auto pMouseStruct = reinterpret_cast<PMSLLHOOKSTRUCT>(lParam);
        if (pMouseStruct != nullptr) {
            static DWORD lastClickTime = 0;
            static POINT lastClickPos = {0, 0};
            static bool isDoubleClick = false;
            const DWORD currentTime = GetTickCount();
            const POINT currentPos = pMouseStruct->pt;

            switch (wParam) {
                case WM_LBUTTONDOWN:
                    isDoubleClick = false;
                    if (currentTime - lastClickTime < GetDoubleClickTime() &&
                        abs(currentPos.x - lastClickPos.x) < GetSystemMetrics(SM_CXDOUBLECLK) &&
                        abs(currentPos.y - lastClickPos.y) < GetSystemMetrics(SM_CYDOUBLECLK)) {
                        isDoubleClick = true;
                    }
                    lastClickTime = currentTime;
                    lastClickPos = currentPos;
                    m_startPoint = pMouseStruct->pt;
                    m_isDragging = false;
                    break;

                case WM_MOUSEMOVE:
                    if (GetKeyState(VK_LBUTTON) & 0x8000) {
                        if (!m_isDragging) {
                            const int dx = pMouseStruct->pt.x - m_startPoint.x;
                            const int dy = pMouseStruct->pt.y - m_startPoint.y;
                            if (abs(dx) > 5 || abs(dy) > 5) {
                                m_isDragging = true;
                            }
                        }
                    }
                    break;

                case WM_MOUSEWHEEL: {
                    const auto wheelDelta = GET_WHEEL_DELTA_WPARAM(pMouseStruct->mouseData);
                    PostThreadMessage(workerThreadId, WM_USERMOUSEEVENT, WM_MOUSEWHEEL,
                        static_cast<LPARAM>(wheelDelta));
                } break;

                case WM_LBUTTONUP:
                    if (isDoubleClick) {
                        PostThreadMessage(workerThreadId, WM_USERMOUSEEVENT, WM_LBUTTONDBLCLK, lParam);
                    } else if (m_isDragging) {
                        PostThreadMessage(workerThreadId, WM_USERMOUSEEVENT, WM_DRAGGING, lParam);
                    } else {
                        PostThreadMessage(workerThreadId, WM_USERMOUSEEVENT, WM_LBUTTONUP, lParam);
                    }
                    m_isDragging = false;
                    break;

                default:
                    break;
            }
        }
    }
    return CallNextHookEx(m_hMouseHook, nCode, wParam, lParam);
}

LRESULT IntelliSense::KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN)) {
        const auto* pKeyStruct = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
        if (pKeyStruct != nullptr) {
            const DWORD vkCode = pKeyStruct->vkCode;
            if (vkCode != VK_CONTROL && vkCode != VK_LCONTROL && vkCode != VK_RCONTROL &&
                vkCode != VK_MENU && vkCode != VK_LMENU && vkCode != VK_RMENU &&
                vkCode != VK_SHIFT && vkCode != VK_LSHIFT && vkCode != VK_RSHIFT &&
                vkCode != VK_LWIN && vkCode != VK_RWIN) {
                DWORD modifiers = 0;
                if (GetAsyncKeyState(VK_CONTROL) & 0x8000) modifiers |= EW_MOD_CTRL;
                if (GetAsyncKeyState(VK_MENU) & 0x8000) modifiers |= EW_MOD_ALT;
                if (GetAsyncKeyState(VK_SHIFT) & 0x8000) modifiers |= EW_MOD_SHIFT;
                if ((GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000)) {
                    modifiers |= EW_MOD_WIN;
                }
                if (modifiers != 0) {
                    PostThreadMessage(workerThreadId, WM_USERKEYBOARDEVENT,
                        static_cast<WPARAM>(vkCode), static_cast<LPARAM>(modifiers));
                }
            }
        }
    }
    return CallNextHookEx(m_hKeyboardHook, nCode, wParam, lParam);
}
