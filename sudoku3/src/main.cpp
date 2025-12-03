#include "cuda_runtime.h"
#include "device_launch_parameters.h"
#include <iostream>
#include <filesystem>
#include <vector>
#include <string>

#include "../include/FilePicker.hpp"
#include "../include/Sudoku.hpp"`
#include "../include/Solver.hpp"
#include "../cuda/SolverGPU.hpp"

int main() {
    std::string folder = "boards";
    std::string path = chooseSudokuFile(folder);

    Sudoku originalBoard;

    if (!originalBoard.loadFromFile(path)) {
        std::cout << "Failed to load Sudoku from file.\n";
        return 1;
    }

    std::cout << "Loaded board:\n\n";
    originalBoard.print();

    std::cout << "\n--- Running CPU solver ---\n";

    Sudoku cpuBoard = originalBoard;
    Solver cpuSolver;

    auto startCPU = std::chrono::high_resolution_clock::now();

    bool cpuSolved = cpuSolver.solve(cpuBoard);

    if (cpuSolved) {
        auto endCPU = std::chrono::high_resolution_clock::now();
        auto cpuMs = std::chrono::duration_cast<std::chrono::milliseconds>(endCPU - startCPU).count();

        std::cout << "\nCPU solution:\n";
        cpuBoard.print();
        std::cout << "CPU time: " << cpuMs << " ms\n";
    }
    else {
        auto endCPU = std::chrono::high_resolution_clock::now();
        std::cout << "CPU solver could NOT solve this Sudoku.\n";
    }


    std::cout << "\n--- Running GPU solver ---\n";

    Sudoku gpuBoard = originalBoard;
	SudokuGPU gpuSudoku;
    SolverGPU gpuSolver;

    bool gpuSolved = gpuSolver.solve(gpuBoard,8);

    if (gpuSolved) {

        std::cout << "\nGPU solution:\n";
        gpuBoard.print();
    }
    else {
        std::cout << "GPU solver could NOT solve this Sudoku.\n";
    }


    std::cout << "\n--- Summary ---\n";

    if (cpuSolved && gpuSolved)
        std::cout << "Both solvers found a solution.\n";
    else if (cpuSolved && !gpuSolved)
        std::cout << "CPU solver succeeded, GPU failed.\n";
    else if (!cpuSolved && gpuSolved)
        std::cout << "GPU solver succeeded, CPU failed.\n";
    else
        std::cout << "Neither solver could solve this puzzle.\n";

    return 0;
}