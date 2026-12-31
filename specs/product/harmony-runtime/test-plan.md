# 鸿蒙运行时测试计划

[规格](spec.md) · [任务](tasks.md) · [系统矩阵](../../../TEST_PLAN.md)

| TEST | REQ | AC | TASK | 层级 | 前置 | 输入或操作 | 预期 | 方法 | 环境 |
|---|---|---|---|---|---|---|---|---|---|
| PROD-HARMONY-RUNTIME-TEST-001 | PROD-HARMONY-RUNTIME-REQ-001 | PROD-HARMONY-RUNTIME-AC-001 | PROD-HARMONY-RUNTIME-TASK-001 | T1 音频与会话 | 对应阶段构建 | 脉冲 PCM 对照闪标和设备帧，暂停恢复、末窗重排、迟到与停滞注入，分通路各跑十次 | 偏移只用一次，迟到不回滚，正常完整收尾，故障不结算 | 设备验证与故障注入 | DAL-W20（API 26） |
| PROD-HARMONY-RUNTIME-TEST-002 | PROD-HARMONY-RUNTIME-REQ-002 | PROD-HARMONY-RUNTIME-AC-002 | PROD-HARMONY-RUNTIME-TASK-002 | T2 视口和输入队列 | 对应阶段构建 | 合成 20:9、16:9、4:3 视口含挖孔安全区四角中心往返，再用平板实际窗口验证，双指交叉、四指同押、出界再入、Cancel、灌满队列 | 像素误差达标，取消一次，无残留，溢出可重试 | 设备验证与故障注入 | DAL-W20（API 26） |
| PROD-HARMONY-RUNTIME-TEST-003 | PROD-HARMONY-RUNTIME-REQ-003 | PROD-HARMONY-RUNTIME-AC-003 | PROD-HARMONY-RUNTIME-TASK-003 | T6 Ability 与资源释放 | 对应阶段构建 | 每轮后台、失焦、窗口重建、拔耳机、重试、加载退出，注入不可恢复位置 | 核对会话代号、帧提交与音频状态，失败可退出 | 设备验证与故障注入 | DAL-W20（API 26） |
| PROD-HARMONY-RUNTIME-TEST-004 | PROD-HARMONY-RUNTIME-REQ-004 | PROD-HARMONY-RUNTIME-AC-004 | PROD-HARMONY-RUNTIME-TASK-004 | T8 帧调度与测量 | 对应阶段构建 | 预热一局，循环游玩，统计局内连续提交间隔和欠载，外部同步录像录音取亮屏减出声时间 | 按最近秩取百分位，核对阈值和内存趋势，缺外测单列受阻 | 性能测量 | DAL-W20（API 26） |

M4 完整 T6 补测轮间断开。可控延长两轮间隙，在 DAL-W20 上关闭真实耳机，核对输出变化后下一轮保持第 0 帧、无自动播放、无触点残留，手动确认后才播放。保留设备与帧日志摘要。
