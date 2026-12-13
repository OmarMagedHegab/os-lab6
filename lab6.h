#ifndef LAB6_H
#define LAB6_H

#include <string>
#include <vector>

struct Process {
    char name;
    int arrival;
    int service; // service time for policies 1-7, initial priority for Aging
    int id;      // keeps original input order
};

struct Policy {
    int type;
    int quantum; // used for RR and Aging
};

struct Result {
    std::vector<std::string> timeline; // '*', '.', or ' ' for each tick
    std::vector<int> finish;
};

void fillReady(Result &res, const std::vector<Process> &processes, int lastInstant, bool isAging);
bool compareArrival(Process a, Process b);

// Part 1 schedulers
Result runFCFS(const std::vector<Process> &processes, int lastInstant);
Result runSPN(const std::vector<Process> &processes, int lastInstant);
Result runSRT(const std::vector<Process> &processes, int lastInstant);
Result runHRRN(const std::vector<Process> &processes, int lastInstant);

// Part 2 schedulers
Result runRR(const std::vector<Process> &processes, int lastInstant, int quantum);
Result runFB1(const std::vector<Process> &processes, int lastInstant);
Result runFB2i(const std::vector<Process> &processes, int lastInstant);
Result runAging(const std::vector<Process> &processes, int lastInstant, int quantum);

#endif