#pragma once
#include "common.h"
#include "minheap.h"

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
    int countState(RequestState s) const;

private:
    Request* items;
    int count;
    int capacity;
    int* indexOfId;
    int idCapacity;
    MinHeap heap;

    RequestManager(const RequestManager&);
    RequestManager& operator=(const RequestManager&);
    void rebuildIndex();
};
