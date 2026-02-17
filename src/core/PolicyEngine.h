// Policy engine for allow/block rules and text capture.
#ifndef POLICY_ENGINE_H
#define POLICY_ENGINE_H

#include <string>

#include "../model/Config.h"
#include "../model/Event.h"

struct PolicyResult {
    bool allowed;
    std::string policyApplied;
};

class PolicyEngine {
public:
    PolicyResult Apply(const std::string& processName, const PrivacyOptions& privacy) const;
    void ApplyEventPolicy(BehaviorEvent& event, const PrivacyOptions& privacy) const;
};

#endif // POLICY_ENGINE_H
