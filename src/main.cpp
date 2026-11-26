#include <iostream>
#include <sstream>
#include <string>
#include "simulation.h"
static int readNumber(int fallback) {
    string line;
    if (!getline(cin, line)) return 0;
    istringstream in(line);
    int value;
    return (in >> value) ? value : fallback;
}
int main(int argc, char** argv) {
    static Simulation simulation;
    string logPath = "output/rescue_log.txt";
    if (argc >= 2) {
        if (argc >= 3) logPath = argv[2];
        if (!simulation.load(argv[1], logPath)) return 1;
        simulation.runAll();
        return 0;
    }
    while (true) {
        cout << "\n=== AI Rescue Robots ===\n 1  Load a scenario file\n 2  Run the whole simulation\n 3  Run some steps\n 4  Show environment\n 5  Show robots\n 6  Show requests\n 7  Show statistics\n 0  Exit\n> ";
        int choice = readNumber(-1);
        if (choice == 0) break;
        if (choice < 1 || choice > 7) {
            cout << "Please type a number from the menu." << endl;
        } else if (choice == 1) {
            cout << "File name (for example data/scenario_provided.txt): ";
            string path;
            getline(cin, path);
            if (!path.empty()) simulation.load(path, logPath);
        } else if (!simulation.isLoaded()) {
            cout << "Load a scenario first." << endl;
        } else if (choice == 2) {
            simulation.runAll();
        } else if (choice == 3) {
            cout << "How many steps? ";
            int count = readNumber(1);
            simulation.runSteps(count < 1 ? 1 : count, true);
            simulation.printRobots();
        } else if (choice == 4) {
            simulation.printEnvironment();
        } else if (choice == 5) {
            simulation.printRobots();
        } else if (choice == 6) {
            simulation.printRequests();
        } else {
            simulation.printStats();
        }
    }
    return 0;
}
