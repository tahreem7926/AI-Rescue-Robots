#include "parser.h"
#include <fstream>
#include <sstream>
#include <cstdlib>

ScenarioData::ScenarioData()
    : maxSteps(250), speed(1), batteryPerCost(1), batteryPerWork(1), rechargePerStep(1) {}

static const int MAX_ERRORS = 50;

static void addError(DynArray<std::string>& errors, int line, const std::string& msg) {
    if (errors.size() == MAX_ERRORS) {
        errors.push_back("too many errors, the rest are not shown");
    }
    if (errors.size() > MAX_ERRORS) return;
    std::ostringstream o;
    if (line > 0) o << "line " << line << ": ";
    o << msg;
    errors.push_back(o.str());
}

static bool toInt(const std::string& s, int& v) {
    if (s.empty()) return false;
    char* end = nullptr;
    long x = std::strtol(s.c_str(), &end, 10);
    if (*end != '\0' || x > 1000000000L || x < -1000000000L) return false;
    v = (int)x;
    return true;
}

static int findWord(const std::string& s, const char* const* list, int n) {
    for (int i = 0; i < n; i++)
        if (s == list[i]) return i;
    return -1;
}

static const char* const LOC_TYPES[] = {"JUNCTION", "BUILDING", "HOSPITAL", "DEPOT", "CHARGING", "COMMAND"};
static const char* const CAPS[] = {"MEDICAL", "FIRE", "SUPPLY", "SEARCH", "GENERAL"};
static const char* const CATS[] = {"MEDICAL", "FIRE", "SUPPLY", "SEARCH"};
static const char* const EVENTS[] = {"BLOCK", "UNBLOCK", "STATION_DOWN", "STATION_UP", "SET_URGENCY", "ROBOT_OFFLINE", "ROBOT_ONLINE"};

template <class T>
static bool hasId(const DynArray<T>& list, int id) {
    for (int i = 0; i < list.size(); i++)
        if (list[i].id == id) return true;
    return false;
}

static bool hasLoc(const ScenarioData& d, int id) { return hasId(d.locs, id); }

static int sectionOf(const std::string& w) {
    if (w == "LOCATIONS") return 1;
    if (w == "CONNECTIONS") return 2;
    if (w == "ROBOTS") return 3;
    if (w == "REQUESTS") return 4;
    if (w == "EVENTS") return 5;
    return 0;
}

static void readParam(ScenarioData& d, DynArray<std::string>& errors, int line, const DynArray<std::string>& t) {
    int v;
    if (t.size() != 3 || !toInt(t[2], v)) {
        addError(errors, line, "PARAM needs a name and a whole number");
        return;
    }
    const std::string& k = t[1];
    if (k == "max_steps")                     { if (v < 1) addError(errors, line, "max_steps must be at least 1"); else d.maxSteps = v; }
    else if (k == "speed")                    { if (v < 1) addError(errors, line, "speed must be at least 1"); else d.speed = v; }
    else if (k == "battery_per_cost_unit")    { if (v < 0) addError(errors, line, "battery_per_cost_unit cannot be negative"); else d.batteryPerCost = v; }
    else if (k == "battery_per_work_step")    { if (v < 0) addError(errors, line, "battery_per_work_step cannot be negative"); else d.batteryPerWork = v; }
    else if (k == "recharge_per_step")        { if (v < 0) addError(errors, line, "recharge_per_step cannot be negative"); else d.rechargePerStep = v; }

}

