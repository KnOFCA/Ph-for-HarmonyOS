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

## SYS-RHYTHM · DAL-W20 单平板 T0 复测（2026-12-31）

本轮 L4 委托替换原手机验收范围。基线 2aefe06，entry 的 module.json5 Git 对象 6b97cea，检查器 a6d38a7。Windows、DevEco SDK 26，framework 482a5bb、kernel 4341776 工作树干净。用户配置本地签名后，首次构建提示 default 产品未关联签名，补上本地引用再构建。凭据与本机配置不纳入提交。

- 用 hdc shell param get 查询 const.product.model、const.product.devicetype、const.product.software.version 和 const.ohos.apiversion，确认 DAL-W20、tablet、7.0.0.130、API 26。T0 不播放音频，不测帧率。手机及 API 12 实机不再是验收项。
- 按 [README](README.md) 运行 CMake、Release 构建、CTest，timeline 1/1 通过。assembleHap 后对未签名包及以下每个签名包执行 python tests/check_tablet_hap.py，均仅声明 tablet 且 arm64 库与 ArkTS 字节码非空。另在内存分别向三处设备列表加入 phone，检查器逐一拒绝。
- 下表每次均重新执行 assembleHap、hdc install -r、hdc shell aa force-stop com.knofca.pfh、hdc shell aa start -a EntryAbility -b com.knofca.pfh。两秒后用 uitest dumpLayout -b com.knofca.pfh 读取应用文本并匹配预期。未保留原始界面数据。

| T0 操作 | 实测页面文本 | 签名 HAP SHA-256 |
|---|---|---|
| 正常冷启 | 第 5 拍 · 3000 ms | A0CE74BF91755382191C49AA2A448EFDB248F3CA3558A2F9BAF506FE0F4D27A9 |
| bridge.cpp 将传给 napi_create_double 的探测值临时替换为 2999.0 | 时间轴校验失败 | EC8915C8C4FED9B5B11AB4F0535772C52BD3892F32195A6213304E19921BFA9F |
| 同位置临时抛出 C++ 异常，经 catch 转为 JS 错误 | 时间轴调用失败 | A5D535FF7FEA86A9EB7931C29BF9D6FAFE7B9B81E60BFBDA862556DEBFC2E453 |
| 恢复原始 bridge.cpp、重建重装，git diff --exit-code 确认文件无差异 | 第 5 拍 · 3000 ms | C0391CAC72D28336D247124C1658132CBF5B7906A81CF863A11365389092D4AF |

系统实施前门禁与三项局部门禁通过。按 [测试计划](TEST_PLAN.md) 执行指定 SYS-RHYTHM 的 L4 检查，86/86 工具测试、44 项输入和模板演练通过。运行时和曲库 v2 已重审，演奏规则 v1 未变，11 组映射保留。T0 开发自测符合预期，系统结果待独立复核，T1–T8 未运行。构建与检查日志位于本机 build/dal-*.log。
整体交付检查 bash tools/sdd/check.sh --deliver --system SYS-RHYTHM 返回 2，FAIL=0、BLOCKED=1、delivery_ready=false。系统任务尚未签署 DONE，保持 DOING，未产品验收或发布。
