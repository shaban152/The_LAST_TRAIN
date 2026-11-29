#include "level.h"
#include "util.h"
#include "physics.h"
#include <iostream>
#include <fstream>
#include <string>
#include <cctype>

using namespace std;



static int findPos(const string& text, const string& sub, int start = 0) {
    if (sub.empty() || start < 0 || (int)text.size() < (int)sub.size()) {
        return -1;
    }
    int end = (int)text.size() - (int)sub.size();
    for (int i = start; i <= end; i++) {
        bool ok = true;
        for (int j = 0; j < (int)sub.size(); j++) {
            if (text[i + j] != sub[j]) {
                ok = false;
                break;
            }
        }
        if (ok) {
            return i;
        }
    }
    return -1;
}

static void resetMapArrays(
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]
) {
    int f = 0;
    while (f < NUM_FLOORS) {
        int c = 0;
        while (c < ROOMS_PER_FLOOR - 1) {
            horizontalConn[f][c] = ' ';
            c++;
        }

        int r = 0;
        do {
            entityCounts[f][r] = 0;
            int e = 0;
            while (e < MAX_ENTITIES_PER_ROOM) {
                roomEntities[f][r][e] = '\0';
                e++;
            }
            r++;
        } while (r < ROOMS_PER_FLOOR);

        f++;
    }
}

static void addEntityToRoom(
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],
    int floor,
    int room,
    char sym
) {
    if (floor < 0 || floor >= NUM_FLOORS || room < 0 || room >= ROOMS_PER_FLOOR) {
        return;
    }
    int n = entityCounts[floor][room];
    if (n < MAX_ENTITIES_PER_ROOM) {
        roomEntities[floor][room][n] = sym;
        entityCounts[floor][room] = n + 1;
    }
}

static bool isKnownEntitySymbol(char ch) {
    const char known[] = "<>)\\4*~;(!%$27@^&";
    for (int i = 0; known[i] != '\0'; i++) {
        if (known[i] == ch) {
            return true;
        }
    }
    return false;
}

static int getRoomIndexFromCol(int col, const int starts[4], const int ends[4]) {
    for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
        if (col >= starts[r] && col < ends[r]) {
            return r;
        }
    }
    return -1;
}

bool loadBuildingMap(
    const char* filename,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]
) {
    ifstream in(filename);
    if (!in.is_open()) {
        return false;
    }

    resetMapArrays(horizontalConn, roomEntities, entityCounts);

    string lines[256];
    int count = 0;
    string cur;
    while (getline(in, cur) && count < 256) {
        lines[count] = cur;
        count++;
    }
    in.close();

    if (count == 0) {
        return false;
    }

    for (int i = 0; i < count; i++) {
        string hdr = lines[i];
        int floor = -1;

        if (findPos(hdr, "F5-R1") != -1) floor = 4;
        else if (findPos(hdr, "F4-R1") != -1) floor = 3;
        else if (findPos(hdr, "F3-R1") != -1) floor = 2;
        else if (findPos(hdr, "F2-R1") != -1) floor = 1;
        else if (findPos(hdr, "F1-R1") != -1) floor = 0;

       if (floor != -1) {
            int p1 = findPos(hdr, "F");
            int p2 = findPos(hdr, "R2", p1 > 0 ? p1 : 0);
            int p3 = findPos(hdr, "R3", p2 > 0 ? p2 : 0);
            int p4 = findPos(hdr, "R4", p3 > 0 ? p3 : 0);

            int starts[4] = {0, 20, 36, 52};
            int ends[4] = {20, 36, 52, 70};
            int sep[3] = {18, 34, 50};

            // 1. Get exact vertical wall columns from the "+---" border above the header
            bool foundBorders = false;
            if (i > 0 && findPos(lines[i - 1], "+---") != -1) {
                int plusPos[6];
                int plusCount = 0;
                for (int idx = 0; idx < (int)lines[i - 1].size() && plusCount < 6; idx++) {
                    if (lines[i - 1][idx] == '+') {
                        plusPos[plusCount++] = idx;
                    }
                }
                if (plusCount == 5) {
                    sep[0] = plusPos[1];
                    sep[1] = plusPos[2];
                    sep[2] = plusPos[3];
                    starts[0] = plusPos[0];
                    starts[1] = plusPos[1];
                    starts[2] = plusPos[2];
                    starts[3] = plusPos[3];
                    ends[0] = plusPos[1];
                    ends[1] = plusPos[2];
                    ends[2] = plusPos[3];
                    ends[3] = plusPos[4] + 1;
                    foundBorders = true;
                }
            }

            // 2. Fallback: search just left of the 'F' in "F<f>-R2/R3/R4" (p2 - 3)
            if (!foundBorders && p2 != -1 && p3 != -1 && p4 != -1) {
                int fCols[3] = {p2 - 3, p3 - 3, p4 - 3};
                for (int c = 0; c < 3; c++) {
                    int s = fCols[c] - 2;
                    for (int k = fCols[c] - 1; k >= 0 && k >= fCols[c] - 4; k--) {
                        char ch = hdr[k];
                        if (ch == '|' || ch == 'D' || ch == 'W' || ch == 'L' || ch == '#') {
                            s = k;
                            break;
                        }
                    }
                    sep[c] = s;
                }
                starts[0] = 0;
                starts[1] = sep[0];
                starts[2] = sep[1];
                starts[3] = sep[2];
                ends[0] = starts[1];
                ends[1] = starts[2];
                ends[2] = starts[3];
                ends[3] = (int)hdr.size();
            }

            // 3. Scan header AND room rows below it for connectors and entities
            for (int rline = i; rline < count; rline++) {
                string row = lines[rline];
                if (rline > i && (findPos(row, "+---") != -1 || findPos(row, "-R1") != -1)) {
                    break;
                }

                // Read horizontal connectors on the 3 wall columns
                for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) {
                    if (horizontalConn[floor][c] != ' ') {
                        continue;
                    }
                    int col = sep[c];
                    if (col >= 0 && col < (int)row.size()) {
                        char ch = row[col];
                        bool isLiftLabel = (ch == 'L' && col + 1 < (int)row.size() &&
                                            (row[col + 1] == '1' || row[col + 1] == '2'));
                        if (!isLiftLabel && (ch == 'D' || ch == 'W' || ch == 'L' || ch == '#')) {
                            horizontalConn[floor][c] = ch;
                        }
                    }
                }

                if (rline > i) {
                    for (int idx = 0; idx < (int)row.size(); idx++) {
                        char ch = row[idx];
                        if (isKnownEntitySymbol(ch)) {
                            int room = getRoomIndexFromCol(idx, starts, ends);
                            if (room != -1) {
                                addEntityToRoom(roomEntities, entityCounts, floor, room, ch);
                            }
                        }
                    }
                }
            }
        }
    }

    return true;
}

