#include "solve.hpp"
#include <algorithm>
#include <cstddef>
#include <istream>
#include <map>
#include <ostream>
#include <string>
#include <vector>

struct Node {
    std::string name;
    int work_time = 0;
    std::vector<std::string> needs;
    bool old = false;
    bool needed = false;
    int state = 0;
};

template<class T, class Pred>
std::vector<std::size_t> matching_indices(const std::vector<T>& values, Pred check) {
    std::vector<std::size_t> result;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (check(values[i])) result.push_back(i);
    }
    return result;
}

void mark_needed(std::size_t task_index, std::vector<Node>& tasks, const std::map<std::string, std::size_t>& index_by_name) {
    if (tasks[task_index].needed) return;
    tasks[task_index].needed = true;

    for (const std::string& name : tasks[task_index].needs) {
        mark_needed(index_by_name.at(name), tasks, index_by_name);
    }
}

struct Worker {
    std::size_t task_index = 0;
    int finish_time = 0;
};

struct Job {
    int start_time;
    int finish_time;
    std::size_t worker;
    std::string name;
};

void solve(std::istream& input, std::ostream& output) {
    std::size_t task_count{}, worker_count{}, changed_count{}, goal_count{};
    input >> task_count >> worker_count >> changed_count >> goal_count;

    std::vector<Node> tasks(task_count);
    std::map<std::string, std::size_t> index_by_name;

    for (std::size_t i = 0; i < task_count; ++i) {
        std::size_t need_count{};
        input >> tasks[i].name >> tasks[i].work_time >> need_count;

        for (std::size_t j = 0; j < need_count; ++j) {
            std::string name;
            input >> name;
            tasks[i].needs.push_back(name);
        }

        index_by_name[tasks[i].name] = i;
    }

    for (std::size_t i = 0; i < changed_count; ++i) {
        std::string name;
        input >> name;
        tasks[index_by_name.at(name)].old = true;
    }

    for (std::size_t i = 0; i < goal_count; ++i) {
        std::string name;
        input >> name;
        mark_needed(index_by_name.at(name), tasks, index_by_name);
    }

    bool changed = true;

    while (changed) {
        changed = false;

        for (Node& task : tasks) {
            if (task.old) continue;

            for (const std::string& name : task.needs) {
                if (tasks[index_by_name.at(name)].old) {
                    task.old = true;
                    changed = true;
                    break;
                }
            }
        }
    }

    auto plan = matching_indices(tasks, [](const Node& task) {
        return task.needed && task.old && task.work_time > 0;
    });

    std::vector<Worker> workers(worker_count, Worker{tasks.size(), 0});
    std::vector<Job> jobs;
    int time_now = 0;
    std::size_t done_count = 0;

    while (done_count < plan.size()) {
        for (Worker& worker : workers) {
            if (worker.task_index != tasks.size() && worker.finish_time == time_now) {
                tasks[worker.task_index].state = 2;
                worker.task_index = tasks.size();
                ++done_count;
            }
        }

        auto ready_tasks = matching_indices(tasks, [&tasks, &index_by_name](const Node& task) {
            if (!task.needed || !task.old || task.work_time == 0 || task.state != 0)
                return false;

            for (const std::string& name : task.needs) {
                const Node& need = tasks[index_by_name.at(name)];

                if (need.needed && need.old && need.work_time > 0 && need.state != 2) return false;
            }

            return true;
        });

        std::sort(ready_tasks.begin(), ready_tasks.end(), [&tasks](std::size_t a, std::size_t b) {
            return tasks[a].name < tasks[b].name;
        });

        std::size_t next_ready = 0;

        for (std::size_t i = 0; i < worker_count && next_ready < ready_tasks.size(); ++i) {
            if (workers[i].task_index != tasks.size()) continue;

            std::size_t task_index = ready_tasks[next_ready++];
            workers[i].task_index = task_index;
            workers[i].finish_time = time_now + tasks[task_index].work_time;
            tasks[task_index].state = 1;
            jobs.push_back(Job{time_now, workers[i].finish_time, i + 1, tasks[task_index].name});
        }

        int next_time = -1;

        for (const Worker& worker : workers) {
            if (worker.task_index != tasks.size() && (next_time == -1 || worker.finish_time < next_time))
                next_time = worker.finish_time;
        }

        if (next_time != -1) time_now = next_time;
    }

    output << "PLAN " << jobs.size() << ' ' << time_now << '\n';

    for (const Job& job : jobs) {
        output << job.start_time << ' ' << job.finish_time << ' ' << job.worker << ' ' << job.name << '\n';
    }
}
