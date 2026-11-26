#pragma once
#include <iostream>
#include <string>
using namespace std;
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
const char* const ROBOT_STATE_NAME[6] = {"AVAILABLE", "TRAVELLING", "PERFORMING", "RETURNING", "RECHARGING", "OFFLINE"};
const char* const REQUEST_STATE_NAME[5] = {"PENDING", "ASSIGNED", "IN_PROGRESS", "COMPLETED", "FAILED"};
const char* const CAPABILITY_NAME[5] = {"MEDICAL", "FIRE", "SUPPLY", "SEARCH", "GENERAL"};
const char* const CATEGORY_NAME[4] = {"MEDICAL", "FIRE", "SUPPLY", "SEARCH"};
template <class T>
class DynArray {
public:
    DynArray() : arr(new T[4]), currentSize(0), capacity(4) {}
    DynArray(const DynArray& other) : arr(nullptr), currentSize(0), capacity(0) { copyFrom(other); }
    DynArray& operator=(const DynArray& other) {
        if (this != &other) {
            delete[] arr;
            copyFrom(other);
        }
        return *this;
    }
    ~DynArray() { delete[] arr; }
    void push_back(const T& value) {
        if (currentSize == capacity) resize();
        arr[currentSize++] = value;
    }
    T& operator[](int index) { return arr[index]; }
    const T& operator[](int index) const { return arr[index]; }
    int size() const { return currentSize; }
    void clear() { currentSize = 0; }
private:
    T* arr;
    int currentSize;
    int capacity;
    void resize() {
        T* bigger = new T[capacity * 2];
        for (int i = 0; i < currentSize; i++) bigger[i] = arr[i];
        delete[] arr;
        arr = bigger;
        capacity *= 2;
    }
    void copyFrom(const DynArray& other) {
        capacity = other.capacity;
        currentSize = other.currentSize;
        arr = new T[capacity];
        for (int i = 0; i < currentSize; i++) arr[i] = other.arr[i];
    }
};
