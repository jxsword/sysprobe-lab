# sysprobe-lab 项目开发计划文档

## 0. 命名分层与设计约束

| 层级 | 命名 | 说明 |
|---|---|---|
| 仓库 / 项目 | **`sysprobe-lab`** | GitHub 仓库名、本地根目录名、CMake `project()` 名、Release 所属仓库 |
| 库组件 | `sysprobe` | 头文件、API 前缀、导出宏、target 名、产物前缀、artifact 名 |

仓库名与库组件名各自独立：CMake `project()` 使用 `sysprobe-lab`，四个 CMake target、头文件、API、导出宏、CI 资产名一律使用 `sysprobe`。CMake 不使用任何 `PROJECT_NAME` 派生变量，版本号由 CI/tag 传递。

---

## 1. 目标与范围

**一句话目标**：一个极简 C 项目，用 CMake 同时产出静态库、动态库、两个可执行文件，在 Windows/Linux/macOS × msvc/gcc/clang 下以 **8 个非笛卡尔积组合**（x64/arm64 仅 64 位、x86 承担 32 位；**arm 架构统一不构建 32 bit**）由 GitHub Actions 构建并运行测试，全部组合通过后上传 `sysprobe-lab` 仓库 Release。

**范围内**
- 库只暴露 2 个 C 函数：编译期 OS/架构/位宽信息、运行时 CPU 型号。
- CMake 单次配置同时产出 4 个产物；两个 exe 分别动态/静态链接同名库。
- GitHub Actions 矩阵构建 + CTest + 两阶段发布门禁 + `gh` 上传 Release。
- **运行结果证据链**：每组合生成运行输出文件，release job 合并为总报告，与全部二进制产物一起打包进总 zip。
- Git 仓库基础规范（.gitignore、README、LICENSE、tag 约定）。

**范围外**（明确不做）
- 不引入第三方依赖、不做包管理器发布、不做安装器、不做 GUI。
- 不做交叉编译产物的模拟运行（QEMU/Wine）；矩阵本身亦无交叉编译组合。
- 不做 CPU 特性检测（SIMD、核心数、频率），只取型号字符串。
- 不构建 arm 32 位：不引入 arm32 交叉工具链、armhf sysroot/multiarch、qemu-user。

---

## 2. 术语与产物定义

### 2.1 四个主产物（计数基准）

| 编号 | 产物 | CMake target | 典型文件名 |
|---|---|---|---|
| P1 | 静态库 | `sysprobe_static` | `libsysprobe_static.a` / `sysprobe_static.lib` |
| P2 | 动态库 | `sysprobe_shared` | `libsysprobe_shared.so` / `.dylib` / `sysprobe_shared.dll` |
| P3 | 动态链接可执行文件 | `sysprobe_dynamic`（链 P2） | `sysprobe_dynamic[.exe]` |
| P4 | 静态链接可执行文件 | `sysprobe_static_app`（链 P1） | `sysprobe_static_app[.exe]` |

**Windows 附加项**：P2 的导入库 `sysprobe_shared.lib` 随 DLL 同组上传（不占"4 个主产物"名额，但必须随附，否则动态 exe 无法复现链接）。Windows 组中 `kind=shared` 对应两个文件：`.dll` 为动态库本体、`.lib` 为导入库，二者以扩展名区分并共用同一命名前缀；43 文件校验与打包脚本据此识别。

**产物唯一命名规范**（前缀见 §0）：

```
sysprobe-<os>-<arch>-<bits>-<compiler>-<kind>.<ext>
例：sysprobe-linux-arm64-64-gcc-shared.so
    sysprobe-windows-x86-32-msvc-dynamic.exe
```

`kind` ∈ `static | shared | dynamic | static_app`；每组构件先归集到 `<build>/dist/<triplet>/` 再重命名打包。`<triplet> = <os>-<arch>-<bits>-<compiler>`。

### 2.2 附加交付物（不占 4 主产物名额）

| 交付物 | 命名 | 层级 |
|---|---|---|
| 逐组合运行结果 | `sysprobe-<triplet>-run.txt` | artifact 内 + 总 zip 内，**不**单独上传 Release |
| 合并结果报告 | `sysprobe-<tag>-results.txt`（例 `sysprobe-v0.1.0-results.txt`） | Release 资产 + 总 zip 根目录 |
| 总产物包 | `sysprobe-all-<tag>.zip`（例 `sysprobe-all-v0.1.0.zip`） | Release 资产 |

