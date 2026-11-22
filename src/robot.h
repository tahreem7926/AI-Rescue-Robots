#pragma once
#include "common.h"
#include "environment.h"

struct Robot {
    int id;
    int location;
    Capability cap;
    RobotState state;
    int battery;
    int maxBattery;
    int requestId;
    int targetPlace;
    int travelLeft;
    Route route;
    int leg;
    int legDone;
    bool stalled;
    int workLeft;
    int busySteps;

    Robot();

    void init(int robotId, int startLocation, Capability capability, int maxBat, int initialBat);

    bool setState(RobotState next);
    bool canServe(Category c) const;

    bool consume(int amount);
    void recharge(int amount);
    bool hasEnough(int need) const;
};

class RobotFleet {
public:
    RobotFleet();
    RobotFleet(const RobotFleet& other);
    RobotFleet& operator=(const RobotFleet& other);
    ~RobotFleet();

    bool addRobot(const Robot& r);
    int size() const;
    Robot& at(int index);
    const Robot& at(int index) const;
    Robot* find(int id);
    const Robot* find(int id) const;
    int availableCount() const;

private:
    Robot* robots;
    int count;
    int capacity;
    int* indexOfId;
    int idCapacity;

    void rebuildIndex();
    void copyFrom(const RobotFleet& other);
    void release();
};
