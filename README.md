# CourseScheduler

**小型院系自动排课系统（Small Department Course Scheduling System）**

基于 C++17 实现的自动排课系统。项目采用约束满足问题（Constraint Satisfaction Problem, CSP）建模，通过候选域生成、深度优先搜索（DFS）、回溯法（Backtracking）、最少剩余值启发式（MRV）和前向检查（Forward Checking），寻找满足全部硬约束的课程安排。

本项目为《计算机问题求解（上）》课程双人小组大作业。

---

## 1. Project Overview

### 1.1 Problem Description

在院系课程安排过程中，需要综合考虑教学任务、教师、班级、教室和可用时间段之间的约束关系。

本项目的目标是：

- 读取给定的五张 CSV 输入数据表。
- 为每项教学任务确定一个合法的时间段和教室。
- 保证教师、班级和教室之间不存在时间冲突。
- 满足教室容量和教师可用时间要求。
- 如果存在合法安排，输出完整的 `schedule.csv`。
- 如果不存在合法安排，输出 `NO SOLUTION`。

系统不修改教学任务原定的教师和班级，也不依赖预先写死的课程数量或资源编号。

### 1.2 Input Files

程序读取以下五张 CSV 文件：

| File | Description |
|---|---|
| `courses.csv` | 教学任务及其教师、班级信息 |
| `classes.csv` | 班级信息及学生人数 |
| `rooms.csv` | 教室编号及容量 |
| `slots.csv` | 可用教学时间段 |
| `teacher_availability.csv` | 教师可用时间记录 |

输入数据按组存放在 `data/` 目录中，目前提供六组测试数据。

---

## 2. Scheduling Constraints

系统将排课要求建模为硬约束（Hard Constraints）。

主要约束如下：

1. **Complete Assignment:** 每项教学任务必须恰好安排一次。
2. **Fixed Assignment:** 不得更换教学任务原定的教师和班级。
3. **Teacher Conflict:** 同一教师不能在同一时间段教授多门课程。
4. **Class Conflict:** 同一班级不能在同一时间段参加多门课程。
5. **Room Conflict:** 同一教室不能在同一时间段安排多门课程。
6. **Room Capacity:** 教室容量必须满足对应班级的学生人数。
7. **Teacher Availability:** 课程安排必须处于对应教师的可用时间段。

所有最终生成的课表均需要经过独立 Validator 检查。

---

## 3. Mathematical Model

本项目采用 CSP 模型：

\[
CSP=(X,D,\mathcal{C})
\]

其中：

- \(X\)：教学任务构成的变量集合。
- \(D\)：每项教学任务对应的候选安排集合。
- \(\mathcal{C}\)：排课过程中必须满足的约束集合。

对于第 \(i\) 项教学任务：

\[
X_i=(slot_i,room_i)
\]

其候选域为：

\[
D_i=\{(t,r)\mid t\text{ 和 }r\text{ 满足初始约束}\}
\]

初始候选域生成时，先排除：

- 教师不可用的时间段；
- 容量不足的教室。

搜索过程中进一步检查教师、班级和教室的时间冲突。

详细数学建模见：

- `docs/mathematical_model.md`
- `docs/02_csp_model.md`

---

## 4. Algorithm Design

### 4.1 Candidate Domain Generation

根据每项教学任务对应的教师、班级及可用资源，生成初始候选安排。

候选安排由以下两个部分组成：

\[
Candidate=(slotId,roomId)
\]

### 4.2 Depth-First Search (DFS)

采用深度优先搜索逐项安排教学任务。

每次尝试一个候选位置，检查当前资源占用情况，并递归安排下一项任务。

### 4.3 Backtracking

当某项安排导致后续无法形成完整合法课表时，撤销当前选择，恢复资源占用状态，并尝试其他候选位置。

### 4.4 Minimum Remaining Values (MRV)

动态计算尚未安排课程的当前合法候选数量。

优先选择剩余合法候选数量最少的课程：