**Release 资产数 = 37**：32 个主产物（8×4）+ 3 个 Windows 导入库 + 1 个总 zip + 1 个合并结果报告。

### 2.3 总 zip 内部结构

```
sysprobe-all-v0.1.0.zip
├── sysprobe-v0.1.0-results.txt
├── windows-x64-64-msvc/
│   ├── sysprobe-windows-x64-64-msvc-static.lib
│   ├── sysprobe-windows-x64-64-msvc-shared.dll
│   ├── sysprobe-windows-x64-64-msvc-shared.lib     # 导入库
│   ├── sysprobe-windows-x64-64-msvc-dynamic.exe
│   ├── sysprobe-windows-x64-64-msvc-static_app.exe
│   └── sysprobe-windows-x64-64-msvc-run.txt
├── ...（其余 7 个 <triplet>/ 目录，结构相同）
└── macos-arm64-64-clang/
```

> 目录名用裸 `<triplet>`，文件名沿用 §2.1 命名规范，避免 `merge-multiple: true` 平铺时同名覆盖。zip 内共 44 个文件（43 个归集文件 + 1 份合并总报告）。

---

## 3. 需求拆解（WBS）

| ID | 模块 | 子需求 | 验收点 |
|---|---|---|---|
| R1 | 项目骨架 | 目录结构、CMakeLists、.gitignore、README、LICENSE | `cmake -S . -B build` 一次配置成功 |
| R2 | 公共头 | `include/sysprobe.h`，2 个 API、跨平台导出宏、`extern "C"` 保护 | 3 类编译器（msvc / gcc / clang）下 8 个组合均可编译 |
| R3 | 编译期检测 | 预定义宏判定 os / arch / bits，输出固定格式字符串 | 矩阵每个组合输出与 matrix 声明一致 |
| R4 | 运行时 CPU 型号 | 三平台各自取型号，失败回退 `"Unknown"` | 输出非空、无越界、无内存泄漏 |
| R5 | CMake 构建 | 同时产出 4 个产物，处理 Windows `.lib` 冲突、导出符号、RPATH、DLL 就位 | 一次 build 得到 4 个文件 |
| R6 | 可执行文件 | 两个 exe 调用 2 个函数并打印结果；目标名体现链接方式 | 两者输出一致（功能等价） |
| R7 | 测试 | CTest 覆盖两个 exe × 编译期信息/CPU 型号 | `ctest --output-on-failure` 全绿 |
| R8 | 矩阵 | 覆盖 3 OS × 3 编译器 × x64/arm64(64bit) / x86(32bit)，arm 架构无 32 位组合 | 每个组合有独立 job、独立 artifact；无 arm32 job |
| R9 | CI 门禁 | 两阶段：矩阵 job → release job，`needs` + `if: success()` | 任一组合失败则 Release 无新产物 |
| R10 | Release 上传 | 逐文件上传 4 产物，另附总 zip 与合并结果报告；先校验齐全再上传 | Release 资产数 = 37 |
| R11 | Git 管理 | `sysprobe-lab` 仓库的分支/tag/提交规范、Actions 权限声明 | tag `v*` 触发发布流水线 |
| R12 | 运行结果归集 | 矩阵 job 生成逐组合 run 文件并随 artifact 上传；release job 校验齐全后合并总报告、打入总 zip | 总报告含 8 段且每段 `consistency: PASS` |

---

## 4. 详细设计

### 4.1 目录结构

```
sysprobe-lab/
├── CMakeLists.txt
├── LICENSE                      # MIT
├── include/
│   └── sysprobe.h
├── src/
│   ├── sysprobe_build_info.c    # R3
│   ├── sysprobe_cpu_model.c     # R4
│   └── sysprobe_platform.h      # 内部宏收敛，隔离平台差异
├── app/
│   └── main.c                   # 两个 exe 共用同一份 main
├── tests/
│   └── CMakeLists.txt           # CTest 注册
├── .github/workflows/
│   └── build-release.yml
├── .gitignore
└── README.md
```

