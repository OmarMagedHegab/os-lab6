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