#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include<iostream>
#include "level.h"
#include<cstdio>
#include<cstring>
#include<cctype>
using namespace std;
// Modular simulation loop using primitive variables

// Following are constants
const char* const SAVE_PATH="./out/savegame.txt";//path of the file the game is saved to and loaded from, relative to the project folder
const char* const SUMMARY_PATH="./out/game_summary.txt";//path of the file where the game summary report is written when the game ends
const int MAX_WORDS=6;//maximum number of words a typed command is split into, any extra words are ignored

const int MAX_SCORE=520;//maximum score achievable in the game, used when printing the final score
const int INITIAL_EMERGENCY_TRIPS=3;//number of emergency trips on Lift 2 granted by the Emergency Access Card
const int TRAIN_FLOOR=5;//floor of the Train Boarding Platform (F5-R2)
const int TRAIN_ROOM=2;//room of the Train Boarding Platform on the train floor
const char CONN_STAIR='S';//connection symbol used for stairs between floors, it is not defined in state.h
const char CONN_LIFT1='1';//connection symbol used for Lift 1, it is not defined in state.h
const char CONN_LIFT2='2';//connection symbol used for Lift 2, it is not defined in state.h, it needs the Fuse installed and the Lift Pass (or an emergency trip)

const char* const ROOM_NAMES[NUM_FLOORS][ROOMS_PER_FLOOR]={{"Entrance Lobby","Reception","Waiting Area","Utility Room"},{"Lounge","Archive","Lab","Meeting Room"},{"Stairwell Annex","Security Vestibule","Animal Room","Control Room"},{"First Aid Station","Medical Room","Maintenance Corridor","Office"},{"Security Room","Train Boarding Platform","Storage Room","Observation Deck"}};//names of all the rooms, indexed by [floor - 1][room - 1] as arrays start from 0 while floors and rooms are numbered from 1

// Prints a room tag such as F1-R2(Reception), floor and room are numbered from 1
static void printRoomTag(int floor,int room)
{
    cout<<"F"<<floor<<"-R"<<room<<"("<<ROOM_NAMES[floor-1][room-1]<<")";}//prints the floor, the room and the name of the room, 1 is subtracted from both as ROOM_NAMES starts from 0

// Returns true if the given symbol is in the entity list of a room, false otherwise
// entities is the list of one room and entityCount is the number of items in it
static bool entityInRoom(const char* entities,int entityCount,char symbol)
{
    for(int i=0;i<entityCount;i++)//checks each item stored in the room
        if(entities[i]==symbol)//if the item is the symbol that is being searched for
            return true;//the symbol is in the room, so true is returned
    return false;}//all the items were checked and the symbol was not found


// Removes one copy of the given symbol from the entity list of a room
// Returns true if it was removed, false if the symbol is not in the list
// entityCount is passed by reference so the number of items in the room is updated as well
static bool takeEntityFromRoom(char* entities,int& entityCount,char symbol)
{
    for(int i=0;i<entityCount;i++)//checks each item stored in the room
        if(entities[i]==symbol)//if this item is the symbol that has to be removed
        {
            for(int j=i;j<entityCount-1;j++)//shifts all the items after it one place to the left to fill the gap
                entities[j] = entities[j + 1];//overwrites item j with the item after it
            entityCount--;//the room now has one item less
            entities[entityCount] = ENT_NONE;//empties the last slot as it is no longer used, ENT_NONE is defined in state.h as ' '
            return true;}//returns true as the item was removed
    return false;}//the symbol was not found, so nothing was removed


// Returns the name of the given connection type, used when printing exits and moves
static const char* connectionName(char conn)
{
    if(conn==CONN_DOOR)//ordinary door, CONN_DOOR is defined in state.h
        return"door";
    else if(conn==CONN_WINDOW)//window, CONN_WINDOW is defined in state.h
        return"window";
    else if(conn==CONN_LOCKED_DOOR)//locked door, CONN_LOCKED_DOOR is defined in state.h, it needs the Master Key
        return"locked door";
    else if(conn==CONN_STAIR)//stairs between floors, CONN_STAIR is defined in this file
        return "stairs";
    else if(conn==CONN_LIFT1)//Lift 1
        return"Lift 1";
    else if(conn==CONN_LIFT2)//Lift 2
        return"Lift 2";
    else//any other symbol means there is no passage
        return "no passage";}//CONN_NONE and CONN_SOLID_WALL (defined in state.h) both end up here



// Sets the energy and time cost of moving through the given connection type
// The costs are negative numbers defined in config.h, deltaEnergy and deltaTime are passed by reference
static void connectionCost(char conn,int& deltaEnergy,int& deltaTime)
{
    if(conn==CONN_WINDOW)//windows cost more than ordinary passages
    {
        deltaEnergy=COST_MOVE_WINDOW_ENERGY;//COST_MOVE_WINDOW_ENERGY is defined in config.h as -3
        deltaTime=COST_MOVE_WINDOW_TIME;}//COST_MOVE_WINDOW_TIME is defined in config.h as -2
    else if(conn==CONN_LIFT1||conn==CONN_LIFT2)//both lifts have the same cost
    {
        deltaEnergy=COST_MOVE_LIFT_ENERGY;//COST_MOVE_LIFT_ENERGY is defined in config.h as -4
        deltaTime=COST_MOVE_LIFT_TIME;}//COST_MOVE_LIFT_TIME is defined in config.h as -3
    else//doors, stairs and every other connection use the ordinary cost
    {
        deltaEnergy=COST_MOVE_ORDINARY_ENERGY;//COST_MOVE_ORDINARY_ENERGY is defined in config.h as -2
        deltaTime=COST_MOVE_ORDINARY_TIME;}}//COST_MOVE_ORDINARY_TIME is defined in config.h as -1



