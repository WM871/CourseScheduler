# CourseScheduler 成员 B 测试记录

测试日期：2026-12-16

测试范围：CSV Parser、Data Loader、独立 Validator、Output Writer 及 `group01` 示例课表流水线。

## 1. 测试环境

- 语言标准：C++17
- 编译器：`g++.exe (Rev7, Built by MSYS2 project) 16.2.0`
- 操作系统环境：Windows / PowerShell
- 测试入口：`tests/test_member_b.cpp`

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

## 4. 当前集成状态

成员 B 负责的模块和单元/模块测试已经可独立编译运行。`group01` 示例课表能够完成“加载 → 独立验证 → 排序写出”的成员 B 侧流水线。

尚未完成的部分：

- 成员 A 负责的完整 `solve()`、MRV 与 Forward Checking；
- 双方共同负责的 `main.cpp` 命令行端到端集成；
- 求解器实际生成课表后的六组正式回归输出；
- 最终 Word 报告中成员 A 负责的算法、正确性、复杂度章节。

因此本记录不把人工示例课表当作程序求解结果，也不提前宣称端到端完成。
