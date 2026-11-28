#include "logger.h"
#include "util.h"
#include <fstream>
#include <string>
#include <cctype>

using namespace std;

static void trimLine(string& s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '\r' || s.back() == '\t')) {
        s.pop_back();
    }
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) {
        s.erase(s.begin());
    }
}

bool saveGameStateToFile(
    const char* filename,
    int playerFloor,
    int playerRoom,
    int energy,
    int time,
    int score,
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    const bool objectives[NUM_OBJECTIVES],
    int emergencyTripsLeft,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]
) {
    ofstream out(filename);
    if (!out.is_open()) {
        return false;
    }

    int invCap = clampInt(inventoryCount, 0, MAX_INVENTORY_CAPACITY);

    out << "playerFloor=" << playerFloor << endl;
    out << "playerRoom=" << playerRoom << endl;
    out << "energy=" << clampInt(energy, 0, 100) << endl;
    out << "time=" << clampInt(time, 0, 100) << endl;
    out << "score=" << score << endl;
    out << "emergencyTripsLeft=" << emergencyTripsLeft << endl;

    out << "inventoryCount=" << invCap << endl;
    out << "inventory=";
    int i = 0;
    while (i < invCap) {
        if (i > 0) {
            out << ",";
        }
        out << inventory[i];
        i++;
    }
    out << endl;

    int objIdx = 0;
    while (objIdx < NUM_OBJECTIVES) {
        out << "objective" << objIdx << "=" << (objectives[objIdx] ? 1 : 0) << endl;
        objIdx++;
    }

    int f = 0;
    if (NUM_FLOORS > 0) {
        do {
            int r = 0;
            if (ROOMS_PER_FLOOR > 0) {
                do {
                    int cnt = clampInt(entityCounts[f][r], 0, MAX_ENTITIES_PER_ROOM);
                    out << "room_" << (f + 1) << "_" << (r + 1) << "_count=" << cnt << endl;
                    out << "room_" << (f + 1) << "_" << (r + 1) << "_entities=";

                    int e = 0;
                    while (e < cnt) {
                        if (e > 0) {
                            out << ",";
                        }
                        out << roomEntities[f][r][e];
                        e++;
                    }
                    out << endl;
                    r++;
                } while (r < ROOMS_PER_FLOOR);
            }
            f++;
        } while (f < NUM_FLOORS);
    }

    out.close();
    return true;
}

bool loadGameStateFromFile(
    const char* filename,
    int& playerFloor,
    int& playerRoom,
    int& energy,
    int& time,
    int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]
) {
    ifstream in(filename);
    if (!in.is_open()) {
        return false;
    }

    inventoryCount = 0;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
        inventory[i] = '\0';
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = false;
    }
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                roomEntities[f][r][e] = '\0';
            }
        }
    }

    string line;
    while (getline(in, line)) {
        trimLine(line);
        if (line.empty()) {
            continue;
        }

        int eq = -1;
        for (int i = 0; i < (int)line.size(); i++) {
            if (line[i] == '=') {
                eq = i;
                break;
            }
        }
        if (eq == -1) {
            continue;
        }

        string key = line.substr(0, eq);
        string val = line.substr(eq + 1);
        trimLine(key);
        trimLine(val);

        if (key == "playerFloor" || key == "floor") {
            playerFloor = stoi(val);
        } else if (key == "playerRoom" || key == "room") {
            playerRoom = stoi(val);
        } else if (key == "energy") {
            energy = clampInt(stoi(val), 0, 100);
        } else if (key == "time") {
            time = clampInt(stoi(val), 0, 100);
        } else if (key == "score") {
            score = stoi(val);
        } else if (key == "emergencyTripsLeft" || key == "emergency_trips") {
            emergencyTripsLeft = stoi(val);
        } else if (key == "inventoryCount") {
            inventoryCount = clampInt(stoi(val), 0, MAX_INVENTORY_CAPACITY);
        } else if (key == "inventory") {
            inventoryCount = 0;
            for (int i = 0; i < (int)val.size(); i++) {
                char ch = val[i];
                if (ch != ',' && ch != ' ' && ch != '-' && inventoryCount < MAX_INVENTORY_CAPACITY) {
                    inventory[inventoryCount] = ch;
                    inventoryCount++;
                }
            }
        } else if (key.size() >= 9 && key.substr(0, 9) == "objective") {
            int idx = -1;
            if ((int)key.size() > 9 && isdigit((unsigned char)key[9])) {
                idx = stoi(key.substr(9));
            }
            if (idx >= 0 && idx < NUM_OBJECTIVES) {
                objectives[idx] = (val == "1" || val == "true" || val == "TRUE");
            }
        } else if (key.size() >= 14 && key.substr(0, 5) == "room_") {
            int fnum = key[5] - '0';
            int rnum = key[7] - '0';
            int fidx = fnum - 1;
            int ridx = rnum - 1;

            if (fidx >= 0 && fidx < NUM_FLOORS && ridx >= 0 && ridx < ROOMS_PER_FLOOR) {
                string suf = key.substr(8);
                if (suf == "_count") {
                    entityCounts[fidx][ridx] = clampInt(stoi(val), 0, MAX_ENTITIES_PER_ROOM);
                } else if (suf == "_entities") {
                    int ecnt = 0;
                    for (int i = 0; i < (int)val.size(); i++) {
                        char ch = val[i];
                        if (ch != ',' && ch != ' ' && ecnt < MAX_ENTITIES_PER_ROOM) {
                            roomEntities[fidx][ridx][ecnt] = ch;
                            ecnt++;
                        }
                    }
                    entityCounts[fidx][ridx] = ecnt;
                }
            }
        }
    }

    in.close();
    return true;
}

void writeGameSummaryReport(
    const char* filename,
    int score,
    int remainingEnergy,
    int remainingTime,
    const bool objectives[NUM_OBJECTIVES],
    bool victory
) {
    ofstream out(filename);
    if (!out.is_open()) {
        return;
    }
    out << "      THE LAST TRAIN - GAME SUMMARY" << endl;
    out << "Outcome: " << (victory ? "VICTORY" : "DEFEAT") << endl;
    out << "Final Score: " << score << endl;
    out << "Remaining Energy: " << clampInt(remainingEnergy, 0, 100) << endl;
    out << "Remaining Time: " << clampInt(remainingTime, 0, 100) << endl;
    out << "Objectives Status:" << endl;

    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        out << "  Objective " << i << ": " << (objectives[i] ? "Completed" : "Incomplete") << endl;
    }
    out.close();
}