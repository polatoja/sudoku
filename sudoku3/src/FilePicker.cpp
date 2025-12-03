#include <filesystem>
#include <iostream>
#include <vector>
#include <string>
#include <limits>

namespace fs = std::filesystem;

std::string chooseSudokuFile(const std::string& folder) {
    std::vector<std::string> files;

    if (!fs::exists(folder)) {
        std::cout << "Error: Folder \"" << folder << "\" does not exist.\n";
        std::cout << "Please create it and put sudoku files inside.\n";
        return "";
    }

    for (const auto& entry : fs::directory_iterator(folder)) {
        if (entry.is_regular_file())
            files.push_back(entry.path().string());
    }

    std::cout << "Available Sudoku boards:\n";
    for (int i = 0; i < files.size(); i++)
        std::cout << i << ": " << files[i] << "\n";

    int choice;
    while (true) {
        std::cout << "Choose file number: ";

        if (!(std::cin >> choice)) {
            std::cout << "Invalid input! Enter a number.\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice < 0 || choice >= files.size()) {
            std::cout << "Out of range! Choose 0.." << files.size() - 1 << "\n";
            continue;
        }

        break;
    }

    return files[choice];
}