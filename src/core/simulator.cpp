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

static const char* SAVE_PATH="./out/savegame.txt";//this is for the game to store and then load.
static const char* SUMMARY_PATH="./out/game_summary.txt";//this is for report of game to show like victory or loose.
static const int MAX_WORDS=6;//this is for that user put maximum 6 word.more than 6 will be neglected.
 
//this all the variable are not declare in the config.h so that why we declare it her because it is used in the simulator.
static const int MAX_SCORE=520;//max score
static const int INITIAL_EMERGENCY_TRIPS=3;//this granted at the start so the user can use it for the lift no 2      
static const int TRAIN_FLOOR=5;//this is the train floor
static const int TRAIN_ROOM=2;//also this the train room on the 5th floor
static const char CONN_STAIR='S';/*config.h header difine the connection of the right left like door ,window
but didn't define the vertical connection so that why we declare it here.*/
static const char CONN_LIFT1='1';
static const char CONN_LIFT2='2';

//
static const char* ROOM_NAMES[NUM_FLOORS][ROOMS_PER_FLOOR]={{"Entrance Lobby","Reception","Waiting Area","Utility Room"},
{"Lounge","Archive","Lab","Meeting Room"},{"Stairwell Annex","Security Vestibule","Animal Room","Control Room"},
{"First Aid Station","Medical Room","Maintenance Corridor","Office"},{"Security Room","Train Boarding Platform","Storage Room","Observation Deck"}};

//here i make the function that helps in the function that mention in the header file.
static void printRoomTag(int floor,int room)
{
    //this is just for the floor no and the room no and also the room name like f1-R2 reception.
    cout<<"F"<<floor<<"-R"<<room<<"("<<ROOM_NAMES[floor-1][room-1]<<")";
}

//this funtion is just for checking that this entity is in the room?
static bool entityInRoom(const char* entities,int entityCount,char symbol)
{
    for(int i=0;i<entityCount;i++)
    {
        if(entities[i]==symbol)
        {
            return true;
        }
    }
         return false;
}

//this for the to take the entity from the room like * and the remove it from the entiies list. 
static bool takeEntityFromRoom(char* entities,int& entityCount,char symbol) 
{
    for(int i=0;i<entityCount;i++)
    {
        if(entities[i]==symbol)
        {
            for(int j=i;j<entityCount-1;j++)//this loop is for to fill the space of the taken one entity
            {
                 entities[j] = entities[j + 1];
                 entityCount--;
            }
                 entities[entityCount] = ENT_NONE;//this for the last array index to make it empty.
                 return true;
        }
    }
    return false;
}


static const char* connectionName(char conn)
{
    if(conn==CONN_DOOR)
    {
        return"door";
    }
    else if(conn==CONN_WINDOW)
    {
        return"window";
    }
    else if(conn==CONN_LOCKED_DOOR)
    {
        return"locked door";
    }
    else if(conn==CONN_STAIR)
    {
        return "stairs";
    }
    else if(conn==CONN_LIFT1)
    {
        return"Lift 1";
    }
    else if(conn==CONN_LIFT2)
    {
        return"Lift 2";
    }
    else
    {
        return "no passage";
    }
}


//this is for the cost of using the connection in time and the energy
static void connectionCost(char conn,int& deltaEnergy,int& deltaTime)
{
    if(conn==CONN_WINDOW)
    {
        deltaEnergy=COST_MOVE_WINDOW_ENERGY;//-3
        deltaTime=COST_MOVE_WINDOW_TIME;//-2
    }
    else if(conn==CONN_LIFT1||conn==CONN_LIFT2)//because the lifts have same cost
    {
        deltaEnergy=COST_MOVE_LIFT_ENERGY; //-4
        deltaTime=COST_MOVE_LIFT_TIME; //-3
    }
    else
    {
        deltaEnergy=COST_MOVE_ORDINARY_ENERGY;//-2(door,locked door,stairs)
        deltaTime=COST_MOVE_ORDINARY_TIME;//-1
    }
}



static char itemFromWord(char* word)
{
    if(word[0]!='\0' && word[1]=='\0')
    {
        return word[0];
    }
    for(int i=0;word[i]!='\0';i++)//tis loop is to covert upper case into lower case.
    {
        word[i] = static_cast<char>(tolower(word[i]));
    }
    if(stringEquals(word,"key") || stringEquals(word, "masterkey"))
    {
          return ENT_MASTER_KEY;
    }
    if(stringEquals(word,"pack") || stringEquals(word, "energy"))
    {
        return ENT_ENERGY_PACK;
    }
    if(stringEquals(word,"toolkit")) 
    {
        return ENT_EMERGENCY_TOOLKIT;
    }
    if(stringEquals(word,"fuse"))
    {
        return ENT_FUSE;
    }
    if(stringEquals(word,"pass") || stringEquals(word, "liftpass"))
    {
          return ENT_LIFT_PASS;
    }
    if(stringEquals(word,"kit") || stringEquals(word, "medkit")) 
    {
        return ENT_MEDICAL_KIT;
    }
    if(stringEquals(word,"card")) 
    {
        return ENT_EMERGENCY_CARD;
    }
    if(stringEquals(word,"carrier")) 
    {
        return ENT_CAT_CARRIER;
    }
    if(stringEquals(word,"token"))
    {
        return ENT_OBSERVATION_TOKEN;
    }
    if(stringEquals(word,"trainkey") || stringEquals(word, "cabinet")) 
    {
        return ENT_CABINET_TRAIN_KEY;
    }
    return ENT_NONE;
}

