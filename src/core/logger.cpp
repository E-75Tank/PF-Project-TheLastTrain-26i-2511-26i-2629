#include "logger.h"
#include "level.h"
#include "util.h"
#include <fstream>
#include <iostream>
#include <cstdio>
#include <cstring>
#include <cctype>
using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables

const int MAX_SCORE = 520;// maximum score achievable by collecting all items and rescuing the passenger
const int INITIAL_EMERGENCY_TRIPS = 3;// granted by the Emergency Access Card

// Objective names for the summary report
const char* OBJECTIVE_NAMES[NUM_OBJECTIVES] = {"Master Key collected","Clue digit 4 found","Clue digit 2 found","Clue digit 7 found","Cabinet unlocked (code 427)","Train Key acquired","Fuse collected","Fuse installed at Control Panel","Lift Pass collected","Lift 2 operational","Passenger rescued","Cat Carrier collected","Cat secured","Train prepared","Train boarded - mission won","Mission failed"};
bool saveGameStateToFile(const char* filename,int playerFloor, int playerRoom, int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) 
//save the current game state to a file, returning true on success and false on failure
//declared in logger.h
{
    ofstream out(filename);//open the file for writing
    if (!out)//check if the file was opened successfully 
        return false;

    const char* status = "IN_PROGRESS";//default status is "IN_PROGRESS"
    if (objectives[OBJ_MISSION_WON])//if the mission is won, set status to "VICTORY"
        status = "VICTORY";
    else if (objectives[OBJ_MISSION_FAILED]) 
        status = "DEFEAT";//if the mission is failed, set status to "DEFEAT"

    // Write the game state to the file
    out << "GAME_STATUS: " << status << "\n";//write the game status to the file
    out << "PLAYER: " << playerFloor << " " << playerRoom << "\n";//write the player's current floor and room to the file
    out << "ENERGY: " << energy << "\n";//write the player's current energy to the file
    out << "TIME: " << time << "\n";//write the current time to the file
    out << "SCORE: " << score << "\n";//write the current score to the file
    out << "EMERGENCY_TRIPS: " << emergencyTripsLeft << "\n";//write the number of remaining emergency trips to the file

    out << "INVENTORY: " << inventoryCount;//write the number of items in the inventory to the file
    for (int i = 0; i < inventoryCount; i++) //
        out << " " << inventory[i];//write the inventory items to the file, inventory is an array defined in state.h, and inventoryCount is the number of items in the inventory
    out << "\n";

    out << "OBJECTIVES:";//write the objectives to the file
    for (int i = 0; i < NUM_OBJECTIVES; i++) //write the objectives to the file, objectives is an array defined in state.h, and NUM_OBJECTIVES is the number of objectives
        out << " " << (objectives[i] ? 1 : 0);//write the objectives as 1 (true) or 0 (false)
    out << "\n";

// Room contents must persist: collected items stay collected after a resume
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) 
        {
            out << "ROOM " << (f + 1) << " " << (r + 1) << " " << entityCounts[f][r];//write the number of entities in the room to the file
            for (int e = 0; e < entityCounts[f][r]; e++)
                 out << " " << roomEntities[f][r][e];//write the entities in the room to the file, roomEntities is a 3D array defined in state.h, and entityCounts is a 2D array defined in state.h
            out << "\n";}}
    return out.good();}//return true if the file was written successfully, false otherwise, good() returns true if the stream is in a good state, false otherwise, defined in fstream


