#pragma once
#include <vector>
#include <array>
#include <algorithm>
#include "SolverGPU.hpp"
#include "../include/Sudoku.hpp"
#include <cuda_runtime.h>
#include <device_launch_parameters.h>

#define CUDA_CHECK(call)                                                      \
    do {                                                                      \
        cudaError_t err = (call);                                             \
        if (err != cudaSuccess) {                                             \
            fprintf(stderr, "CUDA error %s at %s:%d\n",                       \
                    cudaGetErrorString(err), __FILE__, __LINE__);             \
            return false;                                                     \
        }                                                                     \
    } while (0)

static __host__ __device__ inline int boxIndex(int r, int c) {
    return (r / 3) * 3 + (c / 3);
}

static int boxIndexCPU(int r, int c) {
    return (r / 3) * 3 + (c / 3);
}

static int computeCandidateCount(const SudokuGPU& s, int cell)
{
    int r = cell / 9;
    int c = cell % 9;
    int b = boxIndexCPU(r, c);

    unsigned short mask = s.rowMask[r] | s.colMask[c] | s.boxMask[b];

    int count = 0;
    for (int d = 1; d <= 9; d++) {
        if ((mask & (1 << d)) == 0)
            count++;
    }
    return count;
}

struct PartialTask {
    SudokuGPU state;
};

void generateInitialTasks(const SudokuGPU& base,
    int depthLimit,
    std::vector<PartialTask>& outTasks)
{
    struct CellInfo {
        int index;
        int cand;
    };

    std::vector<CellInfo> cells;
    cells.reserve(40);

    for (int i = 0; i < 81; i++) {
        if (base.cells[i] == 0) {
            cells.push_back({ i, computeCandidateCount(base, i) });
        }
    }

    if (cells.empty()) {
        outTasks.push_back({ base });
        return;
    }

    std::sort(cells.begin(), cells.end(),
        [](const CellInfo& a, const CellInfo& b) {
            return a.cand > b.cand;
        });

    std::vector<int> empties;
    empties.reserve(cells.size());
    for (auto& ci : cells) {
        empties.push_back(ci.index);
    }


    depthLimit = std::min<int>(depthLimit, (int)empties.size());

    struct Frame {
        SudokuGPU state;
        int emptyIndex;
        int pos;
        int nextDigit;
    };

    std::vector<Frame> stack;
    stack.reserve(200);

    Frame initial;
    initial.state = base;
    initial.emptyIndex = 0;
    initial.pos = empties[0];
    initial.nextDigit = 1;
    stack.push_back(initial);

    while (!stack.empty()) {
        Frame& f = stack.back();

        if (f.emptyIndex == depthLimit) {
            outTasks.push_back({ f.state });
            stack.pop_back();
            continue;
        }

        int cell = f.pos;
        int r = cell / 9;
        int c = cell % 9;
        int b = boxIndexCPU(r, c);

        bool placed = false;

        for (int d = f.nextDigit; d <= 9; d++) {
            unsigned short bit = 1 << d;

            if ((f.state.rowMask[r] & bit) == 0 &&
                (f.state.colMask[c] & bit) == 0 &&
                (f.state.boxMask[b] & bit) == 0)
            {
                SudokuGPU newState = f.state;
                newState.cells[cell] = (char)d;
                newState.rowMask[r] |= bit;
                newState.colMask[c] |= bit;
                newState.boxMask[b] |= bit;

                Frame next;
                next.state = newState;
                next.emptyIndex = f.emptyIndex + 1;
                next.pos = empties[next.emptyIndex];
                next.nextDigit = 1;

                f.nextDigit = d + 1;

                stack.push_back(next);
                placed = true;
                break;
            }
        }

        if (!placed) {
            stack.pop_back();
        }
    }
}


