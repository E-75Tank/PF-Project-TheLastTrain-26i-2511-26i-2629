#include "level.h"
#include "util.h"

// Modular implementation using primitive arrays for map parsing and verification
bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    // Initialize entity counts to zero
    for (int floor = 0; floor < NUM_FLOORS; ++floor) {
        for (int room = 0; room < ROOMS_PER_FLOOR; ++room) {
            entityCounts[floor][room] = 0;
        }
    }

    // Open the file for reading
    FILE* file = fopen(filename, "r");
    if (!file) {
        return false; // File could not be opened
    }

    // Read horizontal connections
    for (int floor = 0; floor < NUM_FLOORS; ++floor) {
        for (int room = 0; room < ROOMS_PER_FLOOR - 1; ++room) {
            if (fscanf(file, " %c", &horizontalConn[floor][room]) != 1) {
                fclose(file);
                return false; // Error reading horizontal connection
            }
        }
    }

    // Read room entities
    for (int floor = 0; floor < NUM_FLOORS; ++floor) {
        for (int room = 0; room < ROOMS_PER_FLOOR; ++room) {
            int count = 0;
            while (count < MAX_ENTITIES_PER_ROOM && fscanf(file, " %c", &roomEntities[floor][room][count]) == 1) {
                count++;
            }
            entityCounts[floor][room] = count;
        }
    }

    fclose(file);
    return true; // Successfully loaded the building map
}