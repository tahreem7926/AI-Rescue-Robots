#pragma once
#include <iostream>
#include "common.h"
using namespace std;

class Event
{
public:
    int time;
    EventType type;
    int id;
    int value;

    Event()
    {
        time = 0;
        type = BLOCK;
        id = 0;
        value = 0;
    }
};

class EventQueue
{
private:
    Event events[200];
    int count;
    int current;

public:

    EventQueue()
    {
        count = 0;
        current = 0;
    }

    void addEvent(int t, EventType tp, int i, int v = 0)
    {
        if (count < 200)
        {
            events[count].time = t;
            events[count].type = tp;
            events[count].id = i;
            events[count].value = v;

            count++;
        }
    }

    void sortEvents()
    {
        for (int i = 0; i < count - 1; i++)
        {
            for (int j = 0; j < count - i - 1; j++)
            {
                if (events[j].time > events[j + 1].time)
                {
                    Event temp = events[j];
                    events[j] = events[j + 1];
                    events[j + 1] = temp;
                }
            }
        }

        current = 0;
    }

    bool getNextEvent(int step, Event& e)
    {
        if (current < count && events[current].time <= step)
        {
            e = events[current];
            current++;

            return true;
        }

        return false;
    }

    void displayEvents()
    {
        for (int i = 0; i < count; i++)
        {
            cout << events[i].time << " ";

            switch (events[i].type)
            {
            case BLOCK:
                cout << "BLOCK";
                break;

            case UNBLOCK:
                cout << "UNBLOCK";
                break;

            case STATION_DOWN:
                cout << "STATION_DOWN";
                break;

            case STATION_UP:
                cout << "STATION_UP";
                break;

            case SET_URGENCY:
                cout << "SET_URGENCY";
                break;

            case ROBOT_OFFLINE:
                cout << "ROBOT_OFFLINE";
                break;

            case ROBOT_ONLINE:
                cout << "ROBOT_ONLINE";
                break;
            }

            cout << " " << events[i].id << endl;
        }
    }
};
