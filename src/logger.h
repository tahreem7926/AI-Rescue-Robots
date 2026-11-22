#pragma once
#include <iostream>
#include <fstream>
#include <string>
using namespace std;

class Logger
{
private:
    ofstream file;

public:
    Logger()
    {
    }

    bool startLog(const char* path = "rescue_log.txt")
    {
        if (file.is_open())
        {
            file.close();
        }

        file.open(path);

        if (!file.is_open())
        {
            cout << "Error creating log file " << path << endl;
            return false;
        }

        return true;
    }

    void writeLog(int step, const char kind[], int id, int oldValue, int newValue)
    {
        if (file.is_open())
        {
            file << step << " | "
                << kind << " | "
                << id << " | "
                << oldValue << " -> "
                << newValue << endl;
        }
    }

    void writeText(int step, const char kind[], int id, const std::string& text)
    {
        if (file.is_open())
        {
            file << step << " | " << kind << " | " << id << " | " << text << endl;
        }
    }

    void writeRaw(const std::string& text)
    {
        if (file.is_open())
        {
            file << text << endl;
        }
    }

    void flushLog()
    {
        if (file.is_open())
        {
            file.flush();
        }
    }

    void closeLog()
    {
        if (file.is_open())
        {
            file.close();
        }
    }
};