\[
i^*=\arg\min_{i\in U}|D_i(S)|
\]

其中 \(U\) 为尚未安排的课程集合，\(D_i(S)\) 为当前搜索状态下的合法候选域。

### 4.5 Forward Checking

每次完成课程安排后，检查其他尚未安排的课程是否仍然存在合法候选位置。

如果某门未安排课程的候选域变为空集，则当前搜索分支不可能形成完整解，立即回溯。

### 4.6 Search Modes

求解器支持三种搜索模式：

| Mode | Description |
|---|---|
| `Baseline` | 按原始顺序进行 DFS 回溯 |
| `MRV` | 使用最少剩余值启发式选择课程 |
| `MRVForwardChecking` | 使用 MRV，并在每次安排后进行前向检查 |

三种模式用于比较不同搜索策略的搜索节点、候选检查、回溯次数及运行时间。

---

## 5. Project Architecture

```text
CourseScheduler/
├── data/
│   ├── group01/
│   ├── group02/
│   ├── group03/
│   ├── group04/
│   ├── group05/
│   └── group06/
│
├── docs/
│   ├── 02_csp_model.md
│   ├── 03_algorithm_design.md
│   ├── 04_test_plan_and_roles.md
│   ├── mathematical_model.md
│   ├── test_record_member_b.md
│   └── CourseScheduler_成员B验收报告草稿.docx
│
├── output/
│   ├── group01/schedule.csv
│   ├── group02/schedule.csv
│   ├── group03/schedule.csv
│   ├── group04/schedule.csv
│   ├── group05/schedule.csv
│   └── group06/schedule.csv
│
├── src/
│   ├── model.h
│   ├── csv_reader.h
│   ├── csv_reader.cpp
│   ├── data_loader.h
│   ├── data_loader.cpp
│   ├── solver.h
│   ├── solver.cpp
│   ├── validator.h
│   ├── validator.cpp
│   ├── output_writer.h
│   ├── output_writer.cpp
│   └── main.cpp
│
├── tests/
│   ├── test_domains.cpp
│   ├── test_member_b.cpp
│   ├── test_submission_outputs.cpp
│   ├── test_solver.cpp
│   ├── test_solver_optimized.cpp
│   └── benchmark_solver.cpp
│
├── .gitignore
└── README.md
```

### 5.1 Module Responsibilities

| Module | Responsibility |
|---|---|
| `model.h` | 公共数据结构及 DataSet、Schedule 定义 |
| `csv_reader` | CSV 文件解析 |
| `data_loader` | 五张输入表读取、类型转换、索引建立及输入检查 |
| `solver` | 候选域生成、DFS、回溯、MRV 和 Forward Checking |
| `validator` | 独立验证最终课表的硬约束 |
| `output_writer` | 结果排序及 CSV 文件输出 |
| `main.cpp` | 命令行入口及各模块集成 |

### 5.2 Data Flow

```text
Five CSV Input Files
         |
         v
    Data Loader
         |
         v
       DataSet
         |
         v
  Candidate Generation
         |
         v
  DFS + Backtracking
         |
         +---- MRV
         |
         +---- Forward Checking
         |
         v
      Schedule
         |
         v
 Independent Validator
         |
         +---- Valid Schedule
         |          |
         |          v
         |      schedule.csv
         |
         +---- No Solution
                    |
                    v
                NO SOLUTION
```

---

## 6. Development Progress

### Completed

- [x] 项目目录与基础架构
- [x] 排课问题 CSP 数学建模
- [x] 公共数据结构定义
- [x] CSV 文件读取与解析
- [x] 五张输入表加载
- [x] 输入数据合法性检查
- [x] 教师、班级、教室和时间段索引建立
- [x] 初始候选域生成
- [x] DFS 深度优先搜索
- [x] Backtracking 回溯与状态恢复
- [x] 教师、班级、教室冲突检查
- [x] MRV 动态变量选择
- [x] Forward Checking 前向检查
- [x] 搜索过程统计
- [x] 独立 Validator（H1-H7）
- [x] Output Writer
- [x] 正式 main.cpp 模块集成
- [x] 三种搜索模式测试
- [x] 六组真实输入数据求解

