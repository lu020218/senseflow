//
// Created by luhaishan on 2024/9/1.
//

#include "WinUtils.h"
#include <iostream>
#include <map>
#include <psapi.h>
#include <cctype>
#include <unordered_set>
#include <gdiplus.h>  // GDI+ 头文件
#include <UIAutomation.h>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "uiautomationcore.lib")
using namespace Gdiplus;

bool IsAllWhitespace(const std::string& input) {
    for (unsigned char ch : input) {
        if (!std::isspace(ch)) {
            return false;
        }
    }
    return true;
}

bool IsUnsafeCtrlCWindowClass(const std::string& className) {
    return className == "ConsoleWindowClass" ||
           className == "CASCADIA_HOSTING_WINDOW_CLASS" ||
           className == "Windows.UI.Composition.DesktopWindowContentBridge";
}

bool InitializeGDIPlus(ULONG_PTR& gdiplusToken) {
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::Status status = Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);
    return status == Gdiplus::Ok;
}

void ShutdownGDIPlus(ULONG_PTR gdiplusToken) {
    Gdiplus::GdiplusShutdown(gdiplusToken);
}

bool GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    UINT num = 0;
    UINT size = 0;

    Gdiplus::ImageCodecInfo* pImageCodecInfo = nullptr;

    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return false;

    pImageCodecInfo = (Gdiplus::ImageCodecInfo*)(malloc(size));
    if (pImageCodecInfo == nullptr) return false;

    Gdiplus::GetImageEncoders(num, size, pImageCodecInfo);

    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
            *pClsid = pImageCodecInfo[j].Clsid;
            free(pImageCodecInfo);
            return true;
        }
    }

    free(pImageCodecInfo);
    return false;
}

std::string BuildProcessIconPath(const std::string& processName) {
    char tempPath[MAX_PATH] = {0};
    DWORD len = GetTempPathA(MAX_PATH, tempPath);
    std::string basePath = (len > 0) ? std::string(tempPath, len) : ".\\";
    if (!basePath.empty() && basePath.back() != '\\' && basePath.back() != '/') {
        basePath += "\\";
    }
    std::string iconDir = basePath + "ProcessIcons";
    CreateDirectoryA(iconDir.c_str(), nullptr);
    return iconDir + "\\icon_" + processName + ".png";
}

bool SaveIconAsPng(HICON hIcon, const std::string& filePath) {
    // 将 filePath 转换为 wstring 以与 GDI+ API 兼容
    std::wstring wFilePath(filePath.begin(), filePath.end());

    // 使用 GDI+ 将 HICON 转换为 Bitmap 对象
    Gdiplus::Bitmap bitmap(hIcon);

    // 使用 CLSID 表示保存的图像格式
    CLSID pngClsid;
    if (!GetEncoderClsid(L"image/png", &pngClsid)) {
        std::cerr << "Failed to get PNG encoder CLSID." << std::endl;
        return false;
    }

    // 保存 Bitmap 对象为 PNG 文件
    Gdiplus::Status status = bitmap.Save(wFilePath.c_str(), &pngClsid, nullptr);
    return status == Gdiplus::Ok;
}

bool IsWMCopySupported(HWND hwnd) {
    DWORD_PTR result;
    LRESULT sendResult = SendMessageTimeout(
        hwnd,             // Handle to the window
        WM_COPY,          // WM_COPY message
        0,                // Additional message-specific information
        0,                // Additional message-specific information
        SMTO_ABORTIFHUNG, // Aborts if the message is hung
        100,              // Timeout in milliseconds
        &result           // Result
    );

    return (sendResult != 0);
}

std::map<UINT, HANDLE> BackupClipboard() {
    std::map<UINT, HANDLE> clipboardData;
    if (OpenClipboard(nullptr)) {
        UINT format = 0;
        HANDLE hData = nullptr;
        while ((format = EnumClipboardFormats(format)) != 0) {
            hData = GetClipboardData(format);
            if (hData) {
                HANDLE hCopy = GlobalAlloc(GMEM_MOVEABLE, GlobalSize(hData));
                if (hCopy) {
                    void* pCopyData = GlobalLock(hCopy);
                    if (pCopyData) {
                        memcpy(pCopyData, GlobalLock(hData), GlobalSize(hData));
                        GlobalUnlock(hData);
                        GlobalUnlock(hCopy);
                        clipboardData[format] = hCopy;
                    }
                }
            }
        }
        CloseClipboard();
    }
    return clipboardData;
}

