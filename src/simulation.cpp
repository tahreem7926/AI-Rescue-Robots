#include "simulation.h"
#include <iostream>
#include <sstream>
#include <ctime>
void EventQueue::addEvent(int time, EventType type, int id, int value) {
    Event e;
    e.time = time;
    e.type = type;
    e.id = id;
    e.value = value;
    events.push_back(e);
}
void EventQueue::sortEvents() {
    for (int i = 0; i < events.size() - 1; i++) {
        for (int j = 0; j < events.size() - i - 1; j++) {
            if (events[j].time > events[j + 1].time) {
                Event temp = events[j];
                events[j] = events[j + 1];
                events[j + 1] = temp;
            }
        }
    }
    current = 0;
}
bool EventQueue::getNextEvent(int step, Event& e) {
    if (current >= events.size() || events[current].time > step) return false;
    e = events[current++];
    return true;
}
Simulation::Simulation() : fleet(nullptr), requests(nullptr), coordinator(nullptr), currentStep(0), lastUnblock(-1), runClock(0) {}
Simulation::~Simulation() { release(); }
void Simulation::release() {
    delete coordinator;
    delete requests;
    delete fleet;
    coordinator = nullptr;
    requests = nullptr;
    fleet = nullptr;
}
bool Simulation::load(const string& scenarioPath, const string& logPath) {
    release();
    scenario = ScenarioData();
    DynArray<string> errors;
    if (!loadScenario(scenarioPath.c_str(), scenario, errors)) {
        cout << "The scenario file is not valid (" << errors.size() << " problem" << (errors.size() == 1 ? "" : "s") << "):" << endl;
        for (int i = 0; i < errors.size(); i++) cout << "  " << errors[i] << endl;
        return false;
    }
    if (!buildWorld()) return false;
    if (!logger.startLog(logPath)) cout << "(the log file " << logPath << " could not be created; does the folder exist?)" << endl;
    snapshot();
    currentStep = 0;
    runClock = 0;
    cout << "Loaded " << scenario.name << ": " << scenario.locs.size() << " places, " << scenario.roads.size() << " roads, " << scenario.robots.size() << " robots, " << scenario.reqs.size() << " requests, " << scenario.events.size() << " events, max " << scenario.maxSteps << " steps." << endl;
    return true;
}
bool Simulation::buildWorld() {
    env.reset();
    for (int i = 0; i < scenario.locs.size(); i++) {
        const LocRec& d = scenario.locs[i];
        if (!env.addPlace(d.id, d.name.c_str(), d.type)) {
            cout << "line " << d.line << ": place could not be added" << endl;
            return false;
        }
    }
    for (int i = 0; i < scenario.roads.size(); i++) {
        const RoadRec& d = scenario.roads[i];
        if (!env.addRoad(d.id, d.a, d.b, d.cost, d.blocked)) {
            cout << "line " << d.line << ": connection could not be added" << endl;
            return false;
        }
    }
    fleet = new RobotFleet();
    requests = new RequestManager();
    for (int i = 0; i < scenario.robots.size(); i++) {
        const RobotRec& d = scenario.robots[i];
        Robot r;
        r.init(d.id, d.location, (Capability)d.cap, d.maxBattery, d.battery);
        fleet->addRobot(r);
    }
    for (int i = 0; i < scenario.reqs.size(); i++) {
        const ReqRec& d = scenario.reqs[i];
        Request q;
        q.id = d.id;
        q.reportTime = d.time;
        q.place = d.place;
        q.category = (Category)d.category;
        q.urgency = d.urgency;
        q.duration = d.duration;
        requests->addRequest(q);
    }
    CoordParams p;
    p.batteryPerCost = scenario.batteryPerCost;
    p.batteryPerWork = scenario.batteryPerWork;
    p.rechargePerStep = scenario.rechargePerStep;
    p.speed = scenario.speed;
    coordinator = new Coordinator(*fleet, *requests, env, p, logger);
    events = EventQueue();
    lastUnblock = -1;
    for (int i = 0; i < scenario.events.size(); i++) {
        const EventRec& e = scenario.events[i];
        events.addEvent(e.time, (EventType)e.type, e.id, e.value);
        if (e.type == UNBLOCK && e.time > lastUnblock) lastUnblock = e.time;
    }
    events.sortEvents();
    return true;
}
void Simulation::step() {
    processEvents();
    addRequests();
    coordinator->updateRobots(currentStep, lastUnblock > currentStep);
    coordinator->assignRequests(currentStep, lastUnblock > currentStep);
    recordChanges();
    currentStep++;
}
void Simulation::processEvents() {
    Event e;
    while (events.getNextEvent(currentStep, e)) {
        if (e.type == BLOCK || e.type == UNBLOCK) {
            bool block = e.type == BLOCK;
            bool changed = env.setBlocked(e.id, block);
            logger.writeText(currentStep, "ROAD", e.id, string(block ? "BLOCKED" : "OPEN") + (changed ? "" : " (no change)"));
        } else if (e.type == STATION_DOWN || e.type == STATION_UP) {
            bool up = e.type == STATION_UP;
            bool changed = env.setStation(e.id, up);
            logger.writeText(currentStep, "STATION", e.id, string(up ? "UP" : "DOWN") + (changed ? "" : " (rejected)"));
        } else if (e.type == SET_URGENCY) {
            Request* q = requests->find(e.id);
            int old = q ? q->urgency : 0;
            bool ok = requests->updateUrgency(e.id, e.value);
            logger.writeText(currentStep, "URGENCY", e.id, to_string(old) + " -> " + to_string(e.value) + (ok ? "" : " (rejected)"));
        } else if (e.type == ROBOT_OFFLINE) {
            Robot* r = fleet->find(e.id);
            bool ok = r != nullptr && r->state != OFFLINE && coordinator->robotOffline(currentStep, e.id);
            logger.writeText(currentStep, "ROBOT_EVENT", e.id, ok ? "goes OFFLINE" : "already offline (rejected)");
        } else if (e.type == ROBOT_ONLINE) {
            Robot* r = fleet->find(e.id);
            bool ok = r != nullptr && r->state == OFFLINE && coordinator->robotOnline(currentStep, e.id);
            logger.writeText(currentStep, "ROBOT_EVENT", e.id, ok ? "comes ONLINE" : "was not offline (rejected)");
        }
    }
}
void Simulation::addRequests() {
    for (int i = 0; i < requests->size(); i++) {
        const Request& q = requests->at(i);
        if (!q.released && q.reportTime <= currentStep) logger.writeText(currentStep, "REQUEST_REPORTED", q.id, string(CATEGORY_NAME[q.category]) + " at place " + to_string(q.place) + ", urgency " + to_string(q.urgency) + ", duration " + to_string(q.duration));
    }
    requests->releaseReported(currentStep);
}
void Simulation::recordChanges() {
    for (int i = 0; i < fleet->size(); i++) {
        const Robot& r = fleet->at(i);
        if (r.location != previousPlace[i]) logger.writeText(currentStep, "ROBOT_MOVE", r.id, "place " + to_string(previousPlace[i]) + " -> " + to_string(r.location));
        if (r.battery != previousBattery[i]) logger.writeText(currentStep, "ROBOT_BATTERY", r.id, to_string(previousBattery[i]) + " -> " + to_string(r.battery));
    }
    for (int i = 0; i < requests->size(); i++) {
        const Request& q = requests->at(i);
        if (q.state != previousState[i]) logger.writeText(currentStep, "REQUEST_STATE", q.id, string(REQUEST_STATE_NAME[previousState[i]]) + " -> " + REQUEST_STATE_NAME[q.state] + (q.robotId ? " (robot " + to_string(q.robotId) + ")" : ""));
    }
    snapshot();
}
void Simulation::snapshot() {
    previousPlace.clear();
    previousBattery.clear();
    previousState.clear();
    for (int i = 0; i < fleet->size(); i++) {
        previousPlace.push_back(fleet->at(i).location);
        previousBattery.push_back(fleet->at(i).battery);
    }
    for (int i = 0; i < requests->size(); i++) previousState.push_back(requests->at(i).state);
}
bool Simulation::isFinished() const {
    for (int i = 0; i < requests->size(); i++) if (requests->at(i).state != COMPLETED && requests->at(i).state != FAILED) return false;
    return true;
}
void Simulation::runSteps(int count, bool showEvents) {
    logger.showOnScreen(showEvents);
    clock_t started = clock();
    for (int i = 0; i < count && currentStep < scenario.maxSteps && !isFinished(); i++) {
        if (showEvents) cout << "--- step " << currentStep << " ---" << endl;
        step();
    }
    runClock += (double)(clock() - started);
    logger.showOnScreen(false);
    if (isFinished()) cout << "All requests are finished at step " << currentStep << "." << endl;
    else if (currentStep >= scenario.maxSteps) cout << "Reached max_steps (" << scenario.maxSteps << ")." << endl;
    else cout << "Now at step " << currentStep << "." << endl;
}
void Simulation::runAll() {
    runSteps(scenario.maxSteps);
    ostringstream out;
    writeStats(out);
    logger.writeRaw("--- FINAL STATISTICS ---");
    logger.writeRaw(out.str());
    printStats();
}
Stats Simulation::collectStats() const {
    Stats s;
    s.totalRequests = requests->size();
    s.totalRobots = fleet->size();
    s.totalSteps = currentStep;
    for (int i = 0; i < requests->size(); i++) {
        const Request& q = requests->at(i);
        if (q.state == COMPLETED) s.requestCompleted(q.finishTime - q.reportTime);
        else if (q.state == FAILED) s.failedRequests++;
    }
    for (int i = 0; i < fleet->size(); i++) s.busyRobotSteps += fleet->at(i).busySteps;
    s.movementCost = coordinator->unitsMoved;
    s.batteryUsed = coordinator->batteryUsed;
    s.conflicts = coordinator->conflicts;
    s.reassignments = coordinator->reassignments;
    s.runningTime = runClock / CLOCKS_PER_SEC;
    return s;
}
void Simulation::writeStats(ostream& out) const {
    collectStats().display(out);
    out << "Assignments: " << coordinator->assignments << "   Reroutes: " << coordinator->reroutes << "   Steps run: " << currentStep << "\n";
}
void Simulation::printStats() const { writeStats(cout); }
void Simulation::printEnvironment() { env.print(); }
void Simulation::printRobots() const {
    cout << "Robots (step " << currentStep << "):" << endl;
    for (int i = 0; i < fleet->size(); i++) {
        const Robot& r = fleet->at(i);
        cout << "  robot " << r.id << "  " << CAPABILITY_NAME[r.cap] << "  place " << r.location << "  " << ROBOT_STATE_NAME[r.state] << "  battery " << r.battery << "/" << r.maxBattery << "  request " << (r.requestId ? to_string(r.requestId) : string("-")) << endl;
    }
}
void Simulation::printRequests() const {
    cout << "Requests (step " << currentStep << "):" << endl;
    for (int s = PENDING; s <= FAILED; s++) {
        int n = 0;
        for (int i = 0; i < requests->size(); i++) {
            const Request& q = requests->at(i);
            if (q.state != s) continue;
            if (n++ == 0) cout << " " << REQUEST_STATE_NAME[s] << ":" << endl;
            cout << "   request " << q.id << "  " << CATEGORY_NAME[q.category] << "  place " << q.place << "  urgency " << q.urgency << "  reported at " << q.reportTime << (q.released ? "" : " (not yet)") << (q.robotId ? "  robot " + to_string(q.robotId) : string("")) << endl;
        }
    }
}