> 根目录为 `sysprobe-lab`，其下命名遵循 §0 命名分层。主 `CMakeLists.txt` 需 `include(CTest)` 并 `add_subdirectory(tests)` 以启用 CTest。矩阵无交叉编译组合，因此不存在 `cmake/` 目录与任何 toolchain 文件。CI 归集目录 `dist/`、打包 staging 目录与总 zip 均为构建期产物，不进源码目录树。

### 4.2 公共 API（恰好 2 个函数）

```c
/* 1) 编译期检测：写入 os/arch/bits(/compiler)，返回 0 成功，缓冲区不足返回非 0 */
int sysprobe_build_info(char *buf, size_t len);

/* 2) 运行时 CPU 型号：写入型号字符串；无法获取时写 "Unknown" 并返回非 0 */
int sysprobe_cpu_model(char *buf, size_t len);
```

约定：调用方提供缓冲区（建议 256B），函数内 `snprintf` 截断、不分配堆内存、线程安全、无全局状态。`build_info` 输出固定格式便于 CTest 与 CI 断言：

```
os=<windows|linux|macos>; arch=<x64|arm64|x86|arm>; bits=<32|64>; compiler=<msvc|gcc|clang>
```

`compiler` 为附加字段（不违反"2 个函数"），用于 CI 核对工具链是否走对。`arm` 是编译期识别枚举的兜底值，属 API 契约；矩阵不产生该值，也不对应任何构建产物。

**导出宏 `SYSPROBE_API`（Windows/MSVC 下三态）**：

| 编译对象 | 宏 | `SYSPROBE_API` |
|---|---|---|
| `sysprobe_shared` | `SYSPROBE_BUILD_SHARED` | `__declspec(dllexport)` |
| `sysprobe_dynamic` | `SYSPROBE_SHARED` | `__declspec(dllimport)` |
| `sysprobe_static` / `sysprobe_static_app` | `SYSPROBE_STATIC`（或两者皆不定义） | 空宏 |

静态链接路径必须落为空宏，否则头文件变 `dllimport`，MSVC 会去找 `__imp_sysprobe_build_info` 之类的符号而导致静态 exe 链接失败。GCC/Clang 下统一为 `__attribute__((visibility("default")))`，并设 `C_VISIBILITY_PRESET hidden`。不依赖 `CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS`（行为不可控）。

### 4.3 编译期检测规则（R3）

| 判定项 | 判定宏（优先级从上到下） | 输出值 |
|---|---|---|
| OS 1 | 先判 `__APPLE__ && __MACH__` | `macos` |
| OS 2 | 再判 `__linux__` | `linux` |
| OS 3 | 再判 `_WIN32` | `windows` |
| OS 兜底 | 无匹配 → `#error` | 编译失败（视为 CI 失败） |
| arch x64 | `_M_X64` / `__x86_64__` / `__amd64__` | `x64` |
| arch arm64 | `_M_ARM64` / `__aarch64__` / `_M_ARM64EC` | `arm64` |
| arch x86(32) | `_M_IX86` / `__i386__` / `__i686__` | `x86` |
| arch arm(32) | `_M_ARM` / `__arm__` | `arm`（仅识别兜底，不进矩阵、不触发 CI 构建） |
| bits | `UINTPTR_MAX` 或 `sizeof(void*)*8` | `32` / `64` |
| compiler | `_MSC_VER` → `__clang__` → `__GNUC__` | `msvc` / `clang` / `gcc` |

**关键坑**：MSVC 不定义 `__x86_64__`/`__aarch64__`，必须优先判 `_M_*` 系列；Clang 同时定义 `__GNUC__`，必须先判 clang。另加一致性静态断言：`x64`/`arm64` 必须 bits=64，`x86`/`arm` 必须 bits=32，不一致直接 `#error`；矩阵中仅 `x86` 分支会被 32 位触发。bits 判定使用 `<stdint.h>` 的 `UINTPTR_MAX`，断言用 C11 `_Static_assert`（`C_STANDARD 11` 已具备）；`sizeof(void*)*8` 仅作运行时兜底，不用于 `#if`/`#error`。

### 4.4 运行时 CPU 型号规则（R4）

