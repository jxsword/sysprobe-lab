# sysprobe-lab

一个极简的 C / CMake 实验项目：同一份源码同时构建**静态库、动态库、两个可执行文件**（分别动态、静态链接），并在 GitHub Actions 的多平台矩阵里全部跑通后发布 Release。

> 测试验证项目，当前版本 `v0.1.0`，MIT 许可。完整开发计划见 [REQUIREMENTS.md](REQUIREMENTS.md)。

仓库名是 `sysprobe-lab`；库组件、CMake target、头文件、API 与 CI 资产名一律使用 `sysprobe`。CMake `project()` 用仓库名，四个 target 名不受影响。

## 它能做什么

库 `sysprobe` 只暴露两个函数：

| 函数 | 作用 |
|---|---|
| `int sysprobe_build_info(char *buf, size_t len)` | 输出**编译时**检测到的 OS、CPU 架构、位宽与编译器 |
| `int sysprobe_cpu_model(char *buf, size_t len)` | 输出**运行时**获取的 CPU 型号，取不到时写 `Unknown` |

`build_info` 的输出格式固定：

```
os=<windows|linux|macos>; arch=<x64|arm64|x86|arm>; bits=<32|64>; compiler=<msvc|gcc|clang>
```

两个可执行文件 `sysprobe_dynamic` 与 `sysprobe_static_app` 共用一份 `main`，各打印两行，输出应逐字一致：

```
$ ./sysprobe_dynamic
build_info: os=linux; arch=x64; bits=64; compiler=gcc
cpu_model: Intel(R) Xeon(R) Platinum 8370C CPU @ 2.80GHz
```

CPU 型号随机器而异；Apple Silicon 与部分 ARM 环境可能显示 `Unknown`，测试不因此判失败。

## 目录结构

```
sysprobe-lab/
├── CMakeLists.txt
├── LICENSE
├── include/sysprobe.h            # 2 个 API、导出宏
├── src/                          # 编译期检测、CPU 型号、平台宏收敛
├── app/main.c                    # 两个 exe 共用
├── tests/                        # CTest 注册
├── .github/workflows/build-release.yml
├── .gitignore
└── README.md
```

## 本地构建

Linux / macOS：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Windows（VS 生成器，`-A` 可换 `Win32` / `ARM64`）：

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

一次配置产出 4 个主产物，归集在 `build/dist/<triplet>/` 下（多配置生成器再带一层 `Release/`）：

| target | 产物 | 说明 |
|---|---|---|
| `sysprobe_static` | `libsysprobe_static.a` / `sysprobe_static.lib` | 静态库 |
| `sysprobe_shared` | `libsysprobe_shared.so` / `.dylib` / `sysprobe_shared.dll` | 动态库 |
| `sysprobe_dynamic` | `sysprobe_dynamic[.exe]` | 链接动态库 |
| `sysprobe_static_app` | `sysprobe_static_app[.exe]` | 链接静态库 |

Windows 额外生成导入库 `sysprobe_shared.lib`；构建时 DLL 会自动拷到 exe 同目录。Linux/macOS 通过 `$ORIGIN` / `@loader_path` 定位同目录动态库。归集目录名可用 `-DSYSPROBE_TRIPLET=<os>-<arch>-<bits>-<compiler>` 指定，本地不传也能配置成功。

## 构建矩阵

8 个组合，非笛卡尔积：

| OS | 编译器 | 架构 / 位宽 | runner |
|---|---|---|---|
| windows | msvc | x64 / 64、x86 / 32 | `windows-latest` |
| windows | msvc | arm64 / 64 | `windows-11-arm` |
| linux | gcc | x64 / 64、x86 / 32 | `ubuntu-latest` |
| linux | gcc | arm64 / 64 | `ubuntu-24.04-arm` |
| macos | clang | x64 / 64 | `macos-15-intel` |
| macos | clang | arm64 / 64 | `macos-latest` |

平台约束：

- 32 位只落在 x86（MSVC `-A Win32` + WoW64、GCC `-m32` + `gcc-multilib`），**arm 架构统一不构建 32 bit**；
- 官方标准 runner 没有 32 位架构，32bit 是 64 位 runner 上的多目标编译；
- macOS 自 10.15 起无 32 位目标，仅有 64 位组合；
- Windows ARM64 由 `windows-11-arm` 原生覆盖，无需交叉编译或模拟运行。

`windows-11-vs2026-arm` 与 `windows-11-arm` 指向同一镜像；`*-latest` 为滚动标签，需要固定工具链时可换成 `windows-2025` / `macos-15-intel` 等固定标签。公共仓库的标准 runner 免费且不受限制。

## CI 与 Release

`.github/workflows/build-release.yml` 分两阶段：

1. **build-test**：8 个组合并行 `configure → build → ctest`，通过后生成 `sysprobe-<triplet>-run.txt`（两个 exe 的输出 + 一致性行）并上传 artifact。
2. **release**：`needs: build-test` + `if: success()`，仅在 `push` tag `v*` 时运行。先校验 43 个归集文件齐全，再合并 8 份运行输出、打包总产物，最后用 `gh` 上传。

任一组合失败则 Release 不上传；`pull_request` 与 `workflow_dispatch` 只做构建校验。

每个 Release 含 **37 个资产**：32 个主产物 + 3 个 Windows 导入库 + `sysprobe-all-<tag>.zip` + `sysprobe-<tag>-results.txt`。总 zip 按 `<triplet>/` 分目录，内含全部产物、8 份 run 文件与合并总报告，一次下载即可拿全。

CI 内由 `GITHUB_TOKEN` 注入 `GH_TOKEN`（`permissions: contents: write`）；本地已配置的 `gh` 凭据可用于核查：

```bash
gh release view v0.1.0
```

## 许可

MIT，见 [LICENSE](LICENSE)。
