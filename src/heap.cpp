#include "heap.h"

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
