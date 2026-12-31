# 验证记录

按[测试策略](TEST_PLAN.md)记录系统验证。每次运行追加一行，注明实际版本、环境、命令、观察结果和[证据](evidence/README.md)路径。功能验证记录在对应功能的 `validation.md` 中。

| 日期 | 版本 | 环境 | 验收标准与用例 | 命令 | 实际结果 | 判定 | 证据 |
|---|---|---|---|---|---|---|---|

## SYS-INIT 工程验证摘要（2026-12-31）

基于 c50eefe 的本地初始化工作树。framework 482a5bb，kernel 4341776。执行步骤见[README](README.md)。以下为开发自测，未签署系统验收。

- Windows / MSVC 19.44，Release CTest 1/1。起点、变速前、变速点和第 5 拍往返通过。
- DevEco SDK 26.0.0.105。初次构建的目标版本格式及 SDK 参数警告已修复。assembleHap 成功，未签名 HAP 内含 ets/modules.abc、arm64-v8a/libentry.so 与 libc++_shared.so。SHA-256 为 `07F08FD8B4D5E5F1A127ABA909100311352586427157E5F96290070E0A8A1444`。
- 首轮必需输入检查因文件未跟踪失败。暂存后完整 L4 检查通过，86 项工具测试及三领域模板演练通过。两个子模块无改动。临时仓库模拟框架增量与冲突，冲突保留本地内容及同步基线。
- 本地日志位于 build/hap.log、build/host.log 和 build/regression.log，不入库。hdc list targets 返回空，设备页面和异常显示验证受阻，待配置签名并连接设备。

### SYS-INIT 目录迁移复测（2026-12-31）

从 src/ 重新构建，Hvigor 执行全部 34 项任务。未签名 HAP 含 arm64-v8a/libentry.so 和 ets/modules.abc，SHA-256 为 215C2C0C3168D2F5A8B51B0E1D98A892F68E2D24AC674D6D2AAA9F62DF1AAC32。build/host-src 下 CTest 1/1 通过，L4 检查无失败或阻塞。日志见 build/src-hap.log、build/host-src.log、build/src-check.log。真机验证仍待执行。

## SYS-RHYTHM · M0 本地检查（2026-12-31）

应用与验证器基线 11037851247ce19c11be816ea0bb06fa67fcc66e，叠加本次规格工作树。Windows、Git Bash、Node 24.18、MSBuild 17.14、DevEco SDK 26。以下是开发自测，未独立签署。

| 范围 | 实际步骤与观察 | 结论 |
|---|---|---|
| 契约与追溯 | 三项 v1 自审，11 组 REQ → AC → TASK → TEST。首次 --system 因 PLAN-1 未对应真实任务失败，改用局部任务 ID 后复测通过。按[测试计划](TEST_PLAN.md)执行三次 --level L3 均通过 | Reviewed，批准 Pending，功能未实施，T1–T8 NotRun |
| T0 锁定与主机 | git submodule status、git diff --submodule、子模块 git status。framework 482a5bb、kernel 4341776 均干净。按 [README](README.md) 配置构建，ctest --test-dir build/host-src -C Release --output-on-failure 通过 1/1 | 主机第 5 拍等于 3000 ms，变速边界与往返符合预期 |
| T0 包 | README 中 assembleHap 成功，python -m zipfile -l 确认 libs/arm64-v8a/libentry.so 和 ets/modules.abc。未签名 HAP SHA-256 为 215C2C0C3168D2F5A8B51B0E1D98A892F68E2D24AC674D6D2AAA9F62DF1AAC32 | 包检查通过 |
| T0 手机 | SDK hdc list targets 两次均为 [Empty]。未执行页面启动、异常注入、还原复测。DAL-W20 为后续平板基准机，当前 entry 仅声明 phone | BLOCKED，需本地签名与可连接手机 |
| 系统检查 | bash tools/sdd/check.sh --level L4 --system SYS-RHYTHM 通过，工具 86/86、必需输入 44 项、三领域模板演练通过。首次交付调用参数展开错误，直接执行 bash tools/sdd/check.sh --deliver --system SYS-RHYTHM 返回 2，delivery_ready=false | SYS-M0 未满足，缺手机结果及独立复核。登记父任务 BLOCKED 后局部实施门禁随之阻塞 |

本地日志 build/m0-hap.log、build/m0-L4.log、build/m0-delivery.log、build/m0-final.log 不入库。恢复后补测手机，再复核系统与局部门禁。产品验收和发布尚未进行。
