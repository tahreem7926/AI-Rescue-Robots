#include "coordinator.h"
#include <string>
static const char* const NO_CAPABILITY = "no robot in the fleet has the needed capability";
static const char* const NO_WAY = "the place cannot be reached and no UNBLOCK is left";
Coordinator::Coordinator(RobotFleet& f, RequestManager& q, Environment& e, const CoordParams& p, Logger& l) : assignments(0), reassignments(0), conflicts(0), reroutes(0), unitsMoved(0), batteryUsed(0), fleet(f), requests(q), env(e), params(p), logger(l) {}
bool Coordinator::change(int step, Robot& r, RobotState next) {
    RobotState old = r.state;
    bool ok = r.setState(next);
    logger.writeText(step, ok ? "ROBOT_STATE" : "ROBOT_REJECTED", r.id, string(ROBOT_STATE_NAME[old]) + " -> " + ROBOT_STATE_NAME[next]);
    return ok;
}
void Coordinator::failRequest(int step, Request& q, const char* reason) {
    q.fail(step);
    logger.writeText(step, "FAIL", q.id, reason);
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
                if (!r.stalled) logger.writeText(step, "WAITING", r.id, "no open road from place " + to_string(r.location) + " to place " + to_string(r.targetPlace) + ", waits");
                r.stalled = true;
                return false;
            }
            r.route = rt;
            r.leg = 0;
            r.legDone = 0;
            r.travelLeft = rt.cost;
            r.stalled = false;
            reroutes++;
            logger.writeText(step, "REROUTE", r.id, "road ahead blocked, route cost left " + to_string(before) + " -> " + to_string(rt.cost));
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
            logger.writeText(step, "CHARGE", r.id, "goes to charging station " + to_string(r.location) + ", already there");
        }
        return;
    }
    int station = env.findNearestStation(r.location);
    if (station < 0) return;
    int cost = env.costTo(station);
    if (cost * params.batteryPerCost > r.battery) return;
    if (cost == 0) {
        change(step, r, RECHARGING);
        logger.writeText(step, "CHARGE", r.id, "goes to charging station " + to_string(station) + ", already there");
    } else if (planRoute(r, station) && change(step, r, RETURNING)) {
        logger.writeText(step, "CHARGE", r.id, "goes to charging station " + to_string(station) + ", route cost " + to_string(cost));
    }
}
void Coordinator::giveBack(int step, Robot& r) {
    Request* q = requests.find(r.requestId);
    if (q != nullptr && q->unassign()) {
        requests.requeue(q->id);
        reassignments++;
        logger.writeText(step, "RETURNED", q->id, "robot " + to_string(r.id) + " gave the request back, it waits again");
    }
    r.requestId = 0;
    r.travelLeft = 0;
    r.workLeft = 0;
    r.route.count = 0;
}
void Coordinator::updateRobots(int step, bool unblockPending) {
    for (int i = 0; i < fleet.size(); i++) {
        Robot& r = fleet.at(i);
        if (r.state == AVAILABLE) goChargeIfLow(step, r, true);
        if (r.state == TRAVELLING) {
            if (follow(step, r)) {
                change(step, r, PERFORMING);
                Request* q = requests.find(r.requestId);
                if (q != nullptr) {
                    q->start(step);
                    r.workLeft = q->duration;
                }
            } else if (r.stalled) {
                bool noBattery = r.battery < params.batteryPerCost;
                if (noBattery || (!unblockPending && !env.isReachable(r.location, r.targetPlace))) {
                    Request* q = requests.find(r.requestId);
                    if (noBattery) {
                        logger.writeText(step, "STRANDED", r.id, "no battery to go on at place " + to_string(r.location));
                        giveBack(step, r);
                    } else if (q != nullptr) {
                        q->unassign();
                        failRequest(step, *q, NO_WAY);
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
                logger.writeText(step, "STRANDED", r.id, "no battery to go on at place " + to_string(r.location));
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
bool Coordinator::hasCapableRobot(Category c) const {
    for (int i = 0; i < fleet.size(); i++) if (fleet.at(i).canServe(c)) return true;
    return false;
}
bool Coordinator::capableRobotCanReach(const Request& q) {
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
        if (!hasCapableRobot(q->category)) {
            failRequest(step, *q, NO_CAPABILITY);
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
            if (!r.hasEnough(c * params.batteryPerCost + q->duration * params.batteryPerWork)) continue;
            candidates++;
            if (best == nullptr || c < bestCost) {
                best = &r;
                bestCost = c;
            }
        }
        if (best == nullptr) {
            if (!unblockPending && !capableRobotCanReach(*q)) failRequest(step, *q, NO_WAY);
            else setAside[asideCount++] = q->id;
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
        logger.writeText(step, "ASSIGN", q->id, "robot " + to_string(best->id) + " takes the request, route cost " + to_string(bestCost));
    }
    for (int i = 0; i < asideCount; i++) requests.requeue(setAside[i]);
    delete[] setAside;
    for (int i = 0; i < fleet.size(); i++) goChargeIfLow(step, fleet.at(i), false);
    return made;
}
