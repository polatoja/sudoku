#include "../include/Solver.hpp"

bool Solver::solve(Sudoku& board) {
    int row, col;

    if (!board.findEmpty(row, col))
        return true;

    for (int num = 1; num <= 9; num++) {

        if (board.isSafe(row, col, num)) {
            board.grid[row][col] = num;

            if (solve(board))
                return true;

            board.grid[row][col] = 0;
        }
    }

    return false;
}