# C++ 类拆分与文件结构

```
src/
  addon.cpp
  core/
    HookService.h/.cpp
    EventAggregator.h/.cpp
    PolicyEngine.h/.cpp
    Emitter.h/.cpp
  context/
    ContextProvider.h/.cpp
    UIAProvider.h/.cpp
    ClipboardProvider.h/.cpp
  model/
    Event.h
    Context.h
    Config.h
```

说明：
- HookService 负责钩子、消息循环与窗口焦点采样。
- EventAggregator 将低级事件转换为 BehaviorEvent，并执行去抖/限流/去重。
- ContextProvider 统一 UIA 与剪贴板选区读取。
- PolicyEngine 负责 allow/block 过滤与文本字段裁剪。
- Emitter 负责跨线程事件上报（ThreadSafeFunction 封装）。