void RestoreClipboard(const std::map<UINT, HANDLE>& clipboardData) {
    if (OpenClipboard(nullptr)) {
        EmptyClipboard();
        for (const auto& [format, hData] : clipboardData) {
            SetClipboardData(format, hData);
        }
        CloseClipboard();
    } else {
        // 如果无法恢复，释放备份的数据
        for (const auto& [format, hData] : clipboardData) {
            GlobalFree(hData);
        }
    }
}

bool WinUtils::IsMouseClickInControl(HWND hwndChild) {
    POINT pt;
    RECT rect;

    // 获取鼠标的屏幕坐标
    if (!GetCursorPos(&pt)) {
        std::cerr << "Failed to get cursor position." << std::endl;
        return false;
    }

    // 将屏幕坐标转换为子控件的客户端坐标
    if (!ScreenToClient(hwndChild, &pt)) {
        std::cerr << "Failed to convert screen coordinates to client coordinates." << std::endl;
        return false;
    }

    // 获取子控件的客户端区域
    if (!GetClientRect(hwndChild, &rect)) {
        std::cerr << "Failed to get client rect." << std::endl;
        return false;
    }

    // 判断鼠标是否在子控件的区域内
    if (PtInRect(&rect, pt)) {
        // std::cout << "Mouse click is within the control." << std::endl;
        return true;
    } else {
        // std::cout << "Mouse click is outside the control." << std::endl;
        return false;
    }
}

HWND WinUtils::GetControlFromWindow(HWND hwndWin) {
    HWND hwndChild = nullptr;
    if (hwndWin) {

        EnumChildWindows(hwndWin, EnumChildProc, reinterpret_cast<LPARAM>(&hwndChild));
        return hwndChild;
    }

    return hwndChild;
}

bool WinUtils::GetActiveWindowInfo(std::string &windowTitle, std::string &processName, std::string &iconPath) {
    HWND hwndChild = GetForegroundWindow();
    if (!hwndChild) return false;

    char title[256];
    GetWindowText(hwndChild, title, sizeof(title));
    windowTitle = std::string(title);

    DWORD processId;
    GetWindowThreadProcessId(hwndChild, &processId);

    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (!hProcess) {
        std::cerr << "Failed to open process." << std::endl;
        return false;
    }

    char procName[MAX_PATH];
    if (!GetModuleBaseName(hProcess, nullptr, procName, sizeof(procName))) {
        CloseHandle(hProcess);
        return false;
    }
    processName = std::string(procName);

    char processPath[MAX_PATH];
    if (!GetModuleFileNameExA(hProcess, nullptr, processPath, MAX_PATH)) {
        std::cerr << "Failed to get process module file name." << std::endl;
        CloseHandle(hProcess);
        return false;
    }

    CloseHandle(hProcess);

    iconPath = BuildProcessIconPath(processName);
    const DWORD attr = GetFileAttributesA(iconPath.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
        return true;
    }

    HICON hIcon = ExtractIconA(nullptr, processPath, 0);
    if (!hIcon || hIcon == reinterpret_cast<HICON>(1)) {
        std::cerr << "Failed to extract icon." << std::endl;
        return false;
    }

    ULONG_PTR gdiplusToken = 0;
    if (!InitializeGDIPlus(gdiplusToken)) {
        std::cerr << "Failed to initialize GDI+." << std::endl;
        return false;
    }
    if (!SaveIconAsPng(hIcon, iconPath)) {
        std::cerr << "Failed to save icon as PNG." << std::endl;
        DestroyIcon(hIcon);
        ShutdownGDIPlus(gdiplusToken);
        return false;
    }

    DestroyIcon(hIcon);
    ShutdownGDIPlus(gdiplusToken);
    return true;
}

HWND WinUtils::GetCurrentlyActiveWindowHandle() {
    return GetForegroundWindow();
}

