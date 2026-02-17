# 开发任务清单（含完成状态）
更新时间：2026-02-16

## Phase 1: 设计与脚手架 `已完成`
- [x] 定义 BehaviorEvent 与 ObserverOptions 结构体（C++/TS 对齐）。
- [x] 新增 BehaviorObserver N-API 封装与 JS 层入口。
- [x] 移除 EasyWords 兼容入口，切换为单入口架构。

## Phase 2: HookService 与 Aggregator `已完成`
- [x] 抽出 HookService，统一钩子安装与消息循环。
- [x] 设计 RawEvent 结构体，定义原始输入信号。
- [x] EventAggregator 完成去抖、限流、去重。

## Phase 3: ContextProvider `已完成`
- [x] UIAProvider：选区读取与重试策略。
- [x] ClipboardProvider：回退与重试策略。
- [x] ContextProvider：合并策略与配置项（含 mode 兜底、输入清洗、重试与标准化状态输出）。

## Phase 4: PolicyEngine `已完成`
- [x] allow/block 列表与 recordText 策略。
- [x] 策略执行前置于事件发射。

## Phase 5: JS SDK 与示例 `已完成`
- [x] createObserver + Typescript 类型声明。
- [x] 示例代码与 README 更新。

## Phase 6: 迁移与弃用 `已完成`
- [x] 移除旧 API 入口与兼容层。
- [x] 发布迁移指南与版本变更说明。

## 仍需推进
- 行为事件回归用例扩展（停止/重启、策略过滤、字段完整性）。
