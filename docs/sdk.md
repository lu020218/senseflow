# JS SDK Guide

本节为 Node.js 使用者提供简单的 SDK 入口与示例。

## 安装与构建
```bash
npm install
node-gyp rebuild
```

## 基本用法
```js
const { createObserver } = require('./index');

const observer = createObserver({
  enable: { mouse: true, keyboard: true, window: true, text: true },
  text: { mode: 'uia-first' },
  privacy: { allowApps: [], blockApps: [], recordText: false }
});

observer.on('event', (evt) => {
  console.log('[event]', evt);
});

observer.start();
console.log('Observer started. Press Ctrl+C to stop.');

setTimeout(() => observer.stop(), 60 * 1000);

process.on('SIGINT', () => {
  observer.stop();
  console.log('Observer stopped (SIGINT).');
  process.exit(0);
});
```

## 示例：策略 + 文本
```bash
node examples/policy-text.js
```

## 事件结构
- type: 行为类型，如 mouse.click、keyboard.shortcut
- ts: 毫秒时间戳
- source: 进程/窗口来源
- context: 选区上下文（可选）
- meta: 策略与节流信息

## 配置项
- enable: mouse / keyboard / window / text 开关
- text.mode: uia-first | clipboard-only | uia-only
- privacy.allowApps / blockApps / recordText
- sampling.mouseHz / sampling.keyBurstMs
- debounce.dragMs / debounce.doubleClickMs

## 注意事项
- text 开启会触发 UIA 或剪贴板读取。
- recordText 为 false 时不会返回 selectionText，只返回长度与来源。
- allowApps / blockApps 以进程名匹配，例如 chrome.exe。
