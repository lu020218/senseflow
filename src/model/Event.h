// Event models for behavior sensing.
#ifndef EVENT_H
#define EVENT_H

#include <array>
#include <string>
#include <cstdint>

enum class RawEventType {
    MouseClick,
    MouseDoubleClick,
    MouseDrag,
    MouseWheel,
    KeyboardShortcut,
    WindowFocus
};

struct RawEvent {
    RawEventType type = RawEventType::MouseClick;
    std::int64_t tsMs = 0;
    int x = 0;
    int y = 0;
    int delta = 0;
    std::string keyCombo;
    std::string process;
    std::string windowTitle;
    std::string icon;
};

struct EventSource {
    std::string process;
    std::string windowTitle;
    std::string icon;
};

struct EventInput {
    std::string button;
    std::array<int, 2> position{{0, 0}};
    int delta = 0;
    std::string keyCombo;
};

struct EventContext {
    std::string selectionText;
    std::int32_t selectionLength = 0;
    std::string textSource;
};

struct EventMeta {
    double confidence = 0.0;
    std::string policyApplied;
    bool throttled = false;
};

struct BehaviorEvent {
    std::string type;
    std::int64_t tsMs;
    EventSource source;
    EventInput input;
    EventContext context;
    EventMeta meta;
    bool hasSource = false;
    bool hasInput = false;
    bool hasContext = false;
    bool hasMeta = false;
};

#endif // EVENT_H
