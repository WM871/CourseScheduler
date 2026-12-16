# 3. 算法设计

## 3.1 算法选择

DFS + Backtracking

## 3.2 搜索策略

逐门课程选择候选时间与教室。

## 3.3 约束检查

检查教师、班级、教室、可用时间和容量。

## 3.4 MRV

优先选择剩余候选数量最少的课程。

## 3.5 Forward Checking

安排一门课程后，更新其他未安排课程的候选域。

## 3.6 回溯

如果当前选择导致后续无解，
撤销当前选择并尝试其他候选方案。

## 3.7 输出

生成符合要求的 schedule.csv。

## 4. 程序接口设计

程序采用命令行方式运行：

scheduler <input_directory> <output_file>

参数说明：

1. input_directory：输入数据目录。
2. output_file：排课结果输出路径。

## 5. 输出格式

程序输出 schedule.csv：

- 有解：第一行严格为 `course_id,slot_id,room_id`，每项教学任务一行，按 `course_id` 升序排列，无额外列。
- 无解：文件严格只写一行 `NO SOLUTION`，不写表头、引号或其他内容。

实现由 `output_writer` 模块负责，求解器只返回求解状态与内部 `Schedule`。
