#pragma once
#include <string>
#include "common.h"
#include "parser.h"
#include "environment.h"
#include "robot.h"
#include "request.h"
#include "coordinator.h"
#include "record.h"
struct Event {
    int time = 0;
    EventType type = BLOCK;
    int id = 0;
    int value = 0;
};
class EventQueue {
public:
    EventQueue() : current(0) {}
    void addEvent(int time, EventType type, int id, int value = 0);
    void sortEvents();
    bool getNextEvent(int step, Event& e);
private:
    DynArray<Event> events;
    int current;
};
class Simulation {
public:
    Simulation();
    ~Simulation();
    bool load(const string& scenarioPath, const string& logPath);
    bool isLoaded() const { return coordinator != nullptr; }
    void runSteps(int count, bool showEvents = false);
    void runAll();
    void printEnvironment();
    void printRobots() const;
    void printRequests() const;
    void printStats() const;
private:
    Environment env;
    ScenarioData scenario;
    RobotFleet* fleet;
    RequestManager* requests;
    Coordinator* coordinator;
    EventQueue events;
    Logger logger;
    int currentStep;
    int lastUnblock;
    double runClock;
    DynArray<int> previousPlace, previousBattery, previousState;
    Simulation(const Simulation&);
    Simulation& operator=(const Simulation&);
    void release();
    bool buildWorld();
    void step();
    void processEvents();
    void addRequests();
    void recordChanges();
    void snapshot();
    bool isFinished() const;
    Stats collectStats() const;
    void writeStats(ostream& out) const;
};
