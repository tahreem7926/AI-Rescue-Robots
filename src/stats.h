#pragma once
#include <iostream>
using namespace std;

class Stats
{
private:
    int totalRequests;
    int completedRequests;
    int failedRequests;

    int totalResponseTime;
    int maximumResponseTime;

    int totalRobots;
    int totalSteps;
    int busyRobotSteps;

    double totalMovementCost;
    double totalBatteryUsed;

    int conflicts;
    int reassignments;

    double runningTime;

public:

    Stats()
    {
        totalRequests = 0;
        completedRequests = 0;
        failedRequests = 0;

        totalResponseTime = 0;
        maximumResponseTime = 0;

        totalRobots = 0;
        totalSteps = 0;
        busyRobotSteps = 0;

        totalMovementCost = 0;
        totalBatteryUsed = 0;

        conflicts = 0;
        reassignments = 0;

        runningTime = 0;
    }

    void setTotalRequests(int total)
    {
        totalRequests = total;
    }

    void requestCompleted(int responseTime)
    {
        completedRequests++;

        totalResponseTime += responseTime;

        if (responseTime > maximumResponseTime)
        {
            maximumResponseTime = responseTime;
        }
    }

    void requestFailed()
    {
        failedRequests++;
    }

    void setRobotCount(int count)
    {
        totalRobots = count;
    }

    void setTotalSteps(int steps)
    {
        totalSteps = steps;
    }

    void addBusyRobotSteps(int steps)
    {
        busyRobotSteps += steps;
    }

    void addMovementCost(double cost)
    {
        totalMovementCost += cost;
    }

    void addBatteryUsed(double battery)
    {
        totalBatteryUsed += battery;
    }

    void addConflict()
    {
        conflicts++;
    }

    void addReassignment()
    {
        reassignments++;
    }

    void setRunningTime(double time)
    {
        runningTime = time;
    }

    int getRemainingRequests()
    {
        return totalRequests - completedRequests - failedRequests;
    }

    double getAverageResponseTime()
    {
        if (completedRequests == 0)
            return 0;

        return (double)totalResponseTime / completedRequests;
    }

    double getMaximumResponseTime()
    {
        return maximumResponseTime;
    }

    double getRobotUtilisation()
    {
        if (totalRobots == 0 || totalSteps == 0)
            return 0;

        return ((double)busyRobotSteps / (totalRobots * totalSteps)) * 100;
    }

    void display(std::ostream& out = std::cout)
    {
        out << "\n  SIMULATION STATISTICS  \n";

        out << "Total Requests: " << totalRequests << endl;
        out << "Completed Requests: " << completedRequests << endl;
        out << "Failed Requests: " << failedRequests << endl;
        out << "Remaining Requests: " << getRemainingRequests() << endl;

        out << "\nAverage Response Time: "
            << getAverageResponseTime() << endl;

        out << "Maximum Response Time: "
            << getMaximumResponseTime() << endl;

        out << "\nRobot Utilisation: "
            << getRobotUtilisation() << "%" << endl;

        out << "Total Movement Cost: "
            << totalMovementCost << endl;

        out << "Total Battery Used: "
            << totalBatteryUsed << endl;

        out << "\nConflicts: " << conflicts << endl;
        out << "Reassignments: " << reassignments << endl;

        out << "Running Time: " << runningTime << endl;

        out <<endl;
    }
};
