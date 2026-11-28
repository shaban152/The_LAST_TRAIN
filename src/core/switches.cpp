#include "switches.h"
#include "physics.h"
#include "util.h"
#include <iostream>
using namespace std;

bool canUseLift1(int fromFloor, int toFloor){
    return (fromFloor == 1 && toFloor == 2) || (fromFloor == 2 && toFloor == 1);
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft)
{
    if(fromFloor == toFloor){
        return false;}
    bool fromOk = (fromFloor == 2 || fromFloor == 4 || fromFloor == 5);
    bool toOk = (toFloor == 2 || toFloor == 4 || toFloor == 5);
    if(!fromOk || !toOk){
        return false;} 
    return lift2Operational || emergencyTripsLeft > 0;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount)
{
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int &score)
{
    if(objectives[OBJ_FUSE_INSTALLED]){
        return false;} 
    if(!removeItem(inventory, inventoryCount, ENT_FUSE)){
        return false;} 
    objectives[OBJ_FUSE_INSTALLED] = true;
    applyScoreDelta(score, SCORE_INSTALL_FUSE);
    return true;
}

bool verifyCabinetCode(const char *enteredCode, const bool objectives[NUM_OBJECTIVES])
{
    bool allClues = objectives[OBJ_CLUE_4] && objectives[OBJ_CLUE_2] && objectives[OBJ_CLUE_7];
    if(!allClues){
        return false;}
    return stringEquals(enteredCode, "427");
}
