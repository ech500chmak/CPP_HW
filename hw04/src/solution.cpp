#include "solve.hpp"
#include <algorithm>
#include <cstddef>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

class Text {
    std::vector<std::string> lines_;

public:
    void add(const std::string& line) { lines_.push_back(line); }

    std::size_t size() const { return lines_.size(); }
    const std::string& line(std::size_t index) const { return lines_[index]; }
    Text fragment(std::size_t start, std::size_t finish) const {
        Text result;

        for (std::size_t i = start; i < finish; ++i) result.add(lines_[i]);

        return result;
    }

    bool equals(const Text& other) const { return lines_ == other.lines_; }
    void replace(std::size_t start, std::size_t finish, const Text& new_text) {
        std::vector<std::string> result;

        for (std::size_t i = 0; i < start; ++i) result.push_back(lines_[i]);

        for (const std::string& line : new_text.lines_) result.push_back(line);

        for (std::size_t i = finish; i < size(); ++i) result.push_back(lines_[i]);
        lines_ = result;
    }

    void print(std::ostream& output) const {
        for (const std::string& line : lines_) output << line << '\n';
    }
};

struct Edit {
    std::size_t start = 0;
    std::size_t finish = 0;
    int side = 0;
    Text new_text;
};

Edit read_edit(std::istream& input, const Text& base_text, int side) {
    Edit edit;
    edit.side = side;

    std::string command, rest_of_line;
    input >> command;

    if (command == "SET") {
        std::size_t line_count{};
        input >> edit.start >> edit.finish >> line_count;
        std::getline(input, rest_of_line);

        for (std::size_t i = 0; i < line_count; ++i) {
            std::string line;
            std::getline(input, line);
            edit.new_text.add(line);
        }
    } else if (command == "COPY") {
        std::size_t copy_start{}, copy_finish{};
        input >> edit.start >> edit.finish >> copy_start >> copy_finish;
        std::getline(input, rest_of_line);
        edit.new_text = base_text.fragment(copy_start, copy_finish);
    } else {
        std::size_t cut_start{}, cut_finish{}, copy_start{}, copy_finish{};
        input >> edit.start >> cut_start >> cut_finish >> copy_start >> copy_finish;
        std::getline(input, rest_of_line);
        edit.finish = edit.start + 1;

        const std::string& old_line = base_text.line(edit.start);
        std::string result;

        for (std::size_t i = 0; i < cut_start; ++i) result += old_line[i];

        for (std::size_t i = copy_start; i < copy_finish; ++i) result += old_line[i];

        for (std::size_t i = cut_finish; i < old_line.size(); ++i) result += old_line[i];
        edit.new_text.add(result);
    }

    return edit;
}

struct Region {
    std::size_t start;
    std::size_t finish;
    std::vector<std::size_t> edits;
};

void solve(std::istream& input, std::ostream& output) {
    auto incompatible = [](const Edit& a, const Edit& b) {
        if (a.side == b.side || a.side == 2 || b.side == 2) return false;
        if (a.start == a.finish) return b.start < a.start && a.start < b.finish;
        if (b.start == b.finish) return a.start < b.start && b.start < a.finish;
        return a.start < b.finish && b.start < a.finish;
    };

    std::size_t line_count{};
    input >> line_count;

    std::string rest_of_line;
    std::getline(input, rest_of_line);

    Text base_text;

    for (std::size_t i = 0; i < line_count; ++i) {
        std::string line;
        std::getline(input, line);
        base_text.add(line);
    }

    std::vector<Edit> edits;

    for (int side = 0; side < 2; ++side) {
        std::string title;
        std::size_t edit_count{};
        input >> title >> edit_count;
        std::getline(input, rest_of_line);

        for (std::size_t i = 0; i < edit_count; ++i) {
            Edit edit = read_edit(input, base_text, side);
            bool same_edit = false;

            if (side == 1) {
                for (Edit& old_edit : edits) {
                    if (old_edit.side == 0 && old_edit.start == edit.start && old_edit.finish == edit.finish && old_edit.new_text.equals(edit.new_text)) {
                        old_edit.side = 2;
                        same_edit = true;
                        break;
                    }
                }
            }

            if (!same_edit) edits.push_back(edit);
        }
    }

    const std::size_t edit_count = edits.size();
    std::vector<int> seen(edit_count, 0);
    std::vector<Region> regions;

    for (std::size_t i = 0; i < edit_count; ++i) {
        if (seen[i] != 0) continue;

        Region region{edits[i].start, edits[i].finish, {i}};
        seen[i] = 1;

        for (std::size_t next_edit = 0; next_edit < region.edits.size(); ++next_edit) {
            std::size_t edit_index = region.edits[next_edit];

            for (std::size_t j = 0; j < edit_count; ++j) {
                if (seen[j] == 0 && incompatible(edits[edit_index], edits[j])) {
                    seen[j] = 1;
                    region.edits.push_back(j);

                    if (edits[j].start < region.start) region.start = edits[j].start;

                    if (edits[j].finish > region.finish) region.finish = edits[j].finish;
                }
            }
        }

        std::sort(region.edits.begin(), region.edits.end(), [&edits](std::size_t a, std::size_t b) {
            if (edits[a].start != edits[b].start) return edits[a].start < edits[b].start;

            if (edits[a].finish != edits[b].finish) return edits[a].finish < edits[b].finish;

            return edits[a].side < edits[b].side;
        });

        regions.push_back(region);
    }

    std::sort(regions.begin(), regions.end(), [&edits](const Region& a, const Region& b) {
        if (a.start != b.start) return a.start < b.start;

        if (a.finish != b.finish) return a.finish < b.finish;

        return edits[a.edits[0]].side < edits[b.edits[0]].side;
    });

    std::size_t next_line = 0;

    for (const Region& region : regions) {
        base_text.fragment(next_line, region.start).print(output);

        if (region.edits.size() == 1) {
            edits[region.edits[0]].new_text.print(output);
        } else {
            Text base = base_text.fragment(region.start, region.finish);
            Text left_text = base;
            Text right_text = base;

            for (std::size_t count_left = region.edits.size(); count_left > 0; --count_left) {
                const Edit& edit = edits[region.edits[count_left - 1]];

                if (edit.side == 0) {
                    left_text.replace(edit.start - region.start, edit.finish - region.start, edit.new_text);
                }

                if (edit.side == 1) {
                    right_text.replace(edit.start - region.start, edit.finish - region.start, edit.new_text);
                }
            }

            output << "<<<<<<< LEFT\n";
            left_text.print(output);
            output << "=======\n";
            right_text.print(output);
            output << ">>>>>>> RIGHT\n";
        }

        next_line = region.finish;
    }

    base_text.fragment(next_line, base_text.size()).print(output);
}
