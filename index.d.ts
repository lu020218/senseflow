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
  close?(): void;
  configure(options: ObserverOptions): void;
}

export function createObserver(options?: ObserverOptions): Observer;
export class BehaviorObserver {
  start(): void;
  stop(): void;
  close(): void;
  onEvent(cb: (e: BehaviorEvent) => void): void;
  configure(options: ObserverOptions): void;
}
