// RadarSweep.cpp  -  Module 7

#include "RadarSweep.h"
#include <iostream>

using namespace std;

// Helper classes below are private to this file (unnamed namespace), so their
// names cannot clash with same-named classes in other members' files.
namespace {

    // ------------------------------------------------------------
    // Custom queue for BFS: circular array of ints.
    // BFS marks a sector as seen when it is enqueued, so a sector is
    // never enqueued twice and "capacity = number of sectors" is enough.
    // ------------------------------------------------------------
    class IntQueue {
    private:
        int* data;
        int  capacity;
        int  head;       // index of the front element
        int  count;      // elements currently stored

        IntQueue(const IntQueue&) = delete;
        IntQueue& operator=(const IntQueue&) = delete;

    public:
        IntQueue(int cap) {
            capacity = (cap > 0) ? cap : 1;
            data = new int[capacity];
            head = 0;
            count = 0;
        }
        ~IntQueue() { delete[] data; }

        bool isEmpty() const { return count == 0; }

        bool enqueue(int value) {
            if (count == capacity) return false;
            data[(head + count) % capacity] = value;
            count++;
            return true;
        }

        int dequeue() {
            int value = data[head];
            head = (head + 1) % capacity;
            count--;
            return value;
        }
    };

    // ------------------------------------------------------------
    // Custom stack for DFS: linked list, push/pop at the top.
    // ------------------------------------------------------------
    struct StackNode {
        int        value;
        StackNode* next;
        StackNode(int v, StackNode* n) : value(v), next(n) {}
    };

    class IntStack {
    private:
        StackNode* top;

        IntStack(const IntStack&) = delete;
        IntStack& operator=(const IntStack&) = delete;

    public:
        IntStack() : top(nullptr) {}
        ~IntStack() {
            while (top != nullptr) {
                StackNode* old = top;
                top = top->next;
                delete old;
            }
        }

        bool isEmpty() const { return top == nullptr; }

        void push(int value) { top = new StackNode(value, top); }

        int pop() {
            StackNode* old = top;
            int value = old->value;
            top = old->next;
            delete old;
            return value;
        }
    };

}  // end of unnamed namespace

// ------------------------------------------------------------
// RadarSweep
// ------------------------------------------------------------
RadarSweep::RadarSweep(SpaceGraph* g) {
    graph = g;
}

int RadarSweep::runBFS(int source, int* dist, int* parent, int* order) {
    int n = graph->getSectorCount();
    int* nb = new int[n];
    for (int i = 0; i < n; i++) {
        dist[i] = -1;
        parent[i] = -1;
    }

    IntQueue queue(n);
    int visited = 0;

    dist[source] = 0;
    queue.enqueue(source);

    while (!queue.isEmpty()) {
        int u = queue.dequeue();
        order[visited++] = u;

        int k = graph->getNeighbors(u, nb, nullptr, n);
        for (int i = 0; i < k; i++) {
            int v = nb[i];
            if (dist[v] == -1) {
                dist[v] = dist[u] + 1;
                parent[v] = u;
                queue.enqueue(v);
            }
        }
    }

    delete[] nb;
    return visited;
}

int RadarSweep::bfsFrom(const string& sourceSector) {
    int src = graph->indexOf(sourceSector);
    if (src < 0) {
        cout << "[ATC Error] Unknown sector: " << sourceSector << "\n";
        return 0;
    }

    int n = graph->getSectorCount();
    int* dist = new int[n];
    int* parent = new int[n];
    int* order = new int[n];
    int visited = runBFS(src, dist, parent, order);

    cout << "\n--- BFS radar sweep from " << graph->nameOf(src) << " ---\n";

    // order[] is already grouped by level, so print a new line per level
    int level = -1;
    for (int i = 0; i < visited; i++) {
        int v = order[i];
        if (dist[v] != level) {
            if (level >= 0) cout << "\n";
            level = dist[v];
            cout << "Level " << level << ": ";
        }
        else {
            cout << ", ";
        }
        cout << graph->nameOf(v);
    }
    cout << "\n";

    cout << "Within 2 hops of " << graph->nameOf(src) << ": ";
    bool any = false;
    for (int i = 0; i < visited; i++) {
        int v = order[i];
        if (v != src && dist[v] <= 2) {
            if (any) cout << ", ";
            cout << graph->nameOf(v);
            any = true;
        }
    }
    if (!any) cout << "(none)";
    cout << "\n";

    if (visited < n) {                                // some sectors cut off
        cout << "Not reachable: ";
        bool first = true;
        for (int v = 0; v < n; v++) {
            if (dist[v] == -1) {
                if (!first) cout << ", ";
                cout << graph->nameOf(v);
                first = false;
            }
        }
        cout << "\n";
    }
    cout << "Sectors visited: " << visited << " of " << n << "\n";

    delete[] dist;
    delete[] parent;
    delete[] order;
    return visited;
}

int RadarSweep::dfsFrom(const string& sourceSector) {
    int src = graph->indexOf(sourceSector);
    if (src < 0) {
        cout << "[ATC Error] Unknown sector: " << sourceSector << "\n";
        return 0;
    }

    int n = graph->getSectorCount();
    bool* visited = new bool[n];
    int* nb = new int[n];
    for (int i = 0; i < n; i++) visited[i] = false;

    IntStack stack;
    stack.push(src);
    int count = 0;

    cout << "\n--- DFS sector traversal from " << graph->nameOf(src) << " ---\n";
    while (!stack.isEmpty()) {
        int u = stack.pop();
        if (visited[u]) continue;                     // reached by another path
        visited[u] = true;

        if (count > 0) cout << " -> ";
        cout << graph->nameOf(u);
        count++;

        int k = graph->getNeighbors(u, nb, nullptr, n);
        // push in reverse so the FIRST neighbour is popped (explored) first
        for (int i = k - 1; i >= 0; i--)
            if (!visited[nb[i]]) stack.push(nb[i]);
    }
    cout << "\nSectors visited: " << count << " of " << n << "\n";

    delete[] visited;
    delete[] nb;
    return count;
}

bool RadarSweep::isReachable(const string& from, const string& to) {
    int a = graph->indexOf(from);
    int b = graph->indexOf(to);
    if (a < 0 || b < 0) {
        cout << "[ATC Error] Unknown sector: " << (a < 0 ? from : to) << "\n";
        return false;
    }

    int n = graph->getSectorCount();
    int* dist = new int[n];
    int* parent = new int[n];
    int* order = new int[n];
    runBFS(a, dist, parent, order);
    bool reachable = dist[b] >= 0;

    delete[] dist;
    delete[] parent;
    delete[] order;
    return reachable;
}

bool RadarSweep::searchMissingFlight(const string& lastKnownSector) {
    int target = graph->indexOf(lastKnownSector);
    int tower = graph->indexOf("Control Tower");
    if (target < 0) {
        cout << "[ATC Error] Unknown sector: " << lastKnownSector << "\n";
        return false;
    }
    if (tower < 0) {
        cout << "[ATC Error] Control Tower is not in the airspace network.\n";
        return false;
    }

    int n = graph->getSectorCount();
    int* dist = new int[n];
    int* parent = new int[n];
    int* order = new int[n];
    runBFS(tower, dist, parent, order);

    cout << "Running BFS from Control Tower...\n";
    bool found = dist[target] >= 0;

    if (found) {
        int* path = new int[n];
        int length = 0;
        for (int v = target; v != -1; v = parent[v]) path[length++] = v;

        cout << "Path: ";
        for (int i = length - 1; i >= 0; i--) {
            cout << graph->nameOf(path[i]);
            if (i > 0) cout << " -> ";
        }
        cout << "\n";
        delete[] path;
    }
    else {
        cout << "No path from Control Tower to "
            << graph->nameOf(target) << ".\n";
    }

    delete[] dist;
    delete[] parent;
    delete[] order;
    return found;
}