bool loadInitialState(
    const char* filename,
    int& playerFloor,
    int& playerRoom,
    int& energy,
    int& time,
    int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft
) {
    ifstream in(filename);
    if (!in.is_open()) {
        return false;
    }

    playerFloor = 1;
    playerRoom = 1;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
        inventory[i] = '\0';
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = false;
    }

    string line;
    while (getline(in, line)) {
        if (line.empty()) {
            continue;
        }

        int eq = findPos(line, "=");
        if (eq == -1) {
            continue;
        }

        string key = line.substr(0, eq);
        string val = line.substr(eq + 1);

        while (!key.empty() && (key.back() == ' ' || key.back() == '\r' || key.back() == '\t')) {
            key.pop_back();
        }
        while (!val.empty() && (val.front() == ' ' || val.front() == '\t')) {
            val.erase(val.begin());
        }
        while (!val.empty() && (val.back() == ' ' || val.back() == '\r' || val.back() == '\t')) {
            val.pop_back();
        }

        if (key == "floor" || key == "playerFloor") {
            playerFloor = stoi(val);
        } else if (key == "room" || key == "playerRoom") {
            playerRoom = stoi(val);
        } else if (key == "energy") {
            energy = stoi(val);
        } else if (key == "time") {
            time = stoi(val);
        } else if (key == "score") {
            score = stoi(val);
        } else if (key == "emergencyTripsLeft" || key == "emergency_trips") {
            emergencyTripsLeft = stoi(val);
        } else if (key == "inventory") {
            for (int i = 0; i < (int)val.size(); i++) {
                char ch = val[i];
                if (ch != ',' && ch != ' ' && ch != '-' && inventoryCount < MAX_INVENTORY_CAPACITY) {
                    inventory[inventoryCount] = ch;
                    inventoryCount++;
                }
            }
        } else if (findPos(key, "objective") == 0) {
            int idx = -1;
            if ((int)key.size() > 9 && isdigit((unsigned char)key[9])) {
                idx = stoi(key.substr(9));
            }
            if (idx >= 0 && idx < NUM_OBJECTIVES) {
                objectives[idx] = (val == "1" || val == "true" || val == "TRUE");
            }
        }
    }

    in.close();
    return true;
}

bool validateStartingRoom(
    int startFloor,
    int startRoom,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]
) {
    if (startFloor < 1 || startFloor > NUM_FLOORS) {
        return false;
    }
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR) {
        return false;
    }

    char noItems[MAX_INVENTORY_CAPACITY] = {0};
    bool visited[TOTAL_ROOMS] = {false};
    int queue[TOTAL_ROOMS];
    int head = 0;
    int tail = 0;

    int startId = (startFloor - 1) * ROOMS_PER_FLOOR + (startRoom - 1);
    queue[tail] = startId;
    tail++;
    visited[startId] = true;

    while (head < tail) {
        int cur = queue[head];
        head++;
        int cf = cur / ROOMS_PER_FLOOR + 1;
        int cr = cur % ROOMS_PER_FLOOR + 1;

        for (int nb = 0; nb < TOTAL_ROOMS; nb++) {
            int nf = nb / ROOMS_PER_FLOOR + 1;
            int nr = nb % ROOMS_PER_FLOOR + 1;
            char type = ' ';
            if (!visited[nb] &&
                isDirectlyConnected(cf, cr, nf, nr, horizontalConn, type) &&
                canTraverse(nf, nr, type, noItems, 0, 0, false)) {
                visited[nb] = true;
                queue[tail] = nb;
                tail++;
            }
        }
    }

    return visited[1];
}

const char* getEntityName(char entitySymbol) {
    if (entitySymbol == '<') return "Master Key";
    if (entitySymbol == ')') return "Energy Packs";
    if (entitySymbol == '\\') return "Emergency Toolkit";
    if (entitySymbol == '4') return "Clue Digit 4";
    if (entitySymbol == '*') return "Fuse";
    if (entitySymbol == '~') return "Cat";
    if (entitySymbol == ';') return "Control Panel";
    if (entitySymbol == '(') return "Lift Pass";
    if (entitySymbol == '!') return "Injured Passenger";
    if (entitySymbol == '%') return "Medical Kit";
    if (entitySymbol == '$') return "Emergency Access Card";
    if (entitySymbol == '2') return "Clue Digit 2";
    if (entitySymbol == '7') return "Clue Digit 7";
    if (entitySymbol == '^') return "Cabinet / Train Key";
    if (entitySymbol == '@') return "Cat Carrier";
    if (entitySymbol == '&') return "Observation Token";
    return "Unknown Entity";
}