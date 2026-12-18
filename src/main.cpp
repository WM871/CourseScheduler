#include "model.h"
#include "data_loader.h"
#include "solver.h"
#include "validator.h"
#include "output_writer.h"

#include <chrono>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>


int main(int argc, char* argv[]) {
    //检查命令行参数
    if (argc != 3) {
        std::cerr << "Usage: scheduler <input_dir> <output_file>\n";

        return 1;
    }

    try {
        //获取输入目录与输出文件路径
        const std::filesystem::path inputDir = argv[1];
        const std::filesystem::path outputPath = argv[2];

        DataSet data;
        Schedule result;
        SolverStats stats;

        std::string error;

        //加载并检查输入数据
        if (!loadData(inputDir, data, error)) {
            std::cerr << "Input error: " << error << "\n";

            return 2;
        }


        //调用排课求解器
        auto start = std::chrono::steady_clock::now();

        bool found = solve(
            data,
            result,
            SearchMode::MRVForwardChecking,
            stats
        );

        auto end = std::chrono::steady_clock::now();

        double elapsedMs =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        //有解时进行独立合法性验证
        if (found) {
            error.clear();
            if (!validateSchedule(data, result, error)) {
                std::cerr
                    << "Internal validation error: "
                    << error << "\n";

                return 3;
            }
        }

        //写入结果文件
        error.clear();

        if (!writeSchedule(outputPath,found,result,error)) {
            std::cerr << "Output error: " << error << "\n";
            
            return 4;
        }

        //输出运行统计到终端错误流
        std::cerr << "Courses: " << data.courses.size() << "\n";

        std::cerr << "Result: " << (found ? "SOLVED" : "NO SOLUTION") << "\n";

        std::cerr << "DFS calls: " << stats.dfsCalls << "\n";

        std::cerr << "Candidate checks: " << stats.candidateChecks << "\n";

        std::cerr << "Assignments tried: " << stats.assignmentsTried << "\n";

        std::cerr << "Backtracks: " << stats.backtracks << "\n";

        std::cerr << "Forward prunes: " << stats.forwardPrunes << "\n";

        std::cerr << "Solver time: " << elapsedMs << " ms\n";

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: "
                  << e.what() << "\n";

        return 5;
    }
}
