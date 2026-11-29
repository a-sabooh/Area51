// ============================================================
// RouteFinder.h  -  Module 8: Fastest Intercept Route (Member 3)
// Dijkstra's algorithm on the airspace graph (SpaceGraph, Module 6).
//   - neighbours come from the adjacency list (getNeighbors)
//   - edge weights come from the adjacency matrix (getWeight, O(1))
//   - priority selection uses its own min-heap (private, RouteFinder.cpp)
//   - the route is rebuilt by walking parent pointers back from the goal
// Corridors disabled by a cyber attack are skipped automatically.
// Route is the struct from Types.h (sectors in order + total cost).
// ============================================================
#ifndef ROUTEFINDER_H
#define ROUTEFINDER_H

#include <string>
#include "Types.h"
#include "SpaceGraph.h"

class RouteFinder {
private:
    SpaceGraph* graph;

    // Dijkstra from source. Fills dist[] (shortest known travel time,
    // a huge number if unreachable) and parent[] (previous sector on the
    // shortest path, -1 for none). Arrays must hold getSectorCount() ints.
    void  runDijkstra(int source, int* dist, int* parent);

    // Walks parent[] back from dest to source and fills a Route.
    Route buildRoute(int source, int dest, const int* dist, const int* parent);

    static Route emptyRoute();                 // valid = false, length = 0

public:
    RouteFinder(SpaceGraph* g);

    // Fastest route from a sector to a runway. route.valid is false when
    // a name is unknown, the destination is not a runway, no path exists
    // (e.g. corridors disabled), or the path is longer than MAX_ROUTE_LEN.
    Route findFastestRoute(const std::string& sourceSector,
        const std::string& destinationRunway);

    // [integration] Fastest route to whichever emergency runway (09 or 12)
    // is closest. Used for emergency dispatch / rerouting.
    Route findNearestEmergencyRoute(const std::string& sourceSector);

    // Prints the sector sequence with the cost of each leg and the total.
    void  printRoute(const Route& route);
};

#endif // ROUTEFINDER_H
