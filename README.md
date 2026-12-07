<p align="center">
  <img src="assets/banner.svg" width="100%" alt="AI Rescue Robots: Disaster-response simulator assigning robots to rescue requests as roads, stations and urgencies change.">
</p>

# AI Rescue Robots 

A C++ simulator that decides which rescue robot answers which request in a damaged city: roads get blocked, charging stations fail, robots go offline, urgencies change. No STL containers are used (own dynamic array, heap with position table, adjacency list, direct-address tables); `std::string` and streams are used for text only.

<!-- Screenshot: save one as assets/screenshot.png (suggested: viewer.html with a scenario and its log loaded),
     then replace this comment with: <p align="center"><img src="assets/screenshot.png" width="85%" alt="AI Rescue Robots screenshot"></p> -->

## Build and run

```
git clone https://github.com/tahreem7926/AI-Rescue-Robots.git
cd AI-Rescue-Robots
```

Needs g++ with C++11 (on Windows: MSYS2 `g++`). Run the following commands in a terminal, from the project folder:

```
g++ src/*.cpp -o rescue
.\rescue.exe data/scenario_provided.txt
.\rescue.exe
```

The second line loads a scenario, runs everything and prints the statistics. The third opens a menu (load a file, run all, run some steps and see what happens in each, show environment, robots, requests, statistics). Optional second argument: the log file name.

Every run writes one file, `output/rescue_log.txt`: the simulation record and the final statistics. The `output` folder must exist. The file is replaced by the next run.

## Visual viewer

After the terminal run. Open `viewer.html` in a browser, then open two files together (hold Ctrl): the scenario you ran (from `data`) and `output/rescue_log.txt`.

## Input format

Exactly the format of `data/scenario_provided.txt`. Sections `LOCATIONS`, `CONNECTIONS`, `ROBOTS`, `REQUESTS`, `EVENTS`, each `KEYWORD count` followed by `count` records, then `END`. `PARAM` keys: `max_steps speed battery_per_cost_unit battery_per_work_step recharge_per_step`.
Every problem in a bad file is reported as `line N: message` and nothing is run (see `tests/invalid/`). Checked: counts, unknown places and ids, bad words, duplicate ids, cost and duration above 0, urgency 1 to 5, battery limits, events pointing to missing ids, `STATION_*` only on charging places, missing `END`. Limits: ids below 5000, 500 places, 1000 roads.

## Data folder

| File | Purpose |
|---|---|
| scenario_01_tiny, 02_cutoff | basic routing, a cut-off place |
| scenario_03_competition | ties, low battery, urgency change, robot offline |
| scenario_04_events, 05_medium | blocked roads while travelling, station down, 100 places |
| scenario_06_stress | stress: 120 places, 240 roads, 24 robots, 150 requests, 600-step limit |
| scenario_provided | the scenario of the assignment |

## Rules 

- Roads are undirected. One time step is one unit of time: a robot moves `speed` cost units or does one step of work. Route criterion: minimum total cost (Dijkstra) over open roads.
- **Order inside one step:** 1 events in file order (time order), 2 requests reported at this step (by ID), 3 robots updated (by robot ID), 4 assignment, 5 log.
- **Termination:** all requests COMPLETED or FAILED, or `max_steps` steps done (steps 0 to max_steps-1).
- **Request priority:** higher urgency, then earlier report time, then lower ID (binary heap; `SET_URGENCY` moves the request inside the heap).
- **Robot choice:** robot is AVAILABLE, capable (GENERAL serves all), the place is reachable and battery >= route cost x battery_per_cost_unit + duration x battery_per_work_step (no reserve). Lowest route cost, then lower robot ID. One route search per request.
- A request that nobody can take now is put aside and goes back into the heap after the assignment loop, so it never blocks a less urgent one.
- **FAILED:** no robot in the fleet has the capability, or the place cannot be reached from any capable robot and no `UNBLOCK` event is left. Everything else waits; unfinished requests at the end are "remaining".
- **Movement:** road by road. A road that has been started is always finished. At each place the next road is checked; if it was blocked the route is recalculated (REROUTE); if no route exists the robot waits (the request fails when no `UNBLOCK` is left).
- **Work:** `duration` steps, `battery_per_work_step` per step.
- **Charging:** after a task, a robot below 30% of its maximum battery goes to the nearest working station and recharges `recharge_per_step` per step until full. A free robot that is still below 30% and got no job also goes. A free low robot already standing at a working station recharges first. `STATION_DOWN` only stops the recharging (the robot waits there).
- **Offline:** the robot's request goes back to PENDING (work lost) and counts as one reassignment. `ROBOT_ONLINE` makes it AVAILABLE again, same place, same battery.
- **Robot state table:** 6x6 yes/no table; a change that is not allowed is refused and logged as `ROBOT_REJECTED`.
- **One robot per request:** a request can be assigned only while PENDING with no robot.

## Record (log) format

One line per record: `step | KIND | id | text`. Kinds: `REQUEST_REPORTED`, `ASSIGN`, `REQUEST_STATE`, `ROBOT_STATE`, `ROBOT_MOVE`, `ROBOT_BATTERY`, `REROUTE`, `WAITING`, `CHARGE`, `RETURNED`, `FAIL`, `STRANDED`, `ROAD`, `STATION`, `URGENCY`, `ROBOT_EVENT`, then `--- FINAL STATISTICS ---`.

## Final statistics

Completed, failed, remaining requests; average and maximum response time (report time to completion); robot utilisation (busy robot-steps / robots x steps); movement cost; battery used (moving and working); conflicts (assignments where more than one robot could take the request); reassignments; reroutes; running time.

## Project Structure

| File | Job |
|---|---|
| main.cpp | the terminal menu |
| simulation.* | the time steps: events, new requests, robot update, assignment, log; statistics and displays |
| parser.* | reads and checks the scenario file |
| environment.* | places, roads, blocked roads, stations, Dijkstra (with its heap), reachability |
| request.* | requests, their life cycle, the heap of waiting requests |
| robot.* | robot record, state table, battery, the fleet |
| coordinator.* | assignment, movement road by road, rerouting, charging, offline robots |
| record.h | the log file and the final statistics |
| common.h | limits, enums, names, own dynamic array |

---

<p align="center"><sub>Part of the work at <a href="https://github.com/tahreem7926">github.com/tahreem7926</a></sub></p>