| 平台 | 取值方式 | 回退链 |
|---|---|---|
| Windows x86/x64 | `__cpuid` leaf `0x80000002`–`0x80000004` 拼 brand string（MSVC `<intrin.h>`；clang-cl/gcc 用 `__get_cpuid` 兼容层） | 注册表 `CentralProcessor\0\ProcessorNameString` → `Unknown` |
| Windows arm64 | 注册表 `ProcessorNameString` 或 `GetNativeSystemInfo` | `Unknown` |
| Linux | 逐行读 `/proc/cpuinfo`，x86 取 `model name`，arm64 取 `Processor` / `Hardware` / `model name` | `getauxval`/`uname` → `Unknown` |
| macOS | `sysctlbyname("machdep.cpu.brand_string")` | `hw.model` → `hw.machine`（Apple Silicon 常见路径）→ `Unknown` |

统一后处理：去尾部换行/空格、折叠多余空白、按 `len` 截断、末尾补 `\0`；不 `malloc`。

### 4.5 CMake 设计（R5）

- `cmake_minimum_required(VERSION 3.20)`，**`project(sysprobe-lab VERSION 0.1.0 LANGUAGES C)`**，`C_STANDARD 11`。
- **两个库各自从源码编译**（`src/sysprobe_build_info.c`、`src/sysprobe_cpu_model.c` + `include/sysprobe.h`、`src/sysprobe_platform.h`），不使用 OBJECT 库复用：Windows 的 `dllexport`/`dllimport` 宏需按 target 区分，同一份 object 无法同时满足静/动态库的符号导出语义。`sysprobe_shared` 设 `POSITION_INDEPENDENT_CODE ON`（CMake 对 SHARED 已自动开启，可显式声明）。
- `project()` 名带连字符在 CMake 中合法，会派生 `sysprobe-lab_VERSION` 一类带连字符变量；本项目不使用任何 `PROJECT_NAME` 派生变量，版本号由 CI/tag 传递。`project()` 不产生同名 target，四个 target 名与输出名按 §0 与 §2.1 定义。
- **Windows `.lib` 冲突**（最容易踩）：静态库输出 `sysprobe_static.lib`、动态库导入库输出 `sysprobe_shared.lib`，靠 `OUTPUT_NAME` 区分，避免同名覆盖。
- 导出宏按 target 分配（见 §4.2）：`target_compile_definitions(sysprobe_shared PRIVATE SYSPROBE_BUILD_SHARED)`；`sysprobe_dynamic` 加 `SYSPROBE_SHARED`；`sysprobe_static` 与 `sysprobe_static_app` 加 `SYSPROBE_STATIC`。
- **CI 传入参数**：`SYSPROBE_TRIPLET` 与四个期望值通过 `-D` 注入，并在 CMakeLists 中以 `set(... CACHE STRING ...)` 声明、给本地构建默认值，避免未定义时输出目录含空段：
  `-DSYSPROBE_TRIPLET=<os>-<arch>-<bits>-<compiler>`（如 `windows-x64-64-msvc`）、
  `-DSYSPROBE_EXPECT_OS=...`、`-DSYSPROBE_EXPECT_ARCH=...`、`-DSYSPROBE_EXPECT_BITS=...`、`-DSYSPROBE_EXPECT_COMPILER=...`。
  `tests/CMakeLists.txt` 据此生成 CTest 断言（见 §4.6）。本地 `cmake -S . -B build` 不传这些参数时使用默认值，配置仍须成功。
