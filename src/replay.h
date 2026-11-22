#pragma once
#include <iosfwd>
#include <string>
#include "robot.h"
#include "request.h"

void replayScenario(std::ostream& out, const std::string& scenarioPath);
void replayStep(std::ostream& out, int step);
void replayEvent(std::ostream& out, const std::string& text);
void replayRoad(std::ostream& out, int connectionId, bool blocked);
void replayStation(std::ostream& out, int place, bool up);
void replayState(std::ostream& out, const RobotFleet& fleet, const RequestManager& requests);
