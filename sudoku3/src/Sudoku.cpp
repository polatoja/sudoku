#include "../include/Sudoku.hpp"
#include <iostream>
#include <fstream>

Sudoku::Sudoku() {
    for (int r = 0; r < 9; r++)
        for (int c = 0; c < 9; c++)
            grid[r][c] = 0;
}

void Sudoku::load(const std::array<std::array<int, 9>, 9>& initial) {
    for (int r = 0; r < 9; r++)
        for (int c = 0; c < 9; c++)
            grid[r][c] = initial[r][c];
}

bool Sudoku::loadFromFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open())
        return false;

    for (int r = 0; r < 9; r++) {
        for (int c = 0; c < 9; c++) {
            if (!(file >> grid[r][c]))
                return false;

            if (grid[r][c] < 0 || grid[r][c] > 9)
                return false;
        }
    }

    return true;
}

void Sudoku::print() const {
    for (int r = 0; r < 9; r++) {

        if (r > 0 && r % 3 == 0)
            std::cout << "------+-------+------\n";

        for (int c = 0; c < 9; c++) {

            if (c > 0 && c % 3 == 0)
                std::cout << "| ";

            if (grid[r][c] == 0)
                std::cout << ". ";
            else
                std::cout << grid[r][c] << " ";
        }
        std::cout << "\n";
    }
    std::cout << "\n";
}

bool Sudoku::findEmpty(int& row, int& col) const {
    for (row = 0; row < 9; row++)
        for (col = 0; col < 9; col++)
            if (grid[row][col] == 0)
                return true;
    return false;
}

bool Sudoku::isSafe(int row, int col, int val) const {

    for (int c = 0; c < 9; c++)
        if (grid[row][c] == val)
            return false;

    for (int r = 0; r < 9; r++)
        if (grid[r][col] == val)
            return false;

    int br = row - (row % 3);
    int bc = col - (col % 3);

    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            if (grid[br + r][bc + c] == val)
                return false;

    return true;
}