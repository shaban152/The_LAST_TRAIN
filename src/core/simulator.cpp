#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "level.h"
#include "viewer_iface.h"
#include "util.h"
#include <fstream>
#include <iostream>
using namespace std;

const char CONN_STAIRS = 'S';
const char CONN_LIFT1  = '1';
const char CONN_LIFT2  = '2';
const int MAX_EMERGENCY_TRIPS = 3;
static const char* SAVE_FILE = "out/savegame.txt";
static const char* SUMMARY_FILE = "out/game_summary.txt";

static bool isValidRoom(int floor, int room) {
    return floor >= 1 && floor <= NUM_FLOORS && room >= 1 && room <= ROOMS_PER_FLOOR;
}

static int textLength(const char* s) {
    int n = 0;
    while (s[n] != '\0') n++;
    return n;
}

static void copyText(char* dest, const char* src, int destSize) {
    int i = 0;
    while (src[i] != '\0' && i < destSize - 1){
        dest[i] = src[i]; i++; }
    dest[i] = '\0';
}

static void toUpperCase(char s[]) {
    for (int i = 0; s[i] != '\0'; i++) {
        if(s[i] >= 'a' && s[i] <= 'z'){
            s[i] = s[i] - 'a' + 'A';}
    }
}

static int readInputLine(char buffer[], int bufferSize) {
    buffer[0] = '\0';
    cin.getline(buffer, bufferSize);
    if(cin.eof() && buffer[0] == '\0'){
        return 0;}
    if(cin.fail() && !cin.eof()){
        cin.clear();
        cin.ignore(1000, '\n');
        buffer[0] = '\0';
        return -1;}
    trimWhitespace(buffer);
    return 1;
}


static bool parseRoomId(const char* text, int& outFloor, int& outRoom) {
    if(textLength(text) != 5){
        return false;}
    if(text[0] != 'F' && text[0] != 'f'){
        return false;}
    if(text[2] != '-'){
        return false;}
    if(text[3] != 'R' && text[3] != 'r'){
        return false;}
    if(text[1] < '0' || text[1] > '9' || text[4] < '0' || text[4] > '9'){
        return false;}
    outFloor = text[1] - '0';
    outRoom = text[4] - '0';//this converts back into ascii like 54-48 will be 6.
    return true;
}

static const char* connTypeName(char type) {
    switch (type) {
        case CONN_DOOR:        return "door";
        case CONN_WINDOW:      return "window";
        case CONN_LOCKED_DOOR: return "locked door";
        case CONN_STAIRS:      return "stairs";
        case CONN_LIFT1:       return "Lift 1";
        case CONN_LIFT2:       return "Lift 2";
        default:               return "passage";
    }
}

static char symbolFromArgument(const char* arg) {
    if(arg == nullptr || arg[0] == '\0'){
        return ENT_NONE;}
    if(arg[1] == '\0'){
        return arg[0];}                      
    if(stringEquals(arg, "KEY") || stringEquals(arg, "MASTERKEY")){
        return ENT_MASTER_KEY;}
    if(stringEquals(arg, "PACK") || stringEquals(arg, "ENERGYPACK")){
        return ENT_ENERGY_PACK;}
    if(stringEquals(arg, "TOOLKIT")){
        return ENT_EMERGENCY_TOOLKIT;}
    if(stringEquals(arg, "FUSE")){
        return ENT_FUSE;}
    if(stringEquals(arg, "PASS") || stringEquals(arg, "LIFTPASS")){
        return ENT_LIFT_PASS;}
    if(stringEquals(arg, "MEDKIT") || stringEquals(arg, "KIT")){
        return ENT_MEDICAL_KIT;}
    if(stringEquals(arg, "CARD")){
        return ENT_EMERGENCY_CARD;}
    if(stringEquals(arg, "CARRIER")){
        return ENT_CAT_CARRIER;}
    if(stringEquals(arg, "TOKEN")){
        return ENT_OBSERVATION_TOKEN;}
    if(stringEquals(arg, "TRAINKEY")){
        return ENT_CABINET_TRAIN_KEY;}
    if(stringEquals(arg, "CAT")){
        return ENT_CAT;}
    if(stringEquals(arg, "PASSENGER")){
        return ENT_PASSENGER;}
    if(stringEquals(arg, "PANEL")){
        return ENT_CONTROL_PANEL;}
    return ENT_NONE;
}