- 输出归集：`CMAKE_ARCHIVE/LIBRARY/RUNTIME_OUTPUT_DIRECTORY` 统一到 `${CMAKE_BINARY_DIR}/dist/${SYSPROBE_TRIPLET}`，多配置生成器追加 `/$<CONFIG>`。
- Windows DLL 就位：`POST_BUILD` 把 `$<TARGET_FILE:sysprobe_shared>` 拷到 `$<TARGET_FILE_DIR:sysprobe_dynamic>`；归集步骤再把 4 个主产物、导入库与该 DLL 整体移入 `dist/<triplet>/`，保证生成 run 文件与运行时 exe 能找到 DLL。
- Linux/macOS RPATH：设 `BUILD_RPATH` 为 `$ORIGIN` / `@loader_path`，保证 P3 能找到同目录 `.so`/`.dylib`。
- 架构/位数控制参数（由 workflow matrix 的 `cmake_args` 注入，不在 CMakeLists 写死）：

  | 场景 | 参数 |
  |---|---|
  | Windows（VS generator，自动定位 MSVC 环境） | `-G "Visual Studio 18 2026"` 配 `-A x64` / `-A Win32` / `-A ARM64` |
  | Linux / macOS（单配置 generator） | `-DCMAKE_BUILD_TYPE=Release` |
  | Linux gcc 32bit（仅矩阵 #5） | `-DCMAKE_C_FLAGS=-m32` 与 `-DCMAKE_EXE_LINKER_FLAGS=-m32`、`-DCMAKE_SHARED_LINKER_FLAGS=-m32` + 安装 `gcc-multilib` |
  | macOS clang arch | `-DCMAKE_OSX_ARCHITECTURES=x86_64\|arm64` |

> 表中参数均为"在 64 位 runner 上选择目标架构"，与 runner 自身架构解耦；"cpu: 32 和 64bit"由编译器多目标能力满足，不要求 GitHub 提供 32 位 runner。Windows 行显式锁定 generator，`-A` 才生效且会自动定位镜像内的 MSVC 工具集，无需额外初始化脚本；Linux/macOS 用单配置 generator 并显式给 `CMAKE_BUILD_TYPE=Release`（`--config Release` 仅对多配置生成器有效）。`gcc-multilib` 仅在矩阵 #5 安装。矩阵不引入任何 **arm32 交叉工具链**（`gcc-arm-linux-gnueabihf` 等）、**armhf sysroot / multiarch**，也不需要 **qemu-user**；`CMAKE_TOOLCHAIN_FILE` 在本项目中不使用。

### 4.6 可执行文件与测试（R6/R7）

`app/main.c` 单一实现，打印两行：`build_info: ...` / `cpu_model: ...`，返回 0；两个 target 仅链接对象不同。

CTest 用例（共 4 个，两 exe × 两类断言）：

| 用例 | 断言 |
|---|---|
| `dynamic.build_info` / `static.build_info` | `PASS_REGULAR_EXPRESSION` 按 §4.5 传入的 `SYSPROBE_EXPECT_OS/-ARCH/-BITS/-COMPILER` 生成，校验 `os=` / `arch=` / `bits=` / `compiler=` 与 matrix 声明一致 |
| `dynamic.cpu_model` / `static.cpu_model` | `cpu_model:` 后字符串非空；`Unknown` 记为警告不判失败（避免 CI 偶发） |

另加一致性测试：两 exe 的 `build_info` 与 `cpu_model` 输出逐字相同，证明静/动态库行为等价。

**运行结果文件规范**：`sysprobe-<triplet>-run.txt` 由矩阵 job 在 `ctest` 通过后、于归集目录内显式运行两个 exe 捕获 stdout 生成（不解析 ctest 日志）：

```
=== sysprobe-windows-x64-64-msvc ===
configure/build/ctest: PASS
[sysprobe_dynamic]
build_info: os=windows; arch=x64; bits=64; compiler=msvc
cpu_model: <型号或 Unknown>
[sysprobe_static_app]
build_info: os=windows; arch=x64; bits=64; compiler=msvc
cpu_model: <型号或 Unknown>
consistency: PASS
```

> `cpu_model: Unknown` 按既有约定为警告不判失败。合并总报告 = 头部摘要（tag、commit、8/8 通过、生成时间）+ 8 段按 triplet 排序拼接。

---

## 5. 构建矩阵定义（R8）

