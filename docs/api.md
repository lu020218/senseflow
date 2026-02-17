# API 设计与事件模型
更新时间：2026-02-16

## 类型定义（TS）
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
  source?: EventSource;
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
  events?: {
    mouseClick?: boolean;
    mouseDoubleClick?: boolean;
    mouseDrag?: boolean;
    mouseWheel?: boolean;
    keyboardShortcut?: boolean;
    windowFocus?: boolean;
  };
  text?: {
    mode?: "uia-first" | "clipboard-only" | "uia-only";
    minIntervalMs?: number;
    captureOn?: {
      click?: boolean;
      doubleClick?: boolean;
      drag?: boolean;
      keyboardShortcut?: boolean;
    };
    shortcutAllowlist?: string[];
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

## 已实现事件语义
- `mouse.click`：左键单击。
- `mouse.doubleClick`：左键双击。
- `mouse.drag`：左键拖拽。
- `mouse.wheel`：滚轮事件，`input.delta` 为滚动量。
- `keyboard.shortcut`：键盘快捷键事件（当前 `keyCombo` 为占位值）。
- `keyboard.burst`：`keyBurstMs` 窗口内按键聚合事件。
- `window.focus`：前台窗口焦点变化事件。

## 默认低噪声策略
- 默认开启：`mouse.click`、`keyboard.shortcut`、`window.focus`
- 默认关闭：`mouse.doubleClick`、`mouse.drag`、`mouse.wheel`
- 可通过 `ObserverOptions.events` 精细配置开关。
- `text.shortcutAllowlist` 为空时，键盘快捷键不会触发文本采集。

## TODO
- `mouse.hover` 与 `text.selection` 事件类型已预留，事件级输出尚未补齐。
- `keyboard.shortcut` 的 `keyCombo` 规范化仍需完善。
