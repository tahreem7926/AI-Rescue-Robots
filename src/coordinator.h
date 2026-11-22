#pragma once
#include "robot.h"
#include "request.h"
#include "environment.h"

struct CoordParams {
    int batteryPerCost;
    int batteryPerWork;
    int rechargePerStep;
    int speed;
    int lowPercent;
    CoordParams() : batteryPerCost(1), batteryPerWork(1), rechargePerStep(10), speed(1), lowPercent(30) {}
};

typedef void (*NoteFn)(int step, const char* kind, int id, int a, int b);

class Coordinator {
public:
    Coordinator(RobotFleet& fleet, RequestManager& requests, Environment& env, const CoordParams& params);

    void setNote(NoteFn fn) { note = fn; }

    void updateRobots(int step, bool unblockPending);

    int assignRequests(int step, bool unblockPending);

    bool robotOffline(int step, int robotId);
    bool robotOnline(int step, int robotId);

    int assignments;
    int reassignments;
    int conflicts;
    int failedRequests;
    int reroutes;
    int unitsMoved;
    int batteryUsed;

private:
    RobotFleet& fleet;
    RequestManager& requests;
    Environment& env;
    CoordParams params;
    NoteFn note;

    bool isLow(const Robot& r) const;
    void goChargeIfLow(int step, Robot& r, bool onlyHere);
    bool planRoute(Robot& r, int to);
    bool follow(int step, Robot& r);
    void giveBack(int step, Robot& r);
    bool change(int step, Robot& r, RobotState next);
    void tell(int step, const char* kind, int id, int a, int b);
    bool someoneCanEverServe(Category c) const;
    bool someoneCanReach(const Request& q);
};
