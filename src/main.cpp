#include <filesystem>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstring>
#include <chrono>
#include "scanner.h"
#include <miniz.h>

namespace fs = std::filesystem;

std::size_t scan_zip(const fs::path& zip_path, const std::string& signature, int depth = 0, int max_depth = 2) {
    if (depth > max_depth) return 0; // Ограничение глубины (по методичке)

    std::size_t found_in_zip = 0;
    mz_zip_archive zip_archive;
    memset(&zip_archive, 0, sizeof(zip_archive));

    if (!mz_zip_reader_init_file(&zip_archive, zip_path.string().c_str(), 0)) {
        return 0;
    }

    mz_uint num_files = mz_zip_reader_get_num_files(&zip_archive);

    for (mz_uint i = 0; i < num_files; i++) {
        mz_zip_archive_file_stat file_stat;
        if (!mz_zip_reader_file_stat(&zip_archive, i, &file_stat)) continue;
        if (mz_zip_reader_is_file_a_directory(&zip_archive, i)) continue;

        size_t uncomp_size = 0;
        void* p_data = mz_zip_reader_extract_to_heap(&zip_archive, i, &uncomp_size, 0);

        if (p_data) {
            std::vector<char> buffer((char*)p_data, (char*)p_data + uncomp_size);

            // Проверяем, не является ли файл внутри архива еще одним ZIP
            std::string filename = file_stat.m_filename;
            if (filename.length() > 4 && filename.substr(filename.length() - 4) == ".zip") {
                // Если это вложенный ZIP, сохраняем его во временный файл и сканируем рекурсивно
                fs::path temp_path = "temp_nested.zip";
                std::ofstream temp_file(temp_path, std::ios::binary);
                temp_file.write((char*)p_data, uncomp_size);
                temp_file.close();

                found_in_zip += scan_zip(temp_path, signature, depth + 1, max_depth);
                fs::remove(temp_path);
            } else {
                // Иначе ищем сигнатуру
                std::vector<std::size_t> offsets = find_signature(buffer, signature);
                if (!offsets.empty()) {
                    std::cout << "Found in ZIP: " << zip_path.filename().string()
                              << " -> " << filename << '\n';
                    for (std::size_t offset : offsets) {
                        std::cout << "  - Offset: " << offset << '\n';
                        found_in_zip++;
                    }
                }
            }

            mz_free(p_data);
        }
    }

    mz_zip_reader_end(&zip_archive);
    return found_in_zip;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: sigscan <directory> [--sig <signature>] [--depth <N>]\n";
        return 2;
    }

    fs::path root = argv[1];
    std::string signature = "TMP{VIRUS}";
    int max_depth = 2;

    // Простой парсер аргументов (для Задания 5)
    for (int i = 2; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--sig" && i + 1 < argc) {
            signature = argv[++i];
        } else if (arg == "--depth" && i + 1 < argc) {
            max_depth = std::stoi(argv[++i]);
        }
    }

    if (!fs::is_directory(root)) {
        std::cerr << "Not a directory: " << root << '\n';
        return 2;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    std::size_t total_files = 0;
    std::size_t total_matches = 0;

    for (const auto& entry : fs::recursive_directory_iterator(root, fs::directory_options::skip_permission_denied)) {
        if (!entry.is_regular_file()) continue;

        total_files++;

        if (entry.path().extension() == ".zip") {
            total_matches += scan_zip(entry.path(), signature, 0, max_depth);
        }
        else {
            std::ifstream file(entry.path(), std::ios::binary);
            if (!file.is_open()) {
                std::cerr << "Error opening file: " << entry.path() << '\n';
                continue;
            }

            std::vector<char> buffer((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            std::vector<std::size_t> offsets = find_signature(buffer, signature);

            if (!offsets.empty()) {
                std::cout << "Found in: " << entry.path().string() << '\n';
                for (std::size_t offset : offsets) {
                    std::cout << "  - Offset: " << offset << '\n';
                    total_matches++;
                }
            }
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;

    std::cout << "\nScan complete.\n";
    std::cout << "Files checked: " << total_files << '\n';
    std::cout << "Signatures found: " << total_matches << '\n';
    std::cout << "Time elapsed: " << elapsed.count() << " seconds\n";

    return 0;
}