static void readRecord(ScenarioData& d, DynArray<std::string>& errors, int section, int line, const DynArray<std::string>& t) {
    if (section == 1) {
        LocRec r;
        r.line = line;
        if (t.size() != 3 || !toInt(t[0], r.id)) { addError(errors, line, "location needs: id name type"); return; }
        r.name = t[1];
        r.type = findWord(t[2], LOC_TYPES, 6);
        if (r.id <= 0 || r.id >= maxid) addError(errors, line, "location id must be between 1 and " + std::to_string(maxid - 1));
        else if (hasId(d.locs, r.id)) addError(errors, line, "duplicate location id " + t[0]);
        if (r.type < 0) { addError(errors, line, "unknown location type " + t[2]); return; }
        if (r.id > 0 && r.id < maxid && !hasId(d.locs, r.id)) d.locs.push_back(r);
    } else if (section == 2) {
        RoadRec r;
        r.line = line;
        if (t.size() != 5 || !toInt(t[0], r.id) || !toInt(t[1], r.a) || !toInt(t[2], r.b) || !toInt(t[3], r.cost)) {
            addError(errors, line, "connection needs: id location_a location_b cost status"); return;
        }
        bool ok = true;
        if (r.id <= 0 || r.id >= maxid) { addError(errors, line, "connection id must be between 1 and " + std::to_string(maxid - 1)); ok = false; }
        else if (hasId(d.roads, r.id)) { addError(errors, line, "duplicate connection id " + t[0]); ok = false; }
        if (r.cost < 1) { addError(errors, line, "connection cost must be positive"); ok = false; }
        if (r.a == r.b) { addError(errors, line, "a connection cannot join a place to itself"); ok = false; }
        if (t[4] == "OPEN") r.blocked = false;
        else if (t[4] == "BLOCKED") r.blocked = true;
        else { addError(errors, line, "connection status must be OPEN or BLOCKED"); ok = false; }
        if (ok) d.roads.push_back(r);
    } else if (section == 3) {
        RobotRec r;
        r.line = line;
        if (t.size() != 5 || !toInt(t[0], r.id) || !toInt(t[1], r.location) || !toInt(t[3], r.maxBattery) || !toInt(t[4], r.battery)) {
            addError(errors, line, "robot needs: id start_location capability max_battery initial_battery"); return;
        }
        bool ok = true;
        r.cap = findWord(t[2], CAPS, 5);
        if (r.cap < 0) { addError(errors, line, "unknown capability " + t[2]); ok = false; }
        if (r.id <= 0 || r.id >= maxid) { addError(errors, line, "robot id must be between 1 and " + std::to_string(maxid - 1)); ok = false; }
        else if (hasId(d.robots, r.id)) { addError(errors, line, "duplicate robot id " + t[0]); ok = false; }
        if (r.maxBattery < 1) { addError(errors, line, "max_battery must be positive"); ok = false; }
        if (r.battery < 0 || r.battery > r.maxBattery) { addError(errors, line, "initial_battery must be between 0 and max_battery"); ok = false; }
        if (ok) d.robots.push_back(r);
    } else if (section == 4) {
        ReqRec r;
        r.line = line;
        if (t.size() != 6 || !toInt(t[0], r.id) || !toInt(t[1], r.time) || !toInt(t[2], r.place) || !toInt(t[4], r.urgency) || !toInt(t[5], r.duration)) {
            addError(errors, line, "request needs: id report_time location category urgency duration_steps"); return;
        }
        bool ok = true;
        r.category = findWord(t[3], CATS, 4);
        if (r.category < 0) { addError(errors, line, "unknown category " + t[3]); ok = false; }
        if (r.id <= 0 || r.id >= maxid) { addError(errors, line, "request id must be between 1 and " + std::to_string(maxid - 1)); ok = false; }
        else if (hasId(d.reqs, r.id)) { addError(errors, line, "duplicate request id " + t[0]); ok = false; }
        if (r.time < 0) { addError(errors, line, "report_time cannot be negative"); ok = false; }
        if (r.urgency < 1 || r.urgency > 5) { addError(errors, line, "urgency must be from 1 to 5"); ok = false; }
        if (r.duration < 1) { addError(errors, line, "duration_steps must be positive"); ok = false; }
        if (ok) d.reqs.push_back(r);
    } else if (section == 5) {
        EventRec e;
        e.line = line;
        e.value = 0;
        if (t.size() < 3 || !toInt(t[0], e.time) || !toInt(t[2], e.id)) { addError(errors, line, "event needs: time TYPE id [value]"); return; }
        e.type = findWord(t[1], EVENTS, 7);
        if (e.type < 0) { addError(errors, line, "unknown event type " + t[1]); return; }
        if (e.time < 0) { addError(errors, line, "event time cannot be negative"); return; }
        if (e.type == SET_URGENCY) {
            if (t.size() != 4 || !toInt(t[3], e.value)) { addError(errors, line, "SET_URGENCY needs: time SET_URGENCY request new_urgency"); return; }
            if (e.value < 1 || e.value > 5) { addError(errors, line, "urgency must be from 1 to 5"); return; }
        } else if (t.size() != 3) {
            addError(errors, line, t[1] + " takes one id"); return;
        }
        d.events.push_back(e);
    }
}

