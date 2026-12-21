# CourseScheduler 成员 B 测试记录

初始模块测试：2026-12-16

最终集成复核：2026-12-21

测试范围：CSV Parser、Data Loader、独立 Validator、Output Writer、六组正式输出、无解输出、Windows 中文路径及独立编译运行。

## 1. 测试环境

- 语言标准：C++17
- 编译器：`g++.exe (Rev7, Built by MSYS2 project) 16.2.0`
- 操作系统环境：Windows / PowerShell
- 模块测试入口：`tests/test_member_b.cpp`
- 最终输出验收入口：`tests/test_submission_outputs.cpp`

## 2. 复现命令

在仓库根目录执行：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc `
  tests/test_member_b.cpp src/csv_reader.cpp `
  src/data_loader.cpp src/validator.cpp src/output_writer.cpp `
  -o test_member_b.exe

.\test_member_b.exe
```

测试运行结果：

```text
[PASS] CSV reader
[PASS] valid fixture loading
[PASS] teacher with no availability is valid input
[PASS] invalid input rejection
[PASS] independent validator
[PASS] output writer
[PASS] six provided dataset groups
[PASS] group01 example validate and write
Member B checks: 291, failed test groups: 0
```

## 3. 覆盖内容

### 3.1 CSV Parser

- 普通字段、未加引号字段的空白裁剪；
- 带逗号的引号字段、双引号转义、空字段；
- UTF-8 BOM、CRLF、空行；
- 未闭合引号、引号后非法字符；
- 错误表头、错误字段数、文件不存在；
- Windows 下通过 `std::filesystem::path` 读取包含中文文件名的文件。

### 3.2 Data Loader

合法数据：

- 五张表转换为 `DataSet` 的 vector、map、set；
- 填充 `courseIndex`、`classIndex`、`roomIndex`、`slotSet`、`teacherIds`、`teacherAvailability`、`coursesByTeacher`、`coursesByClass`；
- 某教师没有可用时段时仍可成功加载，并由后续 Solver 将其视为候选域为空的无解情形，而不是 CSV 格式错误。

非法数据：

- 缺少输入文件或目录；
- 错误表头、空数据表；
- 空课程编号、重复课程/班级/教室/时段编号；
- 非正整数学生人数或教室容量；
- 未知班级、未知教师可用记录、未知时段；
- 重复的教师—时段可用记录。

六组真实数据加载结果：

| 数据组 | 课程 | 班级 | 教室 | 时段 | 教师 | 可用记录 | 结果 |
|---|---:|---:|---:|---:|---:|---:|---|
| group01 | 8 | 3 | 3 | 6 | 4 | 18 | 通过 |
| group02 | 8 | 3 | 3 | 6 | 4 | 18 | 通过 |
| group03 | 8 | 4 | 2 | 5 | 3 | 10 | 通过 |
| group04 | 12 | 4 | 4 | 8 | 5 | 21 | 通过 |
| group05 | 15 | 5 | 3 | 9 | 6 | 24 | 通过 |
| group06 | 20 | 6 | 5 | 12 | 7 | 29 | 通过 |

### 3.3 独立 Validator

使用不依赖 Solver 内部状态的手写数据集验证：

- 合法课表通过且清空错误原因；
- H1：漏排、多项、重复课程、未知课程；
- H3：同一教师同一时段冲突；
- H4：同一班级同一时段冲突；
- H5：同一教室同一时段冲突；
- H6：教室容量小于班级人数；
- H7：教师在该时段不可用；
- 未知时段和未知教室；
- H2 由 `Schedule` 只保存课程、时段、教室编号保证：Validator 始终从课程编号读取原定教师和班级，不接受替换后的教师或班级。

`group01/schedule_示例.csv` 的 8 条人工示例也通过独立 Validator。

### 3.4 Output Writer

- 写入严格表头 `course_id,slot_id,room_id`；
- 即使输入 `Schedule` 顺序混乱，也按 `course_id` 升序输出；
- 自动创建输出文件的父目录；
- 无解时严格输出单行 `NO SOLUTION`，不包含表头或引号；
- 支持 CSV 特殊字段转义；
- 输出目录不可创建时返回 `false` 和明确错误。

## 4. 最终集成复核

复核基准为远端 `main` 提交 `4e4a234`。在 Windows PowerShell 和 G++ 16.2.0 下，使用 README 中的独立编译命令重新编译并运行：

