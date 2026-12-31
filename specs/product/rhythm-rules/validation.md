# 演奏规则验证

v1 [计划](test-plan.md) M2 单谱子集已通过[独立复核](../../../.sdd/m2-tap/review.json)。M0 仅检查契约与映射，后续阶段实施后按[证据约定](../../../evidence/README.md)复核。

| TEST | AC | 版本 | 环境 | 实际步骤 | 实际结果 | 证据路径 | 结论 |
|---|---|---|---|---|---|---|---|
| PROD-RHYTHM-RULES-TEST-001 | PROD-RHYTHM-RULES-AC-001 | 1 | M2 | 固定谱编译、异常与重载，未测 WAV 文件 | 子集自测通过 | [任务卡](../../../.sdd/m2-tap/task.json) | M2 子集 PASS |
| PROD-RHYTHM-RULES-TEST-002 | PROD-RHYTHM-RULES-AC-002 | 1 | M2 | Tap 窗口、同押、计分 | 子集自测通过 | [任务卡](../../../.sdd/m2-tap/task.json) | M2 子集 PASS |
| PROD-RHYTHM-RULES-TEST-003 | PROD-RHYTHM-RULES-AC-003 | 1 | M3 主机 | 接取、位移、静止、绑指、宽限、旋转交叉、暂停 | 边界及单次结算通过 | [断言](../../../tests/m3_test.cpp) | M3 已复核 |
| PROD-RHYTHM-RULES-TEST-004 | PROD-RHYTHM-RULES-AC-004 | 1 | M2 | 自动满分与跨帧率回放 | 子集自测通过 | [任务卡](../../../.sdd/m2-tap/task.json) | M2 子集 PASS |

M3 [主机用例](../../../tests/m3_test.cpp)补测 TEST-001 的标准头 WAV、180 秒与超长一帧、尾窗少一帧、非法谱和重载，TEST-004 的两谱隔离、版本、暂停、偏移及跳帧。TEST-002 复用 M2 回归。主机自测、两档真人试玩及[M3 独立复核](../../../.sdd/m3-song/review.json)通过。
