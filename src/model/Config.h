// Observer configuration models.
#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <vector>

struct EnableOptions {
    bool mouse = true;
    bool keyboard = true;
    bool window = true;
    bool text = false;
};

// Fine-grained event switches. Default is low-noise mode.
struct EventOptions {
    bool mouseClick = true;
    bool mouseDoubleClick = false;
    bool mouseDrag = false;
    bool mouseWheel = false;
    bool keyboardShortcut = true;
    bool windowFocus = true;
};

struct TextOptions {
    std::string mode = "uia-first";
    int minIntervalMs = 250;
    bool captureOnClick = false;
    bool captureOnDoubleClick = true;
    bool captureOnDrag = true;
    bool captureOnKeyboardShortcut = true;
    std::vector<std::string> shortcutAllowlist;
};

struct PrivacyOptions {
    std::vector<std::string> allowApps;
    std::vector<std::string> blockApps;
    bool recordText = false;
};

struct SamplingOptions {
    int mouseHz = 0;
    int keyBurstMs = 300;
};

struct DebounceOptions {
    int dragMs = 50;
    int doubleClickMs = 300;
};

struct ObserverOptions {
    EnableOptions enable;
    EventOptions events;
    TextOptions text;
    PrivacyOptions privacy;
    SamplingOptions sampling;
    DebounceOptions debounce;
};

struct AggregatorOptions {
    int mouseHz = 0;
    int keyBurstMs = 300;
    int dragMs = 50;
    int doubleClickMs = 300;
    int dedupMs = 30;
};

#endif // CONFIG_H