| 检查项 | 结果 |
|---|---|
| 主程序 `scheduler.exe` 编译 | 通过，无警告 |
| `tests/test_member_b.cpp` | 291 checks，0 failed |
| `tests/test_submission_outputs.cpp` | 462 checks，0 failed |
| `tests/test_domains.cpp` | PASS |
| `tests/test_solver.cpp` | 6 个测试组全部通过 |
| `tests/test_solver_optimized.cpp` | 5 个测试组全部通过 |
| `tests/benchmark_solver.cpp` 编译 | 通过 |

## 5. 六组正式课表复核

使用同一个 `scheduler.exe` 将六组数据重新输出到临时目录，与仓库 `output/group01/schedule.csv` 至 `output/group06/schedule.csv` 比较，并重新按输入数据核查。

| 数据组 | 行数 | 严格格式 | 排序 | H1-H7 | 与已提交输出一致 |
|---|---:|---|---|---|---|
| group01 | 8 | 通过 | 通过 | 0 违规 | 通过 |
| group02 | 8 | 通过 | 通过 | 0 违规 | 通过 |
| group03 | 8 | 通过 | 通过 | 0 违规 | 通过 |
| group04 | 12 | 通过 | 通过 | 0 违规 | 通过 |
| group05 | 15 | 通过 | 通过 | 0 违规 | 通过 |
| group06 | 20 | 通过 | 通过 | 0 违规 | 通过 |

已提交课表由 `tests/test_submission_outputs.cpp` 独立读取，不调用 Solver。该测试检查固定表头、三列、空字段、行结束符一致性、排序、课程完整性、时段/教室存在性、教师可用时间、容量以及教师/班级/教室冲突。

Windows 工作区检出时 Git 可能把 LF 转换为 CRLF，因此该测试接受一致的 LF 或 CRLF，并拒绝混合换行或孤立 CR。重新运行 `scheduler.exe` 生成的输出与已提交文件在统一行结束符后逐字符一致。

## 6. 无解与中文路径复核

### 6.1 无解输出

以 `group01` 为基础，保留合法的课程、班级、教室和时段表，仅将 `teacher_availability.csv` 改为只有表头的空可用时间表。程序加载成功，但所有课程候选域为空。

实际结果：

- 退出码：`0`
- 标准错误流包含 `Result: NO SOLUTION`
- 输出文件字节严格为 `NO SOLUTION\n`
- 不包含表头、引号、BOM 或调试信息

### 6.2 Windows 中文路径

初始复核使用中文输入目录、中文输出目录和中文输出文件名时，旧版 `main.cpp` 直接使用窄字符 `argv`，实际以退出码 `5` 失败：

```text
Fatal error: filesystem error: Cannot convert character sequence: Illegal byte sequence
```

根因是模块层的 `std::filesystem::path` 已支持宽字符路径，但集成入口没有保留 Windows 的 Unicode 命令行参数。复核分支在 `main.cpp` 中改用 `GetCommandLineW` 和 `CommandLineToArgvW` 重新取得宽字符参数，再构造 `std::filesystem::path`；非 Windows 平台仍使用原有 `argv`。

修复后使用中文输入目录 `课程数据 第01组`、中文输出目录 `排课结果 目录` 和文件名 `最终课表.csv` 重新运行：

- 退出码：`0`
- 输出文件成功创建
- 内容与 `output/group01/schedule.csv` 一致
- 终端统计正常输出 `Result: SOLVED`

## 7. 测试计数与版本说明

- `291` 是 `tests/test_member_b.cpp` 自己维护的 `checkCount`，统计 8 个模块测试组中的显式检查。
- `462` 是最终新增的提交结果验收测试计数，按每组格式、排序和约束检查累加；换行校验对每个文件固定计为一项，因此 LF 和 CRLF 合法检出得到相同计数。它和 291 是不同测试入口，不能直接相加后当作同一套计数。
- 求解器测试使用 `assert` 并打印 PASS 测试组或 `All ... tests passed`，不以 `checks` 汇总。
- 经检查，Git 提交历史、README、docs 和 tests 中均不存在“511 项测试”的成员 B 版本；`tests/test_member_b.cpp` 自首次提交 `6cf533f` 起只有当前这一份，首次运行结果就是 291。因此没有遗漏的 511 项测试文件需要同步。

## 8. 当前状态

成员 B 模块、六组正式输出验证、无解输出和 Windows 中文路径均已完成最终复核。算法对比实验、正确性/复杂度分析和最终报告合并仍由成员 A 主导；成员 B 提供本记录、Word 分册和可复现验收命令。
