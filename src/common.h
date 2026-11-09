// Owner: shared (T writes, everyone includes). Change only after telling the others.
// Purpose: enums and small plain structs used by all parts.
#pragma once

enum LocType { JUNCTION, BUILDING, HOSPITAL, DEPOT, CHARGING, COMMAND };
enum Capability { CAP_MEDICAL, CAP_FIRE, CAP_SUPPLY, CAP_SEARCH, CAP_GENERAL };
enum Category { CAT_MEDICAL, CAT_FIRE, CAT_SUPPLY, CAT_SEARCH };
enum RobotState { AVAILABLE, TRAVELLING, PERFORMING, RETURNING, RECHARGING, OFFLINE };
enum RequestState { PENDING, ASSIGNED, IN_PROGRESS, COMPLETED, FAILED };
enum EventType { BLOCK, UNBLOCK, STATION_DOWN, STATION_UP, SET_URGENCY, ROBOT_OFFLINE, ROBOT_ONLINE };

// TODO (all): ScenarioData (raw records from the parser) and ErrorList go here once agreed.
