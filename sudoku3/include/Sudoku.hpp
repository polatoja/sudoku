#pragma once
#include <array> 
#include <string>

struct SudokuGPU {
	char cells[81];
	bool fixed[81];
	unsigned short rowMask[9];
	unsigned short colMask[9];
	unsigned short boxMask[9];
};

class Sudoku {
public:
	Sudoku();
	void load(const std::array<std::array<int, 9>, 9>& initial);
	bool loadFromFile(const std::string& path);

	void print() const;

	bool isSafe(int row, int col, int val) const;
	bool findEmpty(int& row, int& col) const;

	int grid[9][9];
};

