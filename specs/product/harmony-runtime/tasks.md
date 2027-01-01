# 鸿蒙运行时任务

执行授权：用户已委托 M1。001 仅做时钟和末窗诊断，002 做触控，003 做暂停重锚。结算、完整恢复和稳定性留待后续阶段。

[验收](spec.md) · [用例](test-plan.md) · [跨功能依赖](../../../TASKS.md)

| TASK | AC | 修改范围 | 依赖 | 实施内容 | 验证方法 | 状态 | 完成条件 |
|---|---|---|---|---|---|---|---|
| PROD-HARMONY-RUNTIME-TASK-001 | PROD-HARMONY-RUNTIME-AC-001 | 音频与会话 |  | M1 时钟，M2 结算 | PROD-HARMONY-RUNTIME-TEST-001 | M1 与 M2 单谱子集已复核，M3 完曲子集已复核 | PROD-HARMONY-RUNTIME-AC-001 经复核通过 |
| PROD-HARMONY-RUNTIME-TASK-002 | PROD-HARMONY-RUNTIME-AC-002 | 视口和输入队列 |  | M1 触控 | PROD-HARMONY-RUNTIME-TEST-002 | M1 已复核 | PROD-HARMONY-RUNTIME-AC-002 经复核通过 |
| PROD-HARMONY-RUNTIME-TASK-003 | PROD-HARMONY-RUNTIME-AC-003 | Ability 与资源释放 |  | M1 暂停，M4 恢复 | PROD-HARMONY-RUNTIME-TEST-003 | 暂停已复核，M4 恢复待完整 T6 | PROD-HARMONY-RUNTIME-AC-003 经复核通过 |
| PROD-HARMONY-RUNTIME-TASK-004 | PROD-HARMONY-RUNTIME-AC-004 | 帧调度与测量 |  | M5 稳定性 | PROD-HARMONY-RUNTIME-TEST-004 | TODO | PROD-HARMONY-RUNTIME-AC-004 经复核通过 |
