#include "solve.hpp"
#include <algorithm>
#include <cstddef>
#include <istream>
#include <memory>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

class Block {
    std::string bytes_;

public:
    explicit Block(std::string bytes) : bytes_(std::move(bytes)) {}
    Block(const Block&) = delete;
    Block& operator=(const Block&) = delete;
    Block(Block&&) noexcept = default;
    Block& operator=(Block&&) noexcept = default;

    const std::string& bytes() const { return bytes_; }
};

struct File {
    std::string name;
    std::vector<std::shared_ptr<const Block>> blocks;
};

struct Usage {
    std::size_t blocks = 0;
    std::size_t bytes = 0;
};

std::size_t find_file(const std::vector<File>& files, const std::string& name) {
    for (std::size_t file_index = 0; file_index < files.size(); ++file_index) {
        if (files[file_index].name == name) return file_index;
    }

    return files.size();
}

std::string contents(const File& file) {
    std::string result;

    for (const auto& block : file.blocks) result += block->bytes();

    return result;
}

void put_file(std::vector<File>& files, const std::vector<File>& saved_files,
              const std::string& name, const std::string& data, std::size_t block_size) {
    File new_file{name, {}};
    auto get_shared_block = [&](const std::string& bytes) -> std::shared_ptr<const Block> {
        for (const File& file : files) {
            for (const auto& block : file.blocks) {
                if (block->bytes() == bytes) return block;
            }
        }
        for (const File& file : saved_files) {
            for (const auto& block : file.blocks) {
                if (block->bytes() == bytes) return block;
            }
        }
        for (const auto& block : new_file.blocks) {
            if (block->bytes() == bytes) return block;
        }
        return std::make_shared<const Block>(bytes);
    };

    for (std::size_t block_start = 0; block_start < data.size(); block_start += block_size) {
        new_file.blocks.push_back(get_shared_block(data.substr(block_start, block_size)));
    }

    std::size_t file_index = find_file(files, name);
    if (file_index == files.size()) files.push_back(std::move(new_file));
    else files[file_index] = std::move(new_file);
}

Usage measure(const std::vector<File>& files) {
    std::vector<std::string> seen_blocks;
    Usage result;

    for (const File& file : files) {
        for (const auto& block : file.blocks) {
            if (std::find(seen_blocks.begin(), seen_blocks.end(), block->bytes()) == seen_blocks.end()) {
                seen_blocks.push_back(block->bytes());
                ++result.blocks;
                result.bytes += block->bytes().size();
            }
        }
    }

    return result;
}

void solve(std::istream& input, std::ostream& output) {
    std::size_t block_size{}, max_bytes{};
    int group_count{};
    input >> block_size >> max_bytes >> group_count;

    std::vector<File> saved_files;

    for (int group = 1; group <= group_count; ++group) {
        std::vector<File> work_files = saved_files;
        int step_count{};
        input >> step_count;

        bool error = false;

        for (int step = 0; step < step_count; ++step) {
            std::string command, first_word, second_word;
            input >> command >> first_word;

            if (command != "DROP") input >> second_word;

            if (error) continue;

            if (command == "PUT") {
                if (second_word == "-") second_word = "";
                put_file(work_files, saved_files, first_word, second_word, block_size);
            } else if (command == "CLONE") {
                std::size_t from_file = find_file(work_files, first_word);

                if (from_file == work_files.size()) {
                    error = true;
                    continue;
                }

                File copy = work_files[from_file];
                copy.name = second_word;

                std::size_t to_file = find_file(work_files, second_word);

                if (to_file == work_files.size()) work_files.push_back(std::move(copy));
                else work_files[to_file] = std::move(copy);
            } else if (command == "APPEND") {
                std::size_t to_file = find_file(work_files, first_word);
                std::size_t from_file = find_file(work_files, second_word);

                if (to_file == work_files.size() || from_file == work_files.size()) {
                    error = true;
                    continue;
                }

                std::string data = contents(work_files[to_file]) + contents(work_files[from_file]);
                put_file(work_files, saved_files, first_word, data, block_size);
            } else {
                std::size_t file_index = find_file(work_files, first_word);

                if (file_index == work_files.size()) {
                    error = true;
                    continue;
                }

                work_files.erase(work_files.begin() + static_cast<std::ptrdiff_t>(file_index));
            }
        }

        std::string choice, status;
        input >> choice;

        if (choice == "ABORT") status = "ABORT";
        else if (error) status = "ERROR";
        else if (measure(work_files).bytes > max_bytes) status = "FULL";
        else {
            status = "OK";
            saved_files = std::move(work_files);
        }

        output << "TX " << group << ' ' << status << '\n';
    }

    Usage used = measure(saved_files);
    output << "ARCHIVE " << saved_files.size() << ' ' << used.blocks << ' ' << used.bytes << '\n';

    std::sort(saved_files.begin(), saved_files.end(), [](const File& a, const File& b) {
        return a.name < b.name;
    });

    for (const File& file : saved_files) {
        std::string data = contents(file);

        if (data.empty()) data = "-";
        output << file.name << ' ' << data << '\n';
    }
}
