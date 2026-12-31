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
