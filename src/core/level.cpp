#include "level.h"
#include "physics.h"
#include "util.h"
#include <fstream>
#include <iostream>
#include <cstdio>
#include <cstring>
#include <cctype>
using namespace std;
// Modular implementation using primitive arrays for map parsing and verification

// Following are constants
const char CONN_LIFT2 = '2';
const int ENERGY_PACKS_AT_SYMBOL = 2;

// Returns the name of the entity corresponding to the given symbol
// Declared in include/state.h
const char* getEntityName(char entitySymbol) 
{
    switch (entitySymbol) 
        {case ENT_MASTER_KEY:        
            {return "Master Key";}
        case ENT_ENERGY_PACK:      
            {return "Energy Pack";}
        case ENT_EMERGENCY_TOOLKIT: 
            {return "Emergency Toolkit";}
        case ENT_CLUE_4:            
            {return "Clue Digit 4";}    
        case ENT_FUSE:              
            {return "Fuse";}
        case ENT_CAT:               
            {return "Stranded Cat";}
        case ENT_CONTROL_PANEL:     
            {return "Control Panel";}
        case ENT_LIFT_PASS:         
            {return "Lift Pass";}
        case ENT_PASSENGER:         
            {return "Injured Passenger";}
        case ENT_MEDICAL_KIT:       
            {return "Medical Kit";}
        case ENT_EMERGENCY_CARD:    
            {return "Emergency Access Card";}
        case ENT_CLUE_2:            
            {return "Clue Digit 2";}
        case ENT_CLUE_7:            
            {return "Clue Digit 7";}
        case ENT_CABINET_TRAIN_KEY: 
            {return "Cabinet / Train Key";}
        case ENT_CAT_CARRIER:       
            {return "Cat Carrier";}
        case ENT_OBSERVATION_TOKEN: 
            {return "Observation Token";}
        default:                    
            {return "Unknown";}}}


// Returns true if the given character is a valid entity symbol, false otherwise
// If getEntityName returns "Unknown" for a character, it is not a valid entity symbol
// stringEquals is used to compare the returned name with "Unknown", if invalid, stringEquals returns True which is then not and vice versa.
bool isEntitySymbol(char c) 
{
    return !stringEquals(getEntityName(c), "Unknown");}

const int LABEL_LEN = 5;          // length of a label is 5 characters (eg. "F1-R1")
const int CELL_LEFT_PAD = 1;      // cell starts one column before its label (label displayed after an empty space)
const int CELL_RIGHT_PAD = 9;     // ...and ends 9 columns after the label start(so a cell is of 15 columns)
// any non-empty space in the cell(excluding the label) is considered to be an item in the room
// Returns the number of labels found in the given line, and fills the cols, floors, and rooms arrays with the corresponding information
int findLabels(const char* line, int cols[], int floors[], int rooms[], int maxLabels)
 {
    int count = 0;
    int len = 0;
    while (line[len] != '\0') len++;
    for (int i = 0; i + LABEL_LEN <= len && count < maxLabels; i++)
    {
        if (line[i] == 'F' && line[i + 1] >= '0' && line[i + 1] <= '9' && line[i + 2] == '-' &&line[i + 3] == 'R' && line[i + 4] >= '0' && line[i + 4] <= '9')
        {
            cols[count] = i;
            floors[count] = line[i + 1] - '0';
            rooms[count] = line[i + 4] - '0';
            count++;
            i += LABEL_LEN - 1;}}
    return count;}

//reads the building map from the given file and fills the horizontalConn, roomEntities, and entityCounts arrays with the corresponding information
//Returns true if the map was loaded successfully, false otherwise
bool loadBuildingMap(const char* filename,char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++) 
            horizontalConn[f][r] = CONN_NONE;
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) 
                roomEntities[f][r][e] = ENT_NONE;}}
//at this point the arrays have been set to empty values, now we read the file and fill them with the actual data
    ifstream in(filename);
    if (!in) return false;
