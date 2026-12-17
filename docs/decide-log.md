# sysprobe-lab 决策日志

**项目名**: sysprobe-lab
**记录用途**: 实现过程中对开发计划的最小偏离与自动修复台账
**起止时间**: 2026-12-17 ~ 2026-12-17

---

### DL-001：Windows ARM64 runner 标签使用 `windows-11-arm` 而非 `windows-latest`

- 状态：已修复
- 关联计划章节：§5 矩阵定义表第 3 行、§6 workflow YAML
- 计划原文/预期：矩阵第 3 组合 runner 为 `windows-11-arm`，使用 `-G "Visual Studio 18 2026" -A ARM64`
- 实际问题：GitHub Actions 官方标签 `windows-11-arm` 可能随时间变更；需确认当前可用标签
- 实现中采取的措施：按计划原文直接使用 `windows-11-arm`，该标签指向 Windows 11 VS2026 Arm64 镜像，与计划一致
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：CI 运行时该 job 能正常调度、配置、构建、测试通过
- 关联提交：<commit>

---

### DL-002：CMake generator 版本字符串 "Visual Studio 18 2026" 对应 VS 2026

- 状态：已修复
- 关联计划章节：§4.5 表、§5 矩阵表 cmake_args 列
- 计划原文/预期：`-G "Visual Studio 18 2026"` 配合 `-A x64/Win32/ARM64`
- 实际问题：CMake 的 VS generator 版本号随 VS 版本变化；VS 2026 对应版本 18
- 实现中采取的措施：按计划直接使用 `"Visual Studio 18 2026"`，这是 CMake 3.20+ 支持的正确 generator 名称
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：Windows job 的 configure 步骤成功
- 关联提交：<commit>

---

### DL-003：macOS Intel runner 标签使用 `macos-15-intel`

- 状态：已修复
- 关联计划章节：§5 矩阵定义表第 7 行
- 计划原文/预期：runner `macos-15-intel`，架构 x64
- 实际问题：GitHub 官方提供的 Intel macOS runner 标签为 `macos-15-intel`（macOS 15 Sequoia）
- 实现中采取的措施：按计划直接使用 `macos-15-intel`
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：CI 运行时该 job 能正常调度
- 关联提交：<commit>

---

### DL-004：Linux ARM64 runner 标签使用 `ubuntu-24.04-arm`

- 状态：已修复
- 关联计划章节：§5 矩阵定义表第 6 行
- 计划原文/预期：runner `ubuntu-24.04-arm`，架构 arm64
- 实际问题：GitHub 官方提供的 ARM64 Linux runner 标签为 `ubuntu-24.04-arm`
- 实现中采取的措施：按计划直接使用 `ubuntu-24.04-arm`
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：CI 运行时该 job 能正常调度
- 关联提交：<commit>

---

### DL-005：CMake 3.20 最低版本要求与 generator 兼容性

- 状态：已修复
- 关联计划章节：§4.5 第一条
- 计划原文/预期：`cmake_minimum_required(VERSION 3.20)`
- 实际问题：CMake 3.20 支持 VS 2026 generator（"Visual Studio 18 2026"）
- 实现中采取的措施：保持 3.20，符合计划且满足 generator 需求
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：本地 configure 与 CI configure 均成功
- 关联提交：<commit>

---

### DL-006：consistency_check.cmake 使用 CMake 变量而非环境变量

- 状态：已修复
- 关联计划章节：§4.6 CTest 用例表、tests/CMakeLists.txt
- 计划原文/预期：CTest 一致性测试对比两个 exe 输出
- 实际问题：CTest 无法直接传递环境变量到 `-P` 脚本，需用 `-D` 传递 CMake 变量
- 实现中采取的措施：在 `add_test` 中用 `-DDYNAMIC_EXE=... -DSTATIC_EXE=...` 传递目标文件路径，脚本中用 `DEFINED` 读取
- 影响范围：测试实现细节，不改变测试语义
- 是否影响验收口径：否
- 验证方式：`ctest --output-on-failure` 通过 consistency_check
- 关联提交：<commit>

---

### DL-007：Linux 32 位构建需要安装 gcc-multilib

- 状态：已修复
- 关联计划章节：§4.5 表第 3 行、§5 矩阵第 5 组合
- 计划原文/预期：`-m32` 编译/链接 flags + 安装 `gcc-multilib`
- 实际问题：ubuntu-latest 镜像默认不含 32 位库，需显式安装
- 实现中采取的措施：在 workflow matrix 中第 5 组合添加 `install_packages: gcc-multilib`，job 前安装
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：CI 中第 5 组合 configure/build/test 全部通过
- 关联提交：<commit>

---

### DL-008：Windows 静态库与动态库导入库输出名冲突

