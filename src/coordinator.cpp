#include "coordinator.h"

Coordinator::Coordinator(RobotFleet& f, RequestManager& q, Environment& e, const CoordParams& p)
    : assignments(0), reassignments(0), conflicts(0), failedRequests(0), reroutes(0), unitsMoved(0), batteryUsed(0),
      fleet(f), requests(q), env(e), params(p), note(nullptr) {}

bool Coordinator::change(int step, Robot& r, RobotState next) {
    RobotState old = r.state;
    if (!r.setState(next)) {
        tell(step, "REJECTED", r.id, old, next);
        return false;
    }
    tell(step, "STATE", r.id, old, next);
    return true;
}

void Coordinator::tell(int step, const char* kind, int id, int a, int b) {
    if (note != nullptr) note(step, kind, id, a, b);
}

bool Coordinator::planRoute(Robot& r, int to) {
    Route rt;
    if (!env.findShortestPath(r.location, to, rt)) return false;
    r.route = rt;
    r.leg = 0;
    r.legDone = 0;
    r.stalled = false;
    r.travelLeft = rt.cost;
    r.targetPlace = to;
    return true;
}

bool Coordinator::follow(int step, Robot& r) {
    int budget = params.speed;
    r.busySteps++;
    while (budget > 0 && r.leg < r.route.count - 1) {
        int road = r.route.roads[r.leg];
        int cost = env.roadCost(road);
        if (r.legDone == 0 && env.isRoadBlocked(road)) {
            int before = r.travelLeft;
            Route rt;
            if (!env.findShortestPath(r.location, r.targetPlace, rt)) {
                if (!r.stalled) tell(step, "WAITING", r.id, r.location, r.targetPlace);
                r.stalled = true;
                return false;
            }
            r.route = rt;
            r.leg = 0;
            r.legDone = 0;
            r.travelLeft = rt.cost;
            r.stalled = false;
            reroutes++;
            tell(step, "REROUTE", r.id, before, rt.cost);
            continue;
        }
        int move = cost - r.legDone;
        if (move > budget) move = budget;
        if (params.batteryPerCost > 0 && move * params.batteryPerCost > r.battery) {
            move = r.battery / params.batteryPerCost;
            if (move == 0) {
                r.stalled = true;
                return false;
            }
        }
        r.consume(move * params.batteryPerCost);
        batteryUsed += move * params.batteryPerCost;
        unitsMoved += move;
        r.legDone += move;
        r.travelLeft -= move;
        budget -= move;
        if (r.legDone == cost) {
            r.leg++;
            r.legDone = 0;
            r.location = r.route.places[r.leg];
        }
    }
    r.stalled = false;
    return r.leg >= r.route.count - 1;
}

bool Coordinator::isLow(const Robot& r) const {
    return r.battery * 100 < params.lowPercent * r.maxBattery;
}

void Coordinator::goChargeIfLow(int step, Robot& r, bool onlyHere) {
    if (r.state != AVAILABLE || !isLow(r)) return;
    if (onlyHere) {
        if (env.isChargingStation(r.location) && env.isStationUp(r.location)) {
            change(step, r, RECHARGING);
            tell(step, "CHARGE", r.id, r.location, 0);
        }
        return;
    }
    int station = env.findNearestStation(r.location);
    if (station < 0) return;
    int cost = env.costTo(station);
    if (cost * params.batteryPerCost > r.battery) return;
    if (cost == 0) {
        change(step, r, RECHARGING);
        tell(step, "CHARGE", r.id, station, 0);
    } else if (planRoute(r, station) && change(step, r, RETURNING)) {
        tell(step, "CHARGE", r.id, station, cost);
    }
}

void Coordinator::giveBack(int step, Robot& r) {
    Request* q = requests.find(r.requestId);
    if (q != nullptr && q->unassign()) {
        requests.requeue(q->id);
        reassignments++;
        tell(step, "RETURNED", q->id, r.id, 0);
    }
    r.requestId = 0;
    r.travelLeft = 0;
    r.workLeft = 0;
    r.route.count = 0;
}