// Converts what the player typed into an entity symbol, it accepts a symbol (eg. "<") or a word (eg. "key")
// Returns ENT_NONE if the word is not recognised
static char itemFromWord(char* word)
{
    if(word[0]!='\0' && word[1]=='\0')//if the word is a single character, it is already a symbol and is returned as it is
        return word[0];
    for(int i=0;word[i]!='\0';i++)//converts the word to lowercase so that the comparison is not case-sensitive
        word[i] = (char)(tolower(word[i]));//tolower is defined in cctype, the result is converted back to char
    if(stringEquals(word,"key") || stringEquals(word, "masterkey"))//key or masterkey is the Master Key, stringEquals is declared in util.h
        return ENT_MASTER_KEY;
    if(stringEquals(word,"pack") || stringEquals(word, "energy"))//pack or energy is the Energy Pack
        return ENT_ENERGY_PACK;
    if(stringEquals(word,"toolkit"))//toolkit is the Emergency Toolkit
        return ENT_EMERGENCY_TOOLKIT;
    if(stringEquals(word,"fuse"))//fuse is the Fuse
        return ENT_FUSE;
    if(stringEquals(word,"pass") || stringEquals(word, "liftpass"))//pass or liftpass is the Lift Pass
        return ENT_LIFT_PASS;
    if(stringEquals(word,"kit") || stringEquals(word, "medkit"))//kit or medkit is the Medical Kit
        return ENT_MEDICAL_KIT;
    if(stringEquals(word,"card"))//card is the Emergency Access Card
        return ENT_EMERGENCY_CARD;
    if(stringEquals(word,"carrier"))//carrier is the Cat Carrier
        return ENT_CAT_CARRIER;
    if(stringEquals(word,"token"))//token is the Observation Token
        return ENT_OBSERVATION_TOKEN;
    if(stringEquals(word,"trainkey") || stringEquals(word, "cabinet"))//trainkey or cabinet is the Cabinet / Train Key
        return ENT_CABINET_TRAIN_KEY;
    return ENT_NONE;}//the word did not match any item, so ENT_NONE is returned



// Reads one line typed by the player into buffer and removes the extra spaces around it
// Returns false if the input has ended and nothing was read, true otherwise
static bool readLine(char* buffer, int size)
{
    cin.getline(buffer, size);//reads a whole line of at most size - 1 characters from the keyboard
    if (cin.eof() && buffer[0] == '\0')//if the end of the input is reached and nothing was read, there is no more input
        return false;//so false is returned
    if (cin.fail() && !cin.eof())//if the line was longer than the buffer, the fail flag is set
    {
        cin.clear();//clears the error flag so that reading can continue
        cin.ignore(10000, '\n');//throws away the rest of the long line, up to 10000 characters or until the newline
        buffer[0] = '\0';}//makes the buffer an empty string so that the line is treated as an empty command
    trimWhitespace(buffer);//removes the leading and trailing whitespace, trimWhitespace is declared in util.h
    return true;}//returns true as a line was read

// Prints the list of commands that the player can type
static void printHelp()
{
    cout<< "\nCommands (a failed command costs nothing):\n"//prints the heading, \n moves to a new line
        << "  move <floor> <room>   e.g. move 2 1  or  move F2-R1\n"
        << "  inspect               search the room (reveals items and clue digits)\n"
        << "  collect <item>        symbol or word: collect <   collect key\n"
        << "  use <item>            use an item you carry: use %   use fuse\n"
        << "  unlock <code>         try a cabinet code, e.g. unlock 123\n"
        << "  board                 board the prepared train (F5-R2)\n"
        << "  exits                 list passages from this room\n"
        << "  map | status | objectives | help | clear\n"
        << "  save                  write ./out/savegame.txt\n"
        << "  quit                  leave without a result\n";}//prints each command with a short description, a failed command costs nothing

// Prints every room that can be reached directly from the given room and marks the passages that are blocked
// Used by the exits command, trips is the number of emergency trips left
static void printExits(int floor, int room, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int trips, bool lift2Operational)
{
    cout << "Exits from ";//prints the heading
    printRoomTag(floor, room);//prints the tag of the current room
    cout << ":\n";//ends the heading line
    bool any = false;//any becomes true if at least one passage is found
    for (int f = 1; f <= NUM_FLOORS; f++)//goes through every floor
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++)//goes through every room on that floor, so every room in the building is checked as a possible destination
        {
            char conn = CONN_NONE;//conn will hold the type of connection between the two rooms, CONN_NONE is defined in state.h as ' '
            if (!isDirectlyConnected(floor, room, f, r, horizontalConn, conn))//checks if the two rooms are directly connected, isDirectlyConnected is declared in physics.h
                continue;//if they are not connected, the room is skipped
            any = true;//at least one passage exists
            bool open = canTraverse(f, r, conn, inventory, inventoryCount, trips, lift2Operational);//checks if the player can pass right now, canTraverse is declared in physics.h, it considers the Master Key, Lift 2 and the emergency trips
            cout << "  -> "; printRoomTag(f, r);//prints the destination room
            cout << " via " << connectionName(conn) << (open ? "" : "  [BLOCKED]") << "\n";}//prints the type of connection and marks the passage as blocked if it cannot be used right now
    if (!any)//if no passage was found
        cout << "  (none)\n";//prints that there are no exits
}

