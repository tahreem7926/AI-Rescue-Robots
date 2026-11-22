#pragma once

const int maxplace = 500;
const int maxroad = 1000;
const int maxid = 5000;
const int maxname = 40;
const int maxhalf = 2000;
const int maxheap = 5000;
const int maxroute = 500;
const int big = 1000000000;

const int typecharging = 4;
const char* const typenames[6] = {"junction", "building", "hospital", "depot", "charging", "command"};

enum LocType { JUNCTION, BUILDING, HOSPITAL, DEPOT, CHARGING, COMMAND };
enum Capability { CAP_MEDICAL, CAP_FIRE, CAP_SUPPLY, CAP_SEARCH, CAP_GENERAL };
enum Category { CAT_MEDICAL, CAT_FIRE, CAT_SUPPLY, CAT_SEARCH };
enum RobotState { AVAILABLE, TRAVELLING, PERFORMING, RETURNING, RECHARGING, OFFLINE };
enum RequestState { PENDING, ASSIGNED, IN_PROGRESS, COMPLETED, FAILED };
enum EventType { BLOCK, UNBLOCK, STATION_DOWN, STATION_UP, SET_URGENCY, ROBOT_OFFLINE, ROBOT_ONLINE };
