# PFH

HarmonyOS DAL-W20 平板 Stage 工程。ArkUI 首页通过 Node-API 调用 HRK 的 TimingMap，前四拍为 120 BPM，此后为 60 BPM，第 5 拍应显示 3000 ms。当前仅验证时间轴，不启动音频或玩法会话。

平板音游处于 [M0 契约与基线阶段](docs/ROADMAP.md)。[功能规格索引](SPEC.md#4-功能索引) · [T0 进展](VALIDATION.md)

## 构建

在仓库根目录执行。使用 DevEco Studio 自带的 SDK 26、OHPM、Hvigor 和 JBR。兼容配置 API 12，目标 arm64-v8a。将示例路径替换为本机安装位置，也可直接用 DevEco Studio 打开 `src/` 目录。

```powershell
git submodule update --init --recursive
python tools/harmony/harmony_build.py --project src --deveco 'D:/ophm/DevEco Studio' --module entry@default --task assembleHap
python tests/check_tablet_hap.py src/entry/build/default/outputs/default/entry-default-unsigned.hap
```

检查器核对包内的 libs/arm64-v8a/libentry.so、ets/modules.abc 以及三处仅 tablet 的设备声明。真机运行前在 DevEco Studio 本地配置签名，确保 default 产品引用对应 signingConfig。对实际安装的 entry-default-signed.hap 也运行同一检查器。勿提交签名材料。故障回归时分别让 probeTimeline 返回非 3000 数值和抛出错误，先确认“时间轴校验失败”，再确认页面提示“时间轴调用失败”。还原后重新构建并安装正常包复测。

## 回归

Windows 使用 Visual Studio 2022、CMake 3.20+ 和 Git Bash。治理检查需要 Node.js 22.14+。

```sh
cmake -S src/entry/src/main/cpp -B build/host-src
cmake --build build/host-src --config Release
ctest --test-dir build/host-src -C Release --output-on-failure
bash tools/sdd/check.sh --level L4 --system SYS-RHYTHM
git submodule status
git diff --submodule
```

## 独立更新

主仓库锁定两个 gitlink。每次从干净工作树选择一组操作，回归并审查差异后单独提交。正常克隆使用上面的初始化命令即可复现固定版本。

- HRK 跟踪 master。运行 `git submodule update --remote -- kernel`，回归后 `git add kernel`。CMake 直接读取该子模块。
- 框架跟踪 main。运行 `git submodule update --remote -- framework`，再运行 `python sync_framework.py`。工具按自己的仓库根目录定位规格，故主仓库保留治理文件实例。脚本按上一次同步提交应用上游增量，冲突时停止。审查上游配置和模板变化，按需适配实际工程，连同 framework 指针、.framework-revision 和迁移差异一起纳管。仅更新指针不会刷新根工具。

[开发协议](AGENTS.md) · [系统规格](SPEC.md) · [系统设计](DESIGN.md) · [迁移记录](docs/migration/SDD_ARCHITECTURE_MIGRATION.md) · [任务](TASKS.md) · [验证](VALIDATION.md)