## 7. Build

### Requirements

- C++17 compatible compiler
- GCC / G++
- Windows PowerShell or compatible terminal

### Compile Main Program

在项目根目录执行：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic `
  src/main.cpp src/csv_reader.cpp src/data_loader.cpp `
  src/solver.cpp src/validator.cpp src/output_writer.cpp `
  -o scheduler.exe
```

---

## 8. Usage

程序采用以下命令行格式：

```text
scheduler <input_directory> <output_file>
```

例如，运行第一组数据：

```powershell
.\scheduler.exe data\group01 output\group01\schedule.csv
```

运行第六组数据：

```powershell
.\scheduler.exe data\group06 output\group06\schedule.csv
```

程序会自动：

1. 加载指定目录中的五张 CSV 文件。
2. 检查输入数据。
3. 生成课程候选域。
4. 使用 MRV + Forward Checking DFS 求解。
5. 对找到的课表进行独立合法性验证。
6. 将结果写入指定输出文件。
7. 在终端输出搜索统计和运行时间。

### Output Format

有解时：

```csv
course_id,slot_id,room_id
C01,T01,R01
C02,T02,R02
```

输出按 `course_id` 排序。

无解时：

```text
NO SOLUTION
```

无解输出文件严格只包含这一行，不包含表头或调试信息。

程序运行统计通过标准错误流输出，不写入 `schedule.csv`。

Windows 下命令行入口会从宽字符命令行读取参数，输入目录、输出目录和文件名均可包含中文或空格。

### Exit Codes

| Code | Meaning |
|---:|---|
| `0` | 正常完成并写出有解课表或无解结果 |
| `1` | 命令行参数数量错误 |
| `2` | 输入文件或数据格式错误 |
| `3` | 内部独立验证失败（正常发布版本不应出现） |
| `4` | 输出目录或输出文件写入失败 |
| `5` | 未预期的文件系统或运行时异常 |

---

## 9. Testing

### 9.1 Candidate Domain Tests

编译：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Isrc `
  tests/test_domains.cpp src/solver.cpp `
  -o domain_test.exe
```

运行：

```powershell
.\domain_test.exe
```

### 9.2 Member B Module Tests

编译：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc `
  tests/test_member_b.cpp src/csv_reader.cpp `
  src/data_loader.cpp src/validator.cpp src/output_writer.cpp `
  -o test_member_b.exe
```

运行：

```powershell
.\test_member_b.exe
```

### 9.3 Basic Solver Tests

编译：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Isrc `
  tests/test_solver.cpp src/solver.cpp `
  -o solver_test.exe
```

运行：

```powershell
.\solver_test.exe
```

### 9.4 Optimized Solver Tests

编译：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Isrc `
  tests/test_solver_optimized.cpp src/solver.cpp `
  -o solver_optimized_test.exe
```

运行：

```powershell
.\solver_optimized_test.exe
```

覆盖内容：

- 三种搜索策略的有解测试；
- 无解测试；
- 初始候选域为空的测试；
- 搜索状态恢复；
- 连续调用；
- 原有公共 `solve()` 接口兼容性。

### 9.5 Algorithm Benchmark

编译：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc `
  tests/benchmark_solver.cpp src/csv_reader.cpp `
  src/data_loader.cpp src/solver.cpp `
  src/validator.cpp src/output_writer.cpp `
  -o benchmark.exe
```

运行：

```powershell
.\benchmark.exe data\group01
```

实验对比：

- Baseline DFS
- MRV
- MRV + Forward Checking

记录 DFS 调用次数、候选检查次数、尝试安排次数、回溯次数、前向剪枝次数及平均求解时间。

### 9.6 Submission Output Acceptance Tests

