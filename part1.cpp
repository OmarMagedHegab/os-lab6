#include "lab6.h"
#include <algorithm>

using namespace std;

// sort by arrival time, and break ties using original input order
bool compareArrival(Process a, Process b) {
    if (a.arrival != b.arrival) {
        return a.arrival < b.arrival;
    }
    return a.id < b.id;
}

// Policy 1: First Come First Serve (non-preemptive)
Result runFCFS(const vector<Process> &processes, int lastInstant) {
    int n = processes.size();
    Result res;
    res.timeline.assign(n, string(lastInstant, ' '));
    res.finish.assign(n, 0);

    vector<Process> sorted = processes;
    sort(sorted.begin(), sorted.end(), compareArrival);

    int currentTime = 0;
    for (int i = 0; i < n; i++) {
        Process p = sorted[i];

        // if CPU is idle, jump to when this process arrives
        if (currentTime < p.arrival) {
            currentTime = p.arrival;
        }

        for (int k = 0; k < p.service; k++) {
            int t = currentTime + k;
            if (t < lastInstant) {
                res.timeline[p.id][t] = '*';
            }
        }

        currentTime += p.service;
        res.finish[p.id] = currentTime;
    }

    fillReady(res, processes, lastInstant, false);
    return res;
}

// Policy 3: Shortest Process Next (non-preemptive)
Result runSPN(const vector<Process> &processes, int lastInstant) {
    int n = processes.size();
    Result res;
    res.timeline.assign(n, string(lastInstant, ' '));
    res.finish.assign(n, 0);

    // sorting by arrival (then input order) makes tie-breaking automatic
    vector<Process> sorted = processes;
    sort(sorted.begin(), sorted.end(), compareArrival);

    vector<bool> done(n, false);
    int completed = 0;
    int currentTime = 0;

    while (completed < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (!done[i] && sorted[i].arrival <= currentTime) {
                if (best == -1 || sorted[i].service < sorted[best].service) {
                    best = i;
                }
            }
        }

        // if nothing has arrived yet, jump to the next arriving process
        if (best == -1) {
            for (int i = 0; i < n; i++) {
                if (!done[i]) {
                    currentTime = sorted[i].arrival;
                    break;
                }
            }
            continue;
        }

        Process p = sorted[best];
        for (int k = 0; k < p.service; k++) {
            int t = currentTime + k;
            if (t < lastInstant) {
                res.timeline[p.id][t] = '*';
            }
        }

        currentTime += p.service;
        res.finish[p.id] = currentTime;
        done[best] = true;
        completed++;
    }

    fillReady(res, processes, lastInstant, false);
    return res;
}

// Policy 4: Shortest Remaining Time (preemptive)
Result runSRT(const vector<Process> &processes, int lastInstant) {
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

    int completed = 0;
    int currentTime = 0;

    while (completed < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (remaining[i] > 0 && sorted[i].arrival <= currentTime) {
                if (best == -1 || remaining[i] < remaining[best]) {
                    best = i;
                }
            }
        }

        // if nothing is ready, jump to the next arriving process
        if (best == -1) {
            for (int i = 0; i < n; i++) {
                if (remaining[i] > 0) {
                    currentTime = sorted[i].arrival;
                    break;
                }
            }
            continue;
        }

        // run for 1 tick so a shorter arriving process can preempt it
        if (currentTime < lastInstant) {
            res.timeline[sorted[best].id][currentTime] = '*';
        }
        remaining[best]--;
        currentTime++;

        if (remaining[best] == 0) {
            res.finish[sorted[best].id] = currentTime;
            completed++;
        }
    }

    fillReady(res, processes, lastInstant, false);
    return res;
}

// Policy 5: Highest Response Ratio Next (non-preemptive)
Result runHRRN(const vector<Process> &processes, int lastInstant) {
    int n = processes.size();
    Result res;
    res.timeline.assign(n, string(lastInstant, ' '));
    res.finish.assign(n, 0);

    vector<Process> sorted = processes;
    sort(sorted.begin(), sorted.end(), compareArrival);

    vector<bool> done(n, false);
    int completed = 0;
    int currentTime = 0;

    while (completed < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (!done[i] && sorted[i].arrival <= currentTime) {
                if (best == -1) {
                    best = i;
                } else {
                    // cross-multiply (wait + service) / service to avoid float precision issues
                    long long numA = (currentTime - sorted[i].arrival) + sorted[i].service;
                    long long numB = (currentTime - sorted[best].arrival) + sorted[best].service;
                    if (numA * sorted[best].service > numB * sorted[i].service) {
                        best = i;
                    }
                }
            }
        }

        // if nothing is ready, jump to the next arriving process
        if (best == -1) {
            for (int i = 0; i < n; i++) {
                if (!done[i]) {
                    currentTime = sorted[i].arrival;
                    break;
                }
            }
            continue;
        }

        Process p = sorted[best];
        for (int k = 0; k < p.service; k++) {
            int t = currentTime + k;
            if (t < lastInstant) {
                res.timeline[p.id][t] = '*';
            }
        }

        currentTime += p.service;
        res.finish[p.id] = currentTime;
        done[best] = true;
        completed++;
    }

    fillReady(res, processes, lastInstant, false);
    return res;
}