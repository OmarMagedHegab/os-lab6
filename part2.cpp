#include "lab6.h"

#include <algorithm>
#include <deque>
#include <map>
#include <stdexcept>
#include <vector>

using namespace std;

namespace {

// Allocate a result without modifying the original process descriptions.
Result makeResult(int count, int lastInstant) {
    Result result;
    result.timeline.assign(count, string(lastInstant, ' '));
    result.finish.assign(count, 0);
    return result;
}

Result runFeedback(const vector<Process> &processes,
                   int lastInstant,
                   bool exponentialQuantum) {
    const int n = static_cast<int>(processes.size());
    Result result = makeResult(n, lastInstant);

    vector<Process> sorted = processes;
    sort(sorted.begin(), sorted.end(), compareArrival);

    vector<int> remaining(n);
    for (int i = 0; i < n; ++i) {
        remaining[i] = sorted[i].service;
    }

    // Smaller level number means higher priority.
    map<int, deque<int>> queues;

    int next = 0;
    int completed = 0;
    int time = 0;

    auto addArrivals = [&]() {
        while (next < n && sorted[next].arrival <= time) {
            queues[0].push_back(next);
            ++next;
        }
    };

    while (completed < n) {
        addArrivals();

        // Jump over idle CPU time.
        if (queues.empty()) {
            if (next >= n) {
                break;
            }

            time = max(time, sorted[next].arrival);
            addArrivals();
        }

        auto highest = queues.begin();
        const int level = highest->first;
        const int index = highest->second.front();

        highest->second.pop_front();

        if (highest->second.empty()) {
            queues.erase(highest);
        }

        /*
         * Calculate min(quantum, remaining service) without shifting an
         * integer by an unsafe number of bits.
         */
        int runTime = 1;

        if (exponentialQuantum) {
            long long quantum = 1;

            for (int i = 0;
                 i < level && quantum < remaining[index];
                 ++i) {
                quantum *= 2;
            }

            runTime = static_cast<int>(
                min<long long>(quantum, remaining[index])
            );
        } else {
            runTime = min(1, remaining[index]);
        }

        // Execute the complete allocated slice.
        for (int tick = 0; tick < runTime; ++tick) {
            if (time < lastInstant) {
                result.timeline[sorted[index].id][time] = '*';
            }

            ++time;
        }

        remaining[index] -= runTime;

        // Include arrivals at the exact end of this slice before demotion.
        addArrivals();

        if (remaining[index] == 0) {
            result.finish[sorted[index].id] = time;
            ++completed;
        } else {
            /*
             * If nobody else is waiting, keep the same priority level.
             * Otherwise, demote by one level.
             */
            const int nextLevel = queues.empty() ? level : level + 1;
            queues[nextLevel].push_back(index);
        }
    }

    fillReady(result, processes, lastInstant, false);
    return result;
}

} // namespace

// Policy 2: Round Robin.
Result runRR(const vector<Process> &processes,
             int lastInstant,
             int quantum) {
    if (quantum <= 0) {
        throw invalid_argument("Round Robin quantum must be positive");
    }

    const int n = static_cast<int>(processes.size());
    Result result = makeResult(n, lastInstant);

    vector<Process> sorted = processes;
    sort(sorted.begin(), sorted.end(), compareArrival);

    vector<int> remaining(n);
    for (int i = 0; i < n; ++i) {
        remaining[i] = sorted[i].service;
    }

    deque<int> ready;
    int next = 0;
    int time = 0;
    int completed = 0;

    auto addArrivals = [&]() {
        while (next < n && sorted[next].arrival <= time) {
            ready.push_back(next);
            ++next;
        }
    };

    while (completed < n) {
        addArrivals();

        if (ready.empty()) {
            if (next >= n) {
                break;
            }

            time = max(time, sorted[next].arrival);
            addArrivals();
        }

        const int index = ready.front();
        ready.pop_front();

        const int runTime = min(quantum, remaining[index]);

        for (int tick = 0; tick < runTime; ++tick) {
            if (time < lastInstant) {
                result.timeline[sorted[index].id][time] = '*';
            }

            ++time;
        }

        remaining[index] -= runTime;

        // Arrivals enter before the expired process is requeued.
        addArrivals();

        if (remaining[index] == 0) {
            result.finish[sorted[index].id] = time;
            ++completed;
        } else {
            ready.push_back(index);
        }
    }

    fillReady(result, processes, lastInstant, false);
    return result;
}

// Policy 6: Feedback with quantum 1 at every level.
Result runFB1(const vector<Process> &processes, int lastInstant) {
    return runFeedback(processes, lastInstant, false);
}

// Policy 7: Feedback with quantum 2^i at level i.
Result runFB2i(const vector<Process> &processes, int lastInstant) {
    return runFeedback(processes, lastInstant, true);
}

// Policy 8: Aging. The service field contains the initial priority.
Result runAging(const vector<Process> &processes,
                int lastInstant,
                int quantum) {
    if (quantum <= 0) {
        throw invalid_argument("Aging quantum must be positive");
    }

    const int n = static_cast<int>(processes.size());
    Result result = makeResult(n, lastInstant);

    vector<Process> sorted = processes;
    sort(sorted.begin(), sorted.end(), compareArrival);

    vector<long long> priority(n);
    for (int i = 0; i < n; ++i) {
        priority[i] = sorted[i].service;
    }

    /*
     * Only waiting processes are stored here.
     * The currently running process is kept separately.
     */
    deque<int> ready;

    int next = 0;
    int time = 0;
    int current = -1;

    auto addArrivals = [&]() {
        while (next < n && sorted[next].arrival <= time) {
            ready.push_back(next);
            ++next;
        }
    };

    while (time < lastInstant) {
        addArrivals();

        if (current == -1 && ready.empty()) {
            if (next >= n) {
                break;
            }

            time = max(time, sorted[next].arrival);

            if (time >= lastInstant) {
                break;
            }

            addArrivals();
        }

        // Reset the outgoing process, but do not age it.
        if (current != -1) {
            priority[current] = sorted[current].service;
        }

        // Every process already waiting gains one priority point.
        for (int index : ready) {
            ++priority[index];
        }

        /*
         * Put the outgoing process behind processes already waiting.
         * This implements round robin when priorities are equal.
         */
        if (current != -1) {
            ready.push_back(current);
            current = -1;
        }

        /*
         * Select the first highest-priority process.
         * Erase only that process; preserve every other process's order.
         */
        auto best = ready.begin();

        for (auto it = ready.begin(); it != ready.end(); ++it) {
            if (priority[*it] > priority[*best]) {
                best = it;
            }
        }

        current = *best;
        ready.erase(best);

        const int runTime = min(quantum, lastInstant - time);

        for (int tick = 0; tick < runTime; ++tick) {
            result.timeline[sorted[current].id][time] = '*';
            ++time;

            // Admit arrivals, without interrupting the current quantum.
            addArrivals();
        }
    }

    // Aging processes remain eligible throughout the displayed interval.
    fillReady(result, processes, lastInstant, true);
    return result;
}