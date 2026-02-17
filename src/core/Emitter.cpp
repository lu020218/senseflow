// Thread-safe N-API event emitter wrapper.
#include "Emitter.h"

Emitter::Emitter() : ready_(false) {
    tsFn_ = nullptr;
}

Emitter::~Emitter() {
    Close();
}

void Emitter::Register(const Napi::Env& env, const Napi::Function& callback, const std::string& resourceName) {
    Close();
    tsFn_ = Napi::ThreadSafeFunction::New(env, callback, resourceName, 0, 1);
    ready_ = true;
}

void Emitter::Close() {
    if (ready_ && tsFn_) {
        tsFn_.Abort();
        tsFn_.Release();
        tsFn_ = nullptr;
    }
    ready_ = false;
}

bool Emitter::IsReady() const {
    return ready_ && tsFn_;
}

bool Emitter::Emit(const BehaviorEvent& event) const {
    if (!IsReady()) {
        return false;
    }

    const BehaviorEvent eventCopy = event;
    const auto status = tsFn_.NonBlockingCall([eventCopy](Napi::Env env, Napi::Function jsCallback) {
        jsCallback.Call({ToJsEvent(env, eventCopy)});
    });
    if (status == napi_queue_full) {
        // Backpressure: drop event instead of blocking the hook thread.
        return true;
    }
    return status == napi_ok;
}

Napi::Object Emitter::ToJsEvent(const Napi::Env& env, const BehaviorEvent& event) {
    Napi::Object obj = Napi::Object::New(env);
    obj.Set("type", Napi::String::New(env, event.type));
    obj.Set("ts", Napi::Number::New(env, static_cast<double>(event.tsMs)));

    if (event.hasSource) {
        Napi::Object source = Napi::Object::New(env);
        source.Set("process", Napi::String::New(env, event.source.process));
        source.Set("windowTitle", Napi::String::New(env, event.source.windowTitle));
        source.Set("icon", Napi::String::New(env, event.source.icon));
        obj.Set("source", source);
    }

    if (event.hasInput) {
        Napi::Object input = Napi::Object::New(env);
        if (!event.input.button.empty()) {
            input.Set("button", Napi::String::New(env, event.input.button));
        }
        Napi::Object position = Napi::Object::New(env);
        position.Set("x", Napi::Number::New(env, event.input.position[0]));
        position.Set("y", Napi::Number::New(env, event.input.position[1]));
        input.Set("position", position);
        if (event.input.delta != 0) {
            input.Set("delta", Napi::Number::New(env, event.input.delta));
        }
        if (!event.input.keyCombo.empty()) {
            input.Set("keyCombo", Napi::String::New(env, event.input.keyCombo));
        }
        obj.Set("input", input);
    }

    if (event.hasContext) {
        Napi::Object context = Napi::Object::New(env);
        if (!event.context.selectionText.empty()) {
            context.Set("selectionText", Napi::String::New(env, event.context.selectionText));
        }
        context.Set("selectionLength", Napi::Number::New(env, event.context.selectionLength));
        if (!event.context.textSource.empty()) {
            context.Set("textSource", Napi::String::New(env, event.context.textSource));
        }
        obj.Set("context", context);
    }

    if (event.hasMeta) {
        Napi::Object meta = Napi::Object::New(env);
        if (event.meta.confidence > 0.0) {
            meta.Set("confidence", Napi::Number::New(env, event.meta.confidence));
        }
        if (!event.meta.policyApplied.empty()) {
            meta.Set("policyApplied", Napi::String::New(env, event.meta.policyApplied));
        }
        meta.Set("throttled", Napi::Boolean::New(env, event.meta.throttled));
        obj.Set("meta", meta);
    }

    return obj;
}
