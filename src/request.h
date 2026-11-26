#pragma once
#include "common.h"
struct HeapItem {
    int id;
    int urgency;
    int reportTime;
};
class MinHeap {
public:
    MinHeap() : items(nullptr), count(0), capacity(0), pos(nullptr), posCapacity(0) {}
    ~MinHeap() { delete[] items; delete[] pos; }
    int size() const { return count; }
    bool contains(int id) const { return id > 0 && id < posCapacity && pos[id] >= 0; }
    bool push(int id, int urgency, int reportTime) {
        if (id <= 0 || contains(id)) return false;
        growItems();
        growPos(id);
        items[count].id = id;
        items[count].urgency = urgency;
        items[count].reportTime = reportTime;
        pos[id] = count;
        count++;
        up(count - 1);
        return true;
    }
    bool pop(HeapItem& out) {
        if (count == 0) return false;
        out = items[0];
        removeAt(0);
        return true;
    }
    bool updateKey(int id, int newUrgency) {
        if (!contains(id)) return false;
        int i = pos[id];
        items[i].urgency = newUrgency;
        up(i);
        down(pos[id]);
        return true;
    }
private:
    HeapItem* items;
    int count;
    int capacity;
    int* pos;
    int posCapacity;
    MinHeap(const MinHeap&);
    MinHeap& operator=(const MinHeap&);
    static bool better(const HeapItem& a, const HeapItem& b) {
        if (a.urgency != b.urgency) return a.urgency > b.urgency;
        if (a.reportTime != b.reportTime) return a.reportTime < b.reportTime;
        return a.id < b.id;
    }
    void growItems() {
        if (count < capacity) return;
        int bigger = capacity == 0 ? 16 : capacity * 2;
        HeapItem* n = new HeapItem[bigger];
        for (int i = 0; i < count; i++) n[i] = items[i];
        delete[] items;
        items = n;
        capacity = bigger;
    }
    void growPos(int id) {
        if (id < posCapacity) return;
        int bigger = posCapacity == 0 ? 16 : posCapacity;
        while (bigger <= id) bigger *= 2;
        int* n = new int[bigger];
        for (int i = 0; i < bigger; i++) n[i] = -1;
        for (int i = 0; i < posCapacity; i++) n[i] = pos[i];
        delete[] pos;
        pos = n;
        posCapacity = bigger;
    }
    void swapAt(int i, int j) {
        HeapItem t = items[i];
        items[i] = items[j];
        items[j] = t;
        pos[items[i].id] = i;
        pos[items[j].id] = j;
    }
    void up(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (!better(items[i], items[parent])) break;
            swapAt(i, parent);
            i = parent;
        }
    }
    void down(int i) {
        while (true) {
            int best = i, l = 2 * i + 1, r = 2 * i + 2;
            if (l < count && better(items[l], items[best])) best = l;
            if (r < count && better(items[r], items[best])) best = r;
            if (best == i) break;
            swapAt(i, best);
            i = best;
        }
    }
    void removeAt(int i) {
        int id = items[i].id;
        int last = count - 1;
        if (i != last) swapAt(i, last);
        count--;
        pos[id] = -1;
        if (i < count) {
            int moved = items[i].id;
            up(i);
            down(pos[moved]);
        }
    }
};
struct Request {
    int id;
    int reportTime;
    int place;
    Category category;
    int urgency;
    int duration;
    RequestState state;
    int robotId;
    int startTime;
    int finishTime;
    bool released;
    Request();
    bool assign(int robot);
    bool start(int step);
    bool complete(int step, int robot);
    bool fail(int step);
    bool unassign();
};
class RequestManager {
public:
    RequestManager();
    ~RequestManager();
    bool addRequest(const Request& r);
    int size() const;
    Request& at(int index);
    const Request& at(int index) const;
    Request* find(int id);
    const Request* find(int id) const;
    void releaseReported(int step);
    Request* popMostUrgent();
    void requeue(int id);
    bool updateUrgency(int id, int urgency);
    int waiting() const;
private:
    Request* items;
    int count;
    int capacity;
    int* indexOfId;
    int idCapacity;
    MinHeap waitingHeap;
    RequestManager(const RequestManager&);
    RequestManager& operator=(const RequestManager&);
    void rebuildIndex();
};
