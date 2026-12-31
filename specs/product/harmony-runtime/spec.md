---
id: PROD-HARMONY-RUNTIME
schema_version: 2
change_level: L4
system_task: SYS-RHYTHM
evidence_manifest: null
legacy_ids: []
retired_ids: []
acceptance_evidence: null
release_ref: null
title: 鸿蒙运行时
domain: product
spec_status: Reviewed
approval: Pending
approver: null
approval_date: null
approval_evidence: null
implementation_status: InProgress
validation_status: Blocked
release_status: NotAccepted
canonical_spec: specs/product/harmony-runtime/spec.md
requirements_version: 2
---

# 鸿蒙运行时

## 范围与契约

本版仅在 DAL-W20（HarmonyOS 7，API 26）验收。适用[系统规格](../../../SPEC.md) §3、§5。接收页面命令、设备播放位置、原始触摸与窗口事件，输出状态、绘制、故障和结算快照。平台不决定音符等级。使用原始单调纳秒和同次查询的播放帧位置，扣除预填充并处理重启基址。低时延不可用时尝试普通通路并重测。时钟域无法对齐时阻止计分并提示退出。

安全区内居中最大等比舞台，左上为原点，屏幕减留边后除以同一缩放，再按宽高归一到 [0,1]²。边界有效，黑边 Down 忽略，捕获后越界只发一次 Cancel。保留 pointerId，窗口变换前暂停并清触点。

## 需求

| REQ | 行为 | 优先级 |
|---|---|---|
| PROD-HARMONY-RUNTIME-REQ-001 | 启用重排，交付余量 40 ms。输入减输入偏移，显示加视觉偏移并限于曲内。水位前迟到只计拒绝。曲尾静音供数覆盖余量，不改曲长。启用进度监测。 | P0 |
| PROD-HARMONY-RUNTIME-REQ-002 | 按事件所属视口还原触点。队列溢出中断本局并提示重试。 | P0 |
| PROD-HARMONY-RUNTIME-REQ-003 | 后台、失焦、切换输出或丢失 Surface 时停播冻结并屏蔽输入。恢复须用户确认并重锚，失败只可重试或退出。销毁后不得提交帧。 | P0 |
| PROD-HARMONY-RUNTIME-REQ-004 | DAL-W20 Release 外放 60 Hz 热身后连续 15 分钟，帧间隔 P95 ≤18 ms、P99 ≤34 ms，欠载 0。 | P0 |

## 验收

| AC | REQ | 条件、操作与可观察结果 |
|---|---|---|
| PROD-HARMONY-RUNTIME-AC-001 | PROD-HARMONY-RUNTIME-REQ-001 | 520 ms 在 +20 ms 输入偏移下为 500 ms。DAL-W20 上 10 次末窗均收齐且只结束一次，无 EofTimeout。停滞报 ClockStall，无成绩。 |
| PROD-HARMONY-RUNTIME-AC-002 | PROD-HARMONY-RUNTIME-REQ-002 | 2400×1080 左右各留 240，2048×1536 上下各留 192。往返误差 ≤1 px。黑边无命中，无串指。 |
| PROD-HARMONY-RUNTIME-AC-003 | PROD-HARMONY-RUNTIME-REQ-003 | DAL-W20 上 20 轮无崩溃、自动续播、重叠播放、旧回调或失效帧。 |
| PROD-HARMONY-RUNTIME-AC-004 | PROD-HARMONY-RUNTIME-REQ-004 | 校准后首尾各十个闪标，音画差两组中位数绝对值均 ≤30 ms，两中位数之差绝对值 ≤10 ms。报告峰值和每轮退出内存。 |
