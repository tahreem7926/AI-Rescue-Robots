#pragma once
#include <iostream>
using namespace std;

template <class T>
class DynArray
{
private:
    T* arr;
    int currentSize;
    int capacity;

    void resize()
    {
        int newCapacity = capacity * 2;

        T* newArr = new T[newCapacity];

        for (int i = 0; i < currentSize; i++)
        {
            newArr[i] = arr[i];
        }

        delete[] arr;

        arr = newArr;
        capacity = newCapacity;
    }

public:

    DynArray()
    {
        capacity = 4;
        currentSize = 0;
        arr = new T[capacity];
    }

    DynArray(const DynArray& other)
    {
        capacity = other.capacity;
        currentSize = other.currentSize;

        arr = new T[capacity];

        for (int i = 0; i < currentSize; i++)
        {
            arr[i] = other.arr[i];
        }
    }

    DynArray& operator=(const DynArray& other)
    {
        if (this != &other)
        {
            delete[] arr;

            capacity = other.capacity;
            currentSize = other.currentSize;

            arr = new T[capacity];

            for (int i = 0; i < currentSize; i++)
            {
                arr[i] = other.arr[i];
            }
        }

        return *this;
    }

    ~DynArray()
    {
        delete[] arr;
    }

    void push_back(const T& value)
    {
        if (currentSize == capacity)
        {
            resize();
        }

        arr[currentSize] = value;
        currentSize++;
    }

    T& operator[](int index)
    {
        return arr[index];
    }

    const T& operator[](int index) const
    {
        return arr[index];
    }

    int size() const
    {
        return currentSize;
    }

    void pop_back()
    {
        if (currentSize > 0)
        {
            currentSize--;
        }
    }

    void clear()
    {
        currentSize = 0;
    }
};