void WinUtils::SimulateCtrlC(HWND hwnd) {
    // Bring the window to the foreground
    // SetForegroundWindow(hwnd);

    // Press Ctrl+C
    INPUT inputs[4] = {};

    // Press Ctrl
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = VK_CONTROL;

    // Press C
    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = 'C';

    // Release C
    inputs[2].type = INPUT_KEYBOARD;
    inputs[2].ki.wVk = 'C';
    inputs[2].ki.dwFlags = KEYEVENTF_KEYUP;

    // Release Ctrl
    inputs[3].type = INPUT_KEYBOARD;
    inputs[3].ki.wVk = VK_CONTROL;
    inputs[3].ki.dwFlags = KEYEVENTF_KEYUP;

    SendInput(std::size(inputs), inputs, sizeof(INPUT));
}

std::string WinUtils::CopySelectedTextToClipboard(HWND hwnd) {
    std::string retCopiedText;

    // 获取控件的类名
    char className[256];
    GetClassNameA(hwnd, className, sizeof(className));

    // 备份剪贴板内容
    std::map<UINT, HANDLE> clipboardBackup = BackupClipboard();

    // 清空剪贴板内容
    if (OpenClipboard(nullptr)) {
        EmptyClipboard();
        CloseClipboard();
    } else {
        std::cerr << "Failed to empty clipboard!" << std::endl;
    }

    const bool unsafeCtrlCFallback = IsUnsafeCtrlCWindowClass(className);

    // 发送 WM_COPY 消息到目标窗口
    if (IsWMCopySupported(hwnd)) {
        // SendMessage(hwnd, WM_COPY, 0, 0);
        retCopiedText = GetClipboardContent();
        if (retCopiedText.empty()) {
            if (!unsafeCtrlCFallback) {
                SimulateCtrlC(hwnd);
                // Wait a little bit to ensure the clipboard is updated
                Sleep(100);
                retCopiedText = GetClipboardContent();
            }
        } else {
            // std::cout << "WM_COPY is supported by this window." << std::endl;
        }
    } else {
        if (!unsafeCtrlCFallback) {
            SimulateCtrlC(hwnd);
            // Wait a little bit to ensure the clipboard is updated
            Sleep(100);
            retCopiedText = GetClipboardContent();
        }
    }

    // 恢复剪贴板内容
    RestoreClipboard(clipboardBackup);

    return retCopiedText;
}

std::string WinUtils::WideStringToUTF8(const std::wstring& wstr) {
    // 获取转换后的长度
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), nullptr, 0, nullptr, nullptr);
    if (size_needed == 0) {
        return "";  // 转换失败时返回空字符串
    }

    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &strTo[0], size_needed, nullptr, nullptr);
    return strTo;
}

std::string WinUtils::GetClipboardContent() {
    std::string retCopiedText;
    // 打开剪贴板并读取数据
    if (OpenClipboard(nullptr)) {
        HANDLE hData = GetClipboardData(CF_UNICODETEXT); // CF_UNICODETEXT 用于 Unicode 文本
        if (hData) {
            auto* pszText = static_cast<wchar_t*>(GlobalLock(hData));
            if (pszText) {
                std::wstring wCopiedText(pszText);  // 将Unicode文本存储为std::wstring
                GlobalUnlock(hData);

                // 将 std::wstring 转换为 UTF-8 格式的 std::string
                retCopiedText = WideStringToUTF8(wCopiedText);
            }
        }
        CloseClipboard();
    } else {
        std::cerr << "Failed to open clipboard!" << std::endl;
    }

    return retCopiedText;
}

BOOL WinUtils::EnumChildProc(HWND hwndChild, LPARAM lParam) {
    RECT rect;
    if (GetWindowRect(hwndChild, &rect)) {
        if (IsMouseClickInControl(hwndChild)) {
            *((HWND*)lParam) = hwndChild; // 将句柄保存到传入的指针中
            return FALSE; // 找到目标控件，停止枚举
        }
    }
    return TRUE; // 继续枚举
}

