# 演奏规则任务

执行授权：v1 2026-12-31 用户委托 SYS-RHYTHM 仅覆盖 M0 规格、审查、测试规划与基线。下表开发任务尚未授权，启动前须更新委托。

[验收](spec.md) · [用例](test-plan.md) · [跨功能依赖](../../../TASKS.md)

| TASK | AC | 修改范围 | 依赖 | 实施内容 | 验证方法 | 状态 | 完成条件 |
|---|---|---|---|---|---|---|---|
| PROD-RHYTHM-RULES-TASK-001 | PROD-RHYTHM-RULES-AC-001 | 编译与加载器 |  | M2 谱面加载 | PROD-RHYTHM-RULES-TEST-001 | M2 单谱子集已复核，M3 已复核 | PROD-RHYTHM-RULES-AC-001 经复核通过 |
| PROD-RHYTHM-RULES-TASK-002 | PROD-RHYTHM-RULES-AC-002 | 判定与计分 | PROD-RHYTHM-RULES-TASK-001 | M2 Tap 与计分 | PROD-RHYTHM-RULES-TEST-002 | M2 单谱子集已复核，M3 已复核 | PROD-RHYTHM-RULES-AC-002 经复核通过 |
| PROD-RHYTHM-RULES-TASK-003 | PROD-RHYTHM-RULES-AC-003 | 多线与触点状态 | PROD-RHYTHM-RULES-TASK-001 | M3 连续操作 | PROD-RHYTHM-RULES-TEST-003 | M3 已复核 | PROD-RHYTHM-RULES-AC-003 经复核通过 |
| PROD-RHYTHM-RULES-TASK-004 | PROD-RHYTHM-RULES-AC-004 | 录制与回放 | PROD-RHYTHM-RULES-TASK-002 | M2 回放，M3 扩展 | PROD-RHYTHM-RULES-TEST-004 | M2 单谱子集已复核，M3 已复核 | PROD-RHYTHM-RULES-AC-004 经复核通过 |
