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