| # | runner（官方标签） | os | compiler | arch | bits | 关键参数 | 原生运行测试 |
|---|---|---|---|---|---|---|---|
| 1 | `windows-latest` | windows | msvc | x64 | 64 | `-G "Visual Studio 18 2026" -A x64` | ✅ |
| 2 | `windows-latest` | windows | msvc | x86 | 32 | `-G "Visual Studio 18 2026" -A Win32`（WoW64） | ✅ |
| 3 | `windows-11-arm` | windows | msvc | arm64 | 64 | `-G "Visual Studio 18 2026" -A ARM64` | ✅ |
| 4 | `ubuntu-latest` | linux | gcc | x64 | 64 | `-DCMAKE_BUILD_TYPE=Release` | ✅ |
| 5 | `ubuntu-latest` | linux | gcc | x86 | 32 | `-DCMAKE_BUILD_TYPE=Release` + `-m32` 编译/链接 flags + `gcc-multilib` | ✅ |
| 6 | `ubuntu-24.04-arm` | linux | gcc | arm64 | 64 | `-DCMAKE_BUILD_TYPE=Release` | ✅ |
| 7 | `macos-15-intel` | macos | clang | x64 | 64 | `-DCMAKE_BUILD_TYPE=Release` + `CMAKE_OSX_ARCHITECTURES=x86_64` | ✅ |
| 8 | `macos-latest` | macos | clang | arm64 | 64 | `-DCMAKE_BUILD_TYPE=Release` + `CMAKE_OSX_ARCHITECTURES=arm64` | ✅ |

**标签别名与滚动指向**（README 记录，不单独进矩阵）：`windows-11-vs2026-arm` ≡ `windows-11-arm`（两者指向同一 `Windows11-VS2026-Arm64` 镜像）；`windows-2025` / `windows-2025-vs2026` ≡ `windows-latest`；`macos-26-intel` 可替 #7；`ubuntu-22.04-arm` / `ubuntu-26.04-arm` 可替 #6；`macos-15` / `macos-26` / `xcode-27` 可替 #8。

**规格与计费**：公共仓库标准 runner 免费且不受限制，统一 4 CPU / 16 GB / 14 GB（macOS Intel 4 CPU / 14 GB；macOS arm64 3(M1) / 7 GB）；私有仓库 Linux/Windows 为 2 CPU / 8 GB 并按分钟计费。本项目编译量极小，两种规格均够用；建议仓库设为 public。

**平台现实约束**
- **arm 架构统一不构建 32 bit**：arm64 天然 64 位；`arm`(32) 仅保留 §4.3 的宏识别分支，不进矩阵、不装交叉工具链、不产出资产。据此，32 位组合全部为 x86 多目标编译。
- 官方标准 runner 架构列只有 x64 / arm64 / Intel / arm64，**无 32 位架构 runner**；32bit 是在 x64 runner 上做多目标编译（MSVC `-A Win32` + WoW64 运行，GCC `-m32` + multilib），由 §4.5 的 `cmake_args` 注入，不依赖 32 位机器。
- macOS 自 10.15 起无 32 位目标 → 仅 64 位组合；官方 Intel 标签为 `macos-15-intel` / `macos-26-intel`。
- Windows ARM64 由 `windows-11-arm` 原生覆盖（镜像为 Windows 11 VS2026 Arm64，自带 VS2026 ARM64/ARM64EC 工具链与 CMake 4.4.2，与 3.20 下限兼容），**矩阵无交叉编译组合**，无需 QEMU/Wine，也无 build-only 例外。
- `strategy.fail-fast: false`，单组合失败不掩盖其余诊断，且不影响 `needs` 门禁。

---

## 6. GitHub Actions 设计（R9/R10/R11/R12）

**两阶段流水线**，文件 `.github/workflows/build-release.yml`：

```yaml
on:
  push:
    tags: ['v*']        # 自动发布
  pull_request:          # 仅 job A
  workflow_dispatch:     # 仅 job A
```