// Updates the values that depend on other objectives, it is called every turn before the dashboard is drawn
static void refreshDerivedState(bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft)
{
    objectives[OBJ_LIFT2_ACTIVE] = objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];//Lift 2 is operational only if the Fuse is installed and the Lift Pass is collected
    if (objectives[OBJ_FUSE_INSTALLED])//emergency trips only exist before the Fuse is installed
        emergencyTripsLeft = 0;}//the emergency trips are set to 0 once the Fuse is installed

// Moves the player to the target room if the passage exists and can be used
// Returns true if the player moved, false if the move was rejected (a rejected move costs nothing)
// Declared in include/simulator.h
bool handleMoveCommand(int targetFloor, int targetRoom, int& currentFloor, int& currentRoom, int& energy, int& time, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int& emergencyTripsLeft, bool lift2Operational)
{
    if (targetFloor < 1 || targetFloor > NUM_FLOORS || targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)//checks if the target floor and room exist, floors are 1 to 5 and rooms are 1 to 4
    {
        cout << "That room does not exist (floors 1-5, rooms 1-4).\n";//tells the player that the room does not exist
        return false;}//nothing is charged for a rejected move
    if (targetFloor == currentFloor && targetRoom == currentRoom)//checks if the player is already in the target room
    {
        cout << "You are already in that room.\n";//tells the player that nothing changed
        return false;}

    char conn = CONN_NONE;//conn will hold the type of connection between the current room and the target room
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, conn))//checks if the two rooms are directly connected, isDirectlyConnected is declared in physics.h, it also stores the connection type in conn
    {
        if (conn == CONN_SOLID_WALL)//a solid wall cannot be crossed
            cout << "A solid wall blocks the way. There is no passage.\n";
        else//there is no connection between the two rooms
            cout << "There is no direct passage to that room. Try 'exits'.\n";
        return false;}//returns false as the player cannot move

    if (!canTraverse(targetFloor, targetRoom, conn, inventory, inventoryCount, emergencyTripsLeft, lift2Operational))//checks if the player can pass through the connection right now, canTraverse is declared in physics.h
    {
        if (conn == CONN_LOCKED_DOOR)//a locked door needs the Master Key
            cout << "The door is locked. You need the Master Key.\n";
        else if (conn == CONN_LIFT2)//Lift 2 needs the Fuse installed and the Lift Pass in hand, or an emergency trip
            cout << "Lift 2 is offline: it needs the Fuse installed and the Lift Pass in hand (or an emergency trip).\n";
        else//any other reason
            cout << "You cannot pass that way right now.\n";
        return false;}

    int dEnergy = 0, dTime = 0;//dEnergy and dTime store the energy and time cost of this move
    connectionCost(conn, dEnergy, dTime);//finds the cost of the connection type, connectionCost is defined in this file
    if (conn == CONN_LIFT2 && !lift2Operational)//if Lift 2 is used while it is not operational, the player is using an emergency trip
    {
        emergencyTripsLeft--;//one emergency trip is used up
        cout << "Lift 2 runs on an emergency trip (" << emergencyTripsLeft << " left).\n";}//tells the player how many emergency trips are left
    applyResourceDelta(energy, time, dEnergy, dTime);//subtracts the cost of the move from energy and time, applyResourceDelta is declared in physics.h

    currentFloor = targetFloor;//moves the player to the target floor
    currentRoom = targetRoom;//moves the player to the target room
    cout << "You go via " << connectionName(conn) << " to ";//tells the player how the move was made
    printRoomTag(currentFloor, currentRoom);//prints the room the player is in now, printRoomTag is defined in this file
    cout << ".  (Energy " << dEnergy << ", Time " << dTime << ")\n";//prints how much the move cost
    return true;//returns true as the move was successful
}

// Searches the current room, shows what is in it and records the clue digits that are found
// Returns true, an inspection always succeeds but costs energy and time
// Declared in include/simulator.h
bool handleInspectCommand(int currentFloor, int currentRoom, int& energy, int& time, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount, bool objectives[NUM_OBJECTIVES], int& score)
{
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);//inspecting costs energy and time, COST_INSPECT_ENERGY and COST_INSPECT_TIME are defined in config.h as -1
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);//shows what is in the room, renderRoomDetails is declared in viewer_iface.h

    const char* here = roomEntities[currentFloor - 1][currentRoom - 1];//here is the list of items in the current room
    const char clueSymbols[3] = { ENT_CLUE_4, ENT_CLUE_2, ENT_CLUE_7 };//the symbols of the three clue digits
    const int clueObjectives[3] = { OBJ_CLUE_4, OBJ_CLUE_2, OBJ_CLUE_7 };//the objectives that are marked when each clue digit is found, in the same order as clueSymbols
    for (int i = 0; i < 3; i++)//checks each of the three clue digits
    {
        if (entityInRoom(here, entityCount, clueSymbols[i]) && !objectives[clueObjectives[i]])//if the clue digit is in the room and has not been found yet
        {
            objectives[clueObjectives[i]] = true;//marks the clue digit as found
            applyScoreDelta(score, SCORE_CLUE_FOUND);//awards score for finding it, SCORE_CLUE_FOUND is defined in config.h as 10, applyScoreDelta is declared in physics.h
            cout << "You memorise clue digit " << clueSymbols[i] << ".  (+" << SCORE_CLUE_FOUND << " score)\n";}}//tells the player that the clue digit was memorised
    cout << "(Inspection cost Energy " << COST_INSPECT_ENERGY << ", Time " << COST_INSPECT_TIME << ")\n";//prints the cost of the inspection
    return true;//returns true
}