依次运行六组数据并生成 `output/group01/schedule.csv` 至 `output/group06/schedule.csv` 后，可编译并运行提交结果验收测试：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc `
  tests/test_submission_outputs.cpp src/csv_reader.cpp `
  src/data_loader.cpp src/validator.cpp `
  -o submission_output_test.exe

.\submission_output_test.exe .
```

该测试独立检查六份已提交课表的表头、列数、统一换行、空字段、`course_id` 排序、任务完整性以及 H1-H7 硬约束，不调用 Solver。

---

## 10. Verification Results

当前项目代码快照已完成以下测试：

| Test | Result |
|---|---|
| 完整主程序编译 | PASS |
| Member B 模块测试 | 291 checks, 0 failures |
| 六组已提交课表验收测试 | 610 checks, 0 failures |
| Candidate Domain Tests | PASS |
| Basic Solver Tests | 6 test groups passed |
| Optimized Solver Tests | 5 test groups passed |
| Benchmark Compilation | PASS |
| 六组真实数据求解 | 6/6 solved |
| 独立 Validator | 六组生成结果均通过 |
| 重新运行与已提交课表比较 | 6/6 内容一致 |
| 合法输入无解输出 | 严格为单行 `NO SOLUTION` |
| Windows 中文输入/输出路径 | PASS |

六组真实数据的规模：

| Group | Courses | Classes | Rooms | Slots |
|---|---:|---:|---:|---:|
| group01 | 8 | 3 | 3 | 6 |
| group02 | 8 | 3 | 3 | 6 |
| group03 | 8 | 4 | 2 | 5 |
| group04 | 12 | 4 | 4 | 8 |
| group05 | 15 | 5 | 3 | 9 |
| group06 | 20 | 6 | 5 | 12 |

**Experimental Note:** The six provided datasets were solved without backtracking or forward-checking pruning in the current run. More constrained synthetic instances are used to test failure detection and pruning behavior. The benchmark results should be interpreted together with candidate-check counts and runtime, rather than DFS calls alone.

详细的成员 B 测试记录见：

`docs/test_record_member_b.md`

测试计数说明：`291` 是 `tests/test_member_b.cpp` 内部的 `checkCount`；`610` 是单独的已提交课表验收测试计数。求解器测试按 PASS 测试组报告，两者口径不同。Git 历史中不存在“511 项”的成员 B 测试版本，也没有第二份待同步的成员 B 测试文件。

---

## 11. Team Contributions

本项目由两名成员合作完成。

### Member A — Scheduling Algorithm and Integration

主要负责：

- CSP 排课模型与算法设计；
- 候选域生成；
- DFS 与 Backtracking；
- 教师、班级、教室冲突处理；
- MRV 启发式；
- Forward Checking；
- Solver 测试与算法对比；
- main.cpp 集成；
- 六组数据求解与系统联调；
- 算法分析及报告相关章节。

### Member B — Data Processing and Validation

主要负责：

- CSV Reader；
- Data Loader；
- 输入数据解析与合法性检查；
- 数据索引建立；
- 独立 Validator；
- Output Writer；
- 数据模块测试；
- 输出格式验证；
- 六组提交课表的独立复核；
- Windows 中文命令行路径修复与回归；
- 报告中数据处理、验证与输出模块相关章节。

双方共同完成：

- 系统接口协调；
- GitHub 分支协作；
- 模块集成；
- 系统测试；
- 最终报告审查与项目提交。

---

## 12. Development Environment

| Item | Configuration |
|---|---|
| Language | C++17 |
| Compiler | GCC / G++ |
| Editor | Visual Studio Code |
| Operating System | Windows |
| Version Control | Git |
| Repository Platform | GitHub |

No external third-party libraries are required.

---

## 13. Collaboration

Git branches:

- `main`: 稳定主分支。
- `feature/solver`: Member A，核心求解算法。
- `feature/data-loader`: Member B，数据处理、验证和输出。

开发完成后通过 Pull Request 将功能分支合并到 `main`。

---

**CourseScheduler — A Constraint-Based Automatic Course Scheduling System.**
