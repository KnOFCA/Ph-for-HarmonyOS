# 测试策略

按规格依次验证构建、静态检查、单元测试、模块测试、集成测试、回归、逐条验收和必要的人工操作。每条 AC 关联实现与测试；缺少外部环境记录 BLOCKED，仓库缺少必需文件记录 FAIL。

| 层次 | 命令 / 位置 | 判定 |
|---|---|---|
| 模板结构与链接 | `bash tools/sdd/check.sh --fast` | 退出码 0 |
| 完整框架检查与模板实例化演练 | `bash tools/sdd/check.sh` | 退出码 0 |
| 应用构建 | 所选工程的构建说明与项目命令 | 真实日志、产物、哈希 |
| 功能测试 | 对应功能 test-plan.md 与 tests/ | 逐条 AC 的通过条件 |

治理测试不替代应用测试。合成数据和临时规格仅证明工具机制，不作为业务验收证据。

## 系统回归

| 系统验收标准 | 用例 | 执行命令与环境 | 预期结果 |
|---|---|---|---|
| SYS-HRK | T-HRK | 按 README 运行治理检查、宿主测试、HAP 构建并在设备打开应用 | 两个 gitlink 独立，变速点往返正确，包内含 arm64 原生库，页面显示 3000 ms。模拟桥接抛错时显示失败 |

## SYS-M0 与 SYS-PLAY

T0 复用 T-HRK。按 [README](README.md) 执行 CMake、CTest、assembleHap、包检查与子模块检查。运行 [HAP 检查器](tests/check_tablet_hap.py)，检查 HAP 内 module.json 及 pack.info 的模块和包设备列表均严格等于 [tablet]。在 DAL-W20 上安装签名包后冷启核对 3000 ms，分别模拟错误返回值与桥接抛错，核对“时间轴校验失败”和“时间轴调用失败”。还原后重建并复测。运行 Git Bash 下的 bash tools/sdd/check.sh，参数依次为 --system SYS-RHYTHM、每个功能的 --level L3 目录、--level L4 --system SYS-RHYTHM。独立复核后以 --deliver --system SYS-RHYTHM 核对整体交付。

| 系统用例 | 功能用例序号 | 集成检查 |
|---|---|---|
| T1、T2、T6、T8 | [运行时](specs/product/harmony-runtime/test-plan.md) 001、002、003、004 | 从 M1 诊断场景到 M5 Release。穿插非法命令、重复退出、过期请求，检查状态不变与资源释放 |
| T3、T4、T5 | [规则](specs/product/rhythm-rules/test-plan.md) 002/003、001、004 | M2 先测 Tap 与移动线，M3 补四类形状盲色辨识、双手同押及旋转跟随，逐条比对手工期望 |
| T5、T7 | [曲库](specs/product/library-results/test-plan.md) 001、002/003 | M2 验证单曲结算，M4 断网重启走通两档难度、校准与失败恢复 |

### 设备与素材登记

- 唯一真机为 DAL-W20，HarmonyOS 7（API 26）。每次记录实际系统、刷新率、音频路由及构建版本。API 12 只检查构建配置。不同宽高比和窄窗可用合成视口作数学回归，实际触控、生命周期和性能须在该平板测量。高刷和蓝牙另测，外放结果不外推。
- M1 计划使用项目自行生成的已知帧号脉冲 PCM 与闪标。M2 使用自制节拍和原创练习谱，M3 完整曲目与美术待选。入包前记录作者、来源、授权范围和文件哈希，缺权属依据不得打包。M0 未引入素材。
