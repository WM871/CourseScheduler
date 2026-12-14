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
│   ├── solver.h          # 求解器接口与候选域定义
│   ├── solver.cpp        # 排课算法实现
│   └── main.cpp          # 程序入口
├── tests/
│   └── test_domains.cpp  # 候选域生成测试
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
- [ ] 完整数据加载与合法性检查
- [ ] DFS 回溯求解
- [ ] MRV 启发式搜索
- [ ] Forward Checking
- [ ] 课表验证与输出
- [ ] 六组数据完整测试

## Build

编译主程序：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra src/*.cpp -o scheduler.exe
```

## Test

编译候选域测试程序：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Isrc tests/test_domains.cpp src/solver.cpp -o domain_test.exe
```

运行测试：

```powershell
.\domain_test.exe
```

## Usage

计划采用以下命令行接口：

```text
scheduler <input_directory> <output_file>
```

完整求解器实现后，可通过指定输入数据目录与输出文件路径进行排课。

## Collaboration

- `main`：公共基础代码与稳定版本。
- `feature/solver`：成员 A，负责核心排课算法。
- `feature/data-loader`：成员 B，负责数据加载、校验与结果输出。

## Environment

- Language: C++17
- Compiler: GCC / G++
- Editor: Visual Studio Code
- Version Control: Git & GitHub