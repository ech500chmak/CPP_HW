#include "solve.hpp"

#include <cstddef>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

enum class Status { wait, seated, move };

struct Request {
    int id;
    std::size_t start;
    std::size_t finish;
    std::size_t group_size;
    bool active = true;
    Status status = Status::wait;
    std::size_t change_at = 0;
    std::size_t first_seat = 0;
    std::size_t second_seat = 0;
};

std::size_t find_block(const std::vector<std::vector<int>>& seats,std::size_t start, std::size_t finish, std::size_t group_size) {
    const std::size_t seat_count = seats[0].size();
    for (std::size_t first_seat = 1; first_seat + group_size - 1 <= seat_count; ++first_seat) {
        bool free = true;
        for (std::size_t part = start - 1; part < finish - 1 && free; ++part) {
            for (std::size_t seat = first_seat - 1; seat < first_seat - 1 + group_size; ++seat) {
                if (seats[part][seat] != 0) {
                    free = false;
                    break;
                }
            }
        }
        if (free) {
            return first_seat;
        }
    }
    return 0;
}

void set_ticket_seats(std::vector<std::vector<int>>& seats, const Request& req, bool taken) {
    auto fill = [&](std::size_t start, std::size_t finish, std::size_t first_seat) {
        for (std::size_t part = start - 1; part < finish - 1; ++part) {
            for (std::size_t seat = first_seat - 1; seat < first_seat - 1 + req.group_size; ++seat) {
                seats[part][seat] = taken;
            }
        }
    };

    if (req.status == Status::seated) {
        fill(req.start, req.finish, req.first_seat);
    } else if (req.status == Status::move) {
        fill(req.start, req.change_at, req.first_seat);
        fill(req.change_at, req.finish, req.second_seat);
    }
}

void assign_ticket(std::vector<std::vector<int>>& seats, Request& req) {
    req.status = Status::wait;
    req.change_at = 0;
    req.first_seat = 0;
    req.second_seat = 0;

    std::size_t first_seat = find_block(seats, req.start, req.finish, req.group_size);
    if (first_seat != 0) {
        req.status = Status::seated;
        req.first_seat = first_seat;
        set_ticket_seats(seats, req, true);
        return;
    }

    for (std::size_t change_at = req.finish - 1; change_at > req.start; --change_at) {
        first_seat = find_block(seats, req.start, change_at, req.group_size);
        if (first_seat == 0) {
            continue;
        }
        const std::size_t second_seat = find_block(seats, change_at, req.finish, req.group_size);
        if (second_seat != 0) {
            req.status = Status::move;
            req.change_at = change_at;
            req.first_seat = first_seat;
            req.second_seat = second_seat;
            set_ticket_seats(seats, req, true);
            return;
        }
    }
}

void solve(std::istream& input, std::ostream& output) {
    std::size_t station_count{};
    std::size_t seat_count{};
    std::size_t step_count{};
    input >> station_count >> seat_count >> step_count;

    std::vector<std::vector<int>> seats(station_count - 1, std::vector<int>(seat_count, 0));
    std::vector<Request> requests;

    for (std::size_t step = 0; step < step_count; ++step) {
        std::string command;
        int id{};
        input >> command >> id;

        if (command == "BOOK") {
            std::size_t start{}, finish{}, group_size{};
            input >> start >> finish >> group_size;

            Request req{id, start, finish, group_size};
            assign_ticket(seats, req);
            requests.push_back(req);
        } else if (command == "CANCEL") {
            bool seats_freed = false;
            for (Request& req : requests) {
                if (req.active && req.id == id) {
                    seats_freed = req.status != Status::wait;
                    set_ticket_seats(seats, req, false);
                    req.active = false;
                    break;
                }
            }

            if (seats_freed) {
                for (Request& req : requests) {
                    if (req.active && req.status == Status::wait) {
                        assign_ticket(seats, req);
                    }
                }
            }
        }
    }

    std::size_t active_count = 0;
    for (const Request& req : requests) {
        if (req.active) {
            ++active_count;
        }
    }

    output << "ACTIVE " << active_count << '\n';
    for (const Request& req : requests) {
        if (!req.active) {
            continue;
        }
        if (req.status == Status::seated) {
            output << "SEATED " << req.id << ' ' << req.first_seat << '\n';
        } else if (req.status == Status::move) {
            output << "MOVE " << req.id << ' ' << req.change_at << ' ' << req.first_seat << ' ' << req.second_seat << '\n';
        } else {
            output << "WAIT " << req.id << '\n';
        }
    }
}
