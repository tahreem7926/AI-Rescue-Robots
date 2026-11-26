#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include "common.h"
class Logger {
public:
    bool startLog(const string& path) {
        closeLog();
        file.open(path.c_str());
        return file.is_open();
    }
    void showOnScreen(bool on) { screen = on; }
    void writeText(int step, const char* kind, int id, const string& text) {
        if (file.is_open()) file << step << " | " << kind << " | " << id << " | " << text << endl;
        if (screen && string(kind) != "ROBOT_BATTERY") cout << "  " << kind << " | " << id << " | " << text << endl;
    }
    void writeRaw(const string& text) {
        if (file.is_open()) file << text << endl;
    }
    void closeLog() {
        if (file.is_open()) file.close();
    }
private:
    ofstream file;
    bool screen = false;
};
struct Stats {
    int totalRequests = 0;
    int completedRequests = 0;
    int failedRequests = 0;
    int totalResponseTime = 0;
    int maximumResponseTime = 0;
    int totalRobots = 0;
    int totalSteps = 0;
    int busyRobotSteps = 0;
    int movementCost = 0;
    int batteryUsed = 0;
    int conflicts = 0;
    int reassignments = 0;
    double runningTime = 0;
    void requestCompleted(int responseTime) {
        completedRequests++;
        totalResponseTime += responseTime;
        if (responseTime > maximumResponseTime) maximumResponseTime = responseTime;
    }
    int remainingRequests() const { return totalRequests - completedRequests - failedRequests; }
    double averageResponseTime() const { return completedRequests == 0 ? 0 : (double)totalResponseTime / completedRequests; }
    double robotUtilisation() const { return totalRobots == 0 || totalSteps == 0 ? 0 : (double)busyRobotSteps / (totalRobots * totalSteps) * 100; }
    void display(ostream& out) const {
        out << "\n  SIMULATION STATISTICS  \n";
        out << "Total Requests: " << totalRequests << endl;
        out << "Completed Requests: " << completedRequests << endl;
        out << "Failed Requests: " << failedRequests << endl;
        out << "Remaining Requests: " << remainingRequests() << endl;
        out << "\nAverage Response Time: " << averageResponseTime() << endl;
        out << "Maximum Response Time: " << maximumResponseTime << endl;
        out << "\nRobot Utilisation: " << robotUtilisation() << "%" << endl;
        out << "Total Movement Cost: " << movementCost << endl;
        out << "Total Battery Used: " << batteryUsed << endl;
        out << "\nConflicts: " << conflicts << endl;
        out << "Reassignments: " << reassignments << endl;
        out << "Running Time: " << runningTime << endl;
        out << endl;
    }
};
