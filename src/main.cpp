#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <ctime>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif
#include "parser.h"
#include "environment.h"
#include "robot.h"
#include "request.h"
#include "coordinator.h"
#include "eventqueue.h"
#include "simulation.h"
#include "logger.h"
#include "stats.h"
#include "replay.h"

using namespace std;

static const char* ROBOT_STATE[] = {"AVAILABLE", "TRAVELLING", "PERFORMING", "RETURNING", "RECHARGING", "OFFLINE"};
static const char* REQUEST_STATE[] = {"PENDING", "ASSIGNED", "IN_PROGRESS", "COMPLETED", "FAILED"};
static const char* CAP_NAME[] = {"MEDICAL", "FIRE", "SUPPLY", "SEARCH", "GENERAL"};
static const char* CAT_NAME[] = {"MEDICAL", "FIRE", "SUPPLY", "SEARCH"};
static const char* EVENT_NAME[] = {"BLOCK", "UNBLOCK", "STATION_DOWN", "STATION_UP", "SET_URGENCY", "ROBOT_OFFLINE", "ROBOT_ONLINE"};

static Environment env;
static ScenarioData scenario;
static RobotFleet* fleet = nullptr;
static RequestManager* reqs = nullptr;
static Coordinator* coord = nullptr;
static EventQueue eventQueue;
static Simulation sim;
static Logger logger;
static Stats stats;
static ofstream replay;
static bool loaded = false;
static bool logOpen = false;
static int lastUnblock = -1;
static double startClock = 0;
static string logPath = "output/rescue_log.txt";
static string replayPath = "output/replay.txt";

static DynArray<int> prevRobotPlace, prevRobotBattery, prevReqState;

static string num(int v) { ostringstream o; o << v; return o.str(); }

static bool unblockPending(int step) { return lastUnblock > step; }

static void snapshot() {
    prevRobotPlace.clear(); prevRobotBattery.clear(); prevReqState.clear();
    for (int i = 0; i < fleet->size(); i++) {
        prevRobotPlace.push_back(fleet->at(i).location);
        prevRobotBattery.push_back(fleet->at(i).battery);
    }
    for (int i = 0; i < reqs->size(); i++) {
        prevReqState.push_back(reqs->at(i).state);
    }
}

static void onNote(int step, const char* kind, int id, int a, int b) {
    string k = kind, text;
    if (k == "ASSIGN") text = "robot " + num(a) + " takes the request, route cost " + num(b);
    else if (k == "REROUTE") text = "road ahead blocked, route cost left " + num(a) + " -> " + num(b);
    else if (k == "WAITING") text = "no open road from place " + num(a) + " to place " + num(b) + ", waits";
    else if (k == "CHARGE") text = "goes to charging station " + num(a) + (b > 0 ? ", route cost " + num(b) : ", already there");
    else if (k == "FAIL") text = a == 0 ? "no robot in the fleet has the needed capability" : "the place cannot be reached and no UNBLOCK is left";
    else if (k == "RETURNED") text = "robot " + num(a) + " gave the request back, it waits again";
    else if (k == "STATE" || k == "REJECTED") {
        k = k == "STATE" ? "ROBOT_STATE" : "ROBOT_REJECTED";
        text = string(ROBOT_STATE[a]) + " -> " + ROBOT_STATE[b];
        logger.writeText(step, k.c_str(), id, text);
        return;
    }
    else if (k == "STRANDED") text = "no battery to go on at place " + num(a);
    else text = num(a) + " " + num(b);
    logger.writeText(step, kind, id, text);
    if (replay.is_open()) replayEvent(replay, k + " " + num(id) + ": " + text);
}

