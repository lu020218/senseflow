#ifndef INTELLISENSE_H
#define INTELLISENSE_H

#include <thread>

#include "SceneInfo.h"
#include "WinUtils.h"

class IntelliSense {
public:
    IntelliSense();
    ~IntelliSense();

    static void InstallHook(DWORD threadId);
    static void UninstallHook();
    static SceneInfo GetSceneInfo();

private:
    static LRESULT CALLBACK MouseProc(int nCode, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);

private:
    static HHOOK m_hMouseHook;
    static HHOOK m_hKeyboardHook;
    static POINT m_startPoint;
    static bool m_isDragging;
    static DWORD workerThreadId;
};

#endif // INTELLISENSE_H
