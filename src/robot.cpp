#include "robot.h"

static const bool ALLOWED[6][6] = {
     {0, 1, 0, 1, 1, 1},
     {1, 1, 1, 0, 0, 1},
     {1, 0, 0, 1, 0, 1},
     {1, 0, 0, 0, 1, 1},
     {1, 0, 0, 0, 0, 1},
     {1, 0, 0, 0, 0, 0}
};

Robot::Robot() : id(0), location(0), cap(CAP_GENERAL), state(AVAILABLE), battery(0), maxBattery(0), requestId(0), targetPlace(0), travelLeft(0), leg(0), legDone(0), stalled(false), workLeft(0), busySteps(0) {
    route.count = 0;
    route.cost = 0;
}

void Robot::init(int robotId, int startLocation, Capability capability, int maxBat, int initialBat) {
    id = robotId;
    location = startLocation;
    cap = capability;
    state = AVAILABLE;
    maxBattery = maxBat < 0 ? 0 : maxBat;
    battery = initialBat;
    if (battery < 0) battery = 0;
    if (battery > maxBattery) battery = maxBattery;
    requestId = 0;
    targetPlace = startLocation;
    travelLeft = 0;
    route.count = 0;
    route.cost = 0;
    leg = 0;
    legDone = 0;
    stalled = false;
    workLeft = 0;
    busySteps = 0;
}

bool Robot::setState(RobotState next) {
    if (!ALLOWED[state][next]) return false;
    state = next;
    return true;
}

bool Robot::canServe(Category c) const {
    switch (cap) {
        case CAP_GENERAL: return true;
        case CAP_MEDICAL: return c == CAT_MEDICAL;
        case CAP_FIRE:    return c == CAT_FIRE;
        case CAP_SUPPLY:  return c == CAT_SUPPLY;
        case CAP_SEARCH:  return c == CAT_SEARCH;
    }
    return false;
}

bool Robot::consume(int amount) {
    if (amount < 0 || amount > battery) return false;
    battery -= amount;
    return true;
}

void Robot::recharge(int amount) {
    if (amount <= 0) return;
    battery += amount;
    if (battery > maxBattery) battery = maxBattery;
}

bool Robot::hasEnough(int need) const {
    return battery >= need;
}

static const int MAX_ROBOT_ID = 1000000;

RobotFleet::RobotFleet() : robots(nullptr), count(0), capacity(0), indexOfId(nullptr), idCapacity(0) {}

RobotFleet::RobotFleet(const RobotFleet& other) : robots(nullptr), count(0), capacity(0), indexOfId(nullptr), idCapacity(0) {
    copyFrom(other);
}

RobotFleet& RobotFleet::operator=(const RobotFleet& other) {
    if (this != &other) {
        release();
        copyFrom(other);
    }
    return *this;
}

RobotFleet::~RobotFleet() {
    release();
}

void RobotFleet::release() {
    delete[] robots;
    delete[] indexOfId;
    robots = nullptr;
    indexOfId = nullptr;
    count = 0;
    capacity = 0;
    idCapacity = 0;
}

void RobotFleet::copyFrom(const RobotFleet& other) {
    count = other.count;
    capacity = other.capacity;
    idCapacity = other.idCapacity;
    robots = capacity > 0 ? new Robot[capacity] : nullptr;
    for (int i = 0; i < count; i++) robots[i] = other.robots[i];
    indexOfId = idCapacity > 0 ? new int[idCapacity] : nullptr;
    for (int i = 0; i < idCapacity; i++) indexOfId[i] = other.indexOfId[i];
}

void RobotFleet::rebuildIndex() {
    int maxId = 0;
    for (int i = 0; i < count; i++)
        if (robots[i].id > maxId) maxId = robots[i].id;
    if (maxId + 1 > idCapacity) {
        delete[] indexOfId;
        idCapacity = maxId + 1;
        indexOfId = new int[idCapacity];
    }
    for (int i = 0; i < idCapacity; i++) indexOfId[i] = -1;
    for (int i = 0; i < count; i++) indexOfId[robots[i].id] = i;
}

bool RobotFleet::addRobot(const Robot& r) {
    if (r.id <= 0 || r.id > MAX_ROBOT_ID) return false;
    if (find(r.id) != nullptr) return false;

    if (count == capacity) {
        int newCapacity = capacity == 0 ? 8 : capacity * 2;
        Robot* bigger = new Robot[newCapacity];
        for (int i = 0; i < count; i++) bigger[i] = robots[i];
        delete[] robots;
        robots = bigger;
        capacity = newCapacity;
    }

    int pos = count;
    while (pos > 0 && robots[pos - 1].id > r.id) {
        robots[pos] = robots[pos - 1];
        pos--;
    }
    robots[pos] = r;
    count++;
    rebuildIndex();
    return true;
}

int RobotFleet::size() const { return count; }

Robot& RobotFleet::at(int index) { return robots[index]; }
const Robot& RobotFleet::at(int index) const { return robots[index]; }

Robot* RobotFleet::find(int id) {
    if (id <= 0 || id >= idCapacity) return nullptr;
    int index = indexOfId[id];
    return index < 0 ? nullptr : &robots[index];
}

const Robot* RobotFleet::find(int id) const {
    if (id <= 0 || id >= idCapacity) return nullptr;
    int index = indexOfId[id];
    return index < 0 ? nullptr : &robots[index];
}

int RobotFleet::availableCount() const {
    int n = 0;
    for (int i = 0; i < count; i++)
        if (robots[i].state == AVAILABLE) n++;
    return n;
}
