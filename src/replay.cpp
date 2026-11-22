#include "replay.h"
#include <ostream>
#include <fstream>

static const char* ROBOT_STATE[] = {"AVAILABLE", "TRAVELLING", "PERFORMING", "RETURNING", "RECHARGING", "OFFLINE"};
static const char* REQUEST_STATE[] = {"PENDING", "ASSIGNED", "IN_PROGRESS", "COMPLETED", "FAILED"};

void replayScenario(std::ostream& out, const std::string& scenarioPath) {
    std::ifstream in(scenarioPath.c_str());
    std::string line;
    out << "BEGIN_SCENARIO\n";
    while (std::getline(in, line)) out << line << "\n";
    out << "END_SCENARIO\n";
}

void replayStep(std::ostream& out, int step) {
    out << "STEP " << step << "\n";
}

void replayEvent(std::ostream& out, const std::string& text) {
    out << "EVENT " << text << "\n";
}

void replayRoad(std::ostream& out, int connectionId, bool blocked) {
    out << "ROAD " << connectionId << (blocked ? " BLOCKED" : " OPEN") << "\n";
}

void replayStation(std::ostream& out, int place, bool up) {
    out << "STATION " << place << (up ? " UP" : " DOWN") << "\n";
}

void replayState(std::ostream& out, const RobotFleet& fleet, const RequestManager& requests) {
    for (int i = 0; i < fleet.size(); i++) {
        const Robot& r = fleet.at(i);
        out << "ROBOT " << r.id << " " << r.location << " " << ROBOT_STATE[r.state] << " " << r.battery
            << " " << r.requestId << " " << r.targetPlace << " " << r.travelLeft << "\n";
    }
    for (int i = 0; i < requests.size(); i++) {
        const Request& q = requests.at(i);
        out << "REQUEST " << q.id << " " << (q.released ? REQUEST_STATE[q.state] : "NEW") << " " << q.robotId << "\n";
    }
}
