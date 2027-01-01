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

## SYS-RHYTHM · M0 迁移至 Lite 后复查（2026-12-31）

基于 2664892 工作树，framework 6bd5cc3、kernel 4341776 均干净且与索引一致。运行 `node sdd.mjs check m0-baseline`，再用 `node sdd.mjs status m0-baseline` 核对快照。[任务卡](.sdd/m0-baseline/task.json) · [运行记录](.sdd/m0-baseline/runs/)。9 项自动检查通过，独立复核 1 项 BLOCKED。

| 检查 | 本轮结果 |
|---|---|
| 系统与局部追溯 | 规则 v1、运行时 v2、曲库 v2 均为 Reviewed。4 + 4 + 3 组 REQ、AC、TASK、TEST 与系统任务和测试编号一致。功能批准仍为 Pending。 |
| SYS-HRK | Windows 主机 CMake 重新配置并构建 Release，CTest timeline 1/1。复查 Index.aboutToAppear 同步调用 probeTimeline，严格比较 3000，异常与数值错误分开提示。原生 Probe 捕获异常并将转换失败转为 JS 错误。Lite 工具测试 2/2、框架及子模块检查 3/3。 |
| T0 包与观察 | 本机已有 signed、unsigned HAP 均通过三处 tablet 和非空库、字节码检查。签名包 SHA-256 与上表还原行完全一致。对照 ab519b9，src/entry、src/AppScope、kernel 与 HAP 检查器无差异。未改动本机签名配置，未重新打包或安装。 |
| 证据范围 | 沿用上节 DAL-W20 四次记录，仅还原包重新核过哈希。设备及素材来源见[测试计划](TEST_PLAN.md)，M0 无新增素材。重跑本卡需保留原还原包和对应 Git 历史，忽略的构建产物变化后须重新 check。若更换实测版本，应另存新一轮四场景证据并更新对照基线。 |

独立复核待办：复核者核对上述版本、断言、设备观察和回归结果，分别记录 SYS-HRK、SYS-M0 的结论、身份、日期及证据路径。取得签署后将卡内空命令换成核验该记录的检查，重跑整卡。未签署前不退出 M0。产品验收、发布均未进行。

## M0 归档（2026-12-31）

用户委托的独立子 Agent `/root/m0_reviewer` 复核了 2664892 工作树的[开发自测快照](.sdd/m0-baseline/runs/1798697251836-0b146b25-a242-4c14-a3a6-ccfedade43bc.json)，分别作出以下[独立决定](.sdd/m0-baseline/review.json)。上节待办已关闭，保留历史 BLOCKED 记录。

| 系统条件 | 复核结论 | 依据 |
|---|---|---|
| SYS-HRK | PASS | 子模块锁定、Release 时间轴复跑、两包 AArch64 原生库与桥接、DAL-W20 四种页面结果 |
| SYS-M0 | PASS | 三项规格和 11 组追溯、设备与素材登记、双包仅 tablet、T0 四次实测与还原包哈希 |

[任务卡](.sdd/m0-baseline/task.json)纳入独立记录及原快照核验。整卡 10/10 通过，最终结果见[运行档案](.sdd/m0-baseline/runs/)中本次归档的 PASS 记录。复现命令为 `node sdd.mjs check m0-baseline` 和 `node sdd.mjs status m0-baseline`。

本轮沿用既有四次设备观察，未重新装机或注入故障。T0 未测刷新率和音频路由，M1 实测时需登记。M0 已结束，M1 未启动。功能批准仍为 Pending，产品验收与发布均未进行。

## 2026-12-31 · M1 平板诊断启动

[任务卡](.sdd/m1-tablet/task.json)处于 BLOCKED。DAL-W20 两种通路各 10 轮末窗、设备单指和后台暂停已自测，见[运行时记录](specs/product/harmony-runtime/validation.md)。可听外放、真人多指、换路和故障等场景待验证。M0 记录仅对应当时的基线，未替换既有复核证据。M1 未退出，未进行独立复核、产品验收或发布。

