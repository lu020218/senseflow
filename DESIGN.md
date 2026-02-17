# Node 用户行为感知插件设计

## 目标
- 提供可感知用户行为的 Windows Node.js 原生插件。
- 采用事件驱动 API，支持监听范围与隐私策略配置。
- 架构可扩展，便于增加新的传感器与策略。

## 能力范围（第一阶段）
- 鼠标：点击、双击、拖拽、滚轮、悬停。
- 键盘：快捷键与输入节奏统计（默认不采集具体字符）。
- 窗口/进程：前台进程名、窗口标题、图标路径。
- 文本上下文（可选）：选区文本（UIA 优先，剪贴板回退）。

## 架构概览
### Native Core (C++/N-API)
- HookService
  - 管理全局钩子与消息循环。
  - 将原始信号发送给聚合器。
- ContextProvider
  - 负责窗口/进程信息采集。
  - 负责选区文本获取（UIA -> 剪贴板）。
- EventAggregator
  - 将低级信号提升为行为事件。
  - 去重、限流、去抖动。
- PolicyEngine
  - 执行隐私策略（白/黑名单、文本采集开关）。
- Emitter
  - 使用 ThreadSafeFunction 将事件发往 Node。

### JS SDK
- createObserver(options)
- observer.on('event', handler)
- observer.stop() / observer.configure(options)

## 事件模型（建议）
- type: string（如 "mouse.click", "mouse.drag", "keyboard.shortcut", "window.focus", "text.selection"）
- ts: number（毫秒时间戳）
- source:
  - process: string
  - windowTitle: string
  - icon: string
- input:
  - button: string
  - position: { x: number, y: number }
  - delta: number
  - keyCombo: string
- context:
  - selectionText?: string
  - selectionLength?: number
  - textSource?: "uia" | "clipboard"
- meta:
  - confidence?: number
  - policyApplied?: string
  - throttled?: boolean

## 配置项
- enable: { mouse: boolean, keyboard: boolean, window: boolean, text: boolean }
- text: { mode: "uia-first" | "clipboard-only" | "uia-only" }
- privacy: { allowApps: string[], blockApps: string[], recordText: boolean }
- sampling: { mouseHz: number, keyBurstMs: number }
- debounce: { dragMs: number, doubleClickMs: number }

## 行为定义
- mouse.drag: 左键按下 + 移动超过阈值 + 抬起。
- keyboard.shortcut: 修饰键 + 非修饰键。
- text.selection: 选区变化且长度 > 0。

## 隐私与安全
- 进程白/黑名单在事件发射前强制执行。
- 文本采集默认关闭，需显式开启。
- 策略可将事件降级为仅元信息。

## 里程碑
1) 定义事件模型与 JS API（兼容当前功能）。
2) 将钩子逻辑重构为 HookService 与 EventAggregator。
3) 实现 UIA 优先的 ContextProvider。
4) 加入 PolicyEngine 与动态配置更新。
5) 提供示例与文档。

## 详细 API 设计（TS 类型与事件定义）
```ts
export type BehaviorEventType =
  | "mouse.click"
  | "mouse.doubleClick"
  | "mouse.drag"
  | "mouse.wheel"
  | "mouse.hover"
  | "keyboard.shortcut"
  | "keyboard.burst"
  | "window.focus"
  | "text.selection";

export interface EventSource {
  process: string;
  windowTitle: string;
  icon: string;
}

export interface EventInput {
  button?: "left" | "right" | "middle";
  position?: { x: number; y: number };
  delta?: number;
  keyCombo?: string;
}

export interface EventContext {
  selectionText?: string;
  selectionLength?: number;
  textSource?: "uia" | "clipboard";
}

export interface EventMeta {
  confidence?: number;
  policyApplied?: string;
  throttled?: boolean;
}

export interface BehaviorEvent {
  type: BehaviorEventType;
  ts: number;
  source: EventSource;
  input?: EventInput;
  context?: EventContext;
  meta?: EventMeta;
}

export interface ObserverOptions {
  enable?: {
    mouse?: boolean;
    keyboard?: boolean;
    window?: boolean;
    text?: boolean;
  };
  text?: {
    mode?: "uia-first" | "clipboard-only" | "uia-only";
  };
  privacy?: {
    allowApps?: string[];
    blockApps?: string[];
    recordText?: boolean;
  };
  sampling?: {
    mouseHz?: number;
    keyBurstMs?: number;
  };
  debounce?: {
    dragMs?: number;
    doubleClickMs?: number;
  };
}

export interface Observer {
  on(event: "event", handler: (e: BehaviorEvent) => void): void;
  start(): void;
  stop(): void;
  configure(options: ObserverOptions): void;
}
```

事件语义补充：
- mouse.drag：左键按下 + 移动超过阈值 + 抬起。
- keyboard.shortcut：包含修饰键的组合键，keyCombo 规范化排序。
- keyboard.burst：keyBurstMs 内连续按键聚合为一个事件，仅上报长度或速率。
- text.selection：选区变化且长度 > 0，textSource 表明来源。

## C++ 类拆分与文件结构
```
src/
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
    Config.h
  platform/
    WinHooks.h/.cpp
    WinWindow.h/.cpp
  addon/
    addon.cpp
```

## 逐步改造计划与迁移步骤
1) API 兼容层：保留当前 EasyWords，新增 BehaviorObserver，JS 层双轨。
2) 拆 HookService：将线程与钩子逻辑迁移，输出统一低级事件。
3) 引入 EventAggregator：将低级事件转换为 BehaviorEvent，加入去抖/限流。
4) ContextProvider：统一 UIA 与剪贴板流程，提供选区文本接口。
5) PolicyEngine：实现 allow/block/text 策略与运行时更新。
6) JS SDK：提供 createObserver、类型声明、示例与文档。
7) 替换旧入口：逐步迁移到新 API，并保留弃用周期。
