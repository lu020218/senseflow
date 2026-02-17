// UI Automation provider for selection text.
#ifndef UIA_PROVIDER_H
#define UIA_PROVIDER_H

#include <string>

#include "../model/Context.h"

class UIAProvider {
public:
    static std::string GetSelectionText();
    static SelectionResult GetSelectionTextWithRetries(int maxAttempts, int retryDelayMs);
};

#endif // UIA_PROVIDER_H
