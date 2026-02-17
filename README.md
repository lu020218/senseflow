# senseflow

[English](./README.md) | [中文](./README.zh-CN.md)

Windows Node.js native addon for sensing user behavior (mouse/keyboard/window/text).

## Current Status
- The package now exposes **only** the new observer API.
- Legacy APIs (`EasyWords`, `EasyWordsDataProvider`) were removed.
- Default behavior is now **low-noise mode**.

## Requirements
- OS: Windows (x64)
- Node.js: 18+ (recommended 20+)
- Build toolchain for native addons:
  - Python 3
  - Visual Studio 2022 C++ Build Tools
  - `node-gyp`

## Install and Build
```bash
npm install
node-gyp rebuild
```

## Quick Start
```js
const { createObserver } = require('./index');

const observer = createObserver({
  enable: { mouse: true, keyboard: true, window: true, text: false },
  events: { mouseClick: true, keyboardShortcut: true, windowFocus: true },
  text: { mode: 'uia-first' },
  privacy: { allowApps: [], blockApps: [], recordText: false },
  sampling: { mouseHz: 30, keyBurstMs: 300 },
  debounce: { dragMs: 50, doubleClickMs: 300 }
});

observer.on('event', (event) => {
  console.log(event);
});

observer.start();

setTimeout(() => {
  observer.stop();
  observer.close?.();
}, 60_000);
```

## Public API
### `createObserver(options?)`
Creates an observer instance.

### `BehaviorObserver`
Native class export. For most integrations, prefer `createObserver`.

### `Observer` methods
- `on('event', handler)` subscribe behavior events
- `start()` start hooks and event stream
- `stop()` stop event stream
- `configure(options)` update runtime options
- `close()` release native callback resources

## Event Model
Common event object fields:
- `type`: event type (`mouse.click`, `mouse.doubleClick`, `mouse.drag`, `mouse.wheel`, `keyboard.shortcut`, `keyboard.burst`, `window.focus`)
- `ts`: millisecond timestamp
- `source`: process/window origin info
- `input`: input details (`button`, `position`, `delta`, `keyCombo`)
- `context`: optional text context (`selectionText`, `selectionLength`, `textSource`)
- `meta`: policy/throttle metadata

## Options
- `enable`: enable/disable mouse, keyboard, window, text channels
- `events`: fine-grained event switches
  - default: `mouseClick=true`, `keyboardShortcut=true`, `windowFocus=true`
  - default off (noisy): `mouseDrag`, `mouseWheel`, `mouseDoubleClick`
- `text.mode`: `uia-first` | `clipboard-only` | `uia-only`
- `text.minIntervalMs`: minimum interval for text capture (default `250`)
- `text.captureOn`: text capture triggers
  - default: `doubleClick=true`, `drag=true`, `keyboardShortcut=true`, `click=false`
- `text.shortcutAllowlist`: only capture text for listed keyboard shortcuts
  - example: `['Ctrl+Shift+S', 'Ctrl+Alt+C']`
  - applies when `text.captureOn.keyboardShortcut = true`
  - if empty/not set, keyboard shortcuts will NOT trigger text capture
- `privacy.allowApps`: allow-list by process name (for example `chrome.exe`)
- `privacy.blockApps`: block-list by process name
- `privacy.recordText`: include `selectionText` in output
- `sampling.mouseHz`: mouse event sampling rate
- `sampling.keyBurstMs`: keyboard burst window
- `debounce.dragMs`: drag debounce window
- `debounce.doubleClickMs`: double-click debounce window

## Examples
- `examples/basic.js`
- `examples/policy-text.js`

## Test
```bash
npm test
```

## Migration (Breaking)
If you still use old APIs, migrate to observer API before upgrading:
1. Replace legacy provider creation with `createObserver(options)`.
2. Replace old callback registration with `observer.on('event', handler)`.
3. Replace lifecycle calls with `start()/stop()/close()`.

See `docs/migration.md` for full migration notes.

## Troubleshooting
- Build fails with locked `addon.node` on Windows:
  - Close running Node processes, then run:
  - `node-gyp clean && node-gyp configure && node-gyp build`
- No text returned:
  - Ensure `enable.text = true`
  - Check `privacy.recordText`
  - Try `text.mode = 'clipboard-only'` for fallback scenarios

## Docs
- `docs/overview.md`
- `docs/sdk.md`
- `docs/api.md`
- `docs/migration.md`