//file is read and is sttored in the variable 'in', if the file cannot be opened, the function returns false
    bool floorSeen[NUM_FLOORS];
    for (int i = 0; i < NUM_FLOORS; i++) 
        floorSeen[i] = false;
//floorSeen is an array of booleans that keeps track of which floors have been seen in the file, initialized to false
    char line[MAX_LINE_LEN];
    char entityLine[MAX_LINE_LEN];
//line is a buffer to read each line of the file, entityLine is a buffer to read the line containing the entities in the rooms

    while (in.getline(line, MAX_LINE_LEN))//while line is not empty, read the line from the file and store it in the variable 'line'
    {
        int cols[8], floors[8], rooms[8];
//cols, floors, and rooms are arrays to store the column indices, floor numbers, and room numbers of the labels found in the line
//the number 8 is used because there are 4 rooms per floor and each room has a label, maximum number of labels is 4, any value more than 4 would work
//8 is just a random number that satisfies the requirement
        int found = findLabels(line, cols, floors, rooms, 8);
        if (found != ROOMS_PER_FLOOR) 
            continue;          
//ROOMS_PER_FLOOR is a constant defined in config.h as 4, if the number of labels found is not equal to ROOMS_PER_FLOOR, the validation is skipped and next line is read
//the following validates if the labels are valid, if not, the function returns false
        int floorNum = floors[0];
        if (floorNum < 1 || floorNum > NUM_FLOORS) //checks if floor num is valid
            return false;
        for (int k = 0; k < ROOMS_PER_FLOOR; k++)
        {
            if (floors[k] != floorNum || rooms[k] != k + 1)//checks if the floor and room numbers are valid
                return false;}
        int f = floorNum - 1;
        floorSeen[f] = true;//marks the floor as seen

//finds the text between labels ie. the connections between rooms
        for (int k = 0; k < ROOMS_PER_FLOOR - 1; k++)//4 rooms per floor, so 3 connections between them
        {
            int start = cols[k] + LABEL_LEN;//start of the connection is after the label    
            int end = cols[k + 1];//length of connction is 1
            char token[MAX_NAME_LEN];//MAX_NAME_LEN is a constant defined in config.h as 32, token is a buffer to store the connection symbol
            int n = 0;
            for (int i = start; i < end && n < MAX_NAME_LEN - 1; i++) 
                token[n++] = line[i];//takes the contents of line character by character and stores it in token
            token[n] = '\0';//puts null character at the end of the token to mark the end of the string
            trimWhitespace(token);
//removes any leading or trailing whitespace from the token, using the trimWhitespace function defined in util.h
            char conn = CONN_NONE;//sets a default connection type of CONN_NONE, which is a constant defined in state.h as ' '
            if (token[0] != '\0' && token[1] == '\0')//if the token is not empty and has a length of 1, then it is a valid character
            {
                if (token[0] == CONN_DOOR || token[0] == CONN_WINDOW || token[0] == CONN_LOCKED_DOOR || token[0] == CONN_SOLID_WALL)//checks if the character is a valid connectin type
                    conn = token[0];}//if valid, stores the connection type in conn
// longer tokens such as "L1" mark a lift shaft, not a horizontal passage so CONN_NONE is used for them, as they are not horizontal connections
            horizontalConn[f][k] = conn;}

        if (!in.getline(entityLine, MAX_LINE_LEN))//reads a single line of max length MAX_LINE_LEN from the file and stores it in entityLine
            return false;//if the line cannot be read, returns false
        int entityLen = 0;
        while (entityLine[entityLen] != '\0')//checks each index of entityLine until it finds the null character, which marks the end of the string
            entityLen++;//counts the number of characters in entityLine and stores it in entityLen

        for (int k = 0; k < ROOMS_PER_FLOOR; k++)
        {
            int from = cols[k] - CELL_LEFT_PAD;
            int to = cols[k] + CELL_RIGHT_PAD;
//picks a cell of 10 characters starting from 1 character before the label and ending 9 characters after the label
//1 and 9 are constants defined in config.h as CELL_LEFT_PAD and CELL_RIGHT_PAD respectively, which are used to define the size of the cell
            if (from < 0) from = 0;//used to ensure that the from index does not go out of bounds of the entityLine array, if it does, it is set to 0
            for (int i = from; i <= to && i < entityLen; i++)
            {
                char c = entityLine[i];//takes the character at index i of entityLine and stores it in c
                if (c == ' ' || c == '|' || c == '\r' || c == '\n') 
                    continue;//if the character is a space, vertical bar, carriage return, or newline, it is ignored and the loop continues to the next character
                if (!isEntitySymbol(c))//if not a valid sybol, prints an error message and returns false
                {
                    cout << "Map error: unknown symbol '" << c << "' in F" << floorNum << "-R" << (k + 1) << "\n";
                    return false;}
                int copies = (c == ENT_ENERGY_PACK) ? ENERGY_PACKS_AT_SYMBOL : 1;//if the character is an energy pack, it is counted as 2 copies, otherwise it is counted as 1 copy
                for (int n = 0; n < copies; n++)
                {
                    if (entityCounts[f][k] >= MAX_ENTITIES_PER_ROOM) //if the number of entities in the room exceeds the maximum allowed, prints an error message and returns false
                    {
                        cout << "Map error: too many entities in F" << floorNum << "-R" << (k + 1) << "\n";
                        return false;}
                    roomEntities[f][k][entityCounts[f][k]++] = c;}}}}//strores the character in the roomEntities array at the appropriate floor and room index, and increments the entity count for that room, roomEntities is a 3D array defined in state.h
            
    for (int f = 0; f < NUM_FLOORS; f++)
        if (!floorSeen[f]) 
            return false;       // a floor was missing from the file, so the map is invalid
    return true;}