static bool roomHasEntity(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount, int floor, int room, char symbol){
    if(!isValidRoom(floor, room)){
        return false;}
    for (int k = 0; k < entityCount && k < MAX_ENTITIES_PER_ROOM; k++) {
        if(roomEntities[floor - 1][room - 1][k] == symbol){
            return true;}
    }
    return false;
}

static bool removeEntityFromRoom(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                 int& entityCount, int floor, int room, char symbol){
    if(!isValidRoom(floor, room)){
        return false;}
    if(entityCount <= 0 || entityCount > MAX_ENTITIES_PER_ROOM){
        return false;}
    char* slots = roomEntities[floor - 1][room - 1];     
    int found = -1;
    for (int k = 0; k < entityCount; k++) {
        if(slots[k] == symbol){
            found = k;
            break;}
    }
    if(found < 0){
        return false;}
    for (int j = found; j < entityCount - 1; j++) slots[j] = slots[j + 1];
    entityCount--;
    slots[entityCount] = ENT_NONE;
    return true;
}

static bool isLift2Operational(const bool objectives[NUM_OBJECTIVES],
                               const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    return objectives[OBJ_FUSE_INSTALLED] && hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
}

static void printExits(int curF, int curR,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    cout << "Exits from F" << curF << "-R" << curR << ": ";
    bool any = false;
    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            char type = CONN_NONE;
            if(!isDirectlyConnected(curF, curR, f, r, horizontalConn, type)){
                continue;}
            if(type == CONN_SOLID_WALL){
                continue;}
            if(any){
                cout << ", ";}
            cout << "F" << f << "-R" << r << " (" << connTypeName(type) << ")";
            any = true;
        }
    }
    if(!any){
        cout << "none";}
    cout << "\n";
}

static void printHelp() {
    printHeader("COMMANDS");
    cout << " MOVE F<f>-R<r>   move to a connected room       e.g. MOVE F1-R2\n";
    cout << " INSPECT          search this room (finds clues)\n";
    cout << " TAKE <item>      pick up an item                e.g. TAKE <   or TAKE KEY\n";
    cout << " USE <item>       use an item here               e.g. USE %    or USE MEDKIT\n";
    cout << " UNLOCK <code>    open the cabinet in F5-R1      e.g. UNLOCK 427\n";
    cout << " PREPARE          prepare the train in F5-R2 (same as USE ^)\n";
    cout << " LOOK  MAP  INV  OBJ  STATUS  HELP   (free, no cost)\n";
    cout << " SAVE  LOAD       save to / load from out/savegame.txt (free)\n";
    cout << " QUIT             end the session\n";
    cout << " Item names: KEY PACK TOOLKIT FUSE PASS MEDKIT CARD CARRIER TOKEN TRAINKEY\n";
}

static const char* resultName(int code) {
    if(code == 1){
        return "OK";}
    if(code == 2){
        return "INFO";}
    return "REJECTED";
}