bool loadGameStateFromFile(const char* filename,int& playerFloor, int& playerRoom, int& energy, int& time, int& score,char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) 
//load the game state from a file, returning true on success and false on failure
//declared in logger.h
{
    ifstream in(filename);//open the file for reading, store the file contents in the ifstream object in
    if (!in) 
        return false;//check if the file was opened successfully, return false if not

    int tFloor = 0, tRoom = 0, tEnergy = 0, tTime = 0, tScore = 0, tTrips = 0, tInvCount = 0;//temporary variables to store the game state while reading from the file
    char tInv[MAX_INVENTORY_CAPACITY] = { 0 };//temporary array to store the inventory while reading from the file
    bool tObj[NUM_OBJECTIVES] = { false };//temporary array to store the objectives while reading from the file
    char tRooms[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];//temporary 3D array to store the room entities while reading from the file
    int tCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { { 0 } };//temporary 2D array to store the number of entities in each room while reading from the file
    bool roomSeen[NUM_FLOORS][ROOMS_PER_FLOOR] = { { false } };//temporary 2D array to track which rooms have been seen while reading from the file
    for (int f = 0; f < NUM_FLOORS; f++)//initialize the temporary 3D array to store the room entities while reading from the file
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) 
                tRooms[f][r][e] = ENT_NONE;//initialize the temporary 3D array to store the room entities while reading from the file, ENT_NONE is defined in state.h as ' '

    bool gotPlayer = false, gotEnergy = false, gotTime = false, gotScore = false;//temporary variables to track which game state variables have been read from the file
    bool gotTrips = false, gotInv = false, gotObj = false;//temporary variables to track which game state variables have been read from the file

    char line[MAX_LINE_LEN];//temporary array to store each line read from the file, MAX_LINE_LEN is defined in config.h as 256
    char* words[32];//temporary array to store the words in each line read from the file, 32 is an arbitrary number that should be large enough to hold all the words in a line
    while (in.getline(line, MAX_LINE_LEN))//read each line from the file, store it in the temporary array line, MAX_LINE_LEN is defined in config.h as 256, getline() returns false if the end of the file is reached or an error occurs
    {
        int n = 0;
        char* token = strtok(line, " \t\r\n");//tokenize the line, using space, tab, carriage return and newline as delimiters, store the first token in the temporary array words, strtok() is defined in cstring, returns a pointer to the first token found in the string, or nullptr if no tokens are found
        while (token != nullptr && n < 32) 
        {
            words[n++] = token;//store the token in the temporary array words, increment n to keep track of the number of tokens found  
            token = strtok(nullptr, " \t\r\n");}//get the next token, passing nullptr as the first argument to continue tokenizing the same string
        if (n == 0) //skip empty lines
            continue;
        int a = 0, b = 0, c = 0;//temporary variables to store the parsed integers from the line

        if (stringEquals(words[0], "GAME_STATUS:")) //check if the first word in the line is "GAME_STATUS:", stringEquals() is defined in util.h, returns true if the two strings are equal, false otherwise
        {
            continue;} 
        else if (stringEquals(words[0], "PLAYER:"))//check if the first word in the line is "PLAYER:" 
        {
            if (n != 3 || !(sscanf(words[1], "%d", &tFloor) == 1) || !(sscanf(words[2], "%d", &tRoom) == 1))//check if the line has exactly 3 words, and parse the second and third words as integers, store them in tFloor and tRoom, sscanf() is defined in stdio.h, returns the number of items successfully read 
                return false;
            if (tFloor < 1 || tFloor > NUM_FLOORS || tRoom < 1 || tRoom > ROOMS_PER_FLOOR)//check if the parsed integers are within the valid range, NUM_FLOORS and ROOMS_PER_FLOOR are defined in config.h 
                return false;
            gotPlayer = true;}//set gotPlayer to true to indicate that the player information has been read from the file 
        else if (stringEquals(words[0], "ENERGY:"))//check if the first word in the line is "ENERGY:" 
        {
            if (n != 2 || !(sscanf(words[1], "%d", &tEnergy) == 1) || tEnergy < 0 || tEnergy > MAX_ENERGY)//check if the line has exactly 2 words, and parse the second word as an integer, store it in tEnergy, check if the parsed integer is within the valid range, MAX_ENERGY is defined in config.h
                return false;
            gotEnergy = true;}//set gotEnergy to true to indicate that the energy information has been read from the file 
        else if (stringEquals(words[0], "TIME:"))//check if the first word in the line is "TIME:" 
        {
            if (n != 2 || !(sscanf(words[1], "%d", &tTime) == 1) || tTime < 0 || tTime > MAX_TIME)//check if the line has exactly 2 words, and parse the second word as an integer, store it in tTime, check if the parsed integer is within the valid range, MAX_TIME is defined in config.h 
                return false;
            gotTime = true;}//set gotTime to true to indicate that the time information has been read from the file 
        else if (stringEquals(words[0], "SCORE:"))//check if the first word in the line is "SCORE:" 
        {
            if (n != 2 || !(sscanf(words[1], "%d", &tScore) == 1) || tScore < 0)//check if the line has exactly 2 words, and parse the second word as an integer, store it in tScore, check if the parsed integer is non-negative 
                return false;
            gotScore = true;}//set gotScore to true to indicate that the score information has been read from the file 
        else if (stringEquals(words[0], "EMERGENCY_TRIPS:"))//check if the first word in the line is "EMERGENCY_TRIPS:" 
        {
            if (n != 2 || !(sscanf(words[1], "%d", &tTrips) == 1) || tTrips < 0 || tTrips > INITIAL_EMERGENCY_TRIPS)//check if the line has exactly 2 words, and parse the second word as an integer, store it in tTrips, check if the parsed integer is within the valid range, INITIAL_EMERGENCY_TRIPS is defined in config.h 
                return false;
            gotTrips = true;}//set gotTrips to true to indicate that the emergency trips information has been read from the file 
        else if (stringEquals(words[0], "INVENTORY:"))//check if the first word in the line is "INVENTORY:" 
        {
            if (n < 2 || !(sscanf(words[1], "%d", &tInvCount) == 1))//check if the line has at least 2 words, and parse the second word as an integer, store it in tInvCount 
                return false;
            if (tInvCount < 0 || tInvCount > MAX_INVENTORY_CAPACITY || n != 2 + tInvCount)//check if the parsed integer is within the valid range, MAX_INVENTORY_CAPACITY is defined in config.h, and check if the number of words in the line matches the expected number of inventory items 
                return false;
            for (int i = 0; i < tInvCount; i++)//check if the inventory items are valid, and store them in the temporary array tInv 
            {
                if (words[2 + i][1] != '\0')//check if the inventory item is a single character, return false if not 
                    return false;
                tInv[i] = words[2 + i][0];}//store the inventory item in the temporary array tInv
            gotInv = true;} 
        else if (stringEquals(words[0], "OBJECTIVES:"))//check if the first word in the line is "OBJECTIVES:" 
        {
            if (n != 1 + NUM_OBJECTIVES)//check if the line has exactly 1 + NUM_OBJECTIVES words, return false if not 
                return false;
            for (int i = 0; i < NUM_OBJECTIVES; i++)//check if the objectives are valid, and store them in the temporary array tObj 
            {
                if (!(sscanf(words[1 + i], "%d", &a) == 1) || (a != 0 && a != 1)) //check if the objective is a valid integer (0 or 1), return false if not, a is a temporary variable to store the parsed integer from the line
                    return false;
                tObj[i] = (a == 1);}//store the objective in the temporary array tObj, true if 1, false if 0
            gotObj = true;} 
            else if (stringEquals(words[0], "ROOM"))//check if the first word in the line is "ROOM"                                  
        {
            if (n < 4 || !(sscanf(words[1], "%d", &a) == 1) || !(sscanf(words[2], "%d", &b) == 1) || !(sscanf(words[3], "%d", &c) == 1))//check if the line has at least 4 words, and parse the second, third and fourth words as integers, store them in a, b and c, return false if not
                return false;
            if (a < 1 || a > NUM_FLOORS || b < 1 || b > ROOMS_PER_FLOOR)//check if the parsed integers are within the valid range, return false if not 
                return false;
            if (c < 0 || c > MAX_ENTITIES_PER_ROOM || n != 4 + c)//check if the parsed integer is within the valid range, and check if the number of words in the line matches the expected number of entities in the room, return false if not 
                return false;
            for (int i = 0; i < c; i++) 
            {
                if (words[4 + i][1] != '\0')//check if the entity is a single character, return false if not 
                    return false;
                tRooms[a - 1][b - 1][i] = words[4 + i][0];}//store the entity in the temporary 3D array tRooms, a - 1 and b - 1 are used to convert from 1-based to 0-based indexing
            tCounts[a - 1][b - 1] = c;//store the number of entities in the temporary 2D array tCounts, a - 1 and b - 1 are used to convert from 1-based to 0-based indexing
            roomSeen[a - 1][b - 1] = true;}//mark the room as seen in the temporary 2D array roomSeen, a - 1 and b - 1 are used to convert from 1-based to 0-based indexing
        else 
        {
            return false;}}//return false if the first word in the line is not recognized, indicating a malformed file
        
    if (!(gotPlayer && gotEnergy && gotTime && gotScore && gotTrips && gotInv && gotObj))//check if all required game state variables have been read from the file, return false if not
        return false;
    for (int f = 0; f < NUM_FLOORS; f++)//check if all rooms have been seen, return false if not
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            if (!roomSeen[f][r]) 
                return false;

    // Commit
    playerFloor = tFloor;//commit the temporary variable to the actual game state variable  
    playerRoom = tRoom;//commit the temporary variable to the actual game state variable
    energy = tEnergy;  time = tTime;  score = tScore;//commit the temporary variables to the actual game state variables
    emergencyTripsLeft = tTrips;//commit the temporary variable to the actual game state variable
    inventoryCount = tInvCount;//commit the temporary variable to the actual game state variable
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) 
        inventory[i] = tInv[i];//commit the temporary array to the actual game state array
    for (int i = 0; i < NUM_OBJECTIVES; i++) 
        objectives[i] = tObj[i];//commit the temporary array to the actual game state array
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) 
        {
            entityCounts[f][r] = tCounts[f][r];//commit the temporary 2D array to the actual game state 2D array
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) 
            {
                roomEntities[f][r][e] = tRooms[f][r][e];}}}//commit the temporary 3D array to the actual game state 3D array
    return true;}//return true to indicate that the game state has been loaded successfully

