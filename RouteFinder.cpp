// ============================================================
// RouteFinder.cpp  -  Module 8: Fastest Intercept Route 
// ============================================================
#include "RouteFinder.h"
#include <iostream>

using namespace std;

static const int ROUTE_INF = 1000000000;

// Helper classes below are private to this file (unnamed namespace), so their
// names cannot clash with same-named classes in other members' files.
namespace {

    // ------------------------------------------------------------
    // Custom min-heap for Dijkstra, keyed by shortest-distance-so-far.
    // Array based: children of i are 2i+1 and 2i+2, parent is (i-1)/2.
    // Instead of a decrease-key operation we push a new entry whenever a
    // shorter distance is found; old entries are skipped when popped.
    // So the array can hold more entries than sectors, and it grows.
    // ------------------------------------------------------------
    struct HeapEntry {
        int vertex;      // sector index
        int dist;        // distance when this entry was pushed
    };

    class MinHeap {
    private:
        HeapEntry* data;
        int        capacity;
        int        size;

        MinHeap(const MinHeap&) = delete;
        MinHeap& operator=(const MinHeap&) = delete;

        // a comes before b if it is closer; ties broken by sector index so
        // the result does not depend on insertion order
        static bool before(const HeapEntry& a, const HeapEntry& b) {
            if (a.dist != b.dist) return a.dist < b.dist;
            return a.vertex < b.vertex;
        }

        void grow() {
            int newCap = capacity * 2;
            HeapEntry* bigger = new HeapEntry[newCap];
            for (int i = 0; i < size; i++) bigger[i] = data[i];
            delete[] data;
            data = bigger;
            capacity = newCap;
        }

        void siftUp(int i) {
            while (i > 0) {
                int parent = (i - 1) / 2;
                if (!before(data[i], data[parent])) break;
                HeapEntry temp = data[i];
                data[i] = data[parent];
                data[parent] = temp;
                i = parent;
            }
        }

        void siftDown(int i) {
            while (true) {
                int left = 2 * i + 1;
                int right = 2 * i + 2;
                int smallest = i;
                if (left < size && before(data[left], data[smallest])) smallest = left;
                if (right < size && before(data[right], data[smallest])) smallest = right;
                if (smallest == i) break;
                HeapEntry temp = data[i];
                data[i] = data[smallest];
                data[smallest] = temp;
                i = smallest;
            }
        }

    public:
        MinHeap() {
            capacity = 16;
            size = 0;
            data = new HeapEntry[capacity];
        }
        ~MinHeap() { delete[] data; }

        bool isEmpty() const { return size == 0; }

        void push(int vertex, int dist) {
            if (size == capacity) grow();
            data[size].vertex = vertex;
            data[size].dist = dist;
            siftUp(size);
            size++;
        }

        HeapEntry pop() {                        // call only if !isEmpty()
            HeapEntry top = data[0];
            size--;
            data[0] = data[size];
            siftDown(0);
            return top;
        }
    };

}  // end of unnamed namespace

// ------------------------------------------------------------
// RouteFinder
// ------------------------------------------------------------
RouteFinder::RouteFinder(SpaceGraph* g) {
    graph = g;
}

Route RouteFinder::emptyRoute() {
    Route r;
    for (int i = 0; i < MAX_ROUTE_LEN; i++) r.sectorIndex[i] = -1;
    r.length = 0;
    r.totalCost = 0;
    r.valid = false;
    return r;
}

void RouteFinder::runDijkstra(int source, int* dist, int* parent) {
    int n = graph->getSectorCount();
    int* nb = new int[n];
    bool* done = new bool[n];
    for (int i = 0; i < n; i++) {
        dist[i] = ROUTE_INF;
        parent[i] = -1;
        done[i] = false;
    }

    MinHeap heap;
    dist[source] = 0;
    heap.push(source, 0);

    while (!heap.isEmpty()) {
        HeapEntry top = heap.pop();
        int u = top.vertex;
        if (done[u]) continue;               // old entry, u already settled
        done[u] = true;

        int k = graph->getNeighbors(u, nb, nullptr, n);   // adjacency list
        for (int i = 0; i < k; i++) {
            int v = nb[i];
            if (done[v]) continue;
            int w = graph->getWeight(u, v);               // adjacency matrix
            if (w == NO_EDGE) continue;
            if (dist[u] + w < dist[v]) {                  // shorter way to v
                dist[v] = dist[u] + w;
                parent[v] = u;
                heap.push(v, dist[v]);
            }
        }
    }

    delete[] nb;
    delete[] done;
}

Route RouteFinder::buildRoute(int source, int dest, const int* dist,
    const int* parent) {
    Route route = emptyRoute();
    if (dist[dest] >= ROUTE_INF) return route;

    int length = 0;
    for (int v = dest; v != -1; v = parent[v]) length++;
    if (length > MAX_ROUTE_LEN) {
        cout << "[ATC Error] Route is longer than " << MAX_ROUTE_LEN
            << " sectors.\n";
        return route;
    }

    // filling the array from the back so the sectors end up in travel order
    int pos = length - 1;
    for (int v = dest; v != -1; v = parent[v]) route.sectorIndex[pos--] = v;

    (void)source;
    route.length = length;
    route.totalCost = dist[dest];
    route.valid = true;
    return route;
}

Route RouteFinder::findFastestRoute(const string& sourceSector,
    const string& destinationRunway) {
    int src = graph->indexOf(sourceSector);
    int dst = graph->indexOf(destinationRunway);
    if (src < 0) {
        cout << "[ATC Error] Unknown sector: " << sourceSector << "\n";
        return emptyRoute();
    }
    if (dst < 0) {
        cout << "[ATC Error] Unknown runway: " << destinationRunway << "\n";
        return emptyRoute();
    }
    if (!graph->isRunway(dst)) {
        cout << "[ATC Error] " << graph->nameOf(dst) << " is not a runway.\n";
        return emptyRoute();
    }

    int n = graph->getSectorCount();
    int* dist = new int[n];
    int* parent = new int[n];
    runDijkstra(src, dist, parent);
    Route route = buildRoute(src, dst, dist, parent);
    delete[] dist;
    delete[] parent;
    return route;
}

Route RouteFinder::findNearestEmergencyRoute(const string& sourceSector) {
    int src = graph->indexOf(sourceSector);
    if (src < 0) {
        cout << "[ATC Error] Unknown sector: " << sourceSector << "\n";
        return emptyRoute();
    }

    int n = graph->getSectorCount();
    int* dist = new int[n];
    int* parent = new int[n];
    runDijkstra(src, dist, parent);

    int best = -1;
    for (int v = 0; v < n; v++) {
        if (graph->isEmergencyRunway(v) && dist[v] < ROUTE_INF) {
            if (best == -1 || dist[v] < dist[best]) best = v;
        }
    }

    Route route = emptyRoute();
    if (best != -1) route = buildRoute(src, best, dist, parent);
    delete[] dist;
    delete[] parent;
    return route;
}

void RouteFinder::printRoute(const Route& route) {
    if (!route.valid || route.length <= 0) {
        cout << "No route available.\n";
        return;
    }
    cout << "Route: ";
    for (int i = 0; i < route.length; i++) {
        cout << graph->nameOf(route.sectorIndex[i]);
        if (i + 1 < route.length) {
            int w = graph->getWeight(route.sectorIndex[i], route.sectorIndex[i + 1]);
            if (w == NO_EDGE) cout << " --x--> ";
            else              cout << " --" << w << "--> ";
        }
    }
    cout << "\nSectors on route: " << route.length << "\n";
    cout << "Total travel time: " << route.totalCost << " ticks\n";
}