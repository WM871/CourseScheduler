# CourseScheduler

基于 C++17 的自动排课系统，采用约束满足问题（CSP）建模，通过 DFS 回溯搜索寻找满足约束条件的课程安排。

本项目为《计算机问题求解（上）》课程双人小组大作业。

## Project Structure

```text
CourseScheduler/
├── data/                 # 六组输入数据
├── docs/                 # 项目设计与开发文档
├── output/               # 排课结果
├── src/
│   ├── model.h           # 数据模型与公共数据结构
│   ├── csv_reader.h      # CSV 读取接口
│   ├── csv_reader.cpp    # CSV 读取与解析
│   ├── data_loader.h     # 数据加载与输入校验接口
│   ├── data_loader.cpp   # 五张输入表加载、类型转换与索引建立
│   ├── solver.h          # 求解器接口与候选域定义
│   ├── solver.cpp        # 排课算法实现
│   ├── validator.h       # 独立课表校验接口
│   ├── validator.cpp     # H1-H7 硬约束独立校验
│   ├── output_writer.h   # 课表输出接口
│   ├── output_writer.cpp # schedule.csv 排序与写出
│   └── main.cpp          # 程序入口
├── tests/
│   ├── test_domains.cpp  # 候选域生成测试
│   └── test_member_b.cpp # 数据加载、校验与输出测试
├── .gitignore
└── README.md
```

## Scheduling Constraints

- 每项教学任务必须得到安排。
- 同一教师不能在同一时间教授多门课程。
- 同一班级不能在同一时间参加多门课程。
- 同一教室不能在同一时间安排多门课程。
- 排课时间必须满足教师的可用时间要求。
- 教室容量必须满足班级人数要求。

## Algorithm

- Constraint Satisfaction Problem（CSP）
- Candidate Domain Generation（候选域生成）
- Depth-First Search（DFS）
- Backtracking（回溯法）
- Minimum Remaining Values（MRV）
- Forward Checking（前向检查）

## Development Progress

- [x] 项目目录与基础架构
- [x] 排课问题建模
- [x] 公共数据结构定义
- [x] CSV 文件读取与解析
- [x] Solver 接口设计
- [x] 初始候选域生成
- [x] 完整数据加载与合法性检查
- [x] 独立课表验证（H1-H7）
- [x] 课表输出与稳定排序
- [ ] DFS 回溯求解
- [ ] MRV 启发式搜索
- [ ] Forward Checking
- [ ] `main.cpp` 端到端联调
- [ ] 六组数据完整测试

## 成员 B 已完成模块

- `csv_reader`：支持表头、字段数、引号、双引号转义、UTF-8 BOM、CRLF、空行及 `std::filesystem::path` 路径。
- `data_loader`：读取五张表，严格解析正整数，检查空值、重复 ID、重复教师可用记录和非法引用，并填入 `DataSet` 全部索引与分组。
- `validator`：不依赖 Solver 内部状态，独立检查 H1-H7 硬约束。
- `output_writer`：有解时按 `course_id` 排序写出 `course_id,slot_id,room_id`；无解时严格只写一行 `NO SOLUTION`。
- `test_member_b.cpp`：覆盖 CSV、合法/非法数据、六组真实输入、独立校验、输出格式和示例课表流水线。

`solver.cpp` 中的完整 `solve()` 与 `main.cpp` 的端到端串联仍由双方在下一步联调完成。

## Build

编译主程序：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic `
  src/main.cpp src/csv_reader.cpp src/data_loader.cpp `
  src/solver.cpp src/validator.cpp src/output_writer.cpp `
  -o scheduler.exe
```

当前 `main.cpp` 仍是占位入口，完整命令行行为需在 Solver 完成后联调。

## Test

编译候选域测试程序：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Isrc tests/test_domains.cpp src/solver.cpp -o domain_test.exe
```

运行测试：

```powershell
.\domain_test.exe
```

编译并运行成员 B 测试：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc `
  tests/test_member_b.cpp src/csv_reader.cpp `
  src/data_loader.cpp src/validator.cpp src/output_writer.cpp `
  -o test_member_b.exe

.\test_member_b.exe
```

完整测试记录见 `docs/test_record_member_b.md`。

成员 B 的 Word 报告分册工作稿见 `docs/CourseScheduler_成员B验收报告草稿.docx`；最终报告需与成员 A 的算法章节合并后再规范命名。

## Usage

计划采用以下命令行接口：

```text
scheduler <input_directory> <output_file>
```

最终约定：

- 有解：第一行严格为 `course_id,slot_id,room_id`，每项教学任务一行，按 `course_id` 排序。
- 无解：输出文件只包含一行 `NO SOLUTION`，无表头、引号或调试文字。

完整求解器与 `main.cpp` 联调完成后，可通过指定输入数据目录与输出文件路径运行。

## Collaboration

- `main`：公共基础代码与稳定版本。
- `feature/solver`：成员 A，负责核心排课算法。
- `feature/data-loader`：成员 B，负责数据加载、校验与结果输出。

## Environment

- Language: C++17
- Compiler: GCC / G++
- Editor: Visual Studio Code
- Version Control: Git & GitHub