const int NUM_FLAG_KEYS = 7;
const char* FLAG_KEYS[NUM_FLAG_KEYS] = {"PASSENGER_RESCUED", "CAT_RESCUED", "CABINET_UNLOCKED", "TRAIN_KEY_COLLECTED","FUSE_INSTALLED", "LIFT_PASS_COLLECTED", "TRAIN_PREPARED"};
//these are the keys that are used to set the objectives in the game, they are used in the loadInitialState function to set the objectives based on the values in the file
const int FLAG_OBJECTIVES[NUM_FLAG_KEYS] = {OBJ_PASSENGER_RESCUED, OBJ_CAT_SECURED, OBJ_CABINET_UNLOCKED, OBJ_TRAIN_KEY,OBJ_FUSE_INSTALLED, OBJ_LIFT_PASS, OBJ_TRAIN_PREPARED};
//these are the corresponding objectives for the keys, they are used in the loadInitialState function to set the objectives based on the values in the file

bool loadInitialState(const char* filename,int& playerFloor, int& playerRoom,int& energy, int& time, int& score,char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft)//reads the initial state of the game from the given file and fills the corresponding variables with the information
{
    ifstream in(filename);//reads the file and stores it in the variable 'in', if the file cannot be opened, the function returns false
    if (!in) return false;

    playerFloor = 0;               
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;
//initializes the variables to their default values, which are defined in config.h
    for (int i = 0; i < NUM_OBJECTIVES; i++)//initializes the objectives array to false, which means that none of the objectives have been completed yet 
        objectives[i] = false;

    char line[MAX_LINE_LEN];//line is a buffer to read each line of the file, MAX_LINE_LEN is a constant defined in config.h as 256
    while (in.getline(line, MAX_LINE_LEN))//while line is not empty, read the line from the file and store it in the variable 'line' 
    {
        trimWhitespace(line);
        if (line[0] == '\0')//if the line is empty, skip it and continue to the next line 
            continue;

// split at the first ':'
        char* value = nullptr;//value is a pointer to the value part of the line, which is the part after the ':' character
        for (int i = 0; line[i] != '\0'; i++)
        {
            if (line[i] == ':') //if the character is a colon, split the line at that point and store the value part in the value pointer
                { 
                    line[i] = '\0'; 
                    value = &line[i + 1]; 
                    break; }}

        if (value == nullptr) //if there is no colon in the line, skip it and continue to the next line
            continue;
        char* key = line;//key is a pointer to the key part of the line, which is the part before the ':' character
        trimWhitespace(key);
        trimWhitespace(value);
        for (int i = 0; value[i] != '\0'; i++)//converts the value part to uppercase, so that the comparison is case-insensitive
            value[i] = (char)(toupper(value[i]));

        int number = 0;
        if (stringEquals(key, "START_ROOM"))//if the key is "START_ROOM", parse the value part as a floor and room number and store them in playerFloor and playerRoom  
         {
            if (!stringEquals(value, "PLAYER_SELECTS"))//if the value is not "PLAYER_SELECTS", parse the value part as a floor and room number and store them in playerFloor and playerRoom 
            {
                if (sscanf(value, "F%d-R%d", &playerFloor, &playerRoom) != 2) //if the value part cannot be parsed as a floor and room number, return false
                    return false;}} 
            else if (stringEquals(key, "INITIAL_ENERGY"))//if the key is "INITIAL_ENERGY", parse the value part as an integer and store it in energy, clamped to the range [0, MAX_ENERGY]
            {
                if (!(sscanf(value, "%d", &number) == 1)) //if the value part cannot be parsed as an integer, return false
                    return false;
                energy = clampInt(number, 0, MAX_ENERGY);} //clampInt is a function defined in util.h that clamps the value to the given range
            else if (stringEquals(key, "INITIAL_TIME")) //if the key is "INITIAL_TIME", parse the value part as an integer and store it in time, clamped to the range [0, MAX_TIME]
            {
                if (!(sscanf(value, "%d", &number) == 1)) //if the value part cannot be parsed as an integer, return false
                    return false;
                time = clampInt(number, 0, MAX_TIME);} //clampInt is a function defined in util.h that clamps the value to the given range
            else if (stringEquals(key, "INITIAL_SCORE")) //if the key is "INITIAL_SCORE", parse the value part as an integer and store it in score, clamped to the range [0, infinity)
            {
                if (!(sscanf(value, "%d", &number) == 1)) //if the value part cannot be parsed as an integer, return false
                    return false;
                score = (number < 0) ? 0 : number;} //if the value part is negative, set score to 0, otherwise set it to the parsed value
            else if (stringEquals(key, "INITIAL_INVENTORY")) //if the key is "INITIAL_INVENTORY", parse the value part as a list of entity symbols and add them to the inventory array, updating inventoryCount accordingly
            {
                if (!stringEquals(value, "NONE")) //if the value is not "NONE", parse the value part as a list of entity symbols and add them to the inventory array, updating inventoryCount accordingly
                {
                    for (int i = 0; value[i] != '\0'; i++) //iterate through each character in the value part
                    {
                        if (value[i] == ' ' || value[i] == ',') //if the character is a space or a comma, skip it and continue to the next character
                            continue;
                        if (!isEntitySymbol(value[i]) || !addItem(inventory, inventoryCount, value[i]))//if the character is not a valid entity symbol or if the inventory is full, return false 
                            return false;}}}
            else if (stringEquals(key, "CLUES_COLLECTED")) //if the key is "CLUES_COLLECTED", parse the value part as a list of clue digits and set the corresponding objectives to true
            {
                if (!stringEquals(value, "NONE")) //if the value is not "NONE", parse the value part as a list of clue digits and set the corresponding objectives to true
                {
                    for (int i = 0; value[i] != '\0'; i++) //iterate through each character in the value part
                    {
                        if (value[i] == '4') //if the character is '4', set the corresponding objective to true
                            objectives[OBJ_CLUE_4] = true;
                        else if (value[i] == '2') //if the character is '2', set the corresponding objective to true
                            objectives[OBJ_CLUE_2] = true;
                        else if (value[i] == '7') //if the character is '7', set the corresponding objective to true
                            objectives[OBJ_CLUE_7] = true;}}}
            else//if the key is one of the FLAG_KEYS, set the corresponding objective to true or false based on the value part
            {
                for (int k = 0; k < NUM_FLAG_KEYS; k++) 
                    {
                        if (stringEquals(key, FLAG_KEYS[k])) 
                            {objectives[FLAG_OBJECTIVES[k]] = stringEquals(value, "YES");}}}}
    return true;
}