### M1 故障与恢复复测

新版签名包已重跑两通路各十轮，设备停滞、溢出、迟到、双指注入、取消处理、后台、失焦、画面重建与模拟换路均通过自测。见[分项记录](specs/product/harmony-runtime/validation.md)和[人工步骤](docs/M1-tablet.md)。尚需听测、真人手势及真实耳机换路。

## 2026-12-31 · M1 真人复测

[手动验证证据](.sdd/m1-tablet/manual-20261231.json)与[运行时验证记录](specs/product/harmony-runtime/validation.md)已归档。两种通路外放听测、手动暂停续播、双指换边、四指同押、越界取消及 NORMAL 真实换路通过本轮自测。FAST 耳机转外放未自动暂停，违反运行时 REQ-003，优先级 P0，任务 m1-tablet 为 FAIL。尚未退出 M1。

## 2026-12-31 · FAST 换路修复复测

同一 DAL-W20 实测 FAST 和 NORMAL 均在耳机关闭后暂停，用户点击继续才恢复外放，无重音。两通路各十轮、手动暂停、触摸及 9 项自动场景已重跑。详见[运行时复测](specs/product/harmony-runtime/validation.md)及[修复版证据](.sdd/m1-tablet/route-fix/manual.json)。旧包失败数据保留。本次结论限于 M1 修复自测，未代签独立复核、产品验收或发布。

## 2026-12-31 · M1 已归档

[独立子 Agent 复核](.sdd/m1-tablet/review.json)判定 PASS，M1 可退出。复核针对[修复版 22 项通过快照](.sdd/m1-tablet/runs/1798699631887-fb564e4b-fcb7-43f0-8135-07d6484ec8ce.json)，对照[旧版 P0 失败记录](.sdd/m1-tablet/runs/1798699038598-9b2e5df5-3648-41d0-a325-301796c0ad17.json)。复核员复跑既有主机程序及证据检查，核对本地 HDC 日志、签名包和源码哈希，未重新操作平板。归档检查保留原 22 项，并增加复核记录和归档一致性检查。

范围限于 T1、T2 和 T6 暂停重锚子集。轮间真断开仍需补测，详见[运行时验证](specs/product/harmony-runtime/validation.md)。[后续估算](docs/ROADMAP.md)已更新。正式批准仍待定，产品验收和发布均未进行。

## 2026-12-31 · M2 单曲自测进行中

[m2-tap](.sdd/m2-tap/task.json) 覆盖 T1–T5 的单谱 Tap 子集。主机校验变速、窗口、同押、计分、乱序、暂停、曲尾、版本与逐条回放。DAL-W20 当前签名包 FAST 自动与回放各一次，均为 68 P、1000000 分、无迟到，曲尾后 45 ms 收束。[同包摘要](.sdd/m2-tap/device.json)保留结算和帧数。该数值不代表音画偏移。M1 的各十轮数据仅属于诊断谱。

[手打、重试、音画和触控观察](docs/M2-tap.md)及独立复核待补。尚未进行产品验收或发布。

## M2 · 手打验证与结算修正

DAL-W20 FAST，原包 [15:03:04 手打](.sdd/m2-tap/hand-150304.json)与[首次回放](.sdd/m2-tap/hand-replay.json)均为 936764 分、最大连击 42、56 P、11 G、1 Miss。68 个结果完整，按整数公式复算一致。第二次回放也显示逐音一致。[重试、返回及回放顶栏抽样](.sdd/m2-tap/hand-controls.json)仅保留聚合状态，无触点坐标。重试回到手打开头，返回后 0 ms。未对单次 Miss 归因。

用户观察为先听见声音，随后色块到线。原局显示早 57，回放抽样包含正误差 +5、+12 ms。原页面把队列迟到拒绝数 0 当成晚命中数。实际晚命中总数无法从抽样推回。保留旧包错误证据，修复仅切换显示字段。用户要求暂缓同步排查，输入和视觉偏移独立调整留在 M4。未测物理音画差，不视为 T8 通过。

