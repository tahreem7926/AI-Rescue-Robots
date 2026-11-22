#pragma once
#include <string>
#include "common.h"
#include "dynarray.h"

struct LocRec  { int line; int id; std::string name; int type; };
struct RoadRec { int line; int id; int a; int b; int cost; bool blocked; };
struct RobotRec { int line; int id; int location; int cap; int maxBattery; int battery; };
struct ReqRec  { int line; int id; int time; int place; int category; int urgency; int duration; };
struct EventRec { int line; int time; int type; int id; int value; };

struct ScenarioData {
    std::string name;
    int maxSteps, speed, batteryPerCost, batteryPerWork, rechargePerStep;
    DynArray<LocRec> locs;
    DynArray<RoadRec> roads;
    DynArray<RobotRec> robots;
    DynArray<ReqRec> reqs;
    DynArray<EventRec> events;
    ScenarioData();
};

bool loadScenario(const char* path, ScenarioData& out, DynArray<std::string>& errors);
