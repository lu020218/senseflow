// Context models for selection text.
#ifndef CONTEXT_H
#define CONTEXT_H

#include <string>

struct SelectionResult {
    std::string text;
    std::string source;
    std::string status;
    std::string reason;
    int attempts = 0;
};

#endif // CONTEXT_H
