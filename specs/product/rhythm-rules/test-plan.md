# 演奏规则测试计划

[规格](spec.md) · [任务](tasks.md) · [系统矩阵](../../../TEST_PLAN.md)

| TEST | REQ | AC | TASK | 层级 | 前置 | 输入或操作 | 预期 | 方法 | 环境 |
|---|---|---|---|---|---|---|---|---|---|
| PROD-RHYTHM-RULES-TEST-001 | PROD-RHYTHM-RULES-REQ-001 | PROD-RHYTHM-RULES-AC-001 | PROD-RHYTHM-RULES-TASK-001 | T4 编译与加载器 | 对应阶段构建 | 逐项变异字段，含空谱、截断 WAV、180 s 与超长一帧、末窗刚好与少一帧，再载正常谱 | 有效边界可载，非法逐项拒绝，重载成功 | 手工期望表与自动断言 | 主机 CTest |
| PROD-RHYTHM-RULES-TEST-002 | PROD-RHYTHM-RULES-REQ-002 | PROD-RHYTHM-RULES-AC-002 | PROD-RHYTHM-RULES-TASK-002 | T3 判定与计分 | 对应阶段构建 | 遍历 ±60、±120 ms 和相邻 1 ns，距离 71、72、73，双指同押、单指冲突与两组计分样本 | 窗口及半径含上界，早窗外忽略，逾期断连，逐项核分 | 手工期望表与自动断言 | 主机 CTest |
| PROD-RHYTHM-RULES-TEST-003 | PROD-RHYTHM-RULES-REQ-003 | PROD-RHYTHM-RULES-AC-003 | PROD-RHYTHM-RULES-TASK-003 | T3 多线与触点状态 | 对应阶段构建 | 静止接取、晚入、双线旋转交叉，位移 44/45，采样与静止 50 ms 两侧，离线与提前释放 80 ms 两侧，取消和暂停 | 边界符合各类型规则，绑指不替换，恢复无残留 | 手工期望表与自动断言 | 主机 CTest |
| PROD-RHYTHM-RULES-TEST-004 | PROD-RHYTHM-RULES-REQ-004 | PROD-RHYTHM-RULES-AC-004 | PROD-RHYTHM-RULES-TASK-004 | T5 录制与回放 | 对应阶段构建 | 以 +20 ms 输入偏移录制，含暂停，按 30/60/120 Hz 与随机跳帧回放，分别篡改四个标识 | 逐条相同，错版拒绝，自动演奏满分 | 手工期望表与自动断言 | 主机 CTest |
