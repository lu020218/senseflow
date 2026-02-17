// Context provider for selection text.
#ifndef CONTEXT_PROVIDER_H
#define CONTEXT_PROVIDER_H

#include <string>

#include "../model/Context.h"

class ContextProvider {
public:
    SelectionResult GetSelectionText(const std::string& mode) const;
};

#endif // CONTEXT_PROVIDER_H
