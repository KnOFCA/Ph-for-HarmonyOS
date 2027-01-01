---
id: PROD-LIBRARY-RESULTS
schema_version: 2
change_level: L4
system_task: SYS-RHYTHM
evidence_manifest: null
legacy_ids: []
retired_ids: []
acceptance_evidence: null
release_ref: null
title: 曲库与成绩
domain: product
spec_status: Reviewed
approval: Pending
approver: null
approval_date: null
approval_evidence: null
implementation_status: InProgress
validation_status: Blocked
release_status: NotAccepted
canonical_spec: specs/product/library-results/spec.md
requirements_version: 2
---

# 曲库与成绩

## 范围与契约

本版仅在 DAL-W20（HarmonyOS 7，API 26）验收。适用[系统规格](../../../SPEC.md) §3、§5。仅访问内置清单和本地沙箱。横屏安全区宽 ≥840 vp 时列表与详情并排，否则逐页进入。无法完整显示暂停、恢复及退出控件时保持暂停，提示扩大窗口。无账号、导入或云恢复。

## 需求

| REQ | 行为 | 优先级 |
|---|---|---|
| PROD-LIBRARY-RESULTS-REQ-001 | 冷启动可选曲目与难度。加载失败返回选择页。结算显示分数、最大连击、P/G/Miss 数及命中偏早偏晚数，零误差不计早晚。可重试或返回。 | P0 |
| PROD-LIBRARY-RESULTS-REQ-002 | 输入与视觉偏移分别为 ±150 ms 内整数，默认 0。听音跟拍与音画预览分开，预览不采样，跟拍不显示节拍闪标。点 20 次舍前 4 次，用未校正误差中位数四舍五入建议输入值。超范围或中位绝对偏差 >30 ms 提示重测。确认后下一局生效，换输出提示重校。 | P0 |
| PROD-LIBRARY-RESULTS-REQ-003 | 按曲目、难度、谱面哈希和规则版本隔离，仅完整自然结束 Play 且更高分才替换。损坏保留原件并用默认值，写失败提示未保存。 | P0 |

## 验收

| AC | REQ | 条件、操作与可观察结果 |
|---|---|---|
| PROD-LIBRARY-RESULTS-AC-001 | PROD-LIBRARY-RESULTS-REQ-001 | DAL-W20 上练习谱可打完、重试、返回，完整曲两难度可区分。窄宽切换保留选择，小窗能退出。 |
| PROD-LIBRARY-RESULTS-AC-002 | PROD-LIBRARY-RESULTS-REQ-002 | 首四次异常不影响后续稳定 +20 ms 建议。取消、分散或越限不改旧值，视觉调整不改分。 |
| PROD-LIBRARY-RESULTS-AC-003 | PROD-LIBRARY-RESULTS-REQ-003 | 首局建立最佳，低分、停止、故障、自动及回放均不覆盖。重启可读，坏档可继续，写失败仍显示本局。 |
