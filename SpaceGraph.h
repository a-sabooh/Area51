// ============================================================
// SpaceGraph.h  -  Module 6: Airspace Network (Member 3)
// Weighted, undirected graph. Sectors (and runways) are vertices,
// corridors are edges. Edge weight = travel time (ticks).
// Two representations are kept in sync:
//   1. Adjacency list  (linked nodes)      -> used for traversal
//   2. Adjacency matrix (2D dynamic array) -> O(1) weight lookup
// No STL containers: everything is allocated with new/delete.
// ============================================================
#ifndef SPACEGRAPH_H
#define SPACEGRAPH_H

#include <string>
#include "Types.h"

// getWeight() returns this when there is no corridor, or it is disabled.
const int NO_EDGE = -1;

// One node of a sector's adjacency list (one corridor leaving the sector).
struct AdjNode {
    int      to;        // index of the neighbouring sector
    int      weight;    // travel time of the corridor
    bool     enabled;   // false while a cyber attack has disabled it
    AdjNode* next;
    AdjNode(int t, int w) : to(t), weight(w), enabled(true), next(nullptr) {}
};

class SpaceGraph {
private:
    int          sectorCount;   // sectors currently in the graph
    int          capacity;      // size of the arrays below
    std::string* names;         // names[i]    = name of sector i
    AdjNode** adjHead;       // adjHead[i]  = first corridor of sector i
    int** matrix;        // matrix[i][j] = weight, or NO_EDGE

    // memory management
    void allocate(int cap);     // create empty arrays of size cap
    void freeAll();             // delete every node and array
    void grow();                // double the capacity, keep the data

    // helpers
    bool     validIndex(int i) const;
    int      exactIndex(const std::string& name) const; // case-insensitive
    AdjNode* findNode(int from, int to) const;
    void     appendNode(int from, int to, int weight);

    // not copyable (the graph owns raw pointers)
    SpaceGraph(const SpaceGraph&) = delete;
    SpaceGraph& operator=(const SpaceGraph&) = delete;

public:
    SpaceGraph();
    ~SpaceGraph();

    // ----- required by the manual (Module 6) -----
    int  addSector(const std::string& name);                    // -> index
    void addCorridor(const std::string& from, const std::string& to,
        int weightSeconds);                        // both reps
    int  getWeight(int from, int to);                           // matrix, O(1)
    void displayAdjacencyList();
    void displayAdjacencyMatrix();
    int  getSectorCount();
    bool loadAirspace(const std::string& filename);             // airspace.txt

    // ----- [integration] used by Modules 7, 8, 9 and ThreatManager -----
    int  indexOf(const std::string& name);                      // -1 if none
    std::string nameOf(int index);                              // "" if invalid
    void disableCorridor(int from, int to);                     // cyber event
    void enableCorridor(int from, int to);
    bool isRunway(int index);
    bool isEmergencyRunway(int index);                          // 09 and 12

    // Copies the ENABLED neighbours of sector v into outTo[] (and their
    // weights into outWeight[], which may be nullptr). Writes at most
    // maxCount entries and returns how many it wrote.
    int  getNeighbors(int v, int* outTo, int* outWeight, int maxCount);

    // Empty the graph (new game) / build the built-in sample network
    // (used when airspace.txt is missing, and by the test driver).
    void reset();
    void loadDefaultAirspace();
};

#endif // SPACEGRAPH_H