// 检查控件是否为标准的滚动条
bool WinUtils::IsStandardScrollBar(HWND hwnd) {
    SCROLLBARINFO sbi;
    sbi.cbSize = sizeof(SCROLLBARINFO);
    if (GetScrollBarInfo(hwnd, OBJID_HSCROLL, &sbi) || GetScrollBarInfo(hwnd, OBJID_VSCROLL, &sbi)) {
        std::cout << "ScrollBar Rectangle: "
                  << "Left: " << sbi.rcScrollBar.left
                  << ", Top: " << sbi.rcScrollBar.top
                  << ", Right: " << sbi.rcScrollBar.right
                  << ", Bottom: " << sbi.rcScrollBar.bottom
                  << std::endl;

        std::cout << "Line Button Height: " << sbi.dxyLineButton << std::endl;
        std::cout << "Thumb Top: " << sbi.xyThumbTop << std::endl;
        std::cout << "Thumb Bottom: " << sbi.xyThumbBottom << std::endl;

        // 检查滚动条是否可见
        if (sbi.rgstate[0] & STATE_SYSTEM_INVISIBLE) {
            std::cout << "ScrollBar is invisible." << std::endl;
        } else {
            std::cout << "ScrollBar is visible." << std::endl;
        }
        // 输出滑块(thumb)状态
        std::cout << "\nThumb (scroll bar handle) State: ";
        if (sbi.rgstate[3] & STATE_SYSTEM_INVISIBLE) {
            std::cout << "Invisible";
        } else if (sbi.rgstate[3] & STATE_SYSTEM_UNAVAILABLE) {
            std::cout << "Unavailable (disabled)";
        } else if (sbi.rgstate[3] & STATE_SYSTEM_PRESSED) {
            std::cout << "Pressed";
        } else {
            std::cout << "Normal";
        }
        std::cout << std::endl;
        return true;
    }
    return false;
}

// 检查控件是否为滑动条控件 (TrackBar)
bool WinUtils::IsTrackBarControl(HWND hwnd) {
    char className[256];
    GetClassNameA(hwnd, className, sizeof(className));
    return std::string(className) == "msctls_trackbar32";
}

std::string WinUtils::GetSelectedTextByUIA() {
    std::string selectedText;
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool comInitialized = SUCCEEDED(hr);
    if (hr != S_OK && hr != RPC_E_CHANGED_MODE && FAILED(hr)) {
        return selectedText;
    }

    IUIAutomation* automation = nullptr;
    hr = CoCreateInstance(CLSID_CUIAutomation, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&automation));
    if (FAILED(hr) || !automation) {
        if (comInitialized) {
            CoUninitialize();
        }
        return selectedText;
    }

    IUIAutomationElement* focusedElement = nullptr;
    hr = automation->GetFocusedElement(&focusedElement);
    if (SUCCEEDED(hr) && focusedElement) {
        IUIAutomationTextPattern* textPattern = nullptr;
        hr = focusedElement->GetCurrentPatternAs(UIA_TextPatternId, IID_PPV_ARGS(&textPattern));
        if (SUCCEEDED(hr) && textPattern) {
            IUIAutomationTextRangeArray* selection = nullptr;
            hr = textPattern->GetSelection(&selection);
            if (SUCCEEDED(hr) && selection) {
                int length = 0;
                selection->get_Length(&length);
                if (length > 0) {
                    std::string merged;
                    std::unordered_set<std::string> seen;
                    for (int i = 0; i < length; ++i) {
                        IUIAutomationTextRange* range = nullptr;
                        hr = selection->GetElement(i, &range);
                        if (SUCCEEDED(hr) && range) {
                            BSTR textBstr = nullptr;
                            hr = range->GetText(-1, &textBstr);
                            if (SUCCEEDED(hr) && textBstr) {
                                std::wstring wtext(textBstr, SysStringLen(textBstr));
                                std::string part = WideStringToUTF8(wtext);
                                SysFreeString(textBstr);
                                if (!part.empty() && !IsAllWhitespace(part)) {
                                    if (seen.insert(part).second) {
                                        if (!merged.empty() && merged.back() != '\n' &&
                                            !part.empty() && part.front() != '\n') {
                                            merged += "\n";
                                        }
                                        merged += part;
                                    }
                                }
                            }
                            range->Release();
                        }
                    }
                    selectedText = merged;
                }
                selection->Release();
            }
            textPattern->Release();
        }
        focusedElement->Release();
    }

    automation->Release();
    if (comInitialized) {
        CoUninitialize();
    }
    return selectedText;
}
