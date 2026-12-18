#include "data_loader.h"
#include "solver.h"
#include "validator.h"
#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>


int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: benchmark <input_dir>\n";
        return 1;
    }

    DataSet data;
    std::string error;

    if (!loadData(std::filesystem::path(argv[1]),data,error)) {
        std::cerr << error << "\n";
        return 2;
    }

    const SearchMode modes[] = {
        SearchMode::Baseline,
        SearchMode::MRV,
        SearchMode::MRVForwardChecking
    };

    const std::string names[] = {
        "Baseline",
        "MRV",
        "MRV_FC"
    };

    constexpr int repetitions = 20;

    std::cout << "mode,solved,dfs_calls,candidate_checks,"
     << "assignments,backtracks,forward_prunes,"
     << "mean_time_ms\n";

    for (int i = 0; i < 3; ++i) {
        double totalMs = 0.0;
        Schedule result;
        SolverStats stats;
        bool found = false;

        for (int rep = 0; rep < repetitions; ++rep) {
            auto start = std::chrono::steady_clock::now();

            found = solve(data,result,modes[i],stats);

            auto end = std::chrono::steady_clock::now();

            totalMs += std::chrono::duration<double, std::milli>(end - start).count();

            if (found) {
                error.clear();

                if (!validateSchedule(data, result, error)) {
                    std::cerr << "Invalid schedule: " << error << "\n";

                    return 3;
                }
            }
        }

        std::cout
            << names[i] << ","
            << found << ","
            << stats.dfsCalls << ","
            << stats.candidateChecks << ","
            << stats.assignmentsTried << ","
            << stats.backtracks << ","
            << stats.forwardPrunes << ","
            << totalMs / repetitions
            << "\n";
    }

    return 0;
}
