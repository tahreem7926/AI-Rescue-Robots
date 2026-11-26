#pragma once
#include "robot.h"
#include "request.h"
#include "environment.h"
#include "record.h"
struct CoordParams {
    int batteryPerCost;
    int batteryPerWork;
    int rechargePerStep;
    int speed;
    int lowPercent;
    CoordParams() : batteryPerCost(1), batteryPerWork(1), rechargePerStep(10), speed(1), lowPercent(30) {}
};
class Coordinator {
public:
    Coordinator(RobotFleet& fleet, RequestManager& requests, Environment& env, const CoordParams& params, Logger& logger);
    void updateRobots(int step, bool unblockPending);
    int assignRequests(int step, bool unblockPending);
    bool robotOffline(int step, int robotId);
    bool robotOnline(int step, int robotId);
    int assignments;
    int reassignments;
    int conflicts;
    int reroutes;
    int unitsMoved;
    int batteryUsed;
private:
    RobotFleet& fleet;
    RequestManager& requests;
    Environment& env;
    CoordParams params;
    Logger& logger;
    bool isLow(const Robot& r) const;
    void goChargeIfLow(int step, Robot& r, bool onlyHere);
    bool planRoute(Robot& r, int to);
    bool follow(int step, Robot& r);
    void giveBack(int step, Robot& r);
    bool change(int step, Robot& r, RobotState next);
    void failRequest(int step, Request& q, const char* reason);
    bool hasCapableRobot(Category c) const;
    bool capableRobotCanReach(const Request& q);
};