```
job A: build-test (matrix, fail-fast: false)
  checkout → 按 matrix 条件安装工具链（仅 #5 装 gcc-multilib）
  → cmake configure：§4.5 表参数 + -DSYSPROBE_TRIPLET / -DSYSPROBE_EXPECT_*
  → cmake --build --config Release
  → ctest -C Release --output-on-failure
  → 归集：4 主产物 + 导入库(+ Windows DLL) 按 §2.1 重命名，整体移入 dist/<triplet>/
  → 在归集目录内显式运行两个 exe 捕获 stdout，生成 sysprobe-<triplet>-run.txt
    （Windows 组此时 DLL 与 exe 同目录）
  → actions/upload-artifact，name = sysprobe-<triplet>，path = dist/<triplet>/，
    if-no-files-found: error，retention-days 设合理值

job B: release
    needs: build-test
    if: success() && startsWith(github.ref, 'refs/tags/v')
    permissions:
      contents: write
    env:
      GH_TOKEN: ${{ github.token }}
    steps:
      - uses: actions/download-artifact@v4
        with:
          pattern: sysprobe-*
          merge-multiple: true
          path: dist
      - name: Verify artifacts
        run: |
          # 逐组合检查 4 主产物 + 1 run 文件(+ Windows 导入库)
          # 共 43 个文件齐全且非空，缺一即 exit 1
          # 并校验每段 consistency: PASS
      - name: Merge run reports
        run: |
          # 合并 8 份 run 文件 → sysprobe-<tag>-results.txt
      - name: Package all artifacts
        run: |
          # 在独立 staging 目录按 <triplet>/ 分目录组织 43 个文件
          # 根目录加总报告 → sysprobe-all-<tag>.zip（zip 内 44 个文件）
      - name: Upload to Release
        run: |
          # 从 dist/ 排除 8 份 *-run.txt 后的 35 个二进制文件
          # find dist -maxdepth 1 -type f ! -name '*-run.txt'
          if gh release view "$GITHUB_REF_NAME" >/dev/null 2>&1; then
            gh release upload "$GITHUB_REF_NAME" <文件列表> --clobber
          else
            gh release create "$GITHUB_REF_NAME" <文件列表> --generate-notes
          fi
```

使用的 action（checkout / upload-artifact / download-artifact）取支持 arm64 runner 的当前 v4 及以上版本。合并发生在 job B 内、校验之后、上传之前；打包用独立 staging 目录，不把目录路径传给 `gh`；不新增 job，两阶段结构与 `needs` + `if: success()` 门禁如上。

**门禁语义**：`needs: build-test` 表示**所有**矩阵 job 成功才进入 job B；`if: success()` 再加显式保险；`fail-fast: false` 不影响门禁但保留全量诊断信息。任一组合 configure/build/ctest 失败 → job B 被跳过 → Release 零上传，严格满足"所有组合的代码运行测试通过后再上传"。

**`gh` 凭据**：CI 内由 `GITHUB_TOKEN` 注入（`GH_TOKEN: ${{ github.token }}`），workflow 声明 `permissions: contents: write`（`gh release create/upload` 必需）。用户本地已配置的 gh 凭据仅用于人工核查或补传 Release 资产，不参与 CI。

**触发方式**：`push` tag `v*`（自动发布）+ `pull_request`/`workflow_dispatch`（只跑 job A，不上传），避免非发布分支误传。发布目标为 **`sysprobe-lab` 仓库的 Release**。

**Git 规范**：`sysprobe-lab` 仓库 `main` 受保护、PR 触发构建校验、版本号与 tag 一致（v0.1.0 ↔ `project(VERSION 0.1.0)`）、`.gitignore` 排除 `build*/`、`dist/`、IDE 文件、`LICENSE` 为 MIT；README 写明本地构建命令、矩阵表、产物清单、命名分层约定、别名与滚动指向、运行结果证据链与 Release 门禁逻辑。

---

## 7. 验收标准（Definition of Done）

1. 8 个矩阵组合**全部原生** `configure → build → ctest` 通过，无 build-only 例外、无交叉编译产物混入 Release。
2. 每组恰好产出 4 个主产物，Windows 组附带导入库；另每组合 1 份 run 文件；文件名符合 `sysprobe-<os>-<arch>-<bits>-<compiler>-<kind>`。
3. 每个 exe 运行输出的 `os/arch/bits/compiler` 与该 job 的 matrix 声明逐项一致。
4. `sysprobe_dynamic` 与 `sysprobe_static_app` 输出逐字一致。
5. 四个 CMake target 名与 §0 / §2.1 定义一致；Windows 静态链接 exe 能链接通过（导出宏三态生效）。
6. 在临时 tag 上人为制造一个矩阵组合失败时，Release job 被跳过、无新资产上传（门禁可验证），验证后清理临时 tag。
7. 单个 Release 资产数 = **37**（32 主产物 + 3 导入库 + 1 总 zip + 1 合并报告），无覆盖、无缺失；逐组合 run 文件不单独作为资产。
8. Release 资产中**不存在** `arch=arm`（或 `arm32`）且 `bits=32` 的产物；32 位资产仅来自 #2 `windows-x86-32-msvc-*` 与 #5 `linux-x86-32-gcc-*` 两组。
9. 总 zip 解压后含 8 个 `<triplet>/` 目录，每目录 4 主产物 + 该组合 run 文件（Windows 另含导入库），根目录含合并总报告；总报告 8 段齐全且 `consistency: PASS`。

