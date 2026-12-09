# CourseScheduler

基于 C++ 的自动排课系统。

## Project Structure

- data/：输入数据
- src/：C++ 源代码
- output/：排课结果
- docs/：项目文档

## Algorithm

CSP + DFS + Backtracking

后续加入 MRV 和 Forward Checking。

## Build

g++ -std=c++17 -O2 -Wall -Wextra src/*.cpp -o scheduler.exe