// Returns true if the given symbol is an item that goes into the inventory when collected, false otherwise
// The other items are used immediately (consumables) or cannot be collected
static bool isCarriedItem(char sym)
{
    return sym == ENT_MASTER_KEY || sym == ENT_FUSE || sym == ENT_LIFT_PASS || sym == ENT_MEDICAL_KIT ||//checks the symbol against every item that is kept in the inventory
           sym == ENT_EMERGENCY_CARD || sym == ENT_CAT_CARRIER || sym == ENT_CABINET_TRAIN_KEY;}//the symbol is one of the carried items if any one of the comparisons is true

// Collects an item from the current room
// Returns true if the item was collected or used, false if the command was rejected
// Declared in include/simulator.h
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES])
{
    char* here = roomEntities[currentFloor - 1][currentRoom - 1];//here is the list of items in the current room
    if (!entityInRoom(here, entityCount, itemSymbol))//checks if the item is in the room, entityInRoom is defined in this file
    {
        cout << "There is no '" << itemSymbol << "' in this room.\n";//tells the player that the item is not in this room
        return false;}//nothing is charged for a rejected command

    if (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT || itemSymbol == ENT_OBSERVATION_TOKEN)//the Energy Pack, Emergency Toolkit and Observation Token are consumables, they take effect immediately and never enter the inventory
    {
        takeEntityFromRoom(here, entityCount, itemSymbol);//removes the item from the room, takeEntityFromRoom is defined in this file
        if (itemSymbol == ENT_ENERGY_PACK)//the Energy Pack adds energy
        {
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);//adds BONUS_ENERGY_PACK (defined in config.h as 25) to energy and 0 to time
            cout << "Energy Pack used: Energy +" << BONUS_ENERGY_PACK << " (capped at " << MAX_ENERGY << ").\n";}//MAX_ENERGY is defined in config.h as 100
        else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)//the Emergency Toolkit adds energy
        {
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);//adds BONUS_EMERGENCY_TOOLKIT (defined in config.h as 15) to energy and 0 to time
            cout << "Emergency Toolkit used: Energy +" << BONUS_EMERGENCY_TOOLKIT << ".\n";}//tells the player how much energy was added
        else//the Observation Token adds time
        {
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);//adds 0 to energy and BONUS_OBSERVATION_TOKEN (defined in config.h as 15) to time
            cout << "Observation Token used: Time +" << BONUS_OBSERVATION_TOKEN << " (capped at " << MAX_TIME << ").\n";}//MAX_TIME is defined in config.h as 50
        return true;}//the consumable was used, so the command succeeded

    if (!isCarriedItem(itemSymbol))//checks if the item can be collected at all, isCarriedItem is defined in this file
    {
        cout << getEntityName(itemSymbol) << " cannot be collected.\n";//getEntityName is declared in level.h, it returns the name of the item
        return false;}
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED])//the Train Key is inside the cabinet, it cannot be taken until the cabinet is unlocked
    {
        cout << "The cabinet is locked. Find the three clue digits and use 'unlock <code>'.\n";//tells the player how to open the cabinet
        return false;}
    if (!addItem(inventory, inventoryCount, itemSymbol))//adds the item to the inventory, addItem is declared in physics.h, it returns false if the inventory is full
    {
        cout << "Your inventory is full.\n";//tells the player that the inventory is full
        return false;}

    takeEntityFromRoom(here, entityCount, itemSymbol);//the item is now in the inventory, so it is removed from the room
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);//subtracts the cost of picking up an item, COST_ITEM_PICKUP_ENERGY and COST_ITEM_PICKUP_TIME are defined in config.h as -1
    cout << "Collected " << getEntityName(itemSymbol) << ".  (Energy " << COST_ITEM_PICKUP_ENERGY << ", Time " << COST_ITEM_PICKUP_TIME << ")\n";//tells the player what was collected and what it cost

    switch (itemSymbol)//some items also complete an objective or give score
    {
        case ENT_MASTER_KEY://Master Key
            objectives[OBJ_MASTER_KEY] = true;//marks the Master Key objective as done
            applyScoreDelta(score, SCORE_KEY_COLLECT);//SCORE_KEY_COLLECT is defined in config.h as 10
            cout << "+" << SCORE_KEY_COLLECT << " score.\n";//tells the player how much score was awarded
            break;
        case ENT_FUSE://Fuse, it is only marked as collected, the score is given when it is installed
            objectives[OBJ_FUSE_COLLECTED] = true;
            break;
        case ENT_LIFT_PASS://Lift Pass
            objectives[OBJ_LIFT_PASS] = true;//marks the Lift Pass objective as done
            applyScoreDelta(score, SCORE_LIFT_PASS);//SCORE_LIFT_PASS is defined in config.h as 20
            objectives[OBJ_LIFT2_ACTIVE] = objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];//Lift 2 becomes operational if the Fuse is already installed
            cout << "+" << SCORE_LIFT_PASS << " score.\n";
            break;
        case ENT_CAT_CARRIER://Cat Carrier, it is only marked as collected, the score is given when the cat is secured
            objectives[OBJ_CAT_CARRIER] = true;
            break;
        case ENT_CABINET_TRAIN_KEY://Cabinet / Train Key
            objectives[OBJ_TRAIN_KEY] = true;//marks the Train Key objective as done
            applyScoreDelta(score, SCORE_TRAIN_KEY);//SCORE_TRAIN_KEY is defined in config.h as 10
            cout << "+" << SCORE_TRAIN_KEY << " score.\n";
            break;
        default://the other items need no extra action
            break;}
    return true;//returns true as the item was collected
}

