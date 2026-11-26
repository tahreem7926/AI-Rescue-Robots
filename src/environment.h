#pragma once
#include "common.h"
struct item {
    int dist;
    int node;
};
class heap {
public:
    heap();
    void clear();
    bool empty();
    void push(int d, int node);
    item pop();
private:
    item data[maxheap];
    int size;
    bool less(int i, int j);
    void swapat(int i, int j);
};
struct Route {
    int count;
    int places[maxroute];
    int roads[maxroute];
    int cost;
};
struct Place {
    int id;
    char name[maxname];
    int type;
    bool station_up;
    int head_edge;
};
struct Road {
    int id;
    int from;
    int to;
    int cost;
    bool is_blocked;
};
struct HalfEdge {
    int road_idx;
    int to_place;
    int next_edge;
};
class Environment {
public:
    Environment();
    void reset();
    bool addPlace(int id, const char* name, int type);
    bool addRoad(int id, int a, int b, int cost, bool blocked);
    bool setBlocked(int id, bool blocked);
    bool setStation(int id, bool up);
    bool isStationUp(int id);
    bool isReachable(int a, int b);
    int findNearestStation(int from);
    bool findShortestPath(int from, int to, Route& out);
    void computeFrom(int id);
    int costTo(int id);
    bool isChargingStation(int id);
    int roadCost(int id);
    bool isRoadBlocked(int id);
    void print();
private:
    int num_places;
    int num_roads;
    int num_edges;
    int version;
    int label_version;
    Place places[maxplace];
    Road roads[maxroad];
    HalfEdge edges[maxhalf];
    int place_index[maxid];
    int road_index[maxid];
    heap pq;
    int dist[maxplace];
    int parent_place[maxplace];
    int parent_road[maxplace];
    bool visited[maxplace];
    int component[maxplace];
    int bfs_queue[maxplace];
    int findPlaceIdx(int id);
    int findRoadIdx(int id);
    void addHalfEdge(int from, int road, int to);
    void runDijkstra(int from, int stop);
    void updateComponents();
};
