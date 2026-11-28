#include "switches.h"
#include "util.h"
#include "physics.h"
#include<iostream>
using namespace std;

// Door lock mechanics, lifts, and cabinet verification without structures

static const char cabinet_code[]="427";
bool canUseLift1(int fromFloor, int toFloor)
{
    //as we know that the lift is start from 1st floor and go to the second floor
    return((fromFloor==1 && toFloor==2)||(fromFloor==2 && toFloor==1));
}


bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft)
{
    bool from_go=(fromFloor==2 || fromFloor==4 || fromFloor==5);
    bool to_go=(toFloor==2 || toFloor==4 || toFloor==5);
    //if the user type the same floor where he want to go and where from he want go then we use fromFLOOR==TOfloor
    if(from_go==false || to_go==false || fromFloor==toFloor)
    {
        return false;
    }
    //for the lift2operational in function i take it as a bool so
    if(lift2Operational==true || emergencyTripsLeft>0)
    {
        return true;
    }
    else
    {
        return false;
    }

}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount)
{
    //here i use fuction from the physics.cpp to fint the master key in the bag
    return hasItem(inventory,inventoryCount,ENT_MASTER_KEY);
}


bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES],int& score)
{
    if(objectives[OBJ_FUSE_INSTALLED]==true)
    {
        //becase the fuse is already installed so that why we cant change it and give return statement
        return false;
    }
// if the fuse is not in the bag where removeitem is the function which is use in the physics.cpp tht try remove the item from the bag
    if(removeItem(inventory, inventoryCount, ENT_FUSE)==false) 
    {
        return false;
    }

     objectives[OBJ_FUSE_INSTALLED]=true;
     //score install fuse from cnfig.h
     //applyscoreDelta taken from the physics .cpp
     applyScoreDelta(score,SCORE_INSTALL_FUSE);//it will give it 20 points applyScoreDelta we take it from the physics .cpp and also take SCORE_INSTALL_FUSE from config.h
     objectives[OBJ_LIFT2_ACTIVE]=objectives[OBJ_FUSE_INSTALLED]&&objectives[OBJ_LIFT_PASS];//this func tell us that lift 2 is active  cause fuse is installed and the && the lift is also pass
    //if everything works then tell the game that Yes or return true and this true false go to the simulator 
    return true;
     
}


bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES])
{
    //now we make a bool and store all the 427 password clues
    bool clues=objectives[OBJ_CLUE_4] && objectives[OBJ_CLUE_2] && objectives[OBJ_CLUE_7];
    if(clues==true && stringEquals(enteredCode,cabinet_code)==true)
    {
        return true;
    }
    else 
    {
        return false;
    }
   
}