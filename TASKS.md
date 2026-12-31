# 任务索引

M0 将 entry 切换为仅 tablet，建立契约、审查调用方、将 entry 设备类型切换为 tablet 并测量基线。下列功能行用于排期，实施须另获对应阶段委托。M1 依赖 M0 退出，M2 先验证时钟、视口，再接 Tap 和单曲结算。M3 扩谱，M4 可在 M2 后准备曲库，集成依赖 M3。M5 依赖 M3 和 M4。

| 任务 ID | Feature | 对应需求 | 任务文件 | 依赖 | 测试 | 状态 |
|---|---|---|---|---|---|---|
| SYS-LITE | PFH | 框架同步与任务验证 | 本表 | 无 | T-LITE | PASS（[Lite 自测](.sdd/framework-lite/runs/)） |
| SYS-INIT | PFH | SYS-HRK | 本表 | 无 | T-HRK | DOING |
| SYS-RHYTHM | PFH | SYS-M0 | 本表 | 无 | T0 | DOING |
| PROD-RHYTHM-RULES-TASK-001 | PROD-RHYTHM-RULES | PROD-RHYTHM-RULES-REQ-001 | [任务](specs/product/rhythm-rules/tasks.md) | SYS-RHYTHM | T4 | 随任务 |
| PROD-RHYTHM-RULES-TASK-002 | PROD-RHYTHM-RULES | PROD-RHYTHM-RULES-REQ-002 | [任务](specs/product/rhythm-rules/tasks.md) | SYS-RHYTHM | T3 | 随任务 |
| PROD-RHYTHM-RULES-TASK-003 | PROD-RHYTHM-RULES | PROD-RHYTHM-RULES-REQ-003 | [任务](specs/product/rhythm-rules/tasks.md) | SYS-RHYTHM | T3 | 随任务 |
| PROD-RHYTHM-RULES-TASK-004 | PROD-RHYTHM-RULES | PROD-RHYTHM-RULES-REQ-004 | [任务](specs/product/rhythm-rules/tasks.md) | SYS-RHYTHM | T5 | 随任务 |
| PROD-HARMONY-RUNTIME-TASK-001 | PROD-HARMONY-RUNTIME | PROD-HARMONY-RUNTIME-REQ-001 | [任务](specs/product/harmony-runtime/tasks.md) | SYS-RHYTHM | T1 | 随任务 |
| PROD-HARMONY-RUNTIME-TASK-002 | PROD-HARMONY-RUNTIME | PROD-HARMONY-RUNTIME-REQ-002 | [任务](specs/product/harmony-runtime/tasks.md) | SYS-RHYTHM | T2 | 随任务 |
| PROD-HARMONY-RUNTIME-TASK-003 | PROD-HARMONY-RUNTIME | PROD-HARMONY-RUNTIME-REQ-003 | [任务](specs/product/harmony-runtime/tasks.md) | SYS-RHYTHM | T6 | 随任务 |
| PROD-HARMONY-RUNTIME-TASK-004 | PROD-HARMONY-RUNTIME | PROD-HARMONY-RUNTIME-REQ-004 | [任务](specs/product/harmony-runtime/tasks.md) | SYS-RHYTHM | T8 | 随任务 |
| PROD-LIBRARY-RESULTS-TASK-001 | PROD-LIBRARY-RESULTS | PROD-LIBRARY-RESULTS-REQ-001 | [任务](specs/product/library-results/tasks.md) | SYS-RHYTHM | T5 | 随任务 |
| PROD-LIBRARY-RESULTS-TASK-002 | PROD-LIBRARY-RESULTS | PROD-LIBRARY-RESULTS-REQ-002 | [任务](specs/product/library-results/tasks.md) | SYS-RHYTHM | T7 | 随任务 |
| PROD-LIBRARY-RESULTS-TASK-003 | PROD-LIBRARY-RESULTS | PROD-LIBRARY-RESULTS-REQ-003 | [任务](specs/product/library-results/tasks.md) | SYS-RHYTHM | T7 | 随任务 |

## 系统委托

| ID | 范围 | 执行授权出处 |
|---|---|---|
| SYS-LITE | 同步 lite 并清理旧治理，保留产品规格与证据 | PFH 会话用户明确授权本次移除旧治理的复核例外并提交，不涉及产品签署 |
| SYS-INIT | 初始化 HarmonyOS 宿主、治理与 HRK 接入 | 用户要求初始化工程、接入 HRK、保持子模块独立升级，并将实现统一放到 src/ 下 |
| SYS-RHYTHM | M0 平板范围修订、entry 设备声明、设计审查、计划、门禁和 T0 基线 | 2026-12-31 用户在 PFH 会话要求按路线图开始实施 M0，完善系统规格和功能规格，提交并推送 dev，随后要求当前版本排除手机，仅用 DAL-W20 验证并继续 M0 |

SYS-RHYTHM 已完成 DAL-W20 的 T0 开发自测，等待独立复核签署，见[验证记录](VALIDATION.md)。Lite 运行通过不替代独立复核。