static void processEvents(int step) {
    if (replay.is_open()) replayStep(replay, step);
    Event e;
    while (eventQueue.getNextEvent(step, e)) {
        string text;
        if (e.type == BLOCK || e.type == UNBLOCK) {
            bool block = e.type == BLOCK;
            bool changed = env.setBlocked(e.id, block);
            text = string(block ? "BLOCKED" : "OPEN") + (changed ? "" : " (no change)");
            logger.writeText(step, "ROAD", e.id, text);
            if (replay.is_open()) replayRoad(replay, e.id, env.isRoadBlocked(e.id));
        } else if (e.type == STATION_DOWN || e.type == STATION_UP) {
            bool up = e.type == STATION_UP;
            bool changed = env.setStation(e.id, up);
            text = string(up ? "UP" : "DOWN") + (changed ? "" : " (rejected)");
            logger.writeText(step, "STATION", e.id, text);
            if (replay.is_open()) replayStation(replay, e.id, env.isStationUp(e.id));
        } else if (e.type == SET_URGENCY) {
            Request* q = reqs->find(e.id);
            int old = q ? q->urgency : 0;
            bool ok = reqs->updateUrgency(e.id, e.value);
            text = num(old) + " -> " + num(e.value) + (ok ? "" : " (rejected)");
            logger.writeText(step, "URGENCY", e.id, text);
        } else if (e.type == ROBOT_OFFLINE) {
            Robot* r = fleet->find(e.id);
            bool ok = r != nullptr && r->state != OFFLINE && coord->robotOffline(step, e.id);
            text = ok ? "goes OFFLINE" : "already offline (rejected)";
            logger.writeText(step, "ROBOT_EVENT", e.id, text);
        } else if (e.type == ROBOT_ONLINE) {
            Robot* r = fleet->find(e.id);
            bool ok = r != nullptr && r->state == OFFLINE && coord->robotOnline(step, e.id);
            text = ok ? "comes ONLINE" : "was not offline (rejected)";
            logger.writeText(step, "ROBOT_EVENT", e.id, text);
        }
        if (replay.is_open()) replayEvent(replay, string(EVENT_NAME[e.type]) + " " + num(e.id) + ": " + text);
    }
}

static void addRequests(int step) {
    for (int i = 0; i < reqs->size(); i++) {
        const Request& q = reqs->at(i);
        if (!q.released && q.reportTime <= step) {
            logger.writeText(step, "REQUEST_REPORTED", q.id,
                string(CAT_NAME[q.category]) + " at place " + num(q.place) + ", urgency " + num(q.urgency) + ", duration " + num(q.duration));
        }
    }
    reqs->releaseReported(step);
}

static void updateRobots(int step) { coord->updateRobots(step, unblockPending(step)); }
static void assignRequests(int step) { coord->assignRequests(step, unblockPending(step)); }

static void writeLog(int step) {
    for (int i = 0; i < fleet->size(); i++) {
        const Robot& r = fleet->at(i);
        if (r.location != prevRobotPlace[i])
            logger.writeText(step, "ROBOT_MOVE", r.id, "place " + num(prevRobotPlace[i]) + " -> " + num(r.location));
        if (r.battery != prevRobotBattery[i])
            logger.writeText(step, "ROBOT_BATTERY", r.id, num(prevRobotBattery[i]) + " -> " + num(r.battery));
    }
    for (int i = 0; i < reqs->size(); i++) {
        const Request& q = reqs->at(i);
        if (q.state != prevReqState[i])
            logger.writeText(step, "REQUEST_STATE", q.id, string(REQUEST_STATE[prevReqState[i]]) + " -> " + REQUEST_STATE[q.state] +
                (q.robotId ? " (robot " + num(q.robotId) + ")" : ""));
    }
    snapshot();
    if (replay.is_open()) replayState(replay, *fleet, *reqs);
    logger.flushLog();
}

static bool isFinished() {
    for (int i = 0; i < reqs->size(); i++)
        if (reqs->at(i).state != COMPLETED && reqs->at(i).state != FAILED) return false;
    return true;
}

static void release() {
    delete coord; coord = nullptr;
    delete reqs; reqs = nullptr;
    delete fleet; fleet = nullptr;
    loaded = false;
}

static bool openOutputs(const string& scenarioPath) {
    if (logOpen) { logger.closeLog(); logOpen = false; }
    if (replay.is_open()) replay.close();
    logOpen = logger.startLog(logPath.c_str());
    if (!logOpen) cout << "(the log file could not be created; is there an output folder?)" << endl;
    replay.open(replayPath.c_str());
    if (replay.is_open()) replayScenario(replay, scenarioPath);
    return logOpen;
}

