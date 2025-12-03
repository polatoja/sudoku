#pragma once
#include "../include/Sudoku.hpp"

class SolverGPU {
public:
    bool solve(Sudoku& sudoku, int depthLimit = 3, int maxTasks = 1 << 16);
};