bool validateStartingRoom(int startFloor, int startRoom,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) //returns true if the starting room is valid, false otherwise
{
    if (startFloor < 1 || startFloor > NUM_FLOORS)//if the starting floor is not valid, return false
        return false;
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR)//if the starting room is not valid, return false 
        return false;

    bool visited[NUM_FLOORS][ROOMS_PER_FLOOR] = { { false } };//visited is a 2D array that keeps track of which rooms have been visited, initialized to false
    visited[startFloor - 1][startRoom - 1] = true;//marks the starting room as visited
    int reached = 1;//reached is a counter that keeps track of how many rooms have been reached, initialized to 1 for the starting room
    bool changed = true;//changed is a flag that indicates whether any new rooms have been reached in the current iteration, initialized to true to enter the loop

    while (changed) 
    {
        changed = false;
        bool hasKey  = visited[0][1];//checks if the player has the key
        bool hasCard = visited[3][1];//checks if the player has the card
        bool lift2Usable = hasCard || (visited[2][1] && visited[2][3]); //checks if the player can use lift 2, which requires either the card or both rooms F3-R2 and F3-R4 to be visited

        for (int cf = 1; cf <= NUM_FLOORS; cf++)//iterates through each floor, starting from 1 to NUM_FLOORS 
        {
            for (int cr = 1; cr <= ROOMS_PER_FLOOR; cr++)//iterates through each room on the current floor, starting from 1 to ROOMS_PER_FLOOR 
            {
                if (!visited[cf - 1][cr - 1])//if the current room has not been visited, skip it and continue to the next room 
                    continue;
                for (int tf = 1; tf <= NUM_FLOORS; tf++)//iterates through each floor again, starting from 1 to NUM_FLOORS, to check for connections from the current room to other rooms 
                {
                    for (int tr = 1; tr <= ROOMS_PER_FLOOR; tr++)//iterates through each room on the target floor, starting from 1 to ROOMS_PER_FLOOR, to check for connections from the current room to other rooms 
                    {
                        if (visited[tf - 1][tr - 1])//if the target room has already been visited, skip it and continue to the next room 
                            continue;
                        char type = CONN_NONE;//type is a variable that will hold the type of connection between the current room and the target room, initialized to CONN_NONE
                        if (!isDirectlyConnected(cf, cr, tf, tr, horizontalConn, type)) //if the current room and the target room are not directly connected, skip it and continue to the next room
                            continue;
                        if (type == CONN_LOCKED_DOOR && !hasKey) //if the connection is a locked door and the player does not have the key, skip it and continue to the next room
                            continue;
                        if (type == CONN_LIFT2 && !lift2Usable) //if the connection is lift 2 and the player cannot use it, skip it and continue to the next room
                            continue;
                        visited[tf - 1][tr - 1] = true;//marks the target room as visited
                        reached++;
                        changed = true;}}}}}//if any new rooms have been reached in the current iteration, set changed to true to continue the loop
    return reached == TOTAL_ROOMS;//if the number of rooms reached is equal to TOTAL_ROOMS, return true, otherwise return false
}