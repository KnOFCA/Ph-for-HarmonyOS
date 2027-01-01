# 系统设计

## 1. 架构基线

需求来源为 [SPEC](SPEC.md) 与功能规格。应用工具链、依赖版本和运行平台按项目配置及所选工程说明维护。

## 2. 目录与职责

| 路径 | 职责 |
|---|---|
| specs/product | 产品行为规格 |
| .sdd | Lite 任务卡与运行记录 |
| src | HarmonyOS 工程根目录，含 AppScope、Hvigor 配置和 entry 模块 |
| src/entry | Stage 入口、ArkUI 页面与 C++ 桥接 |
| external/framework / external/kernel | SDD 上游与 HRK 源码，各用独立 gitlink 锁定 |
| tests | 根据 AC 创建的实现测试 |
| tools/harmony | HarmonyOS 构建驱动 |
| sdd.mjs | 任务快照按 Git 索引识别子模块，纳入实际 HEAD，缺失或工作树不干净时阻断检查 |
| evidence | 实际运行的版本、结果与哈希 |
| build | 忽略入库的构建产物与临时验证数据 |

## 3. 模块、接口与数据流

EntryAbility 加载 Index，页面首次显示时通过 Node-API 同步执行固定规模的 TimingMap 往返校验。第 4 拍切换速度，校验前后两段及分界点。C++ 异常转为 JS 错误。升级时重点回归原生 ABI、时间单位和框架检查的根路径。

### 演奏运行时

[平板入口](src/entry/src/main/cpp/tablet.cpp) 管理 OHAudio、触摸与 EGL。音频预填和曲尾静音不计入 PCM 曲长。入口将单调时钟、设备帧时间戳及原始触摸交给 [HRK 会话适配](src/entry/src/main/cpp/runtime.h)。手打、自动演奏、回放和 M1 诊断末窗均由 GameplaySession 驱动。M1 使用合成帧轴，另保留设备停滞探针。

HRK 负责输入映射和重排、暂停与恢复、回放、时钟监测及视觉时间。[玩法扩展](src/entry/src/main/cpp/rules.h) 负责四类音符、连续状态、评分和自动手势。PFH 在入队前检查已关闭的水位和 256 条上限，传入 HRK 的事件仍用原始时间。回放使用 HRK 格式 2，按谱面哈希与版本校验，仅保存在内存。校准按纳秒调用 HRK calibrate，设置及最佳成绩沿用原存档格式。

暂停时先停止平台输入。已入队但尚未交付的最后一个触点使用 HRK 处理该批次时的设备锚点，已重排的事件保留原时间。PFH 仅记录批次末尾时间，由 HRK 在暂停前推进至已接收输入及暂停前的判定边界，随后中断连续状态。交付期间不提供设备采样，防止触发自然结算。画面和恢复起点使用实际 PCM 位置。负偏移使判定先于音频到达曲尾时，恢复阶段使用 PlaybackProgress 监测预填和进度，待真实曲尾采样后再进入 HRK 曲尾等待。

## 4. 决策

所有正式决策单独记录于 [ADR](docs/adr/README.md)，此处只引用。

## 5. M0 系统及调用方审查

对照 2aefe06 与 [ADR-0001](docs/adr/ADR-0001-rhythm-v1.md) 自审，除设备声明外，演奏迁移留在 M1–M5。本轮 M0 仅调整 entry 设备声明，不修改运行逻辑、权限或 gitlink。

| 现有边界 | 后续生产者与消费者 | 风险与回归 |
|---|---|---|
| EntryAbility.ets 只加载 pages/Index，Index.ets 在 aboutToAppear 调自检 | Ability 转发生命周期，页面向 SessionHost 发命令，按代号接收快照 | 退出时废弃迟到的加载结果，保留自检及两类失败提示 |
| bridge.cpp 注册 probeTimeline，types/libentry/index.d.ts 暴露同步 number | 新命令在两侧同步增量声明，原生校验 ID、序号和状态，异常在 ABI 内转换 | 不改变旧导出，非法命令和双重释放回归 |
| module.json5 由 phone 切换为仅 tablet，CMakeLists.txt 分 OHOS entry 与主机 timeline_test | M0 核对打包清单，平台库只链接设备侧，规则库供平板与主机共用 | 检查 API 12 符号、arm64 打包及 tests/timeline_test.cpp，设备不可用时保留主机测试 |
| kernel 365681e，framework 6bd5cc3 | 按 [HRK 扩展点](external/kernel/docs/developer/extensions.md) 接入音频、规则和渲染 | HRK Runtime 显式启用重排后，曲尾设备采样须覆盖 40 ms 加正输入偏移，超时另有 100 ms 容忍期，详见 [HRK 会话](external/kernel/docs/developer/session.md)。连续状态须实现 interrupt 与 discardContinuous。扩展不足先最小复现再单独评审升级 |
| 无旧存档 | 清单供加载器读取，快照供结算和本地最佳读取 | 无历史迁移。资源校验失败不启动，回退时关闭演奏入口并保留沙箱与自检 |

三项功能的输入、失败与恢复由局部设计承接。审查未发现阻断建档的契约冲突。设备时钟域、双手可达性、性能仍需真机验证。