// Uses an item that the player is carrying
// Returns true if the item was used, false if the command was rejected
// Declared in include/simulator.h
bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES])
{
    if (!hasItem(inventory, inventoryCount, itemSymbol))//checks if the player is carrying the item, hasItem is declared in physics.h
    {
        cout << "You are not carrying '" << itemSymbol << "'.\n";//tells the player that the item is not in the inventory
        return false;}

    switch (itemSymbol)//what happens depends on which item is used
    {
        case ENT_FUSE://Fuse, it is installed at the Control Panel
            if (currentFloor != 3 || currentRoom != 4)//the Control Panel is only in F3-R4
            {
                cout << "There is no Control Panel here. It is in F3-R4.\n";
                return false;}
            if (!installFuseControlPanel(inventory, inventoryCount, objectives, score))//installs the Fuse, installFuseControlPanel is declared in switches.h, it updates the inventory, objectives and score
            {
                cout << "The Fuse cannot be installed.\n";
                return false;}
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);//subtracts the cost of using an item, COST_ITEM_USE_ENERGY and COST_ITEM_USE_TIME are defined in config.h as -1
            cout << "Fuse installed. +" << SCORE_INSTALL_FUSE << " score.";//SCORE_INSTALL_FUSE is defined in config.h as 20
            if (objectives[OBJ_LIFT2_ACTIVE])//tells the player if Lift 2 works now or if it still needs the Lift Pass
                cout << " Lift 2 hums to life.";
            else
                cout << " Lift 2 still needs the Lift Pass.";
            cout << "\n";
            return true;//returns true as the Fuse was installed

        case ENT_MEDICAL_KIT://Medical Kit, it treats the passenger
            if (currentFloor != 4 || currentRoom != 1 || objectives[OBJ_PASSENGER_RESCUED])//the passenger is in F4-R1 and must not be rescued yet
            {
                cout << "There is nobody to treat here. The passenger is in F4-R1.\n";
                return false;}
            removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);//the Medical Kit is used up, removeItem is declared in physics.h
            objectives[OBJ_PASSENGER_RESCUED] = true;//marks the passenger as rescued
            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);//SCORE_RESCUE_PASSENGER is defined in config.h as 100
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);//using an item costs energy and time
            cout << "You treat the injured passenger. Rescued! +" << SCORE_RESCUE_PASSENGER << " score.\n";//tells the player that the passenger was rescued
            return true;//returns true as the Medical Kit was used

        case ENT_CAT_CARRIER://Cat Carrier, it secures the cat
            if (currentFloor != 3 || currentRoom != 3 || objectives[OBJ_CAT_SECURED])//the cat is in F3-R3 and must not be secured yet
            {
                cout << "There is no cat here. The cat is in F3-R3.\n";
                return false;}
            removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);//the Cat Carrier is used up
            objectives[OBJ_CAT_SECURED] = true;//marks the cat as secured
            applyScoreDelta(score, SCORE_SECURE_CAT);//SCORE_SECURE_CAT is defined in config.h as 100
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);//using an item costs energy and time
            cout << "The cat is safely in its carrier. +" << SCORE_SECURE_CAT << " score.\n";//tells the player that the cat was secured
            return true;//returns true as the Cat Carrier was used

        case ENT_CABINET_TRAIN_KEY://Cabinet / Train Key, it prepares the train
            if (currentFloor != TRAIN_FLOOR || currentRoom != TRAIN_ROOM)//the train can only be prepared at the Train Boarding Platform (F5-R2)
            {
                cout << "The Train Key must be used at the Train Boarding Platform (F5-R2).\n";
                return false;}
            if (objectives[OBJ_TRAIN_PREPARED])//the train can be prepared only once
            {
                cout << "The train is already prepared. Type 'board'.\n";
                return false;}
            removeItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);//the Train Key is used up
            objectives[OBJ_TRAIN_PREPARED] = true;//marks the train as prepared
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);//using an item costs energy and time
            cout << "The train engine roars. It is ready - type 'board' to leave.\n";//tells the player that the train is ready
            return true;//returns true as the train was prepared

        case ENT_MASTER_KEY://the Master Key, Lift Pass and Emergency Card work automatically when carried, so using them only shows a message and the command is rejected
            cout << "The Master Key opens the F3-R1 <-> F3-R2 door automatically while you carry it.\n";
            return false;
        case ENT_LIFT_PASS:
            cout << "Lift 2 checks the Lift Pass automatically while you carry it.\n";
            return false;
        case ENT_EMERGENCY_CARD:
            cout << "The card works automatically when Lift 2 is offline.\n";
            return false;
        default://any other item has no use
            cout << "Nothing happens.\n";
            return false;}
}

// Tries a code on the cabinet in the current room
// Returns true if the cabinet was unlocked, false otherwise, the caller charges the energy and time cost
// Declared in include/simulator.h
bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom, bool objectives[NUM_OBJECTIVES], int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount)
{
    const char* here = roomEntities[currentFloor - 1][currentRoom - 1];//here is the list of items in the current room
    if (!entityInRoom(here, entityCount, ENT_CABINET_TRAIN_KEY) && !objectives[OBJ_CABINET_UNLOCKED])//if the Train Key is not in the room and the cabinet is not unlocked, there is no cabinet here
    {
        cout << "There is no cabinet in this room.\n";
        return false;}
    if (objectives[OBJ_CABINET_UNLOCKED])//the cabinet can only be opened once
    {
        cout << "The cabinet is already open.\n";
        return false;}
    if (!(objectives[OBJ_CLUE_4] && objectives[OBJ_CLUE_2] && objectives[OBJ_CLUE_7]))//all three clue digits must be found before a code can be tried
    {
        cout << "You have not found all three clue digits yet.\n";
        return false;}
    if (!verifyCabinetCode(code, objectives))//checks the code that was typed, verifyCabinetCode is declared in switches.h
    {
        cout << "Wrong code. The cabinet stays locked.\n";
        return false;}
    objectives[OBJ_CABINET_UNLOCKED] = true;//marks the cabinet as unlocked
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);//SCORE_CABINET_UNLOCK is defined in config.h as 30
    cout << "Click! The cabinet opens. +" << SCORE_CABINET_UNLOCK << " score. Collect the Train Key (^).\n";//tells the player that the cabinet is open
    return true;//returns true, the cost of the action is charged by the caller
}

