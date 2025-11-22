#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include <fstream>
#include <set>
#include <algorithm>
#include <optional>
#include <ranges>
#include <format>

namespace fs = std::filesystem;

struct FileStats {
    std::string filename;
    std::uintmax_t size;
    std::uintmax_t lines;
};

bool is_cpp_file(const fs::path& path) {
    static const std::set<std::string> extensions = {
        ".cpp", ".cc", ".cxx", ".h", ".hh", ".hpp", ".hxx"
    };
    return extensions.contains(path.extension().string());
}

std::uintmax_t count_lines(const fs::path& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return 0;
    }
    std::uintmax_t lines = 0;
    std::string line;
    while (std::getline(file, line)) {
        lines++;
    }
    return lines;
}

int main(int argc, char* argv[]) {
    fs::path target_dir = fs::current_path();
    if (argc > 1) {
        target_dir = argv[1];
    }

    if (!fs::exists(target_dir) || !fs::is_directory(target_dir)) {
        std::cerr << "Error: Invalid directory path: " << target_dir << std::endl;
        return 1;
    }

    std::size_t total_files = 0;
    std::uintmax_t total_lines = 0;
    std::uintmax_t total_size = 0;
    
    std::optional<FileStats> largest_file;
    std::optional<FileStats> longest_file;

    try {
        auto dir_iter = fs::recursive_directory_iterator(target_dir, fs::directory_options::skip_permission_denied);
        
        auto cpp_files = dir_iter | std::views::filter([](const auto& entry) {
            return entry.is_regular_file() && is_cpp_file(entry.path());
        });

        for (const auto& entry : cpp_files) {
            try {
                total_files++;
                
                std::uintmax_t size = entry.file_size();
                std::uintmax_t lines = count_lines(entry.path());
                std::string name = entry.path().filename().string();
                
                total_size += size;
                total_lines += lines;
                
                FileStats current_stats = {name, size, lines};

                if (!largest_file || size > largest_file->size) {
                    largest_file = current_stats;
                }

                if (!longest_file || lines > longest_file->lines) {
                    longest_file = current_stats;
                }
            } catch (const std::exception& e) {
                std::cerr << "Error processing file " << entry.path() << ": " << e.what() << std::endl;
            }
        }
    } catch (const std::exception& e) {
         std::cerr << "Error iterating directory " << target_dir << ": " << e.what() << std::endl;
         return 1;
    }

    std::cout << std::format("Total C++ files: {}\n", total_files);
    std::cout << std::format("Total lines of code: {}\n", total_lines);
    std::cout << std::format("Total size: {} bytes\n\n", total_size);

    if (largest_file) {
        std::cout << std::format("Largest file: {} ({} bytes)\n", largest_file->filename, largest_file->size);
    } else {
        std::cout << "Largest file: N/A\n";
    }

    if (longest_file) {
         std::cout << std::format("Longest file: {} ({} lines)\n", longest_file->filename, longest_file->lines);
    } else {
        std::cout << "Longest file: N/A\n";
    }

    return 0;
}

