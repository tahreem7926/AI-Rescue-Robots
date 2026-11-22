#include "request.h"

Request::Request()
    : id(0), reportTime(0), place(0), category(CAT_MEDICAL), urgency(0), duration(0),
      state(PENDING), robotId(0), startTime(-1), finishTime(-1), released(false) {}

bool Request::assign(int robot) {
    if (state != PENDING || robotId != 0 || robot <= 0) return false;
    state = ASSIGNED;
    robotId = robot;
    return true;
}

bool Request::start(int step) {
    if (state != ASSIGNED) return false;
    state = IN_PROGRESS;
    startTime = step;
    return true;
}

bool Request::complete(int step, int robot) {
    if (state != IN_PROGRESS || robot != robotId) return false;
    state = COMPLETED;
    finishTime = step;
    return true;
}

bool Request::fail(int step) {
    if (state != PENDING) return false;
    state = FAILED;
    finishTime = step;
    return true;
}

bool Request::unassign() {
    if (state != ASSIGNED && state != IN_PROGRESS) return false;
    state = PENDING;
    robotId = 0;
    startTime = -1;
    return true;
}

static const int MAX_REQUEST_ID = 1000000;

RequestManager::RequestManager() : items(nullptr), count(0), capacity(0), indexOfId(nullptr), idCapacity(0) {}

RequestManager::~RequestManager() {
    delete[] items;
    delete[] indexOfId;
}

void RequestManager::rebuildIndex() {
    int maxId = 0;
    for (int i = 0; i < count; i++)
        if (items[i].id > maxId) maxId = items[i].id;
    if (maxId + 1 > idCapacity) {
        delete[] indexOfId;
        idCapacity = maxId + 1;
        indexOfId = new int[idCapacity];
    }
    for (int i = 0; i < idCapacity; i++) indexOfId[i] = -1;
    for (int i = 0; i < count; i++) indexOfId[items[i].id] = i;
}

bool RequestManager::addRequest(const Request& r) {
    if (r.id <= 0 || r.id > MAX_REQUEST_ID) return false;
    if (find(r.id) != nullptr) return false;

    if (count == capacity) {
        int newCapacity = capacity == 0 ? 16 : capacity * 2;
        Request* bigger = new Request[newCapacity];
        for (int i = 0; i < count; i++) bigger[i] = items[i];
        delete[] items;
        items = bigger;
        capacity = newCapacity;
    }

    int p = count;
    while (p > 0 && items[p - 1].id > r.id) {
        items[p] = items[p - 1];
        p--;
    }
    items[p] = r;
    items[p].state = PENDING;
    items[p].robotId = 0;
    items[p].released = false;
    count++;
    rebuildIndex();
    return true;
}

int RequestManager::size() const { return count; }
Request& RequestManager::at(int index) { return items[index]; }
const Request& RequestManager::at(int index) const { return items[index]; }

Request* RequestManager::find(int id) {
    if (id <= 0 || id >= idCapacity) return nullptr;
    int i = indexOfId[id];
    return i < 0 ? nullptr : &items[i];
}

const Request* RequestManager::find(int id) const {
    if (id <= 0 || id >= idCapacity) return nullptr;
    int i = indexOfId[id];
    return i < 0 ? nullptr : &items[i];
}

void RequestManager::releaseReported(int step) {
    for (int i = 0; i < count; i++) {
        Request& r = items[i];
        if (!r.released && r.reportTime <= step) {
            r.released = true;
            if (r.state == PENDING) heap.push(r.id, r.urgency, r.reportTime);
        }
    }
}

Request* RequestManager::popMostUrgent() {
    HeapItem top;
    if (!heap.pop(top)) return nullptr;
    return find(top.id);
}

void RequestManager::requeue(int id) {
    Request* r = find(id);
    if (r != nullptr && r->state == PENDING && r->released)
        heap.push(r->id, r->urgency, r->reportTime);
}

bool RequestManager::updateUrgency(int id, int urgency) {
    Request* r = find(id);
    if (r == nullptr) return false;
    r->urgency = urgency;
    heap.updateKey(id, urgency);
    return true;
}

int RequestManager::waiting() const { return heap.size(); }

int RequestManager::countState(RequestState s) const {
    int n = 0;
    for (int i = 0; i < count; i++)
        if (items[i].state == s) n++;
    return n;
}