bool loadScenario(const char* path, ScenarioData& d, DynArray<std::string>& errors) {
    std::ifstream in(path);
    if (!in.is_open()) {
        addError(errors, 0, std::string("cannot open file ") + path);
        return false;
    }

    int section = 0, left = 0, seen[6] = {0, 0, 0, 0, 0, 0};
    bool gotEnd = false;
    int lineNo = 0, sectionLine = 0;
    std::string raw;
    while (std::getline(in, raw)) {
        lineNo++;
        size_t hash = raw.find('#');
        if (hash != std::string::npos) raw.erase(hash);
        std::istringstream words(raw);
        DynArray<std::string> t;
        std::string w;
        while (words >> w) t.push_back(w);
        if (t.size() == 0) continue;
        if (gotEnd) { addError(errors, lineNo, "text after END"); break; }

        int sec = sectionOf(t[0]);
        if (t[0] == "END" && t.size() == 1) {
            if (left > 0) addError(errors, sectionLine, "section announced more records than found");
            gotEnd = true;
        } else if (t[0] == "SCENARIO") {
            if (t.size() >= 2) d.name = t[1];
        } else if (t[0] == "PARAM") {
            readParam(d, errors, lineNo, t);
        } else if (sec > 0 && t.size() == 2) {
            if (left > 0) addError(errors, sectionLine, "section announced more records than found");
            int n;
            if (!toInt(t[1], n) || n < 0) { addError(errors, lineNo, t[0] + " needs a count of 0 or more"); section = 0; left = 0; continue; }
            if (seen[sec]++) addError(errors, lineNo, "section " + t[0] + " appears twice");
            section = sec;
            left = n;
            sectionLine = lineNo;
        } else if (section > 0 && left > 0) {
            readRecord(d, errors, section, lineNo, t);
            left--;
        } else if (section > 0) {
            addError(errors, lineNo, "more records than the count announced");
        } else {
            addError(errors, lineNo, "unexpected line: " + t[0]);
        }
    }
    if (!gotEnd) addError(errors, 0, "the file does not end with END (or it is cut short)");
    for (int s = 1; s <= 5; s++)
        if (!seen[s]) addError(errors, 0, std::string("missing section ") + (s == 1 ? "LOCATIONS" : s == 2 ? "CONNECTIONS" : s == 3 ? "ROBOTS" : s == 4 ? "REQUESTS" : "EVENTS"));

    if (d.locs.size() > maxplace) addError(errors, 0, "too many locations (limit " + std::to_string(maxplace) + ")");
    if (d.roads.size() > maxroad) addError(errors, 0, "too many connections (limit " + std::to_string(maxroad) + ")");
    for (int i = 0; i < d.roads.size(); i++) {
        if (!hasLoc(d, d.roads[i].a)) addError(errors, d.roads[i].line, "connection uses unknown location " + std::to_string(d.roads[i].a));
        if (!hasLoc(d, d.roads[i].b)) addError(errors, d.roads[i].line, "connection uses unknown location " + std::to_string(d.roads[i].b));
    }
    for (int i = 0; i < d.robots.size(); i++)
        if (!hasLoc(d, d.robots[i].location)) addError(errors, d.robots[i].line, "robot starts at unknown location " + std::to_string(d.robots[i].location));
    for (int i = 0; i < d.reqs.size(); i++)
        if (!hasLoc(d, d.reqs[i].place)) addError(errors, d.reqs[i].line, "request at unknown location " + std::to_string(d.reqs[i].place));
    for (int i = 0; i < d.events.size(); i++) {
        const EventRec& e = d.events[i];
        bool ok = true;
        if (e.type == BLOCK || e.type == UNBLOCK) ok = hasId(d.roads, e.id);
        else if (e.type == STATION_DOWN || e.type == STATION_UP) {
            ok = false;
            for (int k = 0; k < d.locs.size(); k++)
                if (d.locs[k].id == e.id) ok = (d.locs[k].type == CHARGING);
        } else if (e.type == SET_URGENCY) ok = hasId(d.reqs, e.id);
        else ok = hasId(d.robots, e.id);
        if (!ok) addError(errors, e.line, std::string(EVENTS[e.type]) + " refers to an id that does not exist (or is not a charging station)");
    }
    return errors.size() == 0;
}
