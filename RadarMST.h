#pragma once
// ============================================================
// RadarMST.h  -  Module 9: Minimum Radar Coverage (Member 3)
// Prim's Minimum Spanning Tree over SpaceGraph (Module 6).
// Uses a custom array-based Min-Heap (no STL containers) to
// greedily expand minimum-cost radar coverage from Control Tower.
// ============================================================
#ifndef RADARMST_H
#define RADARMST_H

#include <string>
#include "Types.h"
#include "SpaceGraph.h"

struct MSTEdge {
    int u;
    int v;
    int weight;
};

class RadarMST {
private:
    SpaceGraph* graph;
    MSTEdge* mstEdges;
    int         mstEdgeCount;
    int         totalCost;
    bool        computed;
    bool        isConnected;

    void clearMST();

    // true if corridor u - v is one of the selected MST corridors
    bool isTreeEdge(int u, int v) const;

    // Cycle property: every corridor outside the tree must cost at least as
    // much as every tree corridor on the cycle it would close.
    bool checkMinimality();

    RadarMST(const RadarMST&) = delete;
    RadarMST& operator=(const RadarMST&) = delete;

public:
    RadarMST(SpaceGraph* g);
    ~RadarMST();

    // Runs Prim's algorithm using a custom Min-Heap on SpaceGraph
    void computeMST();

    // Recomputes the MST for the CURRENT airspace (so corridors disabled by
    // a cyber attack are respected), then prints corridors and total cost.
    void displayMST();

    // Recomputes the MST for the current airspace, then
    //  1. removes each MST edge one by one and checks the tree falls apart,
    //  2. proves minimality with the cycle property (see checkMinimality).
    // True only if both checks pass.
    bool verifyConnectivity();

    // Results of the last computeMST()
    int getEdgeCount();
    int getTotalCost();
};

#endif // RADARMST_H