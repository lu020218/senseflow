#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <napi.h>
#include <thread>
#include <unordered_set>
#include <vector>

#include "IntelliSense.h"
#include "context/ContextProvider.h"
#include "core/Emitter.h"
#include "core/EventAggregator.h"
#include "core/HookService.h"
#include "core/PolicyEngine.h"
#include "model/Config.h"

class BehaviorObserver : public Napi::ObjectWrap<BehaviorObserver> {
public:
    static Napi::Object Init(Napi::Env env, Napi::Object exports) {
        Napi::Function func = DefineClass(env, "BehaviorObserver", {
            InstanceMethod("start", &BehaviorObserver::Start),
            InstanceMethod("stop", &BehaviorObserver::Stop),
            InstanceMethod("close", &BehaviorObserver::Close),
            InstanceMethod("onEvent", &BehaviorObserver::OnEvent),
            InstanceMethod("configure", &BehaviorObserver::Configure)
        });

        exports.Set("BehaviorObserver", func);
        return exports;
    }

    explicit BehaviorObserver(const Napi::CallbackInfo& info) : Napi::ObjectWrap<BehaviorObserver>(info) {
        running_ = false;
        hasCallback_ = false;
        pipelineRunning_ = false;
        ConfigureAggregator();
        RefreshShortcutAllowlist();
    }

    ~BehaviorObserver() override {
        StopInternal();
        emitter_.Close();
    }

private:
    static void ParseStringArray(const Napi::Value& value, std::vector<std::string>& out) {
        out.clear();
        if (!value.IsArray()) {
            return;
        }
        const Napi::Array arr = value.As<Napi::Array>();
        const uint32_t len = arr.Length();
        out.reserve(len);
        for (uint32_t i = 0; i < len; ++i) {
            if (arr.Get(i).IsString()) {
                out.push_back(arr.Get(i).As<Napi::String>().Utf8Value());
            }
        }
    }

