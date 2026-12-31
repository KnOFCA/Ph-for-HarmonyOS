# 曲库与成绩验证

v2 [计划](test-plan.md) M2 单谱子集已通过[独立复核](../../../.sdd/m2-tap/review.json)。M0 仅检查契约与映射，后续阶段实施后按[证据约定](../../../evidence/README.md)复核。

| TEST | AC | 版本 | 环境 | 实际步骤 | 实际结果 | 证据路径 | 结论 |
|---|---|---|---|---|---|---|---|
| PROD-LIBRARY-RESULTS-TEST-001 | PROD-LIBRARY-RESULTS-AC-001 | 2 | M2 | 单谱自动与手打结算、回放、重试、返回，旧包晚数误显已修复 | 子集自测通过 | [任务卡](../../../.sdd/m2-tap/task.json) | M2 子集 PASS |
| PROD-LIBRARY-RESULTS-TEST-002 | PROD-LIBRARY-RESULTS-AC-002 | 2 | 未部署 | 未运行 | 功能未实施 | - | NotRun |
| PROD-LIBRARY-RESULTS-TEST-003 | PROD-LIBRARY-RESULTS-AC-003 | 2 | 未部署 | 未运行 | 功能未实施 | - | NotRun |

M3 AC-001 难度选择子集已在 DAL-W20 上切换普通和进阶，结算与回放见[同包证据](../../../.sdd/m3-song/device.json)。两档真人试玩及[M3 独立复核](../../../.sdd/m3-song/review.json)通过，M4 的布局、校准与持久化未验收。
