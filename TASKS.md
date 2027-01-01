# 任务索引

M0 将 entry 切换为仅 tablet，建立契约、审查调用方并测量基线。下列功能行用于排期，实施须另获对应阶段委托。M1 依赖 M0 退出，M2 先验证时钟、视口，再接 Tap 和单曲结算。M3 扩谱，M4 可在 M2 后准备曲库，集成依赖 M3。M5 依赖 M3 和 M4。

| 任务 ID | Feature | 对应需求 | 任务文件 | 依赖 | 测试 | 状态 |
|---|---|---|---|---|---|---|
| SYS-LITE | PFH | 框架同步与任务验证 | 本表 | 无 | T-LITE | PASS（[Lite 自测](.sdd/framework-lite/runs/)） |
| SYS-INIT | PFH | SYS-HRK | 本表 | 无 | T-HRK | PASS（[T0 复核](.sdd/m0-baseline/review.json)） |
| SYS-RHYTHM | PFH | SYS-M0 | 本表 | 无 | T0 | PASS（[m0-baseline](.sdd/m0-baseline/runs/)） |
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

2026-12-31 用户委托独立子 Agent 复核 SYS-HRK 与 SYS-M0。两项均通过，M0 已归档，见[验证记录](VALIDATION.md)。已按用户委托启动 [M1](.sdd/m1-tablet/task.json)，范围为运行时 001、002 与 003 的暂停部分。真机记录见[运行时验证](specs/product/harmony-runtime/validation.md)。

M1 真人复测发现运行时 TASK-003 的 FAST 真实换路漏停，P0，详见[复现与恢复条件](specs/product/harmony-runtime/validation.md)。修复后需保留原失败证据并另采新包记录。

2026-12-31 已修复 TASK-003 的 FAST 真实换路漏停，双通路均完成设备回归，见[修复版证据](.sdd/m1-tablet/route-fix/manual.json)。完整 T6 与独立复核仍按原计划跟踪。

2026-12-31 [M1 独立复核](.sdd/m1-tablet/review.json)通过，阶段已归档。运行时 001 的计分结算留在 M2，003 的完整生命周期留在 M4，轮间断开实测纳入 T6。

[M2 独立复核](.sdd/m2-tap/review.json)通过，30 秒单谱已归档。M4 保留视觉和输入偏移调整。见[任务卡](.sdd/m2-tap/task.json)和[试玩步骤](docs/M2-tap.md)。
M3 [m3-song](.sdd/m3-song/task.json) 已通过[独立复核](.sdd/m3-song/review.json)并归档。覆盖演奏规则 AC-001–004 与曲库 AC-001 的难度子集。[两档试玩](.sdd/m3-song/hand.json)通过，谱面打磨和点击反馈暂缓。

M4 [m4-library](.sdd/m4-library/task.json) 已启动，覆盖曲库 001–003 与运行时 001、003。见[复测步骤](docs/M4-library.md)，待完整 T5–T7 真机证据和独立复核。

## 2027-01-01 HRK 运行时重构

[hrk-runtime](.sdd/hrk-runtime/task.json) 已实施并完成主机、真机回归。保留 PROD-HARMONY-RUNTIME-AC-004 外测待办，用户决定暂缓。DAL-W20 四指移动冲突按[已知问题](specs/product/harmony-runtime/validation.md)跟踪。独立复核、产品验收和发布另行记录。
