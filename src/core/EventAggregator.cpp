// Simple aggregator mapping raw input to behavior events.
#include "EventAggregator.h"

#include <chrono>

void EventAggregator::Configure(const AggregatorOptions& options) {
    options_ = options;
}

std::vector<BehaviorEvent> EventAggregator::Aggregate(const RawEvent& raw) {
    if (IsThrottled(raw) || IsDebounced(raw) || IsDuplicated(raw)) {
        return {};
    }

    std::vector<BehaviorEvent> events;
    BehaviorEvent evt = BuildBehaviorEvent(raw);
    events.push_back(evt);

    if (raw.type == RawEventType::KeyboardShortcut) {
        if (lastKeyboardTsMs_ != 0 && raw.tsMs - lastKeyboardTsMs_ <= options_.keyBurstMs) {
            keyboardBurstCount_ += 1;
        } else {
            keyboardBurstCount_ = 1;
        }
        lastKeyboardTsMs_ = raw.tsMs;

        if (keyboardBurstCount_ >= 2) {
            BehaviorEvent burst = evt;
            burst.type = "keyboard.burst";
            burst.input.keyCombo = std::to_string(keyboardBurstCount_);
            burst.meta.confidence = 0.6;
            burst.hasMeta = true;
            events.push_back(burst);
        }
    }

    return events;
}

bool EventAggregator::IsThrottled(const RawEvent& raw) const {
    if (options_.mouseHz <= 0) {
        return false;
    }

    if (raw.type != RawEventType::MouseClick &&
        raw.type != RawEventType::MouseDoubleClick &&
        raw.type != RawEventType::MouseDrag &&
        raw.type != RawEventType::MouseWheel) {
        return false;
    }

    const std::int64_t intervalMs = 1000 / options_.mouseHz;
    if (lastMouseEmitMs_ != 0 && raw.tsMs - lastMouseEmitMs_ < intervalMs) {
        return true;
    }
    lastMouseEmitMs_ = raw.tsMs;
    return false;
}

bool EventAggregator::IsDebounced(const RawEvent& raw) const {
    const int typeKey = static_cast<int>(raw.type);
    const auto it = lastEmitByType_.find(typeKey);
    const std::int64_t lastTs = it == lastEmitByType_.end() ? 0 : it->second;

    if (raw.type == RawEventType::MouseDrag && options_.dragMs > 0 && lastTs != 0 &&
        raw.tsMs - lastTs < options_.dragMs) {
        return true;
    }

    if (raw.type == RawEventType::MouseDoubleClick && options_.doubleClickMs > 0 && lastTs != 0 &&
        raw.tsMs - lastTs < options_.doubleClickMs) {
        return true;
    }

    return false;
}

bool EventAggregator::IsDuplicated(const RawEvent& raw) const {
    const int typeKey = static_cast<int>(raw.type);
    const auto it = lastEmitByType_.find(typeKey);
    if (it != lastEmitByType_.end() && options_.dedupMs > 0 && raw.tsMs - it->second < options_.dedupMs) {
        return true;
    }
    lastEmitByType_[typeKey] = raw.tsMs;
    return false;
}

BehaviorEvent EventAggregator::BuildBehaviorEvent(const RawEvent& raw) const {
    BehaviorEvent evt;
    evt.tsMs = raw.tsMs == 0 ? NowMs() : raw.tsMs;
    evt.source.process = raw.process;
    evt.source.windowTitle = raw.windowTitle;
    evt.source.icon = raw.icon;
    evt.hasSource = !evt.source.process.empty() || !evt.source.windowTitle.empty() || !evt.source.icon.empty();

    switch (raw.type) {
        case RawEventType::MouseClick:
            evt.type = "mouse.click";
            evt.input.button = "left";
            evt.input.position = {raw.x, raw.y};
            evt.hasInput = true;
            break;
        case RawEventType::MouseDoubleClick:
            evt.type = "mouse.doubleClick";
            evt.input.button = "left";
            evt.input.position = {raw.x, raw.y};
            evt.hasInput = true;
            break;
        case RawEventType::MouseDrag:
            evt.type = "mouse.drag";
            evt.input.button = "left";
            evt.input.position = {raw.x, raw.y};
            evt.hasInput = true;
            break;
        case RawEventType::MouseWheel:
            evt.type = "mouse.wheel";
            evt.input.position = {raw.x, raw.y};
            evt.input.delta = raw.delta;
            evt.hasInput = true;
            break;
        case RawEventType::KeyboardShortcut:
            evt.type = "keyboard.shortcut";
            evt.input.keyCombo = raw.keyCombo.empty() ? "unknown" : raw.keyCombo;
            evt.hasInput = true;
            break;
        case RawEventType::WindowFocus:
            evt.type = "window.focus";
            break;
        default:
            evt.type = "unknown";
            break;
    }
    return evt;
}

std::int64_t EventAggregator::NowMs() {
    const auto now = std::chrono::time_point_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now());
    return static_cast<std::int64_t>(now.time_since_epoch().count());
}