    static std::int64_t NowMs() {
        const auto now = std::chrono::time_point_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now());
        return static_cast<std::int64_t>(now.time_since_epoch().count());
    }

    static std::string NormalizeShortcut(const std::string& combo) {
        std::vector<std::string> tokens;
        std::string current;
        for (char ch : combo) {
            if (ch == '+') {
                if (!current.empty()) {
                    tokens.push_back(current);
                    current.clear();
                }
                continue;
            }
            if (!std::isspace(static_cast<unsigned char>(ch))) {
                current.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
            }
        }
        if (!current.empty()) {
            tokens.push_back(current);
        }
        if (tokens.empty()) {
            return "";
        }

        bool hasCtrl = false;
        bool hasAlt = false;
        bool hasShift = false;
        bool hasWin = false;
        std::string key;

        for (const std::string& token : tokens) {
            if (token == "CTRL" || token == "CONTROL") hasCtrl = true;
            else if (token == "ALT") hasAlt = true;
            else if (token == "SHIFT") hasShift = true;
            else if (token == "WIN" || token == "META" || token == "WINDOWS") hasWin = true;
            else key = token;
        }

        std::string normalized;
        if (hasCtrl) normalized += "CTRL+";
        if (hasAlt) normalized += "ALT+";
        if (hasShift) normalized += "SHIFT+";
        if (hasWin) normalized += "WIN+";
        normalized += key;
        return normalized;
    }

    void RefreshShortcutAllowlist() {
        shortcutAllowlistNormalized_.clear();
        for (const auto& item : options_.text.shortcutAllowlist) {
            const std::string normalized = NormalizeShortcut(item);
            if (!normalized.empty()) {
                shortcutAllowlistNormalized_.insert(normalized);
            }
        }
    }

    void ConfigureAggregator() {
        aggregator_.Configure({
            options_.sampling.mouseHz,
            options_.sampling.keyBurstMs,
            options_.debounce.dragMs,
            options_.debounce.doubleClickMs,
            30
        });
    }

    void ApplyOptions(const Napi::Object& opts) {
        if (opts.Has("enable") && opts.Get("enable").IsObject()) {
            const Napi::Object enable = opts.Get("enable").As<Napi::Object>();
            if (enable.Has("mouse")) options_.enable.mouse = enable.Get("mouse").ToBoolean().Value();
            if (enable.Has("keyboard")) options_.enable.keyboard = enable.Get("keyboard").ToBoolean().Value();
            if (enable.Has("window")) options_.enable.window = enable.Get("window").ToBoolean().Value();
            if (enable.Has("text")) options_.enable.text = enable.Get("text").ToBoolean().Value();
        }

        if (opts.Has("events") && opts.Get("events").IsObject()) {
            const Napi::Object events = opts.Get("events").As<Napi::Object>();
            if (events.Has("mouseClick")) options_.events.mouseClick = events.Get("mouseClick").ToBoolean().Value();
            if (events.Has("mouseDoubleClick")) {
                options_.events.mouseDoubleClick = events.Get("mouseDoubleClick").ToBoolean().Value();
            }
            if (events.Has("mouseDrag")) options_.events.mouseDrag = events.Get("mouseDrag").ToBoolean().Value();
            if (events.Has("mouseWheel")) options_.events.mouseWheel = events.Get("mouseWheel").ToBoolean().Value();
            if (events.Has("keyboardShortcut")) {
                options_.events.keyboardShortcut = events.Get("keyboardShortcut").ToBoolean().Value();
            }
            if (events.Has("windowFocus")) options_.events.windowFocus = events.Get("windowFocus").ToBoolean().Value();
        }

        if (opts.Has("text") && opts.Get("text").IsObject()) {
            const Napi::Object text = opts.Get("text").As<Napi::Object>();
            if (text.Has("mode") && text.Get("mode").IsString()) {
                options_.text.mode = text.Get("mode").As<Napi::String>().Utf8Value();
            }
            if (text.Has("minIntervalMs")) {
                options_.text.minIntervalMs = text.Get("minIntervalMs").ToNumber().Int32Value();
            }
            if (text.Has("captureOn") && text.Get("captureOn").IsObject()) {
                const Napi::Object captureOn = text.Get("captureOn").As<Napi::Object>();
                if (captureOn.Has("click")) options_.text.captureOnClick = captureOn.Get("click").ToBoolean().Value();
                if (captureOn.Has("doubleClick")) {
                    options_.text.captureOnDoubleClick = captureOn.Get("doubleClick").ToBoolean().Value();
                }
                if (captureOn.Has("drag")) options_.text.captureOnDrag = captureOn.Get("drag").ToBoolean().Value();
                if (captureOn.Has("keyboardShortcut")) {
                    options_.text.captureOnKeyboardShortcut = captureOn.Get("keyboardShortcut").ToBoolean().Value();
                }
            }
            if (text.Has("shortcutAllowlist")) {
                ParseStringArray(text.Get("shortcutAllowlist"), options_.text.shortcutAllowlist);
            }
        }

        if (opts.Has("privacy") && opts.Get("privacy").IsObject()) {
            const Napi::Object privacy = opts.Get("privacy").As<Napi::Object>();
            if (privacy.Has("allowApps")) ParseStringArray(privacy.Get("allowApps"), options_.privacy.allowApps);
            if (privacy.Has("blockApps")) ParseStringArray(privacy.Get("blockApps"), options_.privacy.blockApps);
            if (privacy.Has("recordText")) options_.privacy.recordText = privacy.Get("recordText").ToBoolean().Value();
        }

        if (opts.Has("sampling") && opts.Get("sampling").IsObject()) {
            const Napi::Object sampling = opts.Get("sampling").As<Napi::Object>();
            if (sampling.Has("mouseHz")) options_.sampling.mouseHz = sampling.Get("mouseHz").ToNumber().Int32Value();
            if (sampling.Has("keyBurstMs")) options_.sampling.keyBurstMs = sampling.Get("keyBurstMs").ToNumber().Int32Value();
        }

        if (opts.Has("debounce") && opts.Get("debounce").IsObject()) {
            const Napi::Object debounce = opts.Get("debounce").As<Napi::Object>();
            if (debounce.Has("dragMs")) options_.debounce.dragMs = debounce.Get("dragMs").ToNumber().Int32Value();
            if (debounce.Has("doubleClickMs")) {
                options_.debounce.doubleClickMs = debounce.Get("doubleClickMs").ToNumber().Int32Value();
            }
        }

        ConfigureAggregator();
        RefreshShortcutAllowlist();
    }

    Napi::Value Configure(const Napi::CallbackInfo& info) {
        if (info.Length() >= 1 && info[0].IsObject()) {
            ApplyOptions(info[0].As<Napi::Object>());
        }
        return info.Env().Undefined();
    }

    Napi::Value OnEvent(const Napi::CallbackInfo& info) {
        if (info.Length() < 1 || !info[0].IsFunction()) {
            throw Napi::Error::New(info.Env(), "Function expected.");
        }
        if (running_) {
            throw Napi::Error::New(info.Env(), "Cannot register callback while running.");
        }

        emitter_.Register(info.Env(), info[0].As<Napi::Function>(), "BehaviorObserver");
        hasCallback_ = true;
        return info.Env().Undefined();
    }

    bool ShouldHandle(const RawEvent& raw) const {
        switch (raw.type) {
            case RawEventType::MouseClick:
                return options_.enable.mouse && options_.events.mouseClick;
            case RawEventType::MouseDoubleClick:
                return options_.enable.mouse && options_.events.mouseDoubleClick;
            case RawEventType::MouseDrag:
                return options_.enable.mouse && options_.events.mouseDrag;
            case RawEventType::MouseWheel:
                return options_.enable.mouse && options_.events.mouseWheel;
            case RawEventType::KeyboardShortcut:
                return options_.enable.keyboard && options_.events.keyboardShortcut;
            case RawEventType::WindowFocus:
                return options_.enable.window && options_.events.windowFocus;
            default:
                return false;
        }
    }

    bool ShouldCaptureTextFor(const BehaviorEvent& evt) const {
        if (evt.type == "mouse.click") return options_.text.captureOnClick;
        if (evt.type == "mouse.doubleClick") return options_.text.captureOnDoubleClick;
        if (evt.type == "mouse.drag") return options_.text.captureOnDrag;
        if (evt.type == "keyboard.shortcut") {
            if (!options_.text.captureOnKeyboardShortcut) {
                return false;
            }
            if (shortcutAllowlistNormalized_.empty()) {
                return false;
            }
            const std::string normalized = NormalizeShortcut(evt.input.keyCombo);
            return !normalized.empty() &&
                   shortcutAllowlistNormalized_.find(normalized) != shortcutAllowlistNormalized_.end();
        }
        return false;
    }

    bool ShouldCaptureTextNow(std::int64_t nowMs) const {
        if (options_.text.minIntervalMs <= 0) {
            return true;
        }
        return (nowMs - lastTextCaptureTsMs_) >= options_.text.minIntervalMs;
    }

    bool NeedsSource() const {
        return options_.enable.window ||
               !options_.privacy.allowApps.empty() ||
               !options_.privacy.blockApps.empty();
    }

    void EnrichSource(BehaviorEvent& evt) const {
        if (evt.hasSource && !evt.source.process.empty()) {
            return;
        }

        const std::int64_t nowMs = NowMs();
        if (!cachedProcess_.empty() && (nowMs - cachedSceneTsMs_) < 500) {
            evt.source.process = cachedProcess_;
            evt.source.icon = cachedIcon_;
            evt.source.windowTitle = cachedWindowTitle_;
            evt.hasSource = true;
            return;
        }

        const SceneInfo scene = IntelliSense::GetSceneInfo();
        evt.source.process = scene.ProcessName;
        evt.source.icon = scene.ProcessIcon;
        evt.hasSource = !evt.source.process.empty() || !evt.source.icon.empty();
        if (evt.hasSource) {
            cachedProcess_ = evt.source.process;
            cachedIcon_ = evt.source.icon;
            cachedWindowTitle_.clear();
            cachedSceneTsMs_ = nowMs;
        }
    }

    void EnrichContext(BehaviorEvent& evt) const {
        const SelectionResult selection = contextProvider_.GetSelectionText(options_.text.mode);
        if (selection.text.empty()) {
            return;
        }
        evt.context.selectionText = selection.text;
        evt.context.selectionLength = static_cast<std::int32_t>(selection.text.size());
        evt.context.textSource = selection.source;
        evt.hasContext = true;
    }

    void EnqueueRawEvent(const RawEvent& raw) {
        std::lock_guard<std::mutex> lock(queueMutex_);
        if (rawQueue_.size() >= kMaxQueueSize) {
            rawQueue_.pop_front();
            ++droppedRawEvents_;
        }
        rawQueue_.push_back(raw);
        queueCv_.notify_one();
    }

    void ProcessLoop() {
        while (pipelineRunning_) {
            RawEvent raw;
            {
                std::unique_lock<std::mutex> lock(queueMutex_);
                queueCv_.wait(lock, [this] { return !pipelineRunning_ || !rawQueue_.empty(); });
                if (!pipelineRunning_ && rawQueue_.empty()) {
                    break;
                }
                if (rawQueue_.empty()) {
                    continue;
                }
                raw = rawQueue_.front();
                rawQueue_.pop_front();
            }

            std::vector<BehaviorEvent> events = aggregator_.Aggregate(raw);
            for (BehaviorEvent& evt : events) {
                if (NeedsSource()) {
                    EnrichSource(evt);
                }

                const PolicyResult policy = policyEngine_.Apply(evt.source.process, options_.privacy);
                if (!policy.allowed) {
                    continue;
                }

                const std::int64_t nowMs = NowMs();
                if (options_.enable.text && ShouldCaptureTextFor(evt) && ShouldCaptureTextNow(nowMs)) {
                    lastTextCaptureTsMs_ = nowMs;
                    EnrichContext(evt);
                }

                evt.meta.policyApplied = policy.policyApplied;
                evt.meta.throttled = false;
                evt.hasMeta = true;

                policyEngine_.ApplyEventPolicy(evt, options_.privacy);
                if (!emitter_.Emit(evt)) {
                    pipelineRunning_ = false;
                    break;
                }
            }
        }
    }

    void StopInternal() {
        if (!running_) {
            return;
        }

        hookService_.Stop();
        running_ = false;

        pipelineRunning_ = false;
        queueCv_.notify_all();
        if (pipelineThread_.joinable()) {
            if (pipelineThread_.get_id() == std::this_thread::get_id()) {
                pipelineThread_.detach();
            } else {
                pipelineThread_.join();
            }
        }

        std::lock_guard<std::mutex> lock(queueMutex_);
        rawQueue_.clear();
    }

    Napi::Value Start(const Napi::CallbackInfo& info) {
        if (running_) {
            return info.Env().Undefined();
        }
        if (!hasCallback_) {
            throw Napi::Error::New(info.Env(), "Callback must be registered before starting.");
        }

        running_ = true;
        pipelineRunning_ = true;
        droppedRawEvents_ = 0;
        pipelineThread_ = std::thread(&BehaviorObserver::ProcessLoop, this);

        hookService_.Start([this](const RawEvent& raw) {
            if (!ShouldHandle(raw)) {
                return;
            }
            EnqueueRawEvent(raw);
        });

        return info.Env().Undefined();
    }

    Napi::Value Stop(const Napi::CallbackInfo& info) {
        StopInternal();
        return info.Env().Undefined();
    }

    Napi::Value Close(const Napi::CallbackInfo& info) {
        StopInternal();
        emitter_.Close();
        hasCallback_ = false;
        return info.Env().Undefined();
    }

private:
    static constexpr std::size_t kMaxQueueSize = 2048;

    ObserverOptions options_;
    ContextProvider contextProvider_;
    HookService hookService_;
    EventAggregator aggregator_;
    PolicyEngine policyEngine_;
    Emitter emitter_;

    std::atomic<bool> running_;
    std::atomic<bool> hasCallback_;
    std::atomic<bool> pipelineRunning_;

    std::thread pipelineThread_;
    mutable std::mutex queueMutex_;
    std::condition_variable queueCv_;
    std::deque<RawEvent> rawQueue_;

    mutable std::string cachedProcess_;
    mutable std::string cachedIcon_;
    mutable std::string cachedWindowTitle_;
    mutable std::int64_t cachedSceneTsMs_ = 0;
    mutable std::int64_t lastTextCaptureTsMs_ = 0;
    std::atomic<std::uint64_t> droppedRawEvents_{0};
    std::unordered_set<std::string> shortcutAllowlistNormalized_;
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    return BehaviorObserver::Init(env, exports);
}

NODE_API_MODULE(NODE_GYP_MODULE_NAME, Init)
