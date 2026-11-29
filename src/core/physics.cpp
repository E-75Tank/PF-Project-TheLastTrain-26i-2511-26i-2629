#include "physics.h"
#include "util.h"
#include "switches.h"
#include<iostream>
using namespace std;

// Movement validation and resource adjustments without structures

//there is no Vertical-link type declared in the state.h between the floors,so thats why we make in this file they are used only in this file
static const char CONN_STAIR='S';//coonection through satirecaase 
static const char CONN_LIFT1='1';//coonection through lift 1 from floor1 to 2
static const char CONN_LIFT2='2';//coonection through lift 2(floor2,4and 5 used it)

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType)
{
    outConnType = CONN_NONE;
    if(fromF<1 || fromF>NUM_FLOORS || toF<1 || toF>NUM_FLOORS)
    {
        return false;
    }
    if(fromR<1 || fromR>ROOMS_PER_FLOOR || toR<1 || toR>ROOMS_PER_FLOOR)//if room is > than no of room false
    {
         return false;
    }
    if(fromF==toF && fromR==toR)//mean that user want to go to the same floor in which he is currently now.
    {
        return false;
    }

    //if the floor where he stand and the floor where he wnt to go is same then
    if(fromF==toF)//but he want to go to the next room
    {
        int roomDiff;//roomDiff is the distance between the two rooms
        if(fromR>toR)
        {
            roomDiff=fromR-toR;
        }
        else
        {
            roomDiff=toR-fromR;
        }
        if(roomDiff!=1)//only the room right next to him can be reached on the same floor
        {
            return false;
        }
        int left;//left is simply the smaller room number of the two rooms
        if(fromR<toR)
        {
            left=fromR;
        }
        else
        {
            left=toR;
        }

        char a=horizontalConn[fromF-1][left-1];//the row of horizontalConn is the floor, not the room
        outConnType=a;

        //comparing the a with the connection types such as D W etc
        if(a==CONN_DOOR || a==CONN_WINDOW || a==CONN_LOCKED_DOOR)
        {
             return true;//there is a connection.
        }
        else
        {
            return false; //there is no connection.
        }
    }

    //the floors are different here, so only stairs and lifts can connect the rooms

    //Staircases S1 (F1-R1<->F2-R1),S2 (F2-R1<->F3-R1),S3 (F4-R1<->F5-R1) but there is no staircase for f3 to f4
    if(fromR==1 && toR==1)
    {
        if((fromF==1 && toF==2) || (fromF==2 && toF==1) || (fromF==2 && toF==3) || (fromF==3 && toF==2) || (fromF==4 && toF==5) || (fromF==5 && toF==4))
        {
            outConnType=CONN_STAIR;
            return true;
        }
    }

    // Lift1:shift between rooms 2 and 3 on floors 1 and 2
    if(fromR>=2 && fromR<=3 && toR>=2 && toR<=3)
    {
        if((fromF==1 && toF==2) || (fromF==2 && toF==1))
        {
            outConnType=CONN_LIFT1;
            return true;
        }
    }
    //Lift2= room 4 on floors 2,4 and 5 but i cant stop on the third floor
    if (fromR==4 && toR==4 && (fromF==2 || fromF==4 || fromF==5) && (toF==2 || toF==4 || toF==5)) 
    {
        outConnType=CONN_LIFT2;
        return true;
    }

    return false;
}


bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational)
{
    if(connType==CONN_DOOR || connType==CONN_WINDOW ||connType==CONN_STAIR)
    {
          return true;
        //because door,window and stair is always open
    }

    else if(connType==CONN_LOCKED_DOOR)//if the door is lock
    {
        return unlockFloor3Door(inventory, inventoryCount);
        //this func will ask or check the key in the bag and this for the lock door
    }

    else if(connType==CONN_LIFT1)
    {//there are only two floor in which lift1 is operates f1 and f2
          int fromFloor;
        if(targetFloor==1)
        {
            fromFloor=2;
        } 
        else 
        {
             fromFloor=1;
        }
        if(targetRoom==2 || targetRoom==3)
        {
            return canUseLift1(fromFloor, targetFloor);
        }
        else
        {
            return false;
        }
    }

    else if(connType==CONN_LIFT2)//for lift 2
    {
        int fromFloor;//from which flooor is unknown so thats why we use it
        if(targetFloor==2)
        {
            fromFloor=4;
        }
        else
        {
            fromFloor=2;
        }

        if (targetRoom==4)
        {
            return canUseLift2(fromFloor, targetFloor, lift2Operational, emergencyTripsLeft);
        }
        else
        {
            return false;
        }
    }
    else
    {
        return false;//if there is any wall or no way
    }
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime)
{
    energy=clampInt(energy+deltaEnergy,0,MAX_ENERGY);//deltaenergy is show how much change in enegy it can be -6 and +20
    time=clampInt(time+deltaTime,0,MAX_TIME);//this enerydelta ass and subtrct the current energy and time.
}//where 0 is the minimum energy nad time and 100 is the maximum

void applyScoreDelta(int& score, int deltaScore)//here again the deltascore is the change in score so it can be score=20+12.
{
    score+=deltaScore;
    if(score<0)
    {
        score=0;
    }
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol)
{       //this func is just for checking that this thing is in my bag 
    for(int i=0;i<inventoryCount;i++)//this is the loop for checking one by one
    {
        if(inventory[i]==itemSymbol)
        {
            return true;
        }
    }//if the thing that we want to fint is not in the bag then return false
    return false;
}



bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{    //this fun is for the addition of new item in the bag
    if(inventoryCount>=MAX_INVENTORY_CAPACITY)//this is codition that the is the bag is full if full the return false because no more addition
    {
        return false;
    }

    inventory[inventoryCount]=itemSymbol;
    inventoryCount=inventoryCount+1;
    return true;
}


bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{      //also this is for the removing the item from the bag
    for(int i=0;i<inventoryCount;i++)
    {
        if(inventory[i]==itemSymbol)
        {
            for(int j=i;j<inventoryCount-1;j++)//this loop is just fill the gap of the thing that  get out from the bagim44
            {
                inventory[j]=inventory[j+1];
                inventoryCount--;
                return true;
            }
        }
    }
    return false;
}















