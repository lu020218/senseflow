# 改造计划与迁移步骤
更新时间：2026-02-16

## 当前落地状态
1) API 层 `已完成`
- 仅保留 `BehaviorObserver` / `createObserver`。
- 已移除 `EasyWords` 与 `EasyWordsDataProvider` 旧入口。

2) HookService `已完成`
- 线程与钩子逻辑迁移至 HookService。
- 原始事件结构统一，包含窗口焦点与滚轮输入。

3) EventAggregator `已完成`
- 低级事件提升为 `BehaviorEvent`。
- 已接入去抖、限流、去重与 keyboard burst 聚合。

4) ContextProvider `已完成`
- 统一 UIA 与剪贴板流程。
- 支持 mode 兜底、输入清洗、多次重试与标准化状态输出。

5) PolicyEngine `已完成`
- 实现 allow/block/text 策略。
- 支持运行时配置更新生效。

6) JS SDK `已完成`
- 提供 `createObserver`、类型声明、示例与文档。

## 迁移步骤（从旧 API 到新 API）
1) 将 `new EasyWordsDataProvider()` 替换为 `createObserver(options)`。
2) 将旧回调替换为 `observer.on('event', handler)`。
3) 使用 `observer.start()/stop()/configure()` 控制生命周期与配置。
4) 如需文本内容，显式开启 `privacy.recordText`。

## 兼容说明
- 当前版本不再兼容旧 API。
- 若业务仍依赖旧入口，需要在业务侧完成调用改造后再升级。
