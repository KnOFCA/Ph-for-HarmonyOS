# 曲库与成绩测试计划

[规格](spec.md) · [任务](tasks.md) · [系统矩阵](../../../TEST_PLAN.md)

| TEST | REQ | AC | TASK | 层级 | 前置 | 输入或操作 | 预期 | 方法 | 环境 |
|---|---|---|---|---|---|---|---|---|---|
| PROD-LIBRARY-RESULTS-TEST-001 | PROD-LIBRARY-RESULTS-REQ-001 | PROD-LIBRARY-RESULTS-AC-001 | PROD-LIBRARY-RESULTS-TASK-001 | T5 页面与结算 | 对应阶段构建 | 断网冷启动，模拟 839/840 vp 断点，实机缩窗，坏曲后选正常曲，手打与自动输入，重试再返回 | 布局符合断点，逐项对照判定明细，新局清零 | 设备验证与故障注入 | DAL-W20（API 26） |
| PROD-LIBRARY-RESULTS-TEST-002 | PROD-LIBRARY-RESULTS-REQ-002 | PROD-LIBRARY-RESULTS-AC-002 | PROD-LIBRARY-RESULTS-TASK-002 | T7 设置与校准 | 对应阶段构建 | 分别试听闪标、纯听音跟拍，注入前四异常、稳定偏晚、正负端点和越界、对称 ±31 ms，取消与确认，重启并切输出 | 预览不采样、跟拍无闪标，稳定组建议正确，端点可存，重测不覆盖，重启保留确认值 | 设备验证与故障注入 | DAL-W20（API 26） |
| PROD-LIBRARY-RESULTS-TEST-003 | PROD-LIBRARY-RESULTS-REQ-003 | PROD-LIBRARY-RESULTS-AC-003 | PROD-LIBRARY-RESULTS-TASK-003 | T7 沙箱读写 | 对应阶段构建 | 同键升降分、逐项换键、退出及非 Play，注入损坏与替换失败，杀进程冷启 | 旧有效记录完整，坏档保留，设置回默认，成绩无跨键污染 | 设备验证与故障注入 | DAL-W20（API 26） |