static bool appendAuditToSummary(const char* filename,
        const char* auditCmd, const int auditRes[],
        const int auditEnergy[], const int auditTime[], const int auditScore[],
        int commandCount) {
    ofstream file(filename, ios::app);
    if(!file){
        return false;}
    file << "\n----- SESSION AUDIT (" << commandCount << " commands) -----\n";
    for (int i = 0; i < commandCount; i++) {
        file << (i + 1) << ". " << (auditCmd + i * 32)
             << " | " << resultName(auditRes[i])
             << " | Energy: " << auditEnergy[i]
             << " | Time: " << auditTime[i]
             << " | Score: " << auditScore[i] << "\n";
    }
    file << "===== END OF REPORT =====\n";
    file.close();
    return true;
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {
    if(!isValidRoom(targetFloor, targetRoom)){
        cout << "There is no room F" << targetFloor << "-R" << targetRoom
             << ". Floors are 1-5, rooms are 1-4.\n";
        return false;}
    if(targetFloor == currentFloor && targetRoom == currentRoom){
        cout << "You are already in that room.\n";
        return false;}
    char type = CONN_NONE;
    if(!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, type)){
        cout << "No direct route from F" << currentFloor << "-R" << currentRoom
             << " to F" << targetFloor << "-R" << targetRoom << ". Type LOOK to see exits.\n";
        return false;}
    if(type == CONN_SOLID_WALL){
        cout << "A solid wall blocks the way.\n";
        return false;}
    if(!canTraverse(targetFloor, targetRoom, type, inventory, inventoryCount,
                     emergencyTripsLeft, lift2Operational)){
        if(type == CONN_LOCKED_DOOR){
            cout << "The door is locked. You need the Master Key.\n";}
        else if(type == CONN_LIFT2){
            cout << "Lift 2 is offline. Install the Fuse in F3-R4 and carry the Lift Pass,"
                    " or use an Emergency Access Card.\n";}
        else{
            cout << "You cannot get through.\n";}
        return false;}

    int dE = COST_MOVE_ORDINARY_ENERGY;
    int dT = COST_MOVE_ORDINARY_TIME;
    if(type == CONN_WINDOW){
        dE = COST_MOVE_WINDOW_ENERGY;
        dT = COST_MOVE_WINDOW_TIME;}
    else if(type == CONN_LIFT1 || type == CONN_LIFT2){
        dE = COST_MOVE_LIFT_ENERGY;
        dT = COST_MOVE_LIFT_TIME;}
    applyResourceDelta(energy, time, dE, dT);

    if(type == CONN_LIFT2 && !lift2Operational){
        emergencyTripsLeft--;
        cout << "Emergency Access Card used. Emergency trips left: " << emergencyTripsLeft << "\n";}

    currentFloor = targetFloor;
    currentRoom = targetRoom;

    const char* verb = "You walk through the door";
    if(type == CONN_WINDOW){
        verb = "You climb through the window";}
    else if(type == CONN_LOCKED_DOOR){
        verb = "You unlock the door with the Master Key and step";}
    else if(type == CONN_STAIRS){
        verb = "You take the stairs";}
    else if(type == CONN_LIFT1){
        verb = "You ride Lift 1";}
    else if(type == CONN_LIFT2){
        verb = "You ride Lift 2";}
    cout << verb << " into F" << currentFloor << "-R" << currentRoom
         << ".  [" << dE << " Energy, " << dT << " Time]\n";
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score) {
    if(!isValidRoom(currentFloor, currentRoom)){
        return false;}
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    cout << "You search the room.  [" << COST_INSPECT_ENERGY << " Energy, "
         << COST_INSPECT_TIME << " Time]\n";
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    for (int k = 0; k < entityCount && k < MAX_ENTITIES_PER_ROOM; k++) {
        char sym = roomEntities[currentFloor - 1][currentRoom - 1][k];
        int flag = -1;
        if(sym == ENT_CLUE_4){
            flag = OBJ_CLUE_4;}
        else if(sym == ENT_CLUE_2){
            flag = OBJ_CLUE_2;}
        else if(sym == ENT_CLUE_7){
            flag = OBJ_CLUE_7;}
        if(flag >= 0 && !objectives[flag]){
            objectives[flag] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You discovered a cabinet code digit: " << sym
                 << "  (+" << SCORE_CLUE_FOUND << " points)\n";}
    }
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]) {
    if(itemSymbol == ENT_NONE){
        cout << "Take what? Example: TAKE <  or  TAKE KEY\n";
        return false;}
    if(!roomHasEntity(roomEntities, entityCount, currentFloor, currentRoom, itemSymbol)){
        cout << "There is no such item here. Type INSPECT to search the room.\n";
        return false;}
    if(itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7){
        cout << "Clue digits are written on the wall. INSPECT the room to record them.\n";
        return false;}
    if(itemSymbol == ENT_PASSENGER || itemSymbol == ENT_CAT ||
        itemSymbol == ENT_CONTROL_PANEL || itemSymbol == ENT_CABINET_TRAIN_KEY){
        cout << getEntityName(itemSymbol) << " cannot be picked up.";
        if(itemSymbol == ENT_PASSENGER){
            cout << " USE the Medical Kit here.";}
        if(itemSymbol == ENT_CAT){
            cout << " USE the Cat Carrier here.";}
        if(itemSymbol == ENT_CONTROL_PANEL){
            cout << " USE the Fuse here.";}
        if(itemSymbol == ENT_CABINET_TRAIN_KEY){
            cout << " UNLOCK it with the code.";}
        cout << "\n";
        return false;}
    bool instant = (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT ||
                    itemSymbol == ENT_OBSERVATION_TOKEN);
    if(!instant && inventoryCount >= MAX_INVENTORY_CAPACITY){
        cout << "Your inventory is full (" << MAX_INVENTORY_CAPACITY << " items).\n";
        return false;}

    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    removeEntityFromRoom(roomEntities, entityCount, currentFloor, currentRoom, itemSymbol);
    cout << "You picked up the " << getEntityName(itemSymbol) << ".  ["
         << COST_ITEM_PICKUP_ENERGY << " Energy, " << COST_ITEM_PICKUP_TIME << " Time]\n";

    switch (itemSymbol) {
        case ENT_ENERGY_PACK:
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
            cout << "Energy restored by " << BONUS_ENERGY_PACK << " (max 100).\n";
            break;
        case ENT_EMERGENCY_TOOLKIT:
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
            cout << "Energy restored by " << BONUS_EMERGENCY_TOOLKIT << " (max 100).\n";
            break;
        case ENT_OBSERVATION_TOKEN:
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
            cout << "Time extended by " << BONUS_OBSERVATION_TOKEN << " (max 100).\n";
            break;
        case ENT_MASTER_KEY:
            addItem(inventory, inventoryCount, itemSymbol);
            if(!objectives[OBJ_MASTER_KEY]){
                objectives[OBJ_MASTER_KEY] = true;
                applyScoreDelta(score, SCORE_KEY_COLLECT);
                cout << "(+" << SCORE_KEY_COLLECT << " points)\n";}
            break;
        case ENT_FUSE:
            addItem(inventory, inventoryCount, itemSymbol);
            objectives[OBJ_FUSE_COLLECTED] = true;
            break;
        case ENT_LIFT_PASS:
            addItem(inventory, inventoryCount, itemSymbol);
            if(!objectives[OBJ_LIFT_PASS]){
                objectives[OBJ_LIFT_PASS] = true;
                applyScoreDelta(score, SCORE_LIFT_PASS);
                cout << "(+" << SCORE_LIFT_PASS << " points)\n";}
            break;
        case ENT_CAT_CARRIER:
            addItem(inventory, inventoryCount, itemSymbol);
            objectives[OBJ_CAT_CARRIER] = true;
            break;
        default:
            addItem(inventory, inventoryCount, itemSymbol);
            break;
    }
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]) {
    if(itemSymbol == ENT_NONE){
        cout << "Use what? Example: USE %  or  USE MEDKIT\n";
        return false;}
    bool carried = hasItem(inventory, inventoryCount, itemSymbol);
    if(itemSymbol == ENT_CABINET_TRAIN_KEY && objectives[OBJ_TRAIN_KEY]){
        carried = true;}
    if(!carried){
        if(itemSymbol == ENT_CABINET_TRAIN_KEY){
            cout << "You need the Train Key from the cabinet in F5-R1 first.\n";}
        else{
            cout << "You are not carrying " << getEntityName(itemSymbol) << ".\n";}
        return false;}

    switch (itemSymbol) {
        case ENT_MEDICAL_KIT:
            if(currentFloor != 4 || currentRoom != 1){
                cout << "There is nobody here to treat. The passenger is in F4-R1.\n";
                return false;}
            if(objectives[OBJ_PASSENGER_RESCUED]){
                cout << "The passenger has already been rescued.\n";
                return false;}
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
            objectives[OBJ_PASSENGER_RESCUED] = true;
            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
            cout << "You treat the injured passenger. Passenger rescued! (+"
                 << SCORE_RESCUE_PASSENGER << " points)\n";
            return true;

        case ENT_CAT_CARRIER:
            if(currentFloor != 3 || currentRoom != 3){
                cout << "There is no cat here. The cat is in F3-R3.\n";
                return false;}
            if(objectives[OBJ_CAT_SECURED]){
                cout << "The cat is already secured.\n";
                return false;}
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            objectives[OBJ_CAT_SECURED] = true;
            applyScoreDelta(score, SCORE_SECURE_CAT);
            cout << "The cat steps into the carrier. Cat secured! (+" << SCORE_SECURE_CAT << " points)\n";
            return true;

        case ENT_FUSE:
            if(currentFloor != 3 || currentRoom != 4){
                cout << "The Control Panel is in F3-R4.\n";
                return false;}
            if(!installFuseControlPanel(inventory, inventoryCount, objectives, score)){
                cout << "The fuse could not be installed.\n";
                return false;}
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            cout << "Fuse installed in the Control Panel. (+" << SCORE_INSTALL_FUSE << " points)\n";
            if(hasItem(inventory, inventoryCount, ENT_LIFT_PASS)){
                cout << "With your Lift Pass, Lift 2 is now operational.\n";}
            else{
                cout << "Lift 2 has power. You still need the Lift Pass to ride it.\n";}
            return true;

        case ENT_CABINET_TRAIN_KEY:
            if(currentFloor != 5 || currentRoom != 2){
                cout << "The train is at the Train Boarding Platform, F5-R2.\n";
                return false;}
            if(objectives[OBJ_TRAIN_PREPARED]){
                cout << "The train is already prepared.\n";
                return false;}
            if(!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]){
                cout << "You cannot leave yet:";
                if(!objectives[OBJ_PASSENGER_RESCUED]){
                    cout << " the passenger still needs rescue (F4-R1).";}
                if(!objectives[OBJ_CAT_SECURED]){
                    cout << " the cat is still stranded (F3-R3).";}
                cout << "\n";
                return false;}
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            objectives[OBJ_TRAIN_PREPARED] = true;
            applyScoreDelta(score, SCORE_PREPARE_TRAIN);
            objectives[OBJ_MISSION_WON] = true;
            applyScoreDelta(score, SCORE_MISSION_VICTORY);
            cout << "You start the engine. The Last Train is prepared and everyone is aboard! (+"
                 << SCORE_PREPARE_TRAIN << " +" << SCORE_MISSION_VICTORY << " points)\n";
            return true;

        case ENT_MASTER_KEY:
            cout << "The Master Key is used automatically when you MOVE through the locked door.\n";
            return false;
        case ENT_LIFT_PASS:
        case ENT_EMERGENCY_CARD:
            cout << "This is used automatically when you ride Lift 2.\n";
            return false;
        default:
            cout << "Nothing happens.\n";
            return false;
    }
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {
    if(currentFloor != 5 || currentRoom != 1 ||
        !roomHasEntity(roomEntities, entityCount, currentFloor, currentRoom, ENT_CABINET_TRAIN_KEY)){
        if(objectives[OBJ_CABINET_UNLOCKED]){
            cout << "The cabinet is already open.\n";}
        else{
            cout << "There is no locked cabinet here. It is in F5-R1.\n";}
        return false;}
    if(code == nullptr || code[0] == '\0'){
        cout << "Enter a code. Example: UNLOCK 123\n";
        return false;}
    if(!(objectives[OBJ_CLUE_4] && objectives[OBJ_CLUE_2] && objectives[OBJ_CLUE_7])){
        cout << "The keypad stays dark. Find all three clue digits first.\n";
        return false;}
    if(!verifyCabinetCode(code, objectives)){
        cout << "Incorrect code. The cabinet stays locked.\n";
        return false;}
    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_TRAIN_KEY);
    removeEntityFromRoom(roomEntities, entityCount, currentFloor, currentRoom, ENT_CABINET_TRAIN_KEY);
    cout << "Click! The cabinet opens and you take the Train Key. (+" << SCORE_CABINET_UNLOCK
         << " +" << SCORE_TRAIN_KEY << " points)\n";
    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    return energy <= 0 || time <= 0 || objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED];
}