---

## 8. 风险与限制

| 风险 | 影响 | 应对 |
|---|---|---|
| 32 位仅覆盖 x86，arm 架构无 32 位组合 | 矩阵非全维度笛卡尔积 | §1/§3/§5 显式声明，README 标注"32bit = x86 多目标编译，arm 架构统一不构建 32 bit"，不作为需求缺口 |
| 滚动标签漂移（`*-latest` 指向的镜像会随官方迁移变化） | 工具链版本不固定，长期复现性下降 | 矩阵默认保留 latest；README 记录别名表，需要完全锁定时一行替换为 `windows-2025` / `macos-15-intel` 等固定标签 |
| 私有仓库分钟计费与倍率 | 8 组合矩阵产生成本 | 建议仓库设为 public（标准 runner 免费无限）；功能与门禁不受可见性影响 |
| Windows 静态库与 DLL 导入库同名 | 静/动态产物互相覆盖 | `OUTPUT_NAME` 强制区分 |
| Windows 头文件误用 `dllimport` | 静态链接 exe 解析 `__imp_` 符号失败 | §4.2 三态宏按 target 分配，两库各自从源码编译，不用 OBJECT 复用 |
| `merge-multiple: true` 平铺时同名覆盖 | run 文件或产物互相覆盖，zip 内缺件 | 所有文件名强制带 `<triplet>` 前缀，zip 内再用 `<triplet>/` 分目录，双重隔离；job B 校验 43 个文件齐全非空 |
| 附加资产与"4 产物"计数口径混淆 | 验收误判为多产出/漏产出 | §2 明确"4 个主产物"为计数基准，总 zip / 合并报告 / run 文件列为附加交付物，不占名额 |
| Apple Silicon / ARM Linux `brand_string` 缺失 | CPU 型号为 Unknown | 多级回退链；测试降级为警告 |
| 多配置生成器输出路径带 `Release/`（仅 Windows VS generator） | CI 归集漏文件 | 输出目录追加 `$<CONFIG>`，归集脚本按 `dist/` 递归收集；Linux/macOS 单配置由 `CMAKE_BUILD_TYPE=Release` 固定 |
| `gh release create` 重复触发 | 资产重复/报错 | 先 `gh release view` 判定，不存在则 create，已存在则 `gh release upload --clobber`；上传集合排除 8 份 run 文件，只用 35 个二进制的显式清单 |
| `project()` 名含连字符派生带 `-` 变量 | 误用派生变量易出错 | 禁用 `PROJECT_NAME` 派生变量，版本由 tag 传递 |

---

## 9. 实施清单

1. 按 §2 与 §5 锁定产物命名与构建矩阵。
2. 在 `sysprobe-lab/` 下落地 R1/R2 骨架与 `CMakeLists.txt`（`project(sysprobe-lab ...)`、四个 target 名见 §2.1、两库各自从源码编译、三态导出宏、`include(CTest)` 与 `add_subdirectory(tests)`、`SYSPROBE_TRIPLET` / `SYSPROBE_EXPECT_*` cache 变量），同时落地 `LICENSE`（MIT），本机验证一次 4 产物；不创建 `cmake/` 目录、不装 arm32 交叉工具链 / armhf multiarch / qemu-user。
3. 落地 R3/R4 平台分支，补 R7 测试（`SYSPROBE_EXPECT_*` 驱动的断言）与 run 文件生成逻辑。
4. 编写 workflow，按 §4.5 锁定 generator、条件化工具链安装与上传集合，先以 `workflow_dispatch` 空跑 job A 全 8 组合。
5. 在临时 tag 上校验门禁（故意制造失败）并清理 → 打 `v0.1.0` tag，自动触发 job B → 核对 37 个资产、总 zip 解压结构、合并报告 8 段。