void Coordinator::updateRobots(int step, bool unblockPending) {
    for (int i = 0; i < fleet.size(); i++) {
        Robot& r = fleet.at(i);

        if (r.state == AVAILABLE) {
            goChargeIfLow(step, r, true);
        }

        if (r.state == TRAVELLING) {
            if (follow(step, r)) {
                change(step, r, PERFORMING);
                Request* q = requests.find(r.requestId);
                if (q != nullptr) {
                    q->start(step);
                    r.workLeft = q->duration;
                }
            } else if (r.stalled) {
                if (r.battery < params.batteryPerCost || (!unblockPending && !env.isReachable(r.location, r.targetPlace))) {

                    Request* q = requests.find(r.requestId);
                    bool noBattery = r.battery < params.batteryPerCost;
                    if (noBattery) {
                        tell(step, "STRANDED", r.id, r.location, 0);
                        giveBack(step, r);
                    } else if (q != nullptr) {
                        q->unassign();
                        q->fail(step);
                        failedRequests++;
                        tell(step, "FAIL", q->id, 1, 0);
                        r.requestId = 0;
                        r.route.count = 0;
                        r.travelLeft = 0;
                    }
                    change(step, r, AVAILABLE);
                }
            }
        } else if (r.state == PERFORMING) {
            int use = params.batteryPerWork < r.battery ? params.batteryPerWork : r.battery;
            r.consume(use);
            batteryUsed += use;
            r.busySteps++;
            if (r.workLeft > 0) r.workLeft--;
            if (r.workLeft == 0) {
                Request* q = requests.find(r.requestId);
                if (q != nullptr) q->complete(step, r.id);
                r.requestId = 0;
                change(step, r, AVAILABLE);
                goChargeIfLow(step, r, false);
            }
        } else if (r.state == RETURNING) {
            if (follow(step, r)) {
                change(step, r, RECHARGING);
            } else if (r.stalled && (r.battery < params.batteryPerCost || (!unblockPending && !env.isReachable(r.location, r.targetPlace)))) {
                tell(step, "STRANDED", r.id, r.location, 0);
                r.route.count = 0;
                r.travelLeft = 0;
                change(step, r, AVAILABLE);
            }
        } else if (r.state == RECHARGING) {
            if (env.isStationUp(r.location)) {
                r.recharge(params.rechargePerStep);
                if (r.battery >= r.maxBattery) change(step, r, AVAILABLE);
            }
        }
    }
}

bool Coordinator::robotOffline(int step, int robotId) {
    Robot* r = fleet.find(robotId);
    if (r == nullptr) return false;
    giveBack(step, *r);
    r->stalled = false;
    change(step, *r, OFFLINE);
    return true;
}

bool Coordinator::robotOnline(int step, int robotId) {
    Robot* r = fleet.find(robotId);
    if (r == nullptr) return false;
    change(step, *r, AVAILABLE);
    return true;
}

bool Coordinator::someoneCanEverServe(Category c) const {
    for (int i = 0; i < fleet.size(); i++)
        if (fleet.at(i).canServe(c)) return true;
    return false;
}

bool Coordinator::someoneCanReach(const Request& q) {
    for (int i = 0; i < fleet.size(); i++) {
        const Robot& r = fleet.at(i);
        if (r.canServe(q.category) && env.costTo(r.location) >= 0) return true;
    }
    return false;
}

int Coordinator::assignRequests(int step, bool unblockPending) {
    int made = 0;
    int* setAside = new int[requests.size() + 1];
    int asideCount = 0;

    while (fleet.availableCount() > 0 && requests.waiting() > 0) {
        Request* q = requests.popMostUrgent();
        if (q == nullptr) break;

        if (!someoneCanEverServe(q->category)) {
            q->fail(step);
            failedRequests++;
            tell(step, "FAIL", q->id, 0, 0);
            continue;
        }

        env.computeFrom(q->place);

        Robot* best = nullptr;
        int bestCost = 0;
        int candidates = 0;
        for (int i = 0; i < fleet.size(); i++) {
            Robot& r = fleet.at(i);
            if (r.state != AVAILABLE || !r.canServe(q->category)) continue;
            int c = env.costTo(r.location);
            if (c < 0) continue;
            int need = c * params.batteryPerCost + q->duration * params.batteryPerWork;
            if (!r.hasEnough(need)) continue;
            candidates++;
            if (best == nullptr || c < bestCost) {
                best = &r;
                bestCost = c;
            }
        }

        if (best == nullptr) {
            if (!unblockPending && !someoneCanReach(*q)) {
                q->fail(step);
                failedRequests++;
                tell(step, "FAIL", q->id, 1, 0);
            } else {
                setAside[asideCount++] = q->id;
            }
            continue;
        }

        if (!q->assign(best->id) || !planRoute(*best, q->place)) {
            q->unassign();
            setAside[asideCount++] = q->id;
            continue;
        }
        if (candidates > 1) conflicts++;
        change(step, *best, TRAVELLING);
        best->requestId = q->id;
        assignments++;
        made++;
        tell(step, "ASSIGN", q->id, best->id, bestCost);
    }

    for (int i = 0; i < asideCount; i++) requests.requeue(setAside[i]);
    delete[] setAside;

    for (int i = 0; i < fleet.size(); i++) goChargeIfLow(step, fleet.at(i), false);
    return made;
}