static bool startSession(int& playerFloor, int& playerRoom,
                         int& energy, int& time, int& score,
                         char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                         bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    char line[MAX_LINE_LEN];
    cout << "(N)ew game or (L)oad saved game? ";
    int status = readInputLine(line, MAX_LINE_LEN);
    if(status == 0){
        return false;}
    if(status > 0 && (line[0] == 'L' || line[0] == 'l')){
        if(loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                                  inventory, inventoryCount, objectives, emergencyTripsLeft,
                                  roomEntities, entityCounts)){
            cout << "Saved game loaded from " << SAVE_FILE << ".\n";
            return true;}
        cout << "No valid saved game found. Starting a new game.\n";}
    while (true) {
        cout << "Choose your starting room (e.g. F1-R1): ";
        status = readInputLine(line, MAX_LINE_LEN);
        if(status == 0){
            return false;}
        int f = 0, r = 0;
        if(status > 0 && parseRoomId(line, f, r) && validateStartingRoom(f, r, horizontalConn)){
            playerFloor = f;
            playerRoom = r;
            cout << "Starting in F" << f << "-R" << r << ".\n";
            return true;}
        cout << "Invalid start room. It must exist (F1-R1 .. F5-R4) and, with no items,\n"
                "you must be able to reach the Master Key in F1-R2 (floors 1-2 or F3-R1).\n";
    }
}



