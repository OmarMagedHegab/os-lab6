#include "lab6.h"
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <sstream>

using namespace std;

// strip spaces and \r in case test files have Windows line endings
string trim(string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == ' ' || s.back() == '\t')) {
        s.pop_back();
    }
    int i = 0;
    while (i < (int)s.size() && (s[i] == ' ' || s[i] == '\t')) {
        i++;
    }
    return s.substr(i);
}

string readLine() {
    string line;
    while (getline(cin, line)) {
        line = trim(line);
        if (!line.empty()) return line;
    }
    return "";
}

string getPolicyName(Policy p) {
    if (p.type == 1) return "FCFS";
    if (p.type == 2) return "RR-" + to_string(p.quantum);
    if (p.type == 3) return "SPN";
    if (p.type == 4) return "SRT";
    if (p.type == 5) return "HRRN";
    if (p.type == 6) return "FB-1";
    if (p.type == 7) return "FB-2i";
    if (p.type == 8) return "Aging";
    return "";
}

// mark waiting ticks with '.' between arrival and finish (or end of timeline for Aging)
void fillReady(Result &res, const vector<Process> &processes, int lastInstant, bool isAging) {
    int n = processes.size();
    for (int i = 0; i < n; i++) {
        int start = max(0, processes[i].arrival);
        int end = isAging ? lastInstant : min(res.finish[i], lastInstant);
        for (int t = start; t < end; t++) {
            if (res.timeline[i][t] == ' ') {
                res.timeline[i][t] = '.';
            }
        }
    }
}

void printTrace(Policy p, const vector<Process> &processes, int lastInstant, const Result &res) {
    // policy label takes 6 characters before the timeline starts
    string label = getPolicyName(p);
    while (label.size() < 6) {
        label += ' ';
    }

    cout << label;
    for (int t = 0; t <= lastInstant; t++) {
        cout << (t % 10) << ' ';
    }
    cout << "\n";

    // divider length scales with lastInstant (48 dashes when lastInstant = 20)
    string dashes(2 * lastInstant + 8, '-');
    cout << dashes << "\n";

    int n = processes.size();
    for (int i = 0; i < n; i++) {
        cout << processes[i].name << "     ";
        for (int t = 0; t < lastInstant; t++) {
            cout << '|' << res.timeline[i][t];
        }
        cout << "| \n";
    }

    cout << dashes << "\n\n";
}

// prints the stats table with fixed column widths to match diff output
void printStats(Policy p, const vector<Process> &processes, const Result &res) {
    string label = getPolicyName(p);
    int n = processes.size();

    printf("%s\n", label.c_str());

    printf("Process    |");
    for (int i = 0; i < n; i++) {
        printf("  %c  |", processes[i].name);
    }
    printf("\n");

    printf("Arrival    |");
    for (int i = 0; i < n; i++) {
        printf("%3d  |", processes[i].arrival);
    }
    printf("\n");

    printf("Service    |");
    for (int i = 0; i < n; i++) {
        printf("%3d  |", processes[i].service);
    }
    printf(" Mean|\n");

    printf("Finish     |");
    for (int i = 0; i < n; i++) {
        printf("%3d  |", res.finish[i]);
    }
    printf("-----|\n");

    printf("Turnaround |");
    double sumTurn = 0;
    for (int i = 0; i < n; i++) {
        int turn = res.finish[i] - processes[i].arrival;
        sumTurn += turn;
        printf("%3d  |", turn);
    }
    printf("%5.2f|\n", sumTurn / n);

    printf("NormTurn   |");
    double sumNorm = 0;
    for (int i = 0; i < n; i++) {
        int turn = res.finish[i] - processes[i].arrival;
        double norm = (double)turn / processes[i].service;
        sumNorm += norm;
        printf("%5.2f|", norm);
    }
    printf("%5.2f|\n\n", sumNorm / n);
}

int main() {
    string mode = readLine();

    // parse comma-separated policies (e.g. "1,2-4,8-1")
    string policyLine = readLine();
    vector<Policy> policies;
    stringstream ss(policyLine);
    string token;
    while (getline(ss, token, ',')) {
        token = trim(token);
        if (token.empty()) continue;

        Policy p;
        p.quantum = 0;
        size_t dash = token.find('-');
        if (dash != string::npos) {
            p.type = stoi(token.substr(0, dash));
            p.quantum = stoi(token.substr(dash + 1));
        } else {
            p.type = stoi(token);
        }
        policies.push_back(p);
    }

    int lastInstant = stoi(readLine());
    int n = stoi(readLine());

    // parse each process line: Name,Arrival,Service (or Priority for Aging)
    vector<Process> processes;
    for (int i = 0; i < n; i++) {
        string line = readLine();
        stringstream ps(line);
        string nameStr, arrStr, servStr;

        getline(ps, nameStr, ',');
        getline(ps, arrStr, ',');
        getline(ps, servStr, ',');

        Process proc;
        proc.name = trim(nameStr)[0];
        proc.arrival = stoi(trim(arrStr));
        proc.service = stoi(trim(servStr));
        proc.id = i;
        processes.push_back(proc);
    }

   // run and print each requested policy in order
    for (int i = 0; i < (int)policies.size(); i++) {
        Result res;
        if (policies[i].type == 1) {
            res = runFCFS(processes, lastInstant);
        } else if (policies[i].type == 2) {
            res = runRR(processes, lastInstant, policies[i].quantum);
        } else if (policies[i].type == 3) {
            res = runSPN(processes, lastInstant);
        } else if (policies[i].type == 4) {
            res = runSRT(processes, lastInstant);
        } else if (policies[i].type == 5) {
            res = runHRRN(processes, lastInstant);
        } else if (policies[i].type == 6) {
            res = runFB1(processes, lastInstant);
        } else if (policies[i].type == 7) {
            res = runFB2i(processes, lastInstant);
        } else if (policies[i].type == 8) {
            res = runAging(processes, lastInstant, policies[i].quantum);
        } else {
            res.timeline.assign(n, string(lastInstant, ' '));
            res.finish.assign(n, 0);
        }

        if (mode == "trace") {
            printTrace(policies[i], processes, lastInstant, res);
        } else if (mode == "stats") {
            printStats(policies[i], processes, res);
        }
    }

    return 0;
}