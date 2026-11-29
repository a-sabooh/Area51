// ============================================================
// RadarMST.cpp  -  Module 9: Minimum Radar Coverage (Member 3)
// Prim's Algorithm using a custom Min-Heap
// ============================================================
#include "RadarMST.h"
#include <iostream>

using namespace std;

static const int MST_INF = 1000000000;

// Helper classes below are private to this file (unnamed namespace), so their
// names cannot clash with same-named classes in other members' files.
namespace {

    // ------------------------------------------------------------
    // Custom Min-Heap for Prim's Algorithm
    // Stores candidate edges (parent -> vertex) keyed by edge weight.
    // ------------------------------------------------------------
    struct PrimHeapNode {
        int vertex;
        int parent;
        int weight;
    };

    class PrimMinHeap {
    private:
        PrimHeapNode* data;
        int           capacity;
        int           size;

        PrimMinHeap(const PrimMinHeap&) = delete;
        PrimMinHeap& operator=(const PrimMinHeap&) = delete;

        // Lower weight first; ties broken by vertex index for determinism
        static bool before(const PrimHeapNode& a, const PrimHeapNode& b) {
            if (a.weight != b.weight) return a.weight < b.weight;
            if (a.vertex != b.vertex) return a.vertex < b.vertex;
            return a.parent < b.parent;
        }

        void grow() {
            int newCap = capacity * 2;
            PrimHeapNode* bigger = new PrimHeapNode[newCap];
            for (int i = 0; i < size; i++) bigger[i] = data[i];
            delete[] data;
            data = bigger;
            capacity = newCap;
        }

        void siftUp(int i) {
            while (i > 0) {
                int p = (i - 1) / 2;
                if (!before(data[i], data[p])) break;
                PrimHeapNode tmp = data[i];
                data[i] = data[p];
                data[p] = tmp;
                i = p;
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
                PrimHeapNode tmp = data[i];
                data[i] = data[smallest];
                data[smallest] = tmp;
                i = smallest;
            }
        }

    public:
        PrimMinHeap() {
            capacity = 16;
            size = 0;
            data = new PrimHeapNode[capacity];
        }

        ~PrimMinHeap() {
            delete[] data;
        }

        bool isEmpty() const { return size == 0; }

        void push(int vertex, int parent, int weight) {
            if (size == capacity) grow();
            data[size].vertex = vertex;
            data[size].parent = parent;
            data[size].weight = weight;
            siftUp(size);
            size++;
        }

        PrimHeapNode pop() {
            PrimHeapNode top = data[0];
            size--;
            data[0] = data[size];
            siftDown(0);
            return top;
        }
    };

    // Custom Circular Queue for BFS Connectivity Verificati
    class PrimQueue {
    private:
        int* data;
        int  capacity;
        int  head;
        int  count;

        PrimQueue(const PrimQueue&) = delete;
        PrimQueue& operator=(const PrimQueue&) = delete;

    public:
        PrimQueue(int cap) {
            capacity = (cap > 0) ? cap : 1;
            data = new int[capacity];
            head = 0;
            count = 0;
        }

        ~PrimQueue() { delete[] data; }

        bool isEmpty() const { return count == 0; }

        void enqueue(int val) {
            if (count == capacity) return;
            data[(head + count) % capacity] = val;
            count++;
        }

        int dequeue() {
            int val = data[head];
            head = (head + 1) % capacity;
            count--;
            return val;
        }
    };

}  // end of unnamed namespace

// ------------------------------------------------------------
// RadarMST Implementation (Prim's Algorithm)
// ------------------------------------------------------------
RadarMST::RadarMST(SpaceGraph* g) {
    graph = g;
    mstEdges = nullptr;
    mstEdgeCount = 0;
    totalCost = 0;
    computed = false;
    isConnected = false;
}

RadarMST::~RadarMST() {
    clearMST();
}

void RadarMST::clearMST() {
    delete[] mstEdges;
    mstEdges = nullptr;
    mstEdgeCount = 0;
    totalCost = 0;
    computed = false;
    isConnected = false;
}