void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if(!startSession(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                      objectives, emergencyTripsLeft, horizontalConn, roomEntities, entityCounts)){
        cout << "\nNo input. Goodbye.\n";
        return;}

    const int MAX_AUDIT = 200;
    char* auditCmd = new char[MAX_AUDIT * 32];
    int* auditRes = new int[MAX_AUDIT];
    int* auditEnergy = new int[MAX_AUDIT];
    int* auditTime = new int[MAX_AUDIT];
    int* auditScore = new int[MAX_AUDIT];
    int commandNumber = 0;

    cout << "Rescue the passenger and the cat, unlock the cabinet, repair Lift 2\n"
            "and prepare the train before Energy or Time runs out. Type HELP for commands.\n";
    renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                    emergencyTripsLeft);
    printExits(playerFloor, playerRoom, horizontalConn);

    char line[MAX_LINE_LEN];
    bool quit = false;
    while (!quit) {
        cout << "\n> ";
        int status = readInputLine(line, MAX_LINE_LEN);
        if(status == 0){
            cout << "\n(end of input)\n";
            break;}
        char auditCommand[32];
        int resultCode = 0;
        if(status < 0){
            cout << "Input too long. Commands are short, e.g. MOVE F1-R2.\n";
            copyText(auditCommand, "(line too long)", 32);}
        else{
            if(line[0] == '\0'){
                continue;}
            toUpperCase(line);
            copyText(auditCommand, line, 32);

            char command[32];
            char argument[32];
            int i = 0;
            int cLen = 0;
            int aLen = 0;

            while (line[i] != '\0' && line[i] != ' ') {
                if(cLen < 31){
                    command[cLen] = line[i];
                    cLen++;}
                i++;
            }
            command[cLen] = '\0';

            while (line[i] == ' ') {
                i++;
            }

            while (line[i] != '\0') {
                if(aLen < 31){
                    argument[aLen] = line[i];
                    aLen++;}
                i++;
            }
            argument[aLen] = '\0';

            bool lift2Operational = isLift2Operational(objectives, inventory, inventoryCount);
            objectives[OBJ_LIFT2_ACTIVE] = lift2Operational;
            int& roomCount = entityCounts[playerFloor - 1][playerRoom - 1];
            bool ok = false;
            bool freeCommand = false;

            if(stringEquals(command, "MOVE") || stringEquals(command, "GO")){
                int tF = 0, tR = 0;
                if(parseRoomId(argument, tF, tR)){
                    ok = handleMoveCommand(tF, tR, playerFloor, playerRoom, energy, time,
                                           horizontalConn, inventory, inventoryCount,
                                           emergencyTripsLeft, lift2Operational);
                    if(ok){
                        printExits(playerFloor, playerRoom, horizontalConn);}}
                else{
                    cout << "Usage: MOVE F<1-5>-R<1-4>   e.g. MOVE F1-R2\n";}}
            else if(stringEquals(command, "INSPECT") || stringEquals(command, "SEARCH")){
                ok = handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
                                          roomCount, objectives, score);}
            else if(stringEquals(command, "TAKE") || stringEquals(command, "COLLECT")){
                char sym = symbolFromArgument(argument);
                ok = handleCollectCommand(sym, playerFloor, playerRoom, energy, time, score,
                                          roomEntities, roomCount, inventory, inventoryCount,
                                          objectives);
                if(ok && sym == ENT_EMERGENCY_CARD){
                    emergencyTripsLeft = MAX_EMERGENCY_TRIPS;
                    cout << "The card authorises " << MAX_EMERGENCY_TRIPS << " emergency trips on Lift 2.\n";}}
            else if(stringEquals(command, "USE") || stringEquals(command, "PREPARE") ||
                       stringEquals(command, "BOARD")){
                char sym = ENT_CABINET_TRAIN_KEY;
                    if(stringEquals(command, "USE")){
                        sym = symbolFromArgument(argument);}

                ok = handleUseCommand(sym, playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives);
                if(ok && sym == ENT_MEDICAL_KIT){
                    removeEntityFromRoom(roomEntities, roomCount, playerFloor, playerRoom, ENT_PASSENGER);}
                if(ok && sym == ENT_CAT_CARRIER){
                    removeEntityFromRoom(roomEntities, roomCount, playerFloor, playerRoom, ENT_CAT);}}
            else if(stringEquals(command, "UNLOCK")){
                ok = handleUnlockCabinetCommand(argument, playerFloor, playerRoom, objectives, score,
                                                roomEntities, roomCount);
                if(ok){
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                    if(!addItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY)){
                        cout << "Inventory full: the Train Key is tracked in your objectives.\n";}}}
            else if(stringEquals(command, "LOOK")){
                freeCommand = true;
                cout << "You are in F" << playerFloor << "-R" << playerRoom << ".\n";
                printExits(playerFloor, playerRoom, horizontalConn);}
            else if(stringEquals(command, "MAP")){
                freeCommand = true;
                renderAsciiBuilding(playerFloor, playerRoom);}
            else if(stringEquals(command, "INV") || stringEquals(command, "INVENTORY") ||
                       stringEquals(command, "STATUS")){
                freeCommand = true;
                renderDashboard(playerFloor, playerRoom, energy, time, score, inventory,
                                inventoryCount, emergencyTripsLeft);}
            else if(stringEquals(command, "OBJ") || stringEquals(command, "OBJECTIVES")){
                freeCommand = true;
                renderObjectivesChecklist(objectives);}
            else if(stringEquals(command, "HELP")){
                freeCommand = true;
                printHelp();}
            else if(stringEquals(command, "CLEAR")){
                freeCommand = true;
                clearScreen();}
            else if(stringEquals(command, "SAVE")){
                freeCommand = true;
                if(saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                                        inventory, inventoryCount, objectives, emergencyTripsLeft,
                                        roomEntities, entityCounts)){
                    cout << "Game saved to " << SAVE_FILE << ".\n";}
                else{
                    cout << "Could not save. Make sure the out/ folder exists.\n";}}
            else if(stringEquals(command, "LOAD")){
                if(loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                                          inventory, inventoryCount, objectives, emergencyTripsLeft,
                                          roomEntities, entityCounts)){
                    ok = true;
                    cout << "Saved game loaded.\n";}
                else{
                    cout << "No valid saved game found in " << SAVE_FILE << ". Current game unchanged.\n";}}
            else if(stringEquals(command, "QUIT") || stringEquals(command, "EXIT")){
                freeCommand = true;
                quit = true;
                cout << "Ending the session. (Use SAVE before QUIT to keep your progress.)\n";}
            else{
                cout << "Unknown command '" << command << "'. Type HELP.\n";}

            if(ok){
                resultCode = 1;}
            else if(freeCommand){
                resultCode = 2;}

            objectives[OBJ_LIFT2_ACTIVE] = isLift2Operational(objectives, inventory, inventoryCount);
            if(ok){
                renderDashboard(playerFloor, playerRoom, energy, time, score, inventory,
                                inventoryCount, emergencyTripsLeft);}}
        if(!objectives[OBJ_MISSION_WON] && (energy <= 0 || time <= 0)){
            objectives[OBJ_MISSION_FAILED] = true;}

        if(commandNumber < MAX_AUDIT){
            copyText(auditCmd + commandNumber * 32, auditCommand, 32);
            auditRes[commandNumber] = resultCode;
            auditEnergy[commandNumber] = energy;
            auditTime[commandNumber] = time;
            auditScore[commandNumber] = score;
            commandNumber++;}

        if(checkEndConditions(energy, time, objectives)){
            break;}
    }
    bool victory = objectives[OBJ_MISSION_WON];
    if(victory){
        printHeader("MISSION COMPLETE - THE LAST TRAIN DEPARTS");}
    else if(objectives[OBJ_MISSION_FAILED]){
        printHeader("MISSION FAILED");
        if(energy <= 0){
            cout << " You ran out of Energy.\n";}
        if(time <= 0){
            cout << " You ran out of Time.\n";}}
    else{
        printHeader("SESSION ENDED");}
    cout << " Final score: " << score << " / 520   Energy: " << energy << "   Time: " << time << "\n";
    renderObjectivesChecklist(objectives);

    writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, victory);
    if(appendAuditToSummary(SUMMARY_FILE, auditCmd, auditRes, auditEnergy, auditTime, auditScore, commandNumber)){
        cout << "\nSummary written to " << SUMMARY_FILE << "\n";}
    else{
        cout << "\nCould not write " << SUMMARY_FILE << " (does out/ exist?)\n";}

    delete[] auditCmd;
    delete[] auditRes;
    delete[] auditEnergy;
    delete[] auditTime;
    delete[] auditScore;
}
