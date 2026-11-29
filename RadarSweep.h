
// ============================================================
// RadarSweep.h  -  Module 7: Radar Sweep (Member 3)
// BFS and DFS over the airspace graph (SpaceGraph, Module 6).
// BFS uses its own circular queue, DFS uses its own linked stack
// (both defined privately in RadarSweep.cpp, nothing shared).
// Corridors disabled by a cyber attack are skipped automatically,
// because SpaceGraph::getNeighbors() only returns enabled ones.
// ============================================================
#ifndef RADARSWEEP_H
#define RADARSWEEP_H

#include <string>
#include "Types.h"
#include "SpaceGraph.h"

class RadarSweep {
private:
    SpaceGraph* graph;

    // Core BFS. Fills dist[] (hops from source, -1 = not reached),
    // parent[] (previous sector on the path, -1 for none) and order[]
    // (sectors in the order they were visited). Arrays must hold
    // getSectorCount() ints. Returns how many sectors were reached.
    int runBFS(int source, int* dist, int* parent, int* order);

public:
    RadarSweep(SpaceGraph* g);

    // Prints the sweep level by level and the sectors within 2 hops.
    // Returns the number of sectors visited (0 for an unknown sector).
    int  bfsFrom(const std::string& sourceSector);

    // Prints the depth-first visiting order.
    // Returns the number of sectors visited (0 for an unknown sector).
    int  dfsFrom(const std::string& sourceSector);

    // True if a path of enabled corridors joins the two sectors.
    bool isReachable(const std::string& from, const std::string& to);

    // BFS from the Control Tower to the flight's last known sector.
    // Prints the path. True = flight located, false = not found.
    bool searchMissingFlight(const std::string& lastKnownSector);
};

#endif // RADARSWEEP_H