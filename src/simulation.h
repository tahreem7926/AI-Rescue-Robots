#pragma once
#include <iostream>
using namespace std;

class Simulation
{
private:
    int currentStep;
    int maximumSteps;
    bool running;

    void (*processEvents)(int);
    void (*addRequests)(int);
    void (*updateRobots)(int);
    void (*assignRequests)(int);
    void (*writeLog)(int);
    bool (*isFinished)();

public:
    Simulation()
    {
        currentStep = 0;
        maximumSteps = 1000;
        running = false;

        processEvents = nullptr;
        addRequests = nullptr;
        updateRobots = nullptr;
        assignRequests = nullptr;
        writeLog = nullptr;
        isFinished = nullptr;
    }

    void setMaximumSteps(int steps)
    {
        if (steps > 0)
            maximumSteps = steps;
    }

    void setEventFunction(void (*function)(int))
    {
        processEvents = function;
    }

    void setRequestFunction(void (*function)(int))
    {
        addRequests = function;
    }

    void setRobotFunction(void (*function)(int))
    {
        updateRobots = function;
    }

    void setAssignmentFunction(void (*function)(int))
    {
        assignRequests = function;
    }

    void setLogFunction(void (*function)(int))
    {
        writeLog = function;
    }

    void setFinishedFunction(bool (*function)())
    {
        isFinished = function;
    }

    void reset()
    {
        currentStep = 0;
        running = false;
    }

    void start()
    {
        running = true;
    }

    void step()
    {
        if (running == false)
            return;

        if (processEvents != nullptr)
            processEvents(currentStep);

        if (addRequests != nullptr)
            addRequests(currentStep);

        if (updateRobots != nullptr)
            updateRobots(currentStep);

        if (assignRequests != nullptr)
            assignRequests(currentStep);

        if (writeLog != nullptr)
            writeLog(currentStep);

        currentStep++;
    }

    void run()
    {
        running = true;

        while (running && currentStep < maximumSteps)
        {
            if (isFinished != nullptr && isFinished())
                break;

            step();
        }

        running = false;

    }

    void stop()
    {
        running = false;
    }

    int getCurrentStep()
    {
        return currentStep;
    }

    bool isRunning()
    {
        return running;
    }
};
