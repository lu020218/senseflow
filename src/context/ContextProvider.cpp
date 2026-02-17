// Context provider for selection text.
#include "ContextProvider.h"

#include "ClipboardProvider.h"
#include "UIAProvider.h"

SelectionResult ContextProvider::GetSelectionText(const std::string& mode) const {
    SelectionResult result{"", "none", "empty", "no-selection", 0};
    std::string resolvedMode = mode;
    if (resolvedMode != "uia-first" && resolvedMode != "clipboard-only" && resolvedMode != "uia-only") {
        resolvedMode = "uia-first";
    }

    if (resolvedMode == "clipboard-only") {
        result = ClipboardProvider::GetSelectionTextWithRetries(2, 50);
        return result;
    }

    if (resolvedMode == "uia-only") {
        result = UIAProvider::GetSelectionTextWithRetries(2, 30);
        return result;
    }

    result = UIAProvider::GetSelectionTextWithRetries(2, 30);
    if (!result.text.empty()) {
        return result;
    }

    SelectionResult fallback = ClipboardProvider::GetSelectionTextWithRetries(2, 50);
    if (!fallback.text.empty()) {
        return fallback;
    }

    result.source = "none";
    result.status = "empty";
    result.reason = "uia-and-clipboard-empty";
    result.attempts += fallback.attempts;
    return result;
}