[修复包复测](.sdd/m2-tap/device-fixed.json)自动和回放均为 68 P，逐音一致。[独立模拟点击局](.sdd/m2-tap/synthetic-late.json)通过 HDC 在开头局部点击，出现早 2、晚 1，队列迟到为 0，验证显示字段分离。模拟局仅用于回归，未用于评价手感。独立复核待办。

## M2 · 已归档

[独立复核](.sdd/m2-tap/review.json)通过。复核时[原始快照](.sdd/m2-tap/runs/1798701018795-caad8a59-4521-4176-86e8-4c420b8244b3.json)的 13 项检查通过，仅待独立复核。归档保留所有既有检查，增加复核记录与归档一致性验证。

原包手打 936764 分，回放逐音一致。原局晚命中总数无法恢复。修复包用模拟点击验证晚数与队列迟到分离，自动演奏和回放各 68 P。修复包未重做真人整局。用户反馈声音先到，M4 再分别处理视觉和输入偏移。未验证物理音画差、完整曲目及长期稳定性。产品验收与发布均未签署。

## M3 双轨 · 已归档

[任务卡](.sdd/m3-song/task.json) · [素材及构建哈希](.sdd/m3-song/assets.json) · [真机摘要](.sdd/m3-song/device.json) · [真人步骤](docs/M3-song.md)

主机 Release 10 项 CTest 全通过。首次 M2 判定回归发现尾窗等于曲长时漏记 Miss，修正为同刻输入处理后到期，原断言重跑通过。T4 覆盖内置标准头 WAV 和谱面异常，T3 覆盖四型、交叉、动态长按与中断，T5 用已校正输入及暂停在 30/60/120 Hz 跳帧逐项对比。静止触点与移动线间的覆盖按歌曲时间每 1 ms 采样，输入和谱面截止点按纳秒处理。

2026-12-31 DAL-W20 API 26，60 Hz，FAST，签名 HAP 通过 tablet 和 arm64 检查。冷启自检 3000 ms。普通 90P、进阶 198P，自动及回放四局均为 1000000 分，曲尾各一次结算，回放均显示逐音一致。一次额外并发读取控件超时，四局结算读取及日志齐全。原创素材源文件哈希在首次构建后补登。

用户确认[两档手打完曲](.sdd/m3-song/hand.json)，形状辨识、同押、移动长按、暂停、重试和返回均正常。手打未记录分数，以上满分来自自动演奏与回放。[原型反馈](.sdd/m3-song/feedback.json)可接受，谱面打磨和点击反馈暂缓。M4 保留输入与视觉校准。

[独立复核](.sdd/m3-song/review.json)通过，范围限 M3 原型。产品验收与发布均未签署。

## 2027-01-01 HRK 运行时重构

[任务卡](.sdd/hrk-runtime/task.json) · [历次运行](.sdd/hrk-runtime/runs/) · [人工复核](.sdd/hrk-runtime/manual-review.md) · [设备记录](.sdd/hrk-runtime/device.json)

基线 2304475，kernel 365681e，framework 6bd5cc3。主机以五档输入偏移对照旧版 Tap 30，120 局共 8160 个判定，逐音结果、连击、成绩和重放一致。另覆盖暂停前已接收但未提交的输入、长按中断、锚点变化及曲尾恢复。

DAL-W20 API 26 上，手打立即暂停前的两条输入均交付，恢复与回放一致。三谱自动演奏与回放均全 Perfect。真人双手同押、移动长按、形状辨识、两种通路耳机断开后暂停及手动续播通过。

- 已知问题为四指移动可能触发系统手势，持续跟踪中断。静止同押及取消清理通过。
- PROD-HARMONY-RUNTIME-AC-004 外部音画测量按用户决定暂缓，任务卡保留 BLOCKED。外放预览仅为主观观察。独立复核、产品验收和发布均未签署。
