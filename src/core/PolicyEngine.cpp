// Policy engine for allow/block rules and text capture.
#include "PolicyEngine.h"

namespace {
bool ContainsProcess(const std::vector<std::string>& list, const std::string& process) {
    for (const auto& item : list) {
        if (item == process) {
            return true;
        }
    }
    return false;
}
} // namespace

PolicyResult PolicyEngine::Apply(const std::string& processName, const PrivacyOptions& privacy) const {
    PolicyResult result{true, ""};

    if (!privacy.blockApps.empty() && ContainsProcess(privacy.blockApps, processName)) {
        result.allowed = false;
        result.policyApplied = "blockApps";
        return result;
    }

    if (!privacy.allowApps.empty() && !ContainsProcess(privacy.allowApps, processName)) {
        result.allowed = false;
        result.policyApplied = "allowApps";
        return result;
    }

    result.allowed = true;
    result.policyApplied = "allow";
    return result;
}

void PolicyEngine::ApplyEventPolicy(BehaviorEvent& event, const PrivacyOptions& privacy) const {
    if (event.hasContext && !privacy.recordText) {
        event.context.selectionText.clear();
    }
}