// Returns true if the game is over: the mission is won or failed, or energy or time has run out
// Declared in include/simulator.h
bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    return objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED] || energy <= 0 || time <= 0;}//the game ends as soon as any one of these conditions is true

// Runs the whole game: the resume offer, the choice of the starting room, the command loop and the final report
// Declared in include/simulator.h
void runSimulation(int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    char line[MAX_LINE_LEN];//line is a buffer to read what the player types, MAX_LINE_LEN is defined in config.h as 256
    char* words[MAX_WORDS];//words stores pointers to the words of a typed command, at most MAX_WORDS of them
    int validActions = 0;//counts the commands that were accepted
    int rejectedActions = 0;//counts the commands that were rejected

    // 1) Offer to resume an unfinished session
    // The save file is read into temporaries first, it is offered only if it is valid and unfinished
    int sFloor = 0, sRoom = 0, sEnergy = 0, sTime = 0, sScore = 0, sTrips = 0, sInvCount = 0;//temporary variables to store the saved game while reading it from the file
    char sInv[MAX_INVENTORY_CAPACITY] = { 0 };//temporary array to store the saved inventory
    bool sObj[NUM_OBJECTIVES] = { false };//temporary array to store the saved objectives
    char sRooms[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM] = { { { 0 } } };//temporary 3D array to store the saved room entities
    int sCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { { 0 } };//temporary 2D array to store the saved number of entities in each room
    if (loadGameStateFromFile(SAVE_PATH, sFloor, sRoom, sEnergy, sTime, sScore, sInv, sInvCount, sObj, sTrips, sRooms, sCounts) && !checkEndConditions(sEnergy, sTime, sObj))//reads the save file into the temporaries, loadGameStateFromFile is declared in logger.h, the save is offered only if it loaded and the game was not finished
    {
        cout << "An unfinished saved game was found. Resume it? (y/n): ";//asks the player if the saved game should be resumed
        if (!readLine(line, MAX_LINE_LEN))//if the input has ended, the function returns
            return;
        if (line[0] == 'y' || line[0] == 'Y')//if the player answers y or Y, the saved game is restored
        {
            playerFloor = sFloor;  playerRoom = sRoom;//copies the saved position of the player
            energy = sEnergy;  time = sTime;  score = sScore;//copies the saved energy, time and score
            emergencyTripsLeft = sTrips;//copies the saved number of emergency trips
            inventoryCount = sInvCount;//copies the saved number of items in the inventory
            for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)//copies the saved inventory
                inventory[i] = sInv[i];
            for (int i = 0; i < NUM_OBJECTIVES; i++)//copies the saved objectives
                objectives[i] = sObj[i];
            for (int f = 0; f < NUM_FLOORS; f++)//copies the saved number of entities and the entities of every room on every floor
                for (int r = 0; r < ROOMS_PER_FLOOR; r++)
                {
                    entityCounts[f][r] = sCounts[f][r];
                    for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                        roomEntities[f][r][e] = sRooms[f][r][e];}
            cout << "Session restored at "; printRoomTag(playerFloor, playerRoom); cout << ".\n";}}//tells the player where the session was restored

    // 2) Choose a starting room (PLAYER_SELECTS)
    while (playerFloor == 0)//repeats until a valid starting room is chosen, playerFloor stays 0 until then
    {
        cout << "Choose your starting room (any of the 20 rooms: 1 1 .. " << NUM_FLOORS << " " << ROOMS_PER_FLOOR << " or F1-R1): ";//asks for the starting room
        if (!readLine(line, MAX_LINE_LEN))//if the input has ended, the function returns
            return;
        int n = 0;//n counts the words that were typed
        char* token = strtok(line, " \t\r\n");//splits the line into words using space, tab, carriage return and newline as separators, strtok is defined in cstring
        while (token != nullptr && n < MAX_WORDS)//stores up to MAX_WORDS words
        {
            words[n++] = token;//stores the word and increases the number of words
            token = strtok(nullptr, " \t\r\n");}//gets the next word, passing nullptr continues with the same line
        int f = 0, r = 0;//f and r store the floor and the room that were typed
        bool parsed = false;//parsed becomes true if the input was understood
        if (n == 1)//one word: the room is typed as F2-R1 or f2-r1
            parsed = (sscanf(words[0], "F%d-R%d", &f, &r) == 2 || sscanf(words[0], "f%d-r%d", &f, &r) == 2);//sscanf is defined in cstdio, it returns the number of values that were read
        else if (n == 2)//two words: the floor and the room are typed as numbers, like 2 1
            parsed = (sscanf(words[0], "%d", &f) == 1) && (sscanf(words[1], "%d", &r) == 1);
        if (!parsed || f < 1 || f > NUM_FLOORS || r < 1 || r > ROOMS_PER_FLOOR)//if the input was not understood or the floor or room is out of range, asks again
        {
            cout << "That is not a valid starting room.\n";//tells the player that the room is not valid
            continue;}//continue goes back to the start of the loop
        if (!validateStartingRoom(f, r, horizontalConn))//rooms that cannot be started from are rejected, validateStartingRoom is declared in level.h
        {
            printRoomTag(f, r);//prints the tag of the rejected room
            cout << " is a dead-end pocket: " << "you cannot move freely from there, so the mission cannot start in it.\n";//tells the player why the room cannot be used
            continue;}
        playerFloor = f;//the chosen floor becomes the floor of the player
        playerRoom = r;}//the chosen room becomes the room of the player, this ends the loop

    cout << "\nType 'help' for the command list.\n";//tells the player how to see the list of commands

    // 3) Command loop
    while (true)//the command loop runs until the game ends or the player quits
    {
        refreshDerivedState(objectives, emergencyTripsLeft);//updates Lift 2 and the emergency trips, which depend on other objectives
        if (!objectives[OBJ_MISSION_WON] && (energy <= 0 || time <= 0))//if energy or time ran out and the mission was not won, the mission has failed
            objectives[OBJ_MISSION_FAILED] = true;
        if (checkEndConditions(energy, time, objectives))//if the game is over, the loop ends
            break;

        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);//shows the energy, time, score, inventory and position of the player, renderDashboard is declared in viewer_iface.h
        cout << "> ";//prints the prompt
        if (!readLine(line, MAX_LINE_LEN))//if the input has ended, the session ends without a result
        {
            cout << "\nInput closed: session ended without a result.\n";
            return;}
        int n = 0;//n counts the words that were typed
        char* token = strtok(line, " \t\r\n");//splits the line into words, same as when the starting room was chosen
        while (token != nullptr && n < MAX_WORDS)//stores up to MAX_WORDS words
        {
            words[n++] = token;//stores the word and increases the number of words
            token = strtok(nullptr, " \t\r\n");}//gets the next word, passing nullptr continues with the same line
        if (n == 0)//an empty line is ignored
            continue;
        for (int i = 0; words[0][i] != '\0'; i++)//converts the command word to lowercase so that the command is not case-sensitive
            words[0][i] = (char)(tolower(words[0][i]));
        bool lift2Operational = objectives[OBJ_LIFT2_ACTIVE];//lift2Operational tells if Lift 2 works, it is passed to the move and exits commands
        int* currentCount = &entityCounts[playerFloor - 1][playerRoom - 1];//currentCount points to the number of items in the room the player is in, so the handlers can change it

        if (stringEquals(words[0], "move") || stringEquals(words[0], "go"))//move or go: moves the player to another room
        {
            int f = 0, r = 0;//f and r store the floor and the room that were typed
            bool parsed = false;//parsed becomes true if the input was understood
            if (n == 2)//one room word: typed as F2-R1 or f2-r1
                parsed = (sscanf(words[1], "F%d-R%d", &f, &r) == 2 || sscanf(words[1], "f%d-r%d", &f, &r) == 2);
            else if (n == 3)//two numbers: the floor and the room, like 2 1
                parsed = (sscanf(words[1], "%d", &f) == 1) && (sscanf(words[2], "%d", &r) == 1);
            if (!parsed)//if the room was not understood, shows how to use the command
                cout << "Usage: move <floor> <room>   (e.g. move 2 1)\n";
            else if (handleMoveCommand(f, r, playerFloor, playerRoom, energy, time, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, lift2Operational))//moves the player, handleMoveCommand is defined in this file
                validActions++;//the move was accepted
            else
                rejectedActions++;}//the move was rejected
        else if (stringEquals(words[0], "inspect") || stringEquals(words[0], "search"))//inspect or search: searches the current room
        {
            if (handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, *currentCount, objectives, score))//searches the room, handleInspectCommand is defined in this file
                validActions++;//the inspection was accepted
            else
                rejectedActions++;}//the inspection was rejected
        else if (stringEquals(words[0], "collect") || stringEquals(words[0], "take"))//collect or take: collects an item from the current room
        {
            char sym = (n >= 2) ? itemFromWord(words[1]) : ENT_NONE;//finds the symbol of the item from what the player typed, ENT_NONE if no item was typed or it is not recognised
            if (sym == ENT_NONE)//if no item was typed or it is not recognised, shows how to use the command
                cout << "Usage: collect <item symbol or name>\n";
            else if (handleCollectCommand(sym, playerFloor, playerRoom, energy, time, score, roomEntities, *currentCount, inventory, inventoryCount, objectives))//collects the item, handleCollectCommand is defined in this file
            {
                if (sym == ENT_EMERGENCY_CARD)//collecting the Emergency Access Card grants the emergency trips
                {
                    emergencyTripsLeft = INITIAL_EMERGENCY_TRIPS;//sets the emergency trips to INITIAL_EMERGENCY_TRIPS
                    cout << "The card grants " << INITIAL_EMERGENCY_TRIPS << " emergency trips on Lift 2 (until the Fuse is installed).\n";}//tells the player how many emergency trips were granted
                validActions++;}//the item was collected
            else
                rejectedActions++;}//the item was not collected
        else if (stringEquals(words[0], "use"))//use: uses an item that the player is carrying
        {
            char sym = (n >= 2) ? itemFromWord(words[1]) : ENT_NONE;//finds the symbol of the item from what the player typed
            if (sym == ENT_NONE)//if no item was typed or it is not recognised, shows how to use the command
                cout << "Usage: use <item symbol or name>\n";
            else if (sym == ENT_FUSE && hasItem(inventory, inventoryCount, ENT_FUSE) && !entityInRoom(roomEntities[playerFloor - 1][playerRoom - 1], *currentCount, ENT_CONTROL_PANEL))//the Fuse can only be used if the Control Panel is in the room
            {
                cout << "There is no Control Panel here. It is in F3-R4.\n";//tells the player where the Control Panel is
                rejectedActions++;}//the use was rejected
            else if (handleUseCommand(sym, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives))//uses the item, handleUseCommand is defined in this file
            {
                if (sym == ENT_MEDICAL_KIT)//after the Medical Kit is used, the passenger is removed from the room
                    takeEntityFromRoom(roomEntities[playerFloor - 1][playerRoom - 1], *currentCount, ENT_PASSENGER);
                else if (sym == ENT_CAT_CARRIER)//after the Cat Carrier is used, the cat is removed from the room
                    takeEntityFromRoom(roomEntities[playerFloor - 1][playerRoom - 1], *currentCount, ENT_CAT);
                validActions++;}//the item was used
            else
                rejectedActions++;}//the item was not used
        else if (stringEquals(words[0], "unlock"))//unlock: tries a code on the cabinet
        {
            if (n < 2)//if no code was typed, shows how to use the command
                cout << "Usage: unlock <code>\n";
            else if (handleUnlockCabinetCommand(words[1], playerFloor, playerRoom, objectives, score, roomEntities, *currentCount))//tries the code, handleUnlockCabinetCommand is defined in this file
            {
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);//a successful unlock costs energy and time like using an item
                validActions++;}//the code was accepted
            else
                rejectedActions++;}//the code was rejected
        else if (stringEquals(words[0], "board"))//board: boards the train
        {
            if (playerFloor != TRAIN_FLOOR || playerRoom != TRAIN_ROOM)//the train can only be boarded at the Train Boarding Platform (F5-R2)
            {
                cout << "The train is at the Train Boarding Platform (F5-R2).\n";
                rejectedActions++;}//the boarding was rejected
            else if (!objectives[OBJ_TRAIN_PREPARED])//the train must be prepared first
            {
                cout << "The train is not prepared. Use the Train Key here first.\n";
                rejectedActions++;}//the boarding was rejected
            else//the player boards the train and the mission is won
            {
                objectives[OBJ_MISSION_WON] = true;//marks the mission as won
                applyScoreDelta(score, SCORE_PREPARE_TRAIN);//SCORE_PREPARE_TRAIN is defined in config.h as 100
                cout << "You board the last train. +" << SCORE_PREPARE_TRAIN << " score.\n";//tells the player that the train was boarded
                if (objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED])//if the passenger was rescued and the cat was secured, the full mission bonus is given
                {
                    applyScoreDelta(score, SCORE_MISSION_VICTORY);//SCORE_MISSION_VICTORY is defined in config.h as 100
                    cout << "Everyone is aboard: full mission bonus +" << SCORE_MISSION_VICTORY << "!\n";}
                else//someone was left behind, so there is no bonus
                    cout << "The train leaves, but not everyone made it aboard (no full-mission bonus).\n";
                validActions++;}}//the boarding was accepted
        else if (stringEquals(words[0], "exits"))//exits: lists the passages from the current room
            printExits(playerFloor, playerRoom, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, lift2Operational);//printExits is defined in this file
        else if (stringEquals(words[0], "map"))//map: draws the building
            renderAsciiBuilding(playerFloor, playerRoom);//renderAsciiBuilding is declared in viewer_iface.h
        else if (stringEquals(words[0], "objectives"))//objectives: shows the objective checklist
            renderObjectivesChecklist(objectives);//renderObjectivesChecklist is declared in viewer_iface.h
        else if (stringEquals(words[0], "status"))//status: nothing to do as the dashboard is redrawn every turn
        {
        }
        else if (stringEquals(words[0], "help"))//help: shows the list of commands
            printHelp();//printHelp is defined in this file
        else if (stringEquals(words[0], "clear"))//clear: clears the screen
            clearScreen();//clearScreen is declared in util.h
        else if (stringEquals(words[0], "save"))//save: saves the game
        {
            if (saveGameStateToFile(SAVE_PATH, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts))//writes the game to SAVE_PATH, saveGameStateToFile is declared in logger.h, it returns false if the file cannot be written
                cout << "Game saved to " << SAVE_PATH << ".\n";//tells the player that the game was saved
            else
                cout << "Could not write " << SAVE_PATH << " (does the out/ folder exist?).\n";}//tells the player that the file could not be written
        else if (stringEquals(words[0], "quit") || stringEquals(words[0], "exit"))//quit or exit: leaves the game without a result
        {
            cout << "Leaving without a result. Use 'save' first if you want to continue later.\n";//tells the player how to keep the progress
            return;}//ends the function, the game is not finished
        else//any other word is not a command
        {
            cout << "Unknown command. Type 'help'.\n";//tells the player that the command is unknown
            rejectedActions++;}}//the unknown command is rejected, the second } closes the command loop

    // 4) Session over: report and final snapshot
    bool victory = objectives[OBJ_MISSION_WON];//victory is true if the mission was won
    renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);//shows the final state of the game
    if (victory)//the heading depends on how the game ended, printHeader is declared in util.h
        printHeader("VICTORY - THE LAST TRAIN DEPARTS");
    else if (energy <= 0)
        printHeader("DEFEAT - YOU RAN OUT OF ENERGY");
    else
        printHeader("DEFEAT - YOU RAN OUT OF TIME");
    cout << "Final score: " << score << " / " << MAX_SCORE << "\n";//prints the final score out of MAX_SCORE

    writeGameSummaryReport(SUMMARY_PATH, score, energy, time, objectives, victory);//writes the summary report to SUMMARY_PATH, writeGameSummaryReport is declared in logger.h
    cout << "Accepted actions: " << validActions << ", rejected actions: " << rejectedActions << ".\n";//prints how many commands were accepted and how many were rejected
    saveGameStateToFile(SAVE_PATH, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts);//saves the final state, a finished game is not offered for resuming again
    cout << "Report written to " << SUMMARY_PATH << ".\n";//tells the player where the report was written
}