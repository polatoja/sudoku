cmake_minimum_required(VERSION 3.25)
project(sudoku2 LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

set(CMAKE_CONFIGURATION_TYPES "Debug;Release" CACHE STRING "" FORCE)

file(GLOB SRC_CPP
    "src/*.cpp"
)

set(SRC_CU
    cuda/SolverGPU.cu
)

set(SRC_HEADERS
    include/FilePicker.hpp
    include/Solver.hpp
    include/Sudoku.hpp
    cuda/SolverGPU.hpp
)

set(CMAKE_CUDA_ARCHITECTURES 75)

set(CMAKE_CUDA_RUNTIME_LIBRARY Static)

add_executable(sudoku2
    ${SRC_CPP}
    ${SRC_CU}
    ${SRC_HEADERS}
)

target_compile_definitions(sudoku2 PRIVATE
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<CONFIG:Release>:NDEBUG>
    WIN32
    WIN64
    _CONSOLE
)

target_link_libraries(sudoku2 PRIVATE
    user32
    gdi32
    winspool
    comdlg32
    advapi32
    shell32
    ole32
    oleaut32
    uuid
    odbc32
    odbccp32
)

target_include_directories(sudoku2 PRIVATE
    include
    cuda
)