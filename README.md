# CourseScheduler — 小型院系自动排课系统

《计算机问题求解（上）》课程(GBU)大作业。C++17 命令行程序，使用 CSP、DFS 回溯、MRV 与 Forward Checking，寻找任意满足 H1–H7 的合法课表，不更换原教师和班级。所有编号与规模从输入动态读取。

## 目录
- `src/`：完整 C++ 源代码（数据模型、CSV、Data Loader、Solver、独立 Validator、Output Writer、命令行入口）。
- `data/group01`–`data/group06`：六组原始输入（group01 另有验证用示例课表）。
- `output/group01`–`output/group06`：正式求解产物，各一份 schedule.csv。
- `tests/`：候选域、模块、求解器、优化、提交输出验收与 benchmark。
- `experiments/`：D9 六组原始算法对比记录。
- `docs/`：最终测试记录。

## 编译运行（Windows PowerShell）

需要支持 C++17 的 GCC/G++，例如 MSYS2 UCRT64；确保 g++ 在 PATH 中。在解压后的大作业文件夹根目录运行：

```powershell
g++ --version
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic src/main.cpp src/csv_reader.cpp src/data_loader.cpp src/solver.cpp src/validator.cpp src/output_writer.cpp -o scheduler.exe -lshell32
.\scheduler.exe "data\group01" "output\group01\schedule.csv"
```

Windows 使用系统 Shell32 API 读取 Unicode 命令行，显式链接 `-lshell32`；Linux 编译时去掉 `-lshell32`、将输出名改为 `scheduler`，运行 `./scheduler data/group01 output/group01/schedule.csv`。无需第三方库。

六组批量运行（在 PowerShell 中）：

```powershell
1..6 | ForEach-Object {
    $group = "group{0:D2}" -f $_
    .\scheduler.exe "data\$group" "output\$group\schedule.csv"
    if ($LASTEXITCODE -ne 0) { throw "Failed: $group" }
}
```

## 输入、输出与退出码

命令行：`scheduler <input_directory> <output_file>`。每个目录包含以下五张含表头的 CSV：

| 文件 | 表头 |
|---|---|
| courses.csv | course_id,course_name,teacher_id,class_id |
| classes.csv | class_id,students |
| rooms.csv | room_id,capacity |
| slots.csv | slot_id |
| teacher_availability.csv | teacher_id,slot_id |

编号仅作标识；未列出的教师-时段组合不可用。有解时首行为 `course_id,slot_id,room_id`，每项任务一行，按 course_id 字典序排序。无解时只写一行 `NO SOLUTION`（结束换行，无表头或其他内容）。统计信息写至 stderr，不污染 CSV。

| 退出码 | 含义 |
|---|---|
| 0 | 正常完成（有解或无解） |
| 1 | 参数数量错误 |
| 2 | 输入错误 |
| 3 | 独立 Validator 拒绝 Solver 返回的解 |
| 4 | 输出错误 |
| 5 | 其他捕获到的异常 |

## 测试与复现（PowerShell）

先在项目根目录执行：

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc tests/test_domains.cpp src/solver.cpp -o domain_test.exe
.\domain_test.exe
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc tests/test_solver.cpp src/solver.cpp -o solver_test.exe
.\solver_test.exe
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc tests/test_solver_optimized.cpp src/solver.cpp -o solver_optimized_test.exe
.\solver_optimized_test.exe
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc tests/test_member_b.cpp src/csv_reader.cpp src/data_loader.cpp src/validator.cpp src/output_writer.cpp -o test_member_b.exe
.\test_member_b.exe
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc tests/test_submission_outputs.cpp src/csv_reader.cpp src/data_loader.cpp src/validator.cpp -o submission_output_test.exe
.\submission_output_test.exe .
```

预期：候选域 PASS；基础测试 6 组、优化测试 5 组全部通过；模块 291 checks，提交课表 462 checks，均无失败。后者直接读取已提交的 CSV，不调用 Solver。

## 算法对比
```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc tests/benchmark_solver.cpp src/csv_reader.cpp src/data_loader.cpp src/solver.cpp src/validator.cpp -o benchmark.exe
.\benchmark.exe data\group01
```
三种策略分别运行 20 次，记录求解器耗时和统计量；有解结果在计时外独立验证。六组数据三种策略均有解、无回溯和 FC 剪枝；构造实例中 MRV/FC 能减少搜索调用，但并不保证所有实例更快。

## 验收结论
本提交的源代码基线为 `7f31e4052e14dfe9071b5e80bc121467fac7531e`。六组共 71 项任务均通过验证，与已提交课表一致。
