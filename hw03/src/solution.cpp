#include "solve.hpp"
#include <algorithm>
#include <cstddef>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

struct Event {
    std::string kind;
    int key = 0;
    int id = 0;
    std::string team;
    int problem = 0;
    int minute = 0;
    std::string answer;
};

struct Standing {
    std::string team;
    int solved = 0;
    int points = 0;
};

void print_table(const std::vector<Event>& events, const std::vector<std::string>& teams,
                 int problem_count, int last_key, std::ostream& output) {
    std::vector<Event> tries;
    for (const Event& event : events) {
        if (event.key > last_key) break;

        if (event.kind == "SUB") {
            tries.push_back(event);
        } else {
            auto try_it = std::find_if(tries.begin(), tries.end(), [&event](const Event& try_item) {
                return try_item.id == event.id;
            });
            if (try_it != tries.end()) try_it->answer = event.answer;
        }
    }

    std::sort(tries.begin(), tries.end(), [](const Event& a, const Event& b) {
        if (a.minute != b.minute) return a.minute < b.minute;
        return a.id < b.id;
    });

    std::vector<Standing> table;
    for (const std::string& team : teams) {
        Standing row{team};
        for (int problem = 1; problem <= problem_count; ++problem) {
            int wrong_count = 0;
            for (const Event& try_item : tries) {
                if (try_item.team != team || try_item.problem != problem) continue;
                if (try_item.answer == "WA") ++wrong_count;
                if (try_item.answer == "OK") {
                    ++row.solved;
                    row.points += try_item.minute + 20 * wrong_count;
                    break;
                }
            }
        }
        table.push_back(row);
    }

    std::sort(table.begin(), table.end(), [](const Standing& a, const Standing& b) {
        if (a.solved != b.solved) return a.solved > b.solved;
        if (a.points != b.points) return a.points < b.points;
        return a.team < b.team;
    });

    std::size_t place = 1;
    for (std::size_t i = 0; i < table.size(); ++i) {
        if (i > 0 && (table[i].solved != table[i - 1].solved || table[i].points != table[i - 1].points)) {
            place = i + 1;
        }
        output << place << ' ' << table[i].team << ' ' << table[i].solved << ' ' << table[i].points << '\n';
    }
}

void solve(std::istream& input, std::ostream& output) {
    std::size_t team_count{};
    int problem_count{}, step_count{}, stop_key{};
    input >> team_count >> problem_count >> step_count >> stop_key;

    std::vector<std::string> teams(team_count);

    for (std::string& team : teams) input >> team;

    std::vector<Event> events;

    for (int step = 0; step < step_count; ++step) {
        Event event;
        input >> event.kind >> event.key >> event.id;

        if (event.kind == "SUB") input >> event.team >> event.problem >> event.minute;
        input >> event.answer;
        events.push_back(event);
    }

    std::sort(events.begin(), events.end(), [](const Event& a, const Event& b) {
        return a.key < b.key;
    });

    output << "FROZEN\n";
    print_table(events, teams, problem_count, stop_key, output);
    output << "FINAL\n";
    print_table(events, teams, problem_count, 1000000, output);
}
