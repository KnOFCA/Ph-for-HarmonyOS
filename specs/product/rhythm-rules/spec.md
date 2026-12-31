---
id: PROD-RHYTHM-RULES
schema_version: 2
change_level: L4
system_task: SYS-RHYTHM
evidence_manifest: null
legacy_ids: []
retired_ids: []
acceptance_evidence: null
release_ref: null
title: 演奏规则
domain: product
spec_status: Reviewed
approval: Pending
approver: null
approval_date: null
approval_evidence: null
implementation_status: InProgress
validation_status: Blocked
release_status: NotAccepted
canonical_spec: specs/product/rhythm-rules/spec.md
requirements_version: 1
---

# 演奏规则

## 范围与契约

适用[系统规格](../../../SPEC.md) §3、§5。接收清单、谱面、音频元数据、已校正输入和中断，输出场景、逐音符结果与汇总。不负责设备采样、落盘或第三方格式。

v1 谱含 songId、chartId、音频 ID、整数 offsetMs、从拍 0 开始严格递增的正 BPM 段、线与非空音符集。线用递增拍的中心和连续角度关键帧，拍转时间再加 offsetMs，按时间线性插值，区间外保持端值。音符含唯一整数 ID、线引用、类型、起拍、沿线距离、来向 ±1。仅 Hold 带尾拍，尾时刻须晚于头部最晚命中时刻。目标为线中心加切向量乘沿线距离，绘制再沿法向按来向及剩余时间匀速接近。判定用事件时刻姿态，显示用视觉时间。

规则 v1 以校正时刻减目标时刻为有符号误差。距离 ≤72 舞台单位、绝对误差 ≤60 ms 为 Perfect，超过 60 至 120 ms 含上界为 Good。过早忽略，同刻先输入再过期，超过晚窗未中为 Miss。等时按入队顺序，候选依次取绝对误差、距离、ID 最小者。一次触发最多命中一个音符。每音符仅一个最终结果。

## 需求

| REQ | 行为 | 优先级 |
|---|---|---|
| PROD-RHYTHM-RULES-REQ-001 | 拒绝未知版本、非有限数、重复 ID、悬空引用、非法节奏、负目标、无效长按、末目标含尾拍加 120 ms 超出音频或不合规 WAV。 | P0 |
| PROD-RHYTHM-RULES-REQ-002 | Tap 仅接受 Down。P/G 各加一连击，Miss 清零。N 为音符数，分数用 64 位整数向下取整 1000000×(10P+7G)/(10N)。 | P0 |
| PROD-RHYTHM-RULES-REQ-003 | Drag 取目标时刻覆盖或晚窗内首次进入。Flick 在窗内以 Move 终点判定，最近 50 ms 内与同指先前采样位移 ≥45，触发后抬手或连续静止 50 ms 才重新激活。Hold 头同 Tap，绑定该指，离开动态半径超过 80 ms、Cancel、暂停中断或早于尾前 80 ms 抬手均 Miss，否则到尾按头部等级结算。 | P0 |
| PROD-RHYTHM-RULES-REQ-004 | 会话内回放绑定谱面哈希、玩法 ID、规则及回放版本，失配拒绝。复用已校正输入与中断，不二次校正。 | P0 |

## 验收

| AC | REQ | 条件、操作与可观察结果 |
|---|---|---|
| PROD-RHYTHM-RULES-AC-001 | PROD-RHYTHM-RULES-REQ-001 | 第 4 拍由 120 变 60 BPM、零偏移时第 5 拍为 3 s。非法输入报曲目与字段，不开播，可重载。 |
| PROD-RHYTHM-RULES-AC-002 | PROD-RHYTHM-RULES-REQ-002 | 同押各判一次，等距等时取小 ID。6P、3G、1 Miss 得 810000，全 P 得 1000000。 |
| PROD-RHYTHM-RULES-AC-003 | PROD-RHYTHM-RULES-REQ-003 | 静止覆盖 Drag 得 P。滑动刚达阈值可中，连续滑动不重复触发。长按提前 80 ms 抬手可中，早 1 ns 或暂停均仅一次 Miss。 |
| PROD-RHYTHM-RULES-AC-004 | PROD-RHYTHM-RULES-REQ-004 | 同一记录不同绘制频率下实体、等级、有符号误差、得分、连击完全一致。 |