__global__
void solveSudokuKernel(const SudokuGPU* d_tasks,
    int numTasks,
    SudokuGPU* d_solution,
    int* d_solutionFound)
{
    int tid = blockIdx.x * blockDim.x + threadIdx.x;
    if (tid >= numTasks) return;

    if (*d_solutionFound) return;

    SudokuGPU state = d_tasks[tid];

    int empties[81];
    int emptyCount = 0;
    for (int i = 0; i < 81; ++i) {
        if (state.cells[i] == 0) {
            empties[emptyCount++] = i;
        }
    }

    if (emptyCount == 0) {
        if (atomicCAS(d_solutionFound, 0, 1) == 0) {
            *d_solution = state;
        }
        return;
    }

    int depth = 0;
    int nextDigit[81];

    for (int i = 0; i < emptyCount; ++i) {
        nextDigit[i] = 1;
    }

    while (depth >= 0 && !(*d_solutionFound)) {
        if (depth == emptyCount) {
            if (atomicCAS(d_solutionFound, 0, 1) == 0) {
                *d_solution = state;
            }
            return;
        }

        int cell = empties[depth];
        int r = cell / 9;
        int c = cell % 9;
        int b = boxIndex(r, c);

        bool placed = false;

        for (int d = nextDigit[depth]; d <= 9; ++d) {
            unsigned short bit = 1 << d;
            if ((state.rowMask[r] & bit) == 0 &&
                (state.colMask[c] & bit) == 0 &&
                (state.boxMask[b] & bit) == 0)
            {
                state.cells[cell] = (char)d;
                state.rowMask[r] |= bit;
                state.colMask[c] |= bit;
                state.boxMask[b] |= bit;

                nextDigit[depth] = d + 1;
                depth++;
                if (depth < emptyCount) {
                    nextDigit[depth] = 1;
                }
                placed = true;
                break;
            }
        }

        if (!placed) {
            nextDigit[depth] = 1;

            if (depth == 0) {
                break;
            }

            depth--;
            int prevCell = empties[depth];
            int pr = prevCell / 9;
            int pc = prevCell % 9;
            int pb = boxIndex(pr, pc);

            int val = (int)state.cells[prevCell];
            if (val != 0) {
                unsigned short bit = 1 << val;
                state.rowMask[pr] &= ~bit;
                state.colMask[pc] &= ~bit;
                state.boxMask[pb] &= ~bit;
                state.cells[prevCell] = 0;
            }
        }
    }
}

static void convertToGPU(const Sudoku& in, SudokuGPU& out)
{
    for (int i = 0; i < 81; ++i) {
        int r = i / 9;
        int c = i % 9;
        int v = in.grid[r][c];

        out.cells[i] = (char)v;
        out.fixed[i] = (v != 0);
    }

    for (int i = 0; i < 9; ++i) {
        out.rowMask[i] = 0;
        out.colMask[i] = 0;
        out.boxMask[i] = 0;
    }

    for (int r = 0; r < 9; ++r) {
        for (int c = 0; c < 9; ++c) {
            int v = in.grid[r][c];
            if (v != 0) {
                unsigned short bit = (unsigned short)(1 << v);
                int b = boxIndexCPU(r, c);
                out.rowMask[r] |= bit;
                out.colMask[c] |= bit;
                out.boxMask[b] |= bit;
            }
        }
    }
}

static void convertFromGPU(const SudokuGPU& in, Sudoku& out)
{
    for (int i = 0; i < 81; ++i) {
        int r = i / 9;
        int c = i % 9;
        out.grid[r][c] = (int)in.cells[i];
    }
}

bool SolverGPU::solve(Sudoku& sudoku,
    int depthLimit,
    int maxTasks)
{
    SudokuGPU base;
    convertToGPU(sudoku, base);

    std::vector<PartialTask> tasks;
    tasks.reserve(maxTasks);
    generateInitialTasks(base, depthLimit, tasks);

    if (tasks.empty()) {
        return false;
    }

    if ((int)tasks.size() > maxTasks) {
        tasks.resize(maxTasks);
    }

    int numTasks = (int)tasks.size();
    printf("Generated %d initial tasks.\n", numTasks);

    SudokuGPU* d_tasks = nullptr;
    SudokuGPU* d_solution = nullptr;
    int* d_solutionFound = nullptr;

    CUDA_CHECK(cudaMalloc(&d_tasks, numTasks * sizeof(SudokuGPU)));
    CUDA_CHECK(cudaMalloc(&d_solution, sizeof(SudokuGPU)));
    CUDA_CHECK(cudaMalloc(&d_solutionFound, sizeof(int)));

    int zero = 0;
    CUDA_CHECK(cudaMemcpy(d_tasks, &tasks[0].state,
        numTasks * sizeof(SudokuGPU),
        cudaMemcpyHostToDevice));
    CUDA_CHECK(cudaMemcpy(d_solutionFound, &zero,
        sizeof(int),
        cudaMemcpyHostToDevice));

    int threadsPerBlock = 128;
    int blocks = (numTasks + threadsPerBlock - 1) / threadsPerBlock;

    solveSudokuKernel << <blocks, threadsPerBlock >> > (
        d_tasks, numTasks, d_solution, d_solutionFound
        );

    CUDA_CHECK(cudaDeviceSynchronize());

    int h_found = 0;
    CUDA_CHECK(cudaMemcpy(&h_found, d_solutionFound,
        sizeof(int),
        cudaMemcpyDeviceToHost));

    bool solved = (h_found != 0);

    if (solved) {
        SudokuGPU h_solution;
        CUDA_CHECK(cudaMemcpy(&h_solution, d_solution,
            sizeof(SudokuGPU),
            cudaMemcpyDeviceToHost));

        convertFromGPU(h_solution, sudoku);
    }

    cudaFree(d_tasks);
    cudaFree(d_solution);
    cudaFree(d_solutionFound);

    return solved;
}
