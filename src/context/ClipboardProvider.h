// Clipboard provider for selection text.
#ifndef CLIPBOARD_PROVIDER_H
#define CLIPBOARD_PROVIDER_H

#include <string>

#include "../model/Context.h"

class ClipboardProvider {
public:
    static std::string GetSelectionText();
    static SelectionResult GetSelectionTextWithRetries(int maxAttempts, int retryDelayMs);
};

#endif // CLIPBOARD_PROVIDER_H