void writeGameSummaryReport(const char* filename, int score, int remainingEnergy, int remainingTime, const bool objectives[NUM_OBJECTIVES], bool victory) 
//write a game summary report to a file, declared in logger.h
{
    ofstream out(filename);//open the file for writing
    if (!out)//check if the file was opened successfully
    {
        cout<< "Warning: could not write " << filename << " (does the out/ folder exist?)\n";
        return;}

    out << "THE LAST TRAIN - GAME SUMMARY\n";//write the game summary title to the file
    out << "=============================\n";//write a separator line to the file
    out << "Result           : " << (victory ? "VICTORY" : "DEFEAT") << "\n";//write the result of the game to the file, victory is a boolean variable defined in state.h, true if the player won, false if the player lost 
    if (victory) 
        out << "Reason           : Train prepared and boarded\n";//write the reason for victory to the file
    else if (remainingEnergy <= 0) 
        out << "Reason           : Energy depleted\n";//write the reason for defeat to the file
    else if (remainingTime <= 0)
        out << "Reason           : Time depleted\n";//write the reason for defeat to the file
    else 
        out << "Reason           : Mission abandoned\n";//write the reason for defeat to the file
    out << "Final score      : " << score << " / " << MAX_SCORE << "\n";//write the final score to the file, MAX_SCORE is defined in config.h
    out << "Remaining energy : " << remainingEnergy << "\n";//write the remaining energy to the file
    out << "Remaining time   : " << remainingTime << "\n";//write the remaining time to the file
    out << "\nObjective checklist:\n";//write the objective checklist title to the file
    for (int i = 0; i < NUM_OBJECTIVES; i++) 
    {
        if (i == OBJ_MISSION_FAILED) //skip the mission failed objective, as it is not relevant to the checklist
            continue;
        out << "  [" << (objectives[i] ? 'x' : ' ') << "] " << OBJECTIVE_NAMES[i] << "\n";}//write the objective checklist to the file, objectives is an array defined in state.h, OBJECTIVE_NAMES is an array defined in logger.cpp, true if the objective is completed, false if not
    int done = 0, total = 0;//initialize counters for completed objectives and total objectives
    for (int i = 0; i < NUM_OBJECTIVES; i++) 
    {
        if (i == OBJ_MISSION_FAILED)//skip the mission failed objective, as it is not relevant to the checklist 
            continue;
        total++;//increment the total objectives counter
        if (objectives[i])//increment the completed objectives counter if the objective is completed 
            done++;
    }
    out << "\nSession audit:\n";//write the session audit title to the file
    out << "  Objectives done  : " << done << " / " << total << "\n";//write the number of completed objectives and total objectives to the file
}