static bool loadFile(const string& path) {
    release();
    scenario = ScenarioData();
    DynArray<string> errors;
    if (!loadScenario(path.c_str(), scenario, errors)) {
        cout << "The scenario file is not valid (" << errors.size() << " problem" << (errors.size() == 1 ? "" : "s") << "):" << endl;
        for (int i = 0; i < errors.size(); i++) cout << "  " << errors[i] << endl;
        return false;
    }
    if (scenario.events.size() > 200) {
        cout << "The scenario has " << scenario.events.size() << " events; the event eventQueue holds at most 200." << endl;
        return false;
    }

    env.reset();
    for (int i = 0; i < scenario.locs.size(); i++)
        if (!env.addPlace(scenario.locs[i].id, scenario.locs[i].name.c_str(), scenario.locs[i].type)) { cout << "line " << scenario.locs[i].line << ": place could not be added" << endl; return false; }
    for (int i = 0; i < scenario.roads.size(); i++)
        if (!env.addRoad(scenario.roads[i].id, scenario.roads[i].a, scenario.roads[i].b, scenario.roads[i].cost, scenario.roads[i].blocked)) { cout << "line " << scenario.roads[i].line << ": connection could not be added" << endl; return false; }

    fleet = new RobotFleet();
    reqs = new RequestManager();
    for (int i = 0; i < scenario.robots.size(); i++) {
        Robot r;
        const RobotRec& d = scenario.robots[i];
        r.init(d.id, d.location, (Capability)d.cap, d.maxBattery, d.battery);
        fleet->addRobot(r);
    }
    for (int i = 0; i < scenario.reqs.size(); i++) {
        Request q;
        const ReqRec& d = scenario.reqs[i];
        q.id = d.id; q.reportTime = d.time; q.place = d.place; q.category = (Category)d.category;
        q.urgency = d.urgency; q.duration = d.duration;
        reqs->addRequest(q);
    }

    CoordParams p;
    p.batteryPerCost = scenario.batteryPerCost;
    p.batteryPerWork = scenario.batteryPerWork;
    p.rechargePerStep = scenario.rechargePerStep;
    p.speed = scenario.speed;
    coord = new Coordinator(*fleet, *reqs, env, p);
    coord->setNote(onNote);

    eventQueue = EventQueue();
    lastUnblock = -1;
    for (int i = 0; i < scenario.events.size(); i++) {
        const EventRec& e = scenario.events[i];
        eventQueue.addEvent(e.time, (EventType)e.type, e.id, e.value);
        if (e.type == UNBLOCK && e.time > lastUnblock) lastUnblock = e.time;
    }
    eventQueue.sortEvents();

    sim = Simulation();
    sim.setMaximumSteps(scenario.maxSteps);
    sim.setEventFunction(processEvents);
    sim.setRequestFunction(addRequests);
    sim.setRobotFunction(updateRobots);
    sim.setAssignmentFunction(assignRequests);
    sim.setLogFunction(writeLog);
    sim.setFinishedFunction(isFinished);

    stats = Stats();
    stats.setTotalRequests(reqs->size());
    stats.setRobotCount(fleet->size());
    openOutputs(path);
    snapshot();
    startClock = (double)clock();
    loaded = true;
    cout << "Loaded " << scenario.name << ": " << scenario.locs.size() << " places, " << scenario.roads.size() << " roads, "
         << scenario.robots.size() << " robots, " << scenario.reqs.size() << " requests, " << scenario.events.size()
         << " events, max " << scenario.maxSteps << " steps." << endl;
    return true;
}

static void finishStats() {
    Stats s;
    s.setTotalRequests(reqs->size());
    s.setRobotCount(fleet->size());
    s.setTotalSteps(sim.getCurrentStep());
    for (int i = 0; i < reqs->size(); i++) {
        const Request& q = reqs->at(i);
        if (q.state == COMPLETED) s.requestCompleted(q.finishTime - q.reportTime);
        else if (q.state == FAILED) s.requestFailed();
    }
    for (int i = 0; i < fleet->size(); i++) s.addBusyRobotSteps(fleet->at(i).busySteps);
    s.addMovementCost(coord->unitsMoved);
    s.addBatteryUsed(coord->batteryUsed);
    for (int i = 0; i < coord->conflicts; i++) s.addConflict();
    for (int i = 0; i < coord->reassignments; i++) s.addReassignment();
    s.setRunningTime(((double)clock() - startClock) / CLOCKS_PER_SEC);
    stats = s;
}

static void printStats() {
    finishStats();
    stats.display(cout);
    cout << "Assignments: " << coord->assignments << "   Reroutes: " << coord->reroutes << "   Steps run: " << sim.getCurrentStep() << endl;
}

static void writeFinalToLog() {
    finishStats();
    ostringstream o;
    stats.display(o);
    o << "Assignments: " << coord->assignments << "   Reroutes: " << coord->reroutes << "   Steps run: " << sim.getCurrentStep() << "\n";
    logger.writeRaw("--- FINAL STATISTICS ---");
    logger.writeRaw(o.str());
    logger.flushLog();
}