void RadarMST::computeMST() {
    clearMST();
    if (graph == nullptr) return;

    int n = graph->getSectorCount();
    if (n <= 0) {
        cout << "[RadarMST] Airspace graph is empty.\n";
        return;
    }

    // Root Prim's at Control Tower (matches manual: "keeps all sectors connected to Control Tower")
    int start = graph->indexOf("Control Tower");
    if (start < 0) start = 0;

    bool* inMST = new bool[n];
    int* bestWeight = new int[n];
    int* nb = new int[n];
    int* nbWeights = new int[n];

    for (int i = 0; i < n; i++) {
        inMST[i] = false;
        bestWeight[i] = MST_INF;
    }

    mstEdges = new MSTEdge[n > 1 ? n - 1 : 1];
    PrimMinHeap heap;

    bestWeight[start] = 0;
    heap.push(start, -1, 0);

    int visitedCount = 0;

    while (!heap.isEmpty()) {
        PrimHeapNode cur = heap.pop();
        int u = cur.vertex;

        if (inMST[u]) continue; // stale entry in min-heap
        inMST[u] = true;
        visitedCount++;

        if (cur.parent != -1) {
            mstEdges[mstEdgeCount].u = cur.parent;
            mstEdges[mstEdgeCount].v = u;
            mstEdges[mstEdgeCount].weight = cur.weight;
            mstEdgeCount++;
            totalCost += cur.weight;
        }

        int k = graph->getNeighbors(u, nb, nbWeights, n);
        for (int i = 0; i < k; i++) {
            int v = nb[i];
            int w = nbWeights[i];
            if (!inMST[v] && w < bestWeight[v]) {
                bestWeight[v] = w;
                heap.push(v, u, w);
            }
        }
    }

    delete[] inMST;
    delete[] bestWeight;
    delete[] nb;
    delete[] nbWeights;

    computed = true;
    isConnected = (visitedCount == n && mstEdgeCount == n - 1);
}

void RadarMST::displayMST() {
    computeMST();            // always use the current airspace (cyber attacks may have changed it)

    int n = graph->getSectorCount();
    cout << "\n===== MINIMUM RADAR COVERAGE (PRIM'S MST) =====\n";
    if (n == 0) {
        cout << "(no sectors in network)\n";
        return;
    }

    for (int i = 0; i < mstEdgeCount; i++) {
        cout << "  " << (i + 1) << ". "
            << graph->nameOf(mstEdges[i].u) << " <---> "
            << graph->nameOf(mstEdges[i].v)
            << "  [Cost: " << mstEdges[i].weight << "]\n";
    }

    cout << "Corridors Selected : " << mstEdgeCount << " (for " << n << " sectors)\n";
    cout << "Total Radar Cost   : " << totalCost << "\n";
    if (!isConnected) {
        cout << "[Warning] Network is disconnected (not all sectors reachable).\n";
    }
    cout << "===============================================\n";
}

bool RadarMST::verifyConnectivity() {
    computeMST();            // always use the current airspace

    int n = graph->getSectorCount();
    cout << "\n--- Verifying MST Minimality & Connectivity ---\n";
    if (n <= 1) {
        cout << "Trivial network (<= 1 sector).\n";
        return true;
    }
    if (!isConnected || mstEdgeCount != n - 1) {
        cout << "[FAIL] Base graph is disconnected; cannot form a single spanning tree.\n";
        return false;
    }

    bool allDisconnectedWhenRemoved = true;
    bool* visited = new bool[n];

    for (int skip = 0; skip < mstEdgeCount; skip++) {
        for (int i = 0; i < n; i++) visited[i] = false;

        // BFS from sector 0 using only the remaining (mstEdgeCount - 1) MST edges
        PrimQueue q(n);
        visited[0] = true;
        q.enqueue(0);
        int reached = 1;

        while (!q.isEmpty()) {
            int curr = q.dequeue();
            for (int e = 0; e < mstEdgeCount; e++) {
                if (e == skip) continue; // edge temporarily removed
                int nextNode = -1;
                if (mstEdges[e].u == curr)      nextNode = mstEdges[e].v;
                else if (mstEdges[e].v == curr) nextNode = mstEdges[e].u;

                if (nextNode != -1 && !visited[nextNode]) {
                    visited[nextNode] = true;
                    reached++;
                    q.enqueue(nextNode);
                }
            }
        }

        bool disconnected = (reached < n);
        cout << "  Remove (" << graph->nameOf(mstEdges[skip].u) << " - "
            << graph->nameOf(mstEdges[skip].v) << "): "
            << (disconnected ? "DISCONNECTED (" + std::to_string(reached) + "/" + std::to_string(n) + " reachable)"
                : "STILL CONNECTED")
            << "\n";

        if (!disconnected) {
            allDisconnectedWhenRemoved = false;
        }
    }

    delete[] visited;

    if (allDisconnectedWhenRemoved) {
        cout << "[PASS] Removing any single MST edge disconnects the airspace.\n";
    }
    else {
        cout << "[FAIL] Some MST edge is not needed to keep the airspace connected.\n";
    }

    // Removing an edge from ANY spanning tree disconnects it, so part 1 only
    // shows this is a tree. Part 2 shows it is the CHEAPEST tree.
    bool minimal = checkMinimality();

    return allDisconnectedWhenRemoved && minimal;
}

