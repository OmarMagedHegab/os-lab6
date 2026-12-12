#include "lab6.h"
#include <algorithm>
#include <queue>

using namespace std;

// Policy 2: Round Robin with time quantum q
Result runRR(const vector<Process> &processes, int lastInstant, int quantum) {
    int n = processes.size();
    Result res;
    res.timeline.assign(n, string(lastInstant, ' '));
    res.finish.assign(n, 0);

    vector<Process> sorted = processes;
    sort(sorted.begin(), sorted.end(), compareArrival);

    vector<int> remaining(n);
    for (int i = 0; i < n; i++) {
        remaining[i] = sorted[i].service;
    }

    queue<int> ready;
    int nextIdx = 0;
    int currentTime = 0;
    int completed = 0;

    while (completed < n) {
        // add any processes that have arrived by now
        while (nextIdx < n && sorted[nextIdx].arrival <= currentTime) {
            ready.push(nextIdx);
            nextIdx++;
        }

        // if CPU is idle, jump to the next arriving process
        if (ready.empty()) {
            currentTime = sorted[nextIdx].arrival;
            while (nextIdx < n && sorted[nextIdx].arrival <= currentTime) {
                ready.push(nextIdx);
                nextIdx++;
            }
        }

        int idx = ready.front();
        ready.pop();

        int runTime = min(quantum, remaining[idx]);
        for (int k = 0; k < runTime; k++) {
            if (currentTime < lastInstant) {
                res.timeline[sorted[idx].id][currentTime] = '*';
            }
            currentTime++;
        }
        remaining[idx] -= runTime;

        // new arrivals enter the queue before the preempted process goes back
        while (nextIdx < n && sorted[nextIdx].arrival <= currentTime) {
            ready.push(nextIdx);
            nextIdx++;
        }

        if (remaining[idx] > 0) {
            ready.push(idx);
        } else {
            res.finish[sorted[idx].id] = currentTime;
            completed++;
        }
    }

    fillReady(res, processes, lastInstant, false);
    return res;
}