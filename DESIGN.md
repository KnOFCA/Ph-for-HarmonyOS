# 系统设计

## 1. 架构基线

需求来源为 [SPEC](SPEC.md) 与功能规格。应用工具链、依赖版本和运行平台按项目配置及所选工程说明维护。

## 2. 目录与职责

| 路径 | 职责 |
|---|---|
| specs/product | 产品行为规格 |
| specs/engineering | 构建、测试、部署等工程能力规格 |
| specs/process | 通用协作、交付流程规格 |
| src | HarmonyOS 工程根目录，含 AppScope、Hvigor 配置和 entry 模块 |
| src/entry | Stage 入口、ArkUI 页面与 C++ 桥接 |
| framework / kernel | SDD 上游与 HRK 源码，各用独立 gitlink 锁定 |
| tests | 根据 AC 创建的实现测试 |
| tools | 版本化治理及验证工具 |
| evidence | 实际运行的版本、结果与哈希 |
| build | 忽略入库的构建产物与临时验证数据 |

## 3. 模块、接口与数据流

EntryAbility 加载 Index，页面首次显示时通过 Node-API 同步执行固定规模的 TimingMap 往返校验。第 4 拍切换速度，校验前后两段及分界点。C++ 异常转为 JS 错误。升级时重点回归原生 ABI、时间单位和框架检查的根路径。

## 4. 决策

所有正式决策单独记录于 [ADR](docs/adr/README.md)，此处只引用。
