# 下一步任务清单（按优先级）
更新时间：2026-02-16

1. 完成事件数据模型对齐（P0）`[已完成]`
- 验收：事件输出补齐 `type/ts/source/input/context/meta`，并新增 `mouse.wheel`、`window.focus`。

2. 实现 Aggregator 的去抖/限流/去重（P0）`[已完成]`
- 验收：`dragMs`、`doubleClickMs`、`mouseHz`、`keyBurstMs` 已接入 `EventAggregator` 并在运行时生效。

3. 抽离并完善 Emitter，降低 `addon.cpp` 复杂度（P1）`[已完成]`
- 验收：`Emitter` 已独立，`addon.cpp` 使用 `HookService -> EventAggregator -> PolicyEngine -> Emitter` 流程。

4. 强化 PolicyEngine（P1）`[已完成]`
- 验收：`allow/block` 与 `recordText` 裁剪都经 `PolicyEngine`；`configure()` 运行时即时生效。

5. 补全 ContextProvider 稳定性策略（P1）`[已完成]`
- 验收：已补齐模式兜底、输入清洗、重试与标准化状态输出。

6. 移除旧 API 与兼容层（P0）`[已完成]`
- 验收：`EasyWords` 与 `EasyWordsDataProvider` 已从导出和类型定义中移除，仅保留新 API。

7. 建立最小验证集（P0）`[已完成]`
- 验收：`test/smoke.js` 覆盖新 API 的导出、配置与生命周期。

8. 文档与实现一致性清理（P2）`[已完成]`
- 验收：文档已更新为单入口架构与破坏性变更说明。
