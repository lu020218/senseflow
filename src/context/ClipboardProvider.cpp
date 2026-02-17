// Clipboard provider for selection text.
#include "ClipboardProvider.h"

#include <algorithm>
#include <cctype>

#include <windows.h>

#include "../WinUtils.h"

std::string ClipboardProvider::GetSelectionText() {
    HWND hwnd = WinUtils::GetCurrentlyActiveWindowHandle();
    if (!hwnd) {
        return "";
    }

    HWND hwndChild = WinUtils::GetControlFromWindow(hwnd);
    if (hwndChild) {
        return WinUtils::CopySelectedTextToClipboard(hwndChild);
    }
    return WinUtils::CopySelectedTextToClipboard(hwnd);
}

SelectionResult ClipboardProvider::GetSelectionTextWithRetries(int maxAttempts, int retryDelayMs) {
    SelectionResult result{"", "clipboard", "empty", "no-selection", 0};

    auto trim = [](const std::string& input) {
        auto begin = std::find_if_not(input.begin(), input.end(), [](unsigned char c) {
            return std::isspace(c) != 0;
        });
        if (begin == input.end()) {
            return std::string();
        }
        auto rbegin = std::find_if_not(input.rbegin(), input.rend(), [](unsigned char c) {
            return std::isspace(c) != 0;
        });
        return std::string(begin, rbegin.base());
    };

    const int attempts = maxAttempts > 0 ? maxAttempts : 1;
    for (int i = 0; i < attempts; ++i) {
        result.attempts = i + 1;
        std::string text = trim(GetSelectionText());
        if (!text.empty()) {
            result.text = text;
            result.status = "ok";
            result.reason = "";
            return result;
        }
        if (i + 1 < attempts) {
            Sleep(retryDelayMs > 0 ? retryDelayMs : 40);
        }
    }

    return result;
}
