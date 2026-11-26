#include <iostream>
#include <cstring>
#include "environment.h"
Environment::Environment() {
    reset();
}
void Environment::reset() {
    num_places = 0;
    num_roads = 0;
    num_edges = 0;
    version = 0;
    label_version = -1;
    pq.clear();
    for (int i = 0; i < maxid; i++) {
        place_index[i] = -1;
        road_index[i] = -1;
    }
}
int Environment::findPlaceIdx(int id) {
    if (id < 0 || id >= maxid) {
        return -1;
    }
    return place_index[id];
}
int Environment::findRoadIdx(int id) {
    if (id < 0 || id >= maxid) {
        return -1;
    }
    return road_index[id];
}
void Environment::addHalfEdge(int from, int road, int to) {
    edges[num_edges].road_idx = road;
    edges[num_edges].to_place = to;
    edges[num_edges].next_edge = places[from].head_edge;
    places[from].head_edge = num_edges;
    num_edges++;
}
bool Environment::addPlace(int id, const char* name, int type) {
    if (num_places >= maxplace || id < 0 || id >= maxid || place_index[id] != -1) {
        return false;
    }
    int p = num_places;
    places[p].id = id;
    strncpy(places[p].name, name, maxname - 1);
    places[p].name[maxname - 1] = '\0';
    places[p].type = type;
    places[p].station_up = true;
    places[p].head_edge = -1;
    place_index[id] = p;
    num_places++;
    return true;
}
bool Environment::addRoad(int id, int a, int b, int cost, bool blocked) {
    if (num_roads >= maxroad || id < 0 || id >= maxid || road_index[id] != -1 || cost < 1) {
        return false;
    }
    int pa = findPlaceIdx(a);
    int pb = findPlaceIdx(b);
    if (pa == -1 || pb == -1 || pa == pb) {
        return false;
    }
    int r = num_roads;
    roads[r].id = id;
    roads[r].from = pa;
    roads[r].to = pb;
    roads[r].cost = cost;
    roads[r].is_blocked = blocked;
    road_index[id] = r;
    num_roads++;
    addHalfEdge(pa, r, pb);
    addHalfEdge(pb, r, pa);
    version++;
    return true;
}
bool Environment::setBlocked(int id, bool blocked) {
    int r = findRoadIdx(id);
    if (r == -1 || roads[r].is_blocked == blocked) {
        return false;
    }
    roads[r].is_blocked = blocked;
    version++;
    return true;
}
bool Environment::setStation(int id, bool up) {
    int p = findPlaceIdx(id);
    if (p == -1 || places[p].type != typecharging) {
        return false;
    }
    places[p].station_up = up;
    return true;
}
bool Environment::isStationUp(int id) {
    int p = findPlaceIdx(id);
    if (p == -1) {
        return false;
    }
    return places[p].station_up;
}
void Environment::updateComponents() {
    if (label_version == version) {
        return;
    }
    for (int i = 0; i < num_places; i++) {
        component[i] = -1;
    }
    int next_comp = 0;
    for (int s = 0; s < num_places; s++) {
        if (component[s] != -1) {
            continue;
        }
        component[s] = next_comp;
        int qh = 0;
        int qt = 0;
        bfs_queue[qt++] = s;
        while (qh < qt) {
            int u = bfs_queue[qh++];
            int e = places[u].head_edge;
            while (e != -1) {
                int r = edges[e].road_idx;
                int v = edges[e].to_place;
                if (!roads[r].is_blocked && component[v] == -1) {
                    component[v] = next_comp;
                    bfs_queue[qt++] = v;
                }
                e = edges[e].next_edge;
            }
        }
        next_comp++;
    }
    label_version = version;
}
bool Environment::isReachable(int a, int b) {
    int pa = findPlaceIdx(a);
    int pb = findPlaceIdx(b);
    if (pa == -1 || pb == -1) {
        return false;
    }
    updateComponents();
    return component[pa] == component[pb];
}
void Environment::runDijkstra(int from, int stop) {
    for (int i = 0; i < num_places; i++) {
        dist[i] = big;
        parent_place[i] = -1;
        parent_road[i] = -1;
        visited[i] = false;
    }
    pq.clear();
    dist[from] = 0;
    pq.push(0, from);
    while (!pq.empty()) {
        item top = pq.pop();
        int u = top.node;
        if (visited[u]) {
            continue;
        }
        visited[u] = true;
        if (u == stop) {
            break;
        }
        int e = places[u].head_edge;
        while (e != -1) {
            int r = edges[e].road_idx;
            int v = edges[e].to_place;
            if (!roads[r].is_blocked) {
                int nd = dist[u] + roads[r].cost;
                if (nd < dist[v]) {
                    dist[v] = nd;
                    parent_place[v] = u;
                    parent_road[v] = r;
                    pq.push(nd, v);
                }
            }
            e = edges[e].next_edge;
        }
    }
}
bool Environment::findShortestPath(int from, int to, Route& out) {
    out.count = 0;
    out.cost = 0;
    int s = findPlaceIdx(from);
    int t = findPlaceIdx(to);
    if (s == -1 || t == -1) {
        return false;
    }
    runDijkstra(s, t);
    if (dist[t] >= big) {
        return false;
    }
    int back[maxroute];
    int n = 0;
    int cur = t;
    back[n++] = cur;
    while (cur != s) {
        cur = parent_place[cur];
        back[n++] = cur;
    }
    out.count = n;
    for (int i = 0; i < n; i++) {
        out.places[i] = places[back[n - 1 - i]].id;
    }
    for (int i = 0; i < n - 1; i++) {
        int next_idx = back[n - 2 - i];
        out.roads[i] = roads[parent_road[next_idx]].id;
    }
    out.cost = dist[t];
    return true;
}
int Environment::findNearestStation(int from) {
    int s = findPlaceIdx(from);
    if (s == -1) {
        return -1;
    }
    runDijkstra(s, -1);
    int best = -1;
    for (int i = 0; i < num_places; i++) {
        if (places[i].type != typecharging || !places[i].station_up || dist[i] >= big) {
            continue;
        }
        if (best == -1 || dist[i] < dist[best]) {
            best = i;
        }
    }
    if (best == -1) {
        return -1;
    }
    return places[best].id;
}
void Environment::computeFrom(int id) {
    int s = findPlaceIdx(id);
    if (s == -1) {
        for (int i = 0; i < num_places; i++) {
            dist[i] = big;
        }
        return;
    }
    runDijkstra(s, -1);
}
int Environment::costTo(int id) {
    int p = findPlaceIdx(id);
    if (p == -1 || dist[p] >= big) {
        return -1;
    }
    return dist[p];
}
bool Environment::isChargingStation(int id) {
    int p = findPlaceIdx(id);
    return p != -1 && places[p].type == typecharging;
}
int Environment::roadCost(int id) {
    int r = findRoadIdx(id);
    return r == -1 ? -1 : roads[r].cost;
}
bool Environment::isRoadBlocked(int id) {
    int r = findRoadIdx(id);
    return r == -1 ? true : roads[r].is_blocked;
}
void Environment::print() {
    cout << "places: " << num_places << endl;
    for (int i = 0; i < num_places; i++) {
        cout << "  id " << places[i].id << "  " << places[i].name << "  " << typenames[places[i].type] << "  station " << (places[i].station_up ? "up" : "down") << endl;
    }
    cout << "roads: " << num_roads << endl;
    for (int i = 0; i < num_roads; i++) {
        cout << "  id " << roads[i].id << "  " << places[roads[i].from].id << " - " << places[roads[i].to].id << "  cost " << roads[i].cost << "  " << (roads[i].is_blocked ? "BLOCKED" : "OPEN") << endl;
    }
}
heap::heap() {
    size = 0;
}
void heap::clear() {
    size = 0;
}
bool heap::empty() {
    return size == 0;
}
bool heap::less(int i, int j) {
    if (data[i].dist != data[j].dist) {
        return data[i].dist < data[j].dist;
    }
    return data[i].node < data[j].node;
}
void heap::swapat(int i, int j) {
    item temp = data[i];
    data[i] = data[j];
    data[j] = temp;
}
void heap::push(int d, int node) {
    if (size >= maxheap) {
        return;
    }
    int pos = size++;
    data[pos].dist = d;
    data[pos].node = node;
    while (pos > 0 && less(pos, (pos - 1) / 2)) {
        int parent = (pos - 1) / 2;
        swapat(pos, parent);
        pos = parent;
    }
}
item heap::pop() {
    item top;
    top.dist = -1;
    top.node = -1;
    if (size <= 0) {
        return top;
    }
    top = data[0];
    size--;
    data[0] = data[size];
    int pos = 0;
    while (true) {
        int left = 2 * pos + 1;
        int right = left + 1;
        int smallest = pos;
        if (left < size && less(left, smallest)) {
            smallest = left;
        }
        if (right < size && less(right, smallest)) {
            smallest = right;
        }
        if (smallest == pos) {
            break;
        }
        swapat(pos, smallest);
        pos = smallest;
    }
    return top;
}
