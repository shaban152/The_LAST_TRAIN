#include "physics.h"
#include "util.h"
#include <iostream>

using namespace std;

// Movement validation and resource adjustments without structures

bool isDirectlyConnected(
    int fromf,
    int fromr,
    int tof,
    int tor,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char& outconntype
) {
    outconntype = ' ';

    if (fromf < 1 || fromf > NUM_FLOORS || fromr < 1 || fromr > ROOMS_PER_FLOOR ||
        tof < 1 || tof > NUM_FLOORS || tor < 1 || tor > ROOMS_PER_FLOOR) {
        return false;
    }

    if (fromf == tof && fromr == tor) {
        return false;
    }

    // Horizontal movement between adjacent rooms on the same floor
    if (fromf == tof && (tor == fromr + 1 || tor == fromr - 1)) {
        int fidx = fromf - 1;
        int cidx = (fromr < tor) ? (fromr - 1) : (tor - 1);
        char conn = horizontalConn[fidx][cidx];

        if (conn == 'D' || conn == 'W' || conn == 'L' || conn == '#') {
            outconntype = conn;
            return true;
        }
    }

    // Staircase 1: F1-R1 <-> F2-R1
    if ((fromf == 1 && fromr == 1 && tof == 2 && tor == 1) ||
        (fromf == 2 && fromr == 1 && tof == 1 && tor == 1)) {
        outconntype = 'S';
        return true;
    }

    // Staircase 2: F2-R1 <-> F3-R1
    if ((fromf == 2 && fromr == 1 && tof == 3 && tor == 1) ||
        (fromf == 3 && fromr == 1 && tof == 2 && tor == 1)) {
        outconntype = 'S';
        return true;
    }

    // Staircase 3: F4-R1 <-> F5-R1
    if ((fromf == 4 && fromr == 1 && tof == 5 && tor == 1) ||
        (fromf == 5 && fromr == 1 && tof == 4 && tor == 1)) {
        outconntype = 'S';
        return true;
    }

    // Lift 1: connects F1 (R2/R3) and F2 (R2/R3)
    bool fl1 = (fromf == 1 || fromf == 2) && (fromr == 2 || fromr == 3);
    bool tl1 = (tof == 1 || tof == 2) && (tor == 2 || tor == 3);
    if (fl1 && tl1 && (fromf != tof || fromr != tor)) {
        outconntype = '1';
        return true;
    }

    // Lift 2: connects F2-R4, F4-R4, and F5-R4 (bypasses Floor 3)
    bool fl2 = (fromf == 2 || fromf == 4 || fromf == 5) && fromr == 4;
    bool tl2 = (tof == 2 || tof == 4 || tof == 5) && tor == 4;
    if (fl2 && tl2 && (fromf != tof || fromr != tor)) {
        outconntype = '2';
        return true;
    }

    return false;
}

bool canTraverse(
    int tfloor,
    int troom,
    char conntype,
    const char inventory[MAX_INVENTORY_CAPACITY],
    int invcount,
    int emertrips,
    bool lift2ok
) {
    if (tfloor < 1 || tfloor > NUM_FLOORS ||
        troom < 1 || troom > ROOMS_PER_FLOOR) {
        return false;
    }

    // Solid wall blocks movement completely
    if (conntype == '#') {
        return false;
    }

    // Ordinary door, window, staircase, and Lift 1 can be traversed directly
    if (conntype == 'D' || conntype == 'W' || conntype == 'S' || conntype == '1') {
        return true;
    }

    // Locked door requires Master Key ('<') in inventory
    if (conntype == 'L') {
        return hasItem(inventory, invcount, '<');
    }

    // Lift 2 requires operational lift (fuse installed + Lift Pass '(') OR emergency trips (> 0)
    if (conntype == '2') {
        if (lift2ok && hasItem(inventory, invcount, '(')) {
            return true;
        }
        if (emertrips > 0) {
            return true;
        }
        return false;
    }

    return false;
}

void applyResourceDelta(int& energy, int& time, int denergy, int dtime) {
    energy = clampInt(energy + denergy, 0, 100);
    time = clampInt(time + dtime, 0, 100);
}

void applyScoreDelta(int& score, int dscore) {
    score = score + dscore;
}

bool hasItem(
    const char inventory[MAX_INVENTORY_CAPACITY],
    int invcount,
    char sym
) {
    int cap = clampInt(invcount, 0, MAX_INVENTORY_CAPACITY);
    for (int i = 0; i < cap; i++) {
        if (inventory[i] == sym) {
            return true;
        }
    }
    return false;
}

bool addItem(
    char inventory[MAX_INVENTORY_CAPACITY],
    int& invcount,
    char sym
) {
    if (invcount < 0) {
        invcount = 0;
    }
    if (invcount >= MAX_INVENTORY_CAPACITY) {
        return false;
    }
    inventory[invcount] = sym;
    invcount++;
    return true;
}

bool removeItem(
    char inventory[MAX_INVENTORY_CAPACITY],
    int& invcount,
    char sym
) {
    int cap = clampInt(invcount, 0, MAX_INVENTORY_CAPACITY);
    int pos = -1;

    for (int i = 0; i < cap; i++) {
        if (inventory[i] == sym) {
            pos = i;
            break;
        }
    }

    if (pos == -1) {
        return false;
    }

    for (int i = pos; i < cap - 1; i++) {
        inventory[i] = inventory[i + 1];
    }
    inventory[cap - 1] = '\0';
    invcount = cap - 1;
    return true;
}