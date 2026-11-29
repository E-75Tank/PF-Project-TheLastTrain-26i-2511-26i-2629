<<<<<<< HEAD

#include "util.h"
#include<iostream>
using namespace std;

=======
#include "util.h"
#include<iostream>
using namespace std;

// Primitive helper utilities, clamping, and screen control
>>>>>>> c2e04de7f7209a3a8231147bdad28b1d65e8b556
static bool space_char(char a)
{
    return a==' ' || a=='\t' || a=='\r' || a=='\n';
}


int clampInt(int val, int minVal, int maxVal)
{
    if(val<minVal)
    {
        return minVal;
    }
    else if(val>maxVal)
    {
        return maxVal;
    }
    else
    {
        return val;
    }

}


void trimWhitespace(char* str)
{
    //here i mention If there is no letter or word then stop the game
    if(str==nullptr)
    {
        return;
    }

    //here i find he total lenght of word
    int length=0;
    while(str[length]!='\0')
    {
        length++;
    }

    //  finding the space that are at the end of the sentence
    int end=length;
    while(end>0 && space_char(str[end-1]))
    {
        end-=1;
    }

    // finding the space that are at the start of the sentence
    int start=0;
    while(start<end && space_char(str[start]))
    {
        start+=1;
    }

    /*now we have the start and the end of the word letter such as '  hi  ' or sentence letter "   i am asim   "
    like For the '  hi  ' we have the end letter is at 3 index and start letter is at index 2 */

    // now i willl use For loop to terminate spaces that start from the start and the end point.
    // here i will move the letter in the same array
    int size=0;
    for(int i=start;i<end;i++)
    {
       str[size]=str[i];
       size++;

    }
    //jus for putting /0 in the last index
    str[size]='\0';
}


bool stringEquals(const char* a, const char* b)
{
    if(a==nullptr || b==nullptr)
    {
        return false;
    }
    int i=0;
    for(;a[i]!='\0' && b[i]!='\0';i++)
    {
        //now here i am jus comparing the two words the one is typed by the user and the other is defined in the game
        if(a[i]!=b[i])
        {
            return false;
        }
        
    }
   // here i use Return just For the checking thet both \0 are end at equal index
    return a[i]==b[i];
}

void printHeader(const char* title)
{
    cout<<"\n=====================================================================\n";
    cout<<"                        "<<title<<"\n";
    cout<<"\n=====================================================================\n";
}

//This func is just use to clear the screen  where as \\033[2J etc is a secret terminal code it not show on the terminal ,terminal just understand this command.
//after typing the clear command the screen gets clean
void clearScreen()
{
    cout<<"\033[2J\033[H";
}


