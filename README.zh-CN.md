# senseflow

[English](./README.md) | 中文

Windows 平台 Node.js 原生插件，用于感知用户行为（鼠标/键盘/窗口/文本）。

## 当前状态
- 当前版本仅提供新观察者 API。
- 旧 API（`EasyWords`、`EasyWordsDataProvider`）已移除。
- 默认行为已切换为**低噪声模式**。

## 环境要求
- 操作系统：Windows（x64）
- Node.js：18+（推荐 20+）
- 原生构建工具链：
  - Python 3
  - Visual Studio 2022 C++ Build Tools
  - `node-gyp`

## 安装与构建
```bash
npm install
node-gyp rebuild
```

## 快速开始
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

## 对外 API
### `createObserver(options?)`
创建观察者实例。

### `BehaviorObserver`
原生类导出。一般建议使用 `createObserver`。

### `Observer` 方法
- `on('event', handler)` 订阅行为事件
- `start()` 启动钩子与事件流
- `stop()` 停止事件流
- `configure(options)` 运行时更新配置
- `close()` 释放原生回调资源

## 事件模型
常见事件字段：
- `type`：事件类型（`mouse.click`、`mouse.doubleClick`、`mouse.drag`、`mouse.wheel`、`keyboard.shortcut`、`keyboard.burst`、`window.focus`）
- `ts`：毫秒时间戳
- `source`：进程/窗口来源信息
- `input`：输入细节（`button`、`position`、`delta`、`keyCombo`）
- `context`：可选文本上下文（`selectionText`、`selectionLength`、`textSource`）
- `meta`：策略/节流元信息

## 配置项
- `enable`：开启/关闭 mouse、keyboard、window、text 通道
- `events`：按事件粒度开关
  - 默认开启：`mouseClick`、`keyboardShortcut`、`windowFocus`
  - 默认关闭（高噪声）：`mouseDrag`、`mouseWheel`、`mouseDoubleClick`
- `text.mode`：`uia-first` | `clipboard-only` | `uia-only`
- `text.minIntervalMs`：文本采集最小间隔（默认 `250`）
- `text.captureOn`：文本采集触发事件
  - 默认：`doubleClick=true`、`drag=true`、`keyboardShortcut=true`、`click=false`
- `text.shortcutAllowlist`：仅在指定快捷键时触发键盘文本采集
  - 示例：`['Ctrl+Shift+S', 'Ctrl+Alt+C']`
  - 仅在 `text.captureOn.keyboardShortcut = true` 时生效
  - 若为空/未配置，则键盘快捷键不会触发文本采集
- `privacy.allowApps`：按进程名白名单过滤（如 `chrome.exe`）
- `privacy.blockApps`：按进程名黑名单过滤
- `privacy.recordText`：是否返回 `selectionText`
- `sampling.mouseHz`：鼠标事件采样率
- `sampling.keyBurstMs`：键盘 burst 聚合时间窗
- `debounce.dragMs`：拖拽去抖窗口
- `debounce.doubleClickMs`：双击去抖窗口

## 示例
- `examples/basic.js`
- `examples/policy-text.js`

## 测试
```bash
npm test
```

## 迁移（破坏性变更）
如果你仍在使用旧 API，请升级前完成迁移：
1. 将旧实例创建替换为 `createObserver(options)`。
2. 将旧回调注册替换为 `observer.on('event', handler)`。
3. 将生命周期调用替换为 `start()/stop()/close()`。

完整迁移说明见 `docs/migration.md`。

## 常见问题
- Windows 下构建失败，提示 `addon.node` 被占用：
  - 关闭所有 Node 进程后执行：
  - `node-gyp clean && node-gyp configure && node-gyp build`
- 未返回文本：
  - 确认 `enable.text = true`
  - 检查 `privacy.recordText`
  - 可尝试 `text.mode = 'clipboard-only'` 验证回退链路

## 文档索引
- `docs/overview.md`
- `docs/sdk.md`
- `docs/api.md`
- `docs/migration.md`