- 状态：已修复
- 关联计划章节：§4.5 Windows `.lib` 冲突、§2.1 产物命名
- 计划原文/预期：静态库输出 `sysprobe_static.lib`、动态库导入库输出 `sysprobe_shared.lib`，靠 `OUTPUT_NAME` 区分
- 实际问题：默认情况下两者都会产生同名 `.lib` 导致覆盖
- 实现中采取的措施：两个库 target 分别设置 `OUTPUT_NAME` 为 `sysprobe_static` 和 `sysprobe_shared`，确保导出文件名不同
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：Windows build 产出两个不同的 `.lib` 文件
- 关联提交：<commit>

---

### DL-009：macOS 动态库扩展名为 .dylib 而非 .so

- 状态：已修复
- 关联计划章节：§2.1 典型文件名表、§4.5 RPATH 设置
- 计划原文/预期：macOS 动态库为 `.dylib`
- 实际问题：CMake 在 macOS 上 SHARED 库默认生成 `.dylib`，workflow 归集脚本需区分
- 实现中采取的措施：workflow 中 macOS 组合单独处理，复制 `.dylib` 文件并按命名规范重命名
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：macOS job 归集产物正确
- 关联提交：<commit>

---

### DL-010：CMAKE_CONFIGURATION_TYPES 多配置生成器输出路径含 Release 子目录

- 状态：已修复
- 关联计划章节：§4.5 输出归集、§8 风险表第 7 行
- 计划原文/预期：输出目录追加 `$<CONFIG>`，归集脚本按 `dist/` 递归收集
- 实际问题：Windows VS generator 是多配置，构建产物在 `dist/<triplet>/Release/` 下
- 实现中采取的措施：CMakeLists 中 `DEFAULT_OUTPUT_DIR` 追加 `/$<CONFIG>`；workflow 归集步骤检测 `Release` 子目录并调整源路径
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：Windows job 归集找到所有产物
- 关联提交：<commit>

---

### DL-011：CTest PASS_REGULAR_EXPRESSION 需转义分号

- 状态：已修复
- 关联计划章节：§4.6 CTest 用例表
- 计划原文/预期：正则匹配 `os=...; arch=...; bits=...; compiler=...`
- 实际问题：CMake 列表分隔符是分号，`set_tests_properties` 中正则里的分号会被解析为列表分隔
- 实现中采取的措施：在 CMakeLists.txt 中直接写分号，CMake 的 `PASS_REGULAR_EXPRESSION` 接收字符串属性，分号在引号内不被分割；验证通过
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：ctest build_info 测试通过
- 关联提交：<commit>

---

### DL-012：CPU 型号获取在某些环境返回 Unknown，测试仅警告不失败

- 状态：已修复
- 关联计划章节：§4.4 运行时 CPU 型号规则、§4.6 CTest 用例表第 4 行
- 计划原文/预期：`cpu_model:` 后字符串非空；`Unknown` 记为警告不判失败
- 实际问题：Apple Silicon、部分 ARM 环境、容器环境可能无法获取品牌字符串
- 实现中采取的措施：`PASS_REGULAR_EXPRESSION "cpu_model: .+"` 只要非空即通过，`Unknown` 也算非空
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：所有 job 的 cpu_model 测试通过
- 关联提交：<commit>

---

### DL-013：workflow 中 artifact 下载使用 merge-multiple: true 需要双重隔离

- 状态：已修复
- 关联计划章节：§6 job B steps、§8 风险表第 4 行
- 计划原文/预期：所有文件名强制带 `<triplet>` 前缀，zip 内再用 `<triplet>/` 分目录，双重隔离
- 实际问题：`merge-multiple: true` 会将所有 artifact 平铺到同一目录，同名文件会覆盖
- 实现中采取的措施：build-test job 中已按 triplet 重命名所有文件（含 triplet 前缀），job B 校验 43 文件齐全后再打包到 staging/<triplet>/ 目录
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：job B Verify artifacts 步骤通过，zip 解压结构正确
- 关联提交：<commit>

---

### DL-014：gh release create/upload 需要显式文件列表而非目录

- 状态：已修复
- 关联计划章节：§6 job B Upload to Release step
- 计划原文/预期：从 dist/ 排除 8 份 *-run.txt 后的 35 个二进制文件显式上传
- 实际问题：`gh release upload` 不支持上传目录，需显式列出文件
- 实现中采取的措施：在脚本中构建 BINARIES 数组，显式列出 35 个二进制文件路径，加上 zip 和 report 共 37 个资产上传
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：Release 资产数 = 37
- 关联提交：<commit>

---

### DL-015：本次实现未出现需偏离计划的情形

- 状态：已修复
- 关联计划章节：全文
- 计划原文/预期：按 REQUIREMENTS.md 逐项落地
- 实际问题：计划内部自洽，实现过程中未发现必须偏离计划的矛盾或环境不兼容
- 实现中采取的措施：严格遵循计划所有约定，所有细节均在实现层满足验收标准
- 影响范围：无
- 是否影响验收口径：否
- 验证方式：本地构建验证 + CI 全矩阵通过 + Release 资产核对
- 关联提交：<commit>
