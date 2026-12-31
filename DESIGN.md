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

## 4. 决策

所有正式决策单独记录于 [ADR](docs/adr/README.md)，此处只引用。

## 5. M0 系统及调用方审查

对照 2aefe06 与 [ADR-0001](docs/adr/ADR-0001-rhythm-v1.md) 自审，除设备声明外，演奏迁移留在 M1–M5。本轮 M0 仅调整 entry 设备声明，不修改运行逻辑、权限或 gitlink。

| 现有边界 | 后续生产者与消费者 | 风险与回归 |
|---|---|---|
| EntryAbility.ets 只加载 pages/Index，Index.ets 在 aboutToAppear 调自检 | Ability 转发生命周期，页面向 SessionHost 发命令，按代号接收快照 | 退出时废弃迟到的加载结果，保留自检及两类失败提示 |
| bridge.cpp 注册 probeTimeline，types/libentry/index.d.ts 暴露同步 number | 新命令在两侧同步增量声明，原生校验 ID、序号和状态，异常在 ABI 内转换 | 不改变旧导出，非法命令和双重释放回归 |
| module.json5 由 phone 切换为仅 tablet，CMakeLists.txt 分 OHOS entry 与主机 timeline_test | M0 核对打包清单，平台库只链接设备侧，规则库供平板与主机共用 | 检查 API 12 符号、arm64 打包及 tests/timeline_test.cpp，设备不可用时保留主机测试 |
| kernel 4341776，framework 482a5bb | 按 [HRK 扩展点](external/kernel/docs/developer/extensions.md) 接入音频、规则和渲染 | 重排必须显式启用，末尾第八次未就绪可能超时。连续状态须实现 interrupt 与 discardContinuous。扩展不足先最小复现再单独评审升级 |
| 无旧存档 | 清单供加载器读取，快照供结算和本地最佳读取 | 无历史迁移。资源校验失败不启动，回退时关闭演奏入口并保留沙箱与自检 |

三项功能的输入、失败与恢复由局部设计承接。审查未发现阻断建档的契约冲突。设备时钟域、双手可达性、性能仍需真机验证。