bool RadarMST::isTreeEdge(int u, int v) const {
    for (int e = 0; e < mstEdgeCount; e++) {
        if ((mstEdges[e].u == u && mstEdges[e].v == v) ||
            (mstEdges[e].u == v && mstEdges[e].v == u)) return true;
    }
    return false;
}

bool RadarMST::checkMinimality() {
    int n = graph->getSectorCount();
    cout << "\n--- Minimality check (cycle property) ---\n";
    cout << "A corridor outside the tree would close a cycle. If it is cheaper than\n"
        << "a tree corridor on that cycle, swapping them would lower the cost.\n";

    int* nb = new int[n];
    int* nbWeights = new int[n];
    int* parentNode = new int[n];
    int* maxOnPath = new int[n];   // heaviest tree corridor from u to each sector
    bool* visited = new bool[n];
    int* path = new int[n];

    bool minimal = true;
    int checked = 0;

    for (int u = 0; u < n; u++) {
        int k = graph->getNeighbors(u, nb, nbWeights, n);
        for (int i = 0; i < k; i++) {
            int v = nb[i];
            int w = nbWeights[i];
            if (v <= u) continue;                 // look at each corridor once
            if (isTreeEdge(u, v)) continue;       // only corridors NOT in the tree

            // BFS from u using only tree edges, remembering the path and the
            // heaviest tree corridor met on the way
            for (int j = 0; j < n; j++) {
                visited[j] = false;
                parentNode[j] = -1;
                maxOnPath[j] = 0;
            }
            PrimQueue q(n);
            visited[u] = true;
            q.enqueue(u);
            while (!q.isEmpty()) {
                int curr = q.dequeue();
                for (int e = 0; e < mstEdgeCount; e++) {
                    int nextNode = -1;
                    if (mstEdges[e].u == curr)      nextNode = mstEdges[e].v;
                    else if (mstEdges[e].v == curr) nextNode = mstEdges[e].u;
                    if (nextNode != -1 && !visited[nextNode]) {
                        visited[nextNode] = true;
                        parentNode[nextNode] = curr;
                        maxOnPath[nextNode] = (mstEdges[e].weight > maxOnPath[curr])
                            ? mstEdges[e].weight : maxOnPath[curr];
                        q.enqueue(nextNode);
                    }
                }
            }

            checked++;
            cout << "  Corridor " << graph->nameOf(u) << " - " << graph->nameOf(v)
                << " [" << w << "] is not in the tree.\n";
            if (!visited[v]) {                    // cannot happen for a spanning tree
                cout << "    [FAIL] the tree does not connect these sectors.\n";
                minimal = false;
                continue;
            }

            int len = 0;
            for (int x = v; x != -1; x = parentNode[x]) path[len++] = x;
            cout << "    Cycle it would close: ";
            for (int p = len - 1; p >= 0; p--) cout << graph->nameOf(path[p]) << " -> ";
            cout << graph->nameOf(u) << "\n";
            cout << "    Heaviest tree corridor on that cycle: " << maxOnPath[v]
                << " | this corridor: " << w;
            if (w >= maxOnPath[v]) {
                cout << " -> OK (swapping would not save anything)\n";
            }
            else {
                cout << " -> NOT MINIMAL (swapping would save " << (maxOnPath[v] - w) << ")\n";
                minimal = false;
            }
        }
    }

    if (checked == 0) {
        cout << "  (no corridors outside the tree: the network is already a tree)\n";
    }
    if (minimal) {
        cout << "[PASS] Minimal: no corridor outside the tree can replace a cheaper-or-equal tree corridor.\n";
    }
    else {
        cout << "[FAIL] The tree is not minimal.\n";
    }

    delete[] nb;
    delete[] nbWeights;
    delete[] parentNode;
    delete[] maxOnPath;
    delete[] visited;
    delete[] path;
    return minimal;
}

int RadarMST::getEdgeCount() { return mstEdgeCount; }
int RadarMST::getTotalCost() { return totalCost; }