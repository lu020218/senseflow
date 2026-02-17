// Simple aggregator mapping raw input to behavior events.
#ifndef EVENT_AGGREGATOR_H
#define EVENT_AGGREGATOR_H

#include <unordered_map>
#include <vector>

#include "../model/Config.h"
#include "../model/Event.h"

class EventAggregator {
public:
    void Configure(const AggregatorOptions& options);
    std::vector<BehaviorEvent> Aggregate(const RawEvent& raw);

private:
    bool IsThrottled(const RawEvent& raw) const;
    bool IsDebounced(const RawEvent& raw) const;
    bool IsDuplicated(const RawEvent& raw) const;
    BehaviorEvent BuildBehaviorEvent(const RawEvent& raw) const;

    static std::int64_t NowMs();

    AggregatorOptions options_;
    mutable std::unordered_map<int, std::int64_t> lastEmitByType_;
    mutable std::int64_t lastMouseEmitMs_ = 0;
    mutable std::int64_t lastKeyboardTsMs_ = 0;
    mutable std::int32_t keyboardBurstCount_ = 0;
};

#endif // EVENT_AGGREGATOR_H
