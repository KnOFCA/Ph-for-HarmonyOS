# 曲库与成绩任务

执行授权：v2 用户要求当前版本仅用 DAL-W20 验证，委托 SYS-RHYTHM 仅覆盖 M0 规格、审查、测试规划与基线。下表开发任务尚未授权，启动前须更新委托。

[验收](spec.md) · [用例](test-plan.md) · [跨功能依赖](../../../TASKS.md)

| TASK | AC | 修改范围 | 依赖 | 实施内容 | 验证方法 | 状态 | 完成条件 |
|---|---|---|---|---|---|---|---|
| PROD-LIBRARY-RESULTS-TASK-001 | PROD-LIBRARY-RESULTS-AC-001 | 页面与结算 |  | M2 单曲，M4 曲库 | PROD-LIBRARY-RESULTS-TEST-001 | M2 单谱子集已复核，M3 难度子集已复核，M4 待实测复核 | PROD-LIBRARY-RESULTS-AC-001 经复核通过 |
| PROD-LIBRARY-RESULTS-TASK-002 | PROD-LIBRARY-RESULTS-AC-002 | 设置与校准 | PROD-LIBRARY-RESULTS-TASK-001 | M4 校准 | PROD-LIBRARY-RESULTS-TEST-002 | M4 已接入，待实测复核 | PROD-LIBRARY-RESULTS-AC-002 经复核通过 |
| PROD-LIBRARY-RESULTS-TASK-003 | PROD-LIBRARY-RESULTS-AC-003 | 沙箱读写 | PROD-LIBRARY-RESULTS-TASK-001 | M4 本地最佳 | PROD-LIBRARY-RESULTS-TEST-003 | M4 已接入，待实测复核 | PROD-LIBRARY-RESULTS-AC-003 经复核通过 |
