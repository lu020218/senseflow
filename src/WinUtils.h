//
// Created by luhaishan on 2024/9/1.
//

#ifndef WINUTILS_H
#define WINUTILS_H

#include <windows.h>
#include <string>

#define WM_DRAGGING (WM_USER + 100)
#define WM_USERMOUSEEVENT (WM_USER + 1)
#define WM_USERKEYBOARDEVENT (WM_USER + 2)
#define EW_MOD_CTRL 0x01
#define EW_MOD_ALT 0x02
#define EW_MOD_SHIFT 0x04
#define EW_MOD_WIN 0x08

class WinUtils {
public:
    // 构造函数
    WinUtils() = delete;
    ~WinUtils() = delete;

    // 判断鼠标是否点击在指定的子控件上
    static bool IsMouseClickInControl(HWND hwndChild);

    // 获取控件句柄
    static auto GetControlFromWindow(HWND hwndWin) -> HWND;

    // 获取当前活动窗口的名称 进程名称 图标
    static bool GetActiveWindowInfo(std::string &windowTitle, std::string &processName, std::string &iconPath);

    static HWND GetCurrentlyActiveWindowHandle();

    static void SimulateCtrlC(HWND hwnd);

    // 将选中文本复制到剪贴板并输出到控制台
    static std::string CopySelectedTextToClipboard(HWND hwnd);

    // 尝试通过 UI Automation 获取当前选区文本
    static std::string GetSelectedTextByUIA();

    static std::string GetClipboardContent();

    static std::string WideStringToUTF8(const std::wstring& wstr);

    // 检查控件是否为标准的滚动条
    static bool IsStandardScrollBar(HWND hwnd);

    // 检查控件是否为滑动条控件 (TrackBar)
    static bool IsTrackBarControl(HWND hwnd);
private:
    static BOOL CALLBACK EnumChildProc(HWND hwndChild, LPARAM lParam);
};

#endif //WINUTILS_H