static void printRobots() {
    cout << "Robots (step " << sim.getCurrentStep() << "):" << endl;
    for (int i = 0; i < fleet->size(); i++) {
        const Robot& r = fleet->at(i);
        cout << "  robot " << r.id << "  " << CAP_NAME[r.cap] << "  place " << r.location << "  " << ROBOT_STATE[r.state]
             << "  battery " << r.battery << "/" << r.maxBattery << "  request " << (r.requestId ? num(r.requestId) : string("-")) << endl;
    }
}

static void printRequests() {
    cout << "Requests (step " << sim.getCurrentStep() << "):" << endl;
    for (int s = PENDING; s <= FAILED; s++) {
        int n = 0;
        for (int i = 0; i < reqs->size(); i++) {
            const Request& q = reqs->at(i);
            if (q.state != s) continue;
            if (n == 0) cout << " " << REQUEST_STATE[s] << ":" << endl;
            n++;
            cout << "   request " << q.id << "  " << CAT_NAME[q.category] << "  place " << q.place << "  urgency " << q.urgency
                 << "  reported at " << q.reportTime << (q.released ? "" : " (not yet)") << (q.robotId ? "  robot " + num(q.robotId) : string("")) << endl;
        }
    }
}

static void runSteps(int count) {
    if (!loaded) { cout << "Load a scenario first." << endl; return; }
    sim.start();
    for (int i = 0; i < count && sim.getCurrentStep() < scenario.maxSteps && !isFinished(); i++) sim.step();
    sim.stop();
    if (isFinished()) cout << "All requests are finished at step " << sim.getCurrentStep() << "." << endl;
    else if (sim.getCurrentStep() >= scenario.maxSteps) cout << "Reached max_steps (" << scenario.maxSteps << ")." << endl;
    else cout << "Now at step " << sim.getCurrentStep() << "." << endl;
}

static void runAll() {
    runSteps(scenario.maxSteps);
    writeFinalToLog();
    printStats();
}

static int readInt(int fallback) {
    string line;
    if (!getline(cin, line)) return 0;
    istringstream in(line);
    int v;
    return (in >> v) ? v : fallback;
}

static void makeOutputFolder() {
#ifdef _WIN32
    _mkdir("output");
#else
    mkdir("output", 0777);
#endif
}

int main(int argc, char** argv) {
    makeOutputFolder();
    if (argc >= 2) {
        if (argc >= 3) logPath = argv[2];
        if (argc >= 4) replayPath = argv[3];
        if (!loadFile(argv[1])) return 1;
        runAll();
        logger.closeLog();
        replay.close();
        return 0;
    }

    for (;;) {
        cout << "\n=== AI Rescue Robots ===\n"
             << " 1  Load a scenario file\n"
             << " 2  Run the whole simulation\n"
             << " 3  Run some steps\n"
             << " 4  Show environment\n"
             << " 5  Show robots\n"
             << " 6  Show requests\n"
             << " 7  Show statistics\n"
             << " 0  Exit\n> ";
        string line;
        if (!getline(cin, line)) break;
        int choice = -1;
        istringstream in(line);
        in >> choice;
        if (choice == 0) break;
        else if (choice == 1) {
            cout << "File name (for example data/scenario_provided.txt): ";
            string path;
            getline(cin, path);
            if (!path.empty()) loadFile(path);
        }
        else if (choice == 2) { if (loaded) runAll(); else cout << "Load a scenario first." << endl; }
        else if (choice == 3) {
            if (!loaded) { cout << "Load a scenario first." << endl; continue; }
            cout << "How many steps? ";
            int n = readInt(1);
            if (n < 1) n = 1;
            runSteps(n);
            printRobots();
        }
        else if (choice == 4) { if (loaded) env.print(); else cout << "Load a scenario first." << endl; }
        else if (choice == 5) { if (loaded) printRobots(); else cout << "Load a scenario first." << endl; }
        else if (choice == 6) { if (loaded) printRequests(); else cout << "Load a scenario first." << endl; }
        else if (choice == 7) { if (loaded) printStats(); else cout << "Load a scenario first." << endl; }
        else cout << "Please type a number from the menu." << endl;
    }
    if (logOpen) logger.closeLog();
    release();
    return 0;
}
