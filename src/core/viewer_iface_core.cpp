#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include<iostream>
using namespace std;


// Terminal UI and dashboard rendering using primitive parameters

//maximum score 
static const int MAX_SCORE=520;
//for room name i use the 2D arry
// NUM_FLOORS=5;
//ROOMS_PER_FLOOR=4;
static const char* ROOM_NAMES[NUM_FLOORS][ROOMS_PER_FLOOR]=
{{"Entrance Lobby","Reception","Waiting Area","Utility Room"},{"Lounge","Archive","Lab","Meeting Room"},
{"Stairwell Annex","Security Vestibule","Animal Room","Control Room"},{"First Aid Station","Medical Room","Maintenance Corridor","Office"},
{"Security Room","Train Boarding Platform","Storage Room","Observation Deck"}};

//now making  the 1D array for all the objects like keys and password in rooms like 4,2 and 7etc
// NUM_OBJECTIVES=16;
static const char* OBJECTIVE_NAMES[NUM_OBJECTIVES]={"Master Key collected","Clue digit 4 found","Clue digit 2 found",
"Clue digit 7 found","Cabinet unlocked (code 427)","Train Key acquired","Fuse collected","Fuse installed at Control Panel",
"Lift Pass collected","Lift 2 operational","Passenger rescued","Cat Carrier collected","Cat secured","Train prepared",
"Train boarded - mission won","Mission failed"};


//for to show that how much life you have left etc for this we will the separate funtion called healthbar
static void healthbar(int val,int max_val)
{
    const int width=10;
    int life;
    if(max_val>0)
    {
        life=(val*width)/max_val;
    }
    else
    {
        life=0;
    }
// making the life in between 0-10
    if(life<0)
    {
        life=0;
    }
    if(life>width)
    {
        life=width;
    }

    //for making the healthbar like [*******....]we have to use this like
    cout<<"[";
    for(int i=0;i<width;i++)
    {
        if(i<life)//like i=0,1,2,3,4 and life=5 then it prints "*",but when i=5,6,7,8,9 and life=5 then it prints "."
        {
            cout<<"*";
        }
        else
        {
           cout<<".";
        }
    }
    cout<<"]"<<val<<"/"<<max_val ;
}

//THIS FUNC SHOW THE DASHBOARD OR MENU LIKE HOW MUCH ENERGY LEFT ,TIME LEFT ETC.
void renderDashboard(int playerFloor,int playerRoom,int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
    cout<<"\n******************************************************\n";
    //in next line ROOM_NAMES[playerFloor-1][playerRoom-1] the room and floor start from the 1 but the array index starts fron zero.
    cout<<"LOCATION : F"<<playerFloor<<"-R"<<playerRoom<<" "<<ROOM_NAMES[playerFloor-1][playerRoom-1]<<endl;
    cout<<"ENERGY  :  ";
    healthbar(energy,MAX_ENERGY);//I TOOK IT SEPARATE BC HELTHBAR IS VOID FUNC SO THATS WHY WE CANT USE COUT FOR THIS.
    cout<<endl;
    cout<<"TIME  : ";
    healthbar(time,MAX_TIME);
    cout<<endl;
    cout<<"SCORE  : "<<score<<"/"<<MAX_SCORE<<endl;
    cout<<"EMERGENCY TRIPS  : "<<emergencyTripsLeft<<endl;
    cout<<"INVENTORY(bag)  : ";
    if(inventoryCount==0)
    {
        cout<<"[Empty(0)]";
    }
    else
    {
        for(int i=0;i<inventoryCount;i++)//where inventoryCount is tell how many thing we have left in the bag.
        {
           
            
                //getEntityName(inventory[i] function is for the name of the particular componenet like key etc
                //inventory give us the symbol of the (<) master key,("(")lift pass etc.
                cout<<inventory[i]<<" "<<getEntityName(inventory[i])<<", ";
            
        }
    }
    cout<<endl;
    cout<<"*******************************************************\n";
}

//in this function we will know that what is in the room.
void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    cout<<"Room F"<<floor<<"-R"<<room<<"("<<ROOM_NAMES[floor-1][room-1]<<"): "<<endl;
    if(entityCount==0)
    {
        cout<<"Nothing,The room is empty."<<endl;
    }
    else
    {
        for(int i=0;i<entityCount;i++)
        {
            char symbol=roomEntities[floor-1][room-1][i];
            cout<<symbol<<" "<<getEntityName(symbol)<<endl;
        }
    }
}


void renderAsciiBuilding(int playerFloor,int playerRoom)
{
    //The connectors come from data/building.txt, the same file the game loads at launch.
    char horizontalConnect[NUM_FLOORS][ROOMS_PER_FLOOR-1];//[ROOMS_PER_FLOOR-1]the -1 is because that there is 4 room and and have three way to connects.
    char mapEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int mapCounts[NUM_FLOORS][ROOMS_PER_FLOOR];
    if (loadBuildingMap("data/building.txt",horizontalConnect,mapEntities,mapCounts)==false)
    {
        cout<<"Could not read data/building.txt to draw the map."<<endl;
        return;
    }
    cout<<endl;
   

    //for mentionning the room and floor that u rae in.
    for(int i=NUM_FLOORS;i>=1;i--)//i is for the floor
    //the reason of i=NUM_FLOORS is thatwe have to go in order and the 1st floor in the end bottom so that's why the top is start from 5th floor.
    {
        cout<<" ";
        for(int j=1;j<=ROOMS_PER_FLOOR;j++)//j for the rooms
        {
            if(i==playerFloor && j==playerRoom)
            {
                cout<<"["<<"F"<<i<<"-R"<<j<<"]";
            }
            else
            {
                cout<<" "<<"F"<<i<<"-R"<<j<<" ";// iuse the space so the map built in beautiful order.
            }
            if(j<ROOMS_PER_FLOOR)
            {
                cout<<" "<<horizontalConnect[i-1][j-1]<<" ";
            }
        }
        cout<<endl;

    }
    cout<<endl;
    cout<<"D door  W window  L locked door  # wall  [...] you are here"<<endl;
    cout<<"Stairs : F1-R1<->F2-R1, F2-R1<->F3-R1, F4-R1<->F5-R1"<<endl;
    cout<<"Lift 1 : floors 1<->2, rooms R2/R3"<<endl;
    cout<<"Lift 2 : F2-R4, F4-R4, F5-R4 (skips floor 3)"<<endl;
}



void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    cout<<"\n Objectives \n";
    for(int i=0;i<NUM_OBJECTIVES;i++)
    {
        if(i==OBJ_MISSION_FAILED)//15 index is that so we can't tick it because it is for the lose info. 
        {
            continue;//so that's why we skip it
        }
        if(objectives[i]==true)
        {
            //goal is done mean tick it
            cout<<" [x] "<< OBJECTIVE_NAMES[i]<<endl;//this is for the name
        }
        else
        {
            //goal is not done yet mean empty box
            cout<<" [ ] "<< OBJECTIVE_NAMES[i]<<endl;
        }
    }
}
