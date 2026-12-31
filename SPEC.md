# 系统规格

## 1. 项目目标

PFH 在 HarmonyOS 平板 DAL-W20 上提供离线横屏节奏游戏，保留独立可复测的 HRK 自检。

## 2. 范围

M0 将 entry 切换为仅 tablet，建立契约和基线，保留平板时间轴自检。M1 以短脉冲、闪标和内存多指轨迹验证平板音频与触摸，M2 交付 30 秒 Tap 练习谱，含预备拍、变速、移动线、双指同押和曲尾输入。M3 增加一首完整曲目、两档难度、四类音符及双线旋转。M4 完成离线选曲、校准和本地成绩，M5 做稳定性回归。第三方谱包、编辑器、联网排名和发布不在首版范围。

## 3. 跨功能约束

- 功能行为与验收标准在对应 `spec.md` 唯一定义；设计与手册只引用。
- 需求变化先更新规格、审查及任务，再修改代码和测试。
- 按需求覆盖正常、异常、边界与恢复行为。
- 未验证内容不得记 PASS；审批、实现、验证与发布状态独立记录。
- 构建产物和凭据不入库；证据只保留可公开的摘要、版本及哈希。
- 保持 Stage 单 entry、SDK 26、构建兼容级别 API 12、arm64-v8a。当前版本仅声明 tablet，排除手机。支持与真机验收范围仅为 DAL-W20、HarmonyOS 7（API 26），不承诺其他机型或系统。仅用原创或明确授权的包内资源，按清单 ID 访问，禁止任意路径、联网与触点轨迹落盘。单曲 WAV 限 48 kHz 双声道 PCM16，最长 180 s。

## 4. 功能索引

按 [执行协议](AGENTS.md) 使用 SDD Lite 任务卡，新增功能手动登记到下表。外部模块位于 `external/framework` 和 `external/kernel`，框架同步须保持两个子模块独立锁定，任务验证应识别子模块版本变化并阻止使用未初始化或有未提交修改的子模块。

| Feature ID | domain | 规格路径 | 优先级 | 状态来源 |
|---|---|---|---|---|
| PROD-LIBRARY-RESULTS | product | [spec](specs/product/library-results/spec.md) | — | spec.md |
| PROD-HARMONY-RUNTIME | product | [spec](specs/product/harmony-runtime/spec.md) | — | spec.md |
| PROD-RHYTHM-RULES | product | [spec](specs/product/rhythm-rules/spec.md) | — | spec.md |

## 5. 系统接口与数据边界

Index 调用 libentry.so 的 probeTimeline()。成功返回毫秒数，转换失败时报告错误。保留同步无参 number ABI、3000 ms 成功值、数值异常校验失败和抛错调用失败两种提示。

演奏命令独立异步传递，带会话 ID 和递增请求序号。一次只允许一个活跃会话。prepare 校验资源到 Ready，start 进入 Playing，pause 冻结，resume 重锚，stop 或 dispose 失效旧请求，retry 以新代号重新加载。非法状态拒绝且不改变当前局，过期结果释放。仅无故障自然 Finished 且判定完整才向结算页交付一次快照。手停和故障不得写成绩，进程重启回曲库。

设备与规则使用单调纳秒映射到歌曲纳秒，输入仅校正一次。共享 1600×900 舞台、同一视口变换与线姿态函数。绘制不得推进判定。仅设置和版本化最佳成绩跨局持久化，无既有成绩迁移。

## 6. 系统验收

SYS-HRK：两个子模块分别锁定且工作树干净。entry 的 arm64 HAP 包含原生库，启动显示 HRK 第 5 拍为 3000 ms，失败时显示错误。见[回归用例](TEST_PLAN.md)。

SYS-M0：演奏规则 v1、鸿蒙运行时 v2、曲库与成绩 v2 均经审查，需求、AC、任务与用例可追溯，系统与局部门禁通过。登记设备及素材来源，复测 SYS-HRK，T0 通过条件为主机断言通过、HAP 内 module.json 与 pack.info 必须仅声明 tablet、DAL-W20 必须分别验证冷启显示、错误数值、桥接异常、还原后冷启。缺任一项实测证据不得退出 M0。

SYS-PLAY：按上述里程碑在 DAL-W20 上走通选曲到结算、重试和冷启动读取，四类音符可凭形状区分，两手可完成同押与移动长按。T1–T8 适用项和 SYS-HRK 均通过独立复核，无未解 P0。产品验收另行签署。
