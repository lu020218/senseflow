// Thread-safe N-API event emitter wrapper.
#ifndef EMITTER_H
#define EMITTER_H

#include <atomic>
#include <string>

#include <napi.h>

#include "../model/Event.h"

class Emitter {
public:
    Emitter();
    ~Emitter();

    void Register(const Napi::Env& env, const Napi::Function& callback, const std::string& resourceName);
    void Close();
    bool IsReady() const;
    bool Emit(const BehaviorEvent& event) const;

private:
    static Napi::Object ToJsEvent(const Napi::Env& env, const BehaviorEvent& event);

    mutable Napi::ThreadSafeFunction tsFn_;
    std::atomic<bool> ready_;
};

#endif // EMITTER_H
