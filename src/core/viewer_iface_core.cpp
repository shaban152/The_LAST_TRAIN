#include "viewer_iface.h"
#include "util.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
using namespace std;
static const char *getRoomLabel(int flr, int rm)
{
    if(flr == 1){
        if(rm == 1){
            return "Entrance Lobby";}
        if(rm == 2){
            return "Reception";}
        if(rm == 3){
            return "Waiting Area";}
        if(rm == 4){
            return "Utility Room";}}
    else if(flr == 2){
        if(rm == 1){
            return "Lounge";}
        if(rm == 2){
            return "Archive";}
        if(rm == 3){
            return "Lab";}
        if(rm == 4){
            return "Meeting Room";}}
    else if(flr == 3){
        if(rm == 1){
            return "Stairwell Annex";}
        if(rm == 2){
            return "Security Vestibule";}
        if(rm == 3){
            return "Animal Room";}
        if(rm == 4){
            return "Control Room";}}
    else if(flr == 4){
        if(rm == 1){
            return "First Aid Station";}
        if(rm == 2){
            return "Medical Room";}
        if(rm == 3){
            return "Maintenance Corridor";}
        if(rm == 4){
            return "Office";}}
    else if(flr == 5){
        if(rm == 1){
            return "Security Room";}
        if(rm == 2){
            return "Train Boarding Platform";}
        if(rm == 3){
            return "Storage Room";}
        if(rm == 4){
            return "Observation Deck";}}
    return "Unknown Room";
}

static const char *getSymbolLabel(char sym)
{
    if(sym == '<'){
        return "Master Key";}
    if(sym == ')'){
        return "Energy Packs";}
    if(sym == '\\'){
        return "Emergency Toolkit";}
    if(sym == '4'){
        return "Clue Digit 4";}
    if(sym == '*'){
        return "Fuse";}
    if(sym == '~'){
        return "Cat";}
    if(sym == ';'){
        return "Control Panel";}
    if(sym == '('){
        return "Lift Pass";}
    if(sym == '!'){
        return "Injured Passenger";}
    if(sym == '%'){
        return "Medical Kit";}
    if(sym == '$'){
        return "Emergency Access Card";}
    if(sym == '2'){
        return "Clue Digit 2";}
    if(sym == '7'){
        return "Clue Digit 7";}
    if(sym == '^'){
        return "Cabinet / Train Key";}
    if(sym == '@'){
        return "Cat Carrier";}
    if(sym == '&'){
        return "Observation Token";}
    return "Unknown Item";
}

void renderDashboard(
    int playerfloor,
    int playerroom,
    int energy,
    int time,
    int score,
    const char inventory[MAX_INVENTORY_CAPACITY],
    int invcount,
    int emertrips
) {
    cout << "           PLAYER DASHBOARD" << endl;
    cout << "Location: F" << playerfloor << "-R" << playerroom
         << " (" << getRoomLabel(playerfloor, playerroom) << ")" << endl;
    cout << "Energy: " << energy << " | Time: " << time << " | Score: " << score << endl;
    cout << "Emergency Lift 2 Trips Left: " << emertrips << endl;

    cout << "Inventory (" << invcount << "): ";
    if (invcount <= 0) {
        cout << "Empty" << endl;
    } else {
        int cap = invcount;
        if (cap > MAX_INVENTORY_CAPACITY) {
            cap = MAX_INVENTORY_CAPACITY;
        }
        int i = 0;
        while (i < cap) {
            if (i > 0) {
                cout << ", ";
            }
            cout << inventory[i] << " (" << getSymbolLabel(inventory[i]) << ")";
            i++;
        }
        cout << endl;
    }
}

void renderRoomDetails(
    int floor,
    int room,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entitycnt
) {
    cout << " Room Details: F" << floor << "-R" << room
         << " (" << getRoomLabel(floor, room) << ")" << endl;

    if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR) {
        cout << "Invalid room coordinates." << endl;
        return;
    }

    int cnt = entitycnt;
    if (cnt < 0) {
        cnt = 0;
    }
    if (cnt > MAX_ENTITIES_PER_ROOM) {
        cnt = MAX_ENTITIES_PER_ROOM;
    }

    if (cnt == 0) {
        cout << "Entities/Items here: None" << endl;
    } else {
        cout << "Entities/Items here:" << endl;
        int i = 0;
        while (i < cnt) {
            char sym = roomEntities[floor - 1][room - 1][i];
            cout << "  [" << sym << "] " << getSymbolLabel(sym) << endl;
            i++;
        }
    }
}

void renderAsciiBuilding(int playerfloor, int playerroom) {
    cout << endl << "BUILDING MAP (P = Player)" << endl;
    int f = NUM_FLOORS;
    while (f >= 1) {
        cout << "Floor " << f << ": ";
        int r = 1;
        while (r <= ROOMS_PER_FLOOR) {
            cout << "[F" << f << "-R" << r;
            if (f == playerfloor && r == playerroom) {
                cout << " *P*";
            }
            cout << "]";
            if (r < ROOMS_PER_FLOOR) {
                cout << " - ";
            }
            r++;
        }
        cout << endl;
        f--;
    }
}

void renderObjectivesChecklist(const bool objs[NUM_OBJECTIVES]) {
    cout << "Objectives Checklist" << endl;
    int i = 0;
    while (i < NUM_OBJECTIVES) {
        cout << "  [" << (objs[i] ? "X" : " ") << "] Objective " << i << endl;
        i++;
    }
}