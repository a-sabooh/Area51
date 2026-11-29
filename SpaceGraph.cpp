// ============================================================
// SpaceGraph.cpp  -  Module 6: Airspace Network 
// ============================================================
#include "SpaceGraph.h"
#include <iostream>
#include <fstream>
#include <iomanip>

using namespace std;

static bool isSpaceChar(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static bool isDigitChar(char c) {
    return c >= '0' && c <= '9';
}

static char lowerChar(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

static string toLower(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.size(); i++) r[i] = lowerChar(r[i]);
    return r;
}

static string trim(const string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isSpaceChar(s[a])) a++;
    while (b > a && isSpaceChar(s[b - 1])) b--;
    return s.substr(a, b - a);
}

static bool startsWith(const string& s, const string& prefix) {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

static bool parseInt(const string& s, int& out) {
    if (s.empty()) return false;
    int v = 0;
    for (size_t i = 0; i < s.size(); i++) {
        if (!isDigitChar(s[i])) return false;
        v = v * 10 + (s[i] - '0');
        if (v > 100000) return false;
    }
    out = v;
    return true;
}
static int splitFields(const string& line, string* parts, int maxParts) {
    int count = 0;
    string current;
    for (size_t i = 0; i <= line.size(); i++) {
        if (i == line.size() || line[i] == '|') {
            if (count < maxParts) parts[count] = trim(current);
            count++;
            current = "";
        }
        else {
            current += line[i];
        }
    }
    return count;
}
void SpaceGraph::allocate(int cap) {
    capacity = cap;
    sectorCount = 0;
    names = new string[capacity];
    adjHead = new AdjNode * [capacity];
    matrix = new int* [capacity];
    for (int i = 0; i < capacity; i++) {
        adjHead[i] = nullptr;
        matrix[i] = new int[capacity];
        for (int j = 0; j < capacity; j++) matrix[i][j] = NO_EDGE;
    }
}

void SpaceGraph::freeAll() {
    for (int i = 0; i < sectorCount; i++) {          
        AdjNode* cur = adjHead[i];
        while (cur != nullptr) {
            AdjNode* next = cur->next;
            delete cur;
            cur = next;
        }
    }
    for (int i = 0; i < capacity; i++) delete[] matrix[i];
    delete[] matrix;
    delete[] adjHead;
    delete[] names;
    matrix = nullptr; adjHead = nullptr; names = nullptr;
    sectorCount = 0; capacity = 0;
}

void SpaceGraph::grow() {
    int newCap = capacity * 2;
    string* newNames = new string[newCap];
    AdjNode** newHead = new AdjNode * [newCap];
    int** newMatrix = new int* [newCap];

    for (int i = 0; i < newCap; i++) {
        newHead[i] = nullptr;
        newMatrix[i] = new int[newCap];
        for (int j = 0; j < newCap; j++) newMatrix[i][j] = NO_EDGE;
    }
    for (int i = 0; i < sectorCount; i++) {          
        newNames[i] = names[i];
        newHead[i] = adjHead[i];                    
        for (int j = 0; j < sectorCount; j++) newMatrix[i][j] = matrix[i][j];
    }

    for (int i = 0; i < capacity; i++) delete[] matrix[i];
    delete[] matrix;
    delete[] adjHead;
    delete[] names;

    names = newNames; adjHead = newHead; matrix = newMatrix;
    capacity = newCap;
}

// ------------------------------------------------------------
// Private helpers
// ------------------------------------------------------------
bool SpaceGraph::validIndex(int i) const {
    return i >= 0 && i < sectorCount;
}

int SpaceGraph::exactIndex(const string& name) const {
    string key = toLower(trim(name));
    for (int i = 0; i < sectorCount; i++)
        if (toLower(names[i]) == key) return i;
    return -1;
}

AdjNode* SpaceGraph::findNode(int from, int to) const {
    if (!validIndex(from)) return nullptr;
    for (AdjNode* cur = adjHead[from]; cur != nullptr; cur = cur->next)
        if (cur->to == to) return cur;
    return nullptr;
}

void SpaceGraph::appendNode(int from, int to, int weight) {
    AdjNode* node = new AdjNode(to, weight);
    if (adjHead[from] == nullptr) {
        adjHead[from] = node;
    }
    else {
        AdjNode* cur = adjHead[from];
        while (cur->next != nullptr) cur = cur->next;
        cur->next = node;
    }
}

// Construction / destruction

SpaceGraph::SpaceGraph() {
    names = nullptr; adjHead = nullptr; matrix = nullptr;
    allocate(MAX_SECTORS);
}

SpaceGraph::~SpaceGraph() {
    freeAll();
}

void SpaceGraph::reset() {
    freeAll();
    allocate(MAX_SECTORS);
}

// Building the graph

int SpaceGraph::addSector(const string& name) {
    string clean = trim(name);
    if (clean.empty()) {
        cout << "[Airspace] Sector ignored: empty name.\n";
        return -1;
    }
    int existing = exactIndex(clean);
    if (existing >= 0) return existing;           

    if (sectorCount == capacity) grow();
    names[sectorCount] = clean;
    return sectorCount++;
}

void SpaceGraph::addCorridor(const string& from, const string& to,
    int weightSeconds) {
    int a = exactIndex(from);
    int b = exactIndex(to);
    if (a < 0 || b < 0) {
        cout << "[Airspace] Corridor ignored, unknown sector: "
            << (a < 0 ? from : to) << "\n";
        return;
    }
    if (a == b || weightSeconds <= 0) {
        cout << "[Airspace] Corridor ignored, invalid corridor: "
            << from << " <-> " << to << " (" << weightSeconds << ")\n";
        return;
    }

    AdjNode* forward = findNode(a, b);
    AdjNode* back = findNode(b, a);
    if (forward != nullptr && back != nullptr) {     
        forward->weight = weightSeconds;
        back->weight = weightSeconds;
        if (forward->enabled) {
            matrix[a][b] = weightSeconds;
            matrix[b][a] = weightSeconds;
        }
        return;
    }

    appendNode(a, b, weightSeconds);
    appendNode(b, a, weightSeconds);
    matrix[a][b] = weightSeconds;                  
    matrix[b][a] = weightSeconds;
}

int SpaceGraph::getWeight(int from, int to) {
    if (!validIndex(from) || !validIndex(to)) return NO_EDGE;
    return matrix[from][to];
}

int SpaceGraph::getSectorCount() {
    return sectorCount;
}

int SpaceGraph::indexOf(const string& name) {
    int exact = exactIndex(name);
    if (exact >= 0) return exact;

    string key = toLower(trim(name));
    if (key.empty()) return -1;
    int found = -1;
    for (int i = 0; i < sectorCount; i++) {
        if (startsWith(toLower(names[i]), key)) {
            if (found >= 0) return -1;               
            found = i;
        }
    }
    return found;
}

string SpaceGraph::nameOf(int index) {
    if (!validIndex(index)) return "";
    return names[index];
}

bool SpaceGraph::isRunway(int index) {
    if (!validIndex(index)) return false;
    return startsWith(toLower(names[index]), "runway");
}

bool SpaceGraph::isEmergencyRunway(int index) {
    if (!isRunway(index)) return false;
    string n = toLower(names[index]);
    return startsWith(n, "runway 09") || startsWith(n, "runway 12");
}

int SpaceGraph::getNeighbors(int v, int* outTo, int* outWeight, int maxCount) {
    if (!validIndex(v) || outTo == nullptr) return 0;
    int count = 0;
    for (AdjNode* cur = adjHead[v]; cur != nullptr && count < maxCount;
        cur = cur->next) {
        if (!cur->enabled) continue;
        outTo[count] = cur->to;
        if (outWeight != nullptr) outWeight[count] = cur->weight;
        count++;
    }
    return count;
}

// ------------------------------------------------------------
// Cyber event support
void SpaceGraph::disableCorridor(int from, int to) {
    AdjNode* forward = findNode(from, to);
    AdjNode* back = findNode(to, from);
    if (forward == nullptr || back == nullptr) return;
    forward->enabled = false;
    back->enabled = false;
    matrix[from][to] = NO_EDGE;
    matrix[to][from] = NO_EDGE;
}

void SpaceGraph::enableCorridor(int from, int to) {
    AdjNode* forward = findNode(from, to);
    AdjNode* back = findNode(to, from);
    if (forward == nullptr || back == nullptr) return;
    forward->enabled = true;
    back->enabled = true;
    matrix[from][to] = forward->weight;              
    matrix[to][from] = back->weight;
}

// ------------------------------------------------------------
// Display
// ------------------------------------------------------------
void SpaceGraph::displayAdjacencyList() {
    cout << "\n===== AIRSPACE NETWORK: ADJACENCY LIST =====\n";
    if (sectorCount == 0) {
        cout << "(no sectors loaded)\n";
        return;
    }
    for (int i = 0; i < sectorCount; i++) {
        cout << left << setw(24) << names[i] << "->";
        if (adjHead[i] == nullptr) cout << " (no corridors)";
        for (AdjNode* cur = adjHead[i]; cur != nullptr; cur = cur->next) {
            cout << " " << names[cur->to] << " [" << cur->weight;
            if (!cur->enabled) cout << ", DISABLED";
            cout << "]";
            if (cur->next != nullptr) cout << " |";
        }
        cout << "\n";
    }
    cout << right;                                   
}

void SpaceGraph::displayAdjacencyMatrix() {
    cout << "\n===== AIRSPACE NETWORK: ADJACENCY MATRIX =====\n";
    if (sectorCount == 0) {
        cout << "(no sectors loaded)\n";
        return;
    }
    for (int i = 0; i < sectorCount; i++)
        cout << "[" << setw(2) << i << "] " << names[i] << "\n";

    cout << "\n    ";
    for (int j = 0; j < sectorCount; j++) cout << setw(4) << j;
    cout << "\n";
    for (int i = 0; i < sectorCount; i++) {
        cout << setw(3) << i << " ";
        for (int j = 0; j < sectorCount; j++) {
            if (matrix[i][j] == NO_EDGE) cout << setw(4) << "-";
            else                         cout << setw(4) << matrix[i][j];
        }
        cout << "\n";
    }
    cout << "( - = no corridor or corridor disabled )\n";
}

// ------------------------------------------------------------
// File loading (airspace.txt)

bool SpaceGraph::loadAirspace(const string& filename) {
    ifstream in(filename.c_str());
    if (!in.is_open()) {
        cout << "[Airspace] Cannot open " << filename << "\n";
        return false;
    }

    reset();                                         
    string line;
    int lineNo = 0;
    while (getline(in, line)) {
        lineNo++;
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        string parts[4];
        int fields = splitFields(line, parts, 4);
        string kind = toLower(parts[0]);

        if (kind == "sector" && fields == 2) {
            addSector(parts[1]);
        }
        else if (kind == "corridor" && fields == 4) {
            int w = 0;
            if (!parseInt(parts[3], w) || w <= 0) {
                cout << "[Airspace] Line " << lineNo << ": bad weight '"
                    << parts[3] << "', skipped.\n";
                continue;
            }
            addCorridor(parts[1], parts[2], w);
        }
        else {
            cout << "[Airspace] Line " << lineNo << ": not understood, skipped.\n";
        }
    }
    in.close();
    return sectorCount > 0;
}

// ------------------------------------------------------------
// Built-in sample network 
// ------------------------------------------------------------
void SpaceGraph::loadDefaultAirspace() {
    reset();
    const char* sectors[] = {
        "Control Tower", "Air Segment (North)", "Syntax Sector (West)",
        "Cache Fly (East)", "Alpha Tree (South)", "Restricted Zone",
        "Holding Pattern Delta",
        "Runway 12", "Runway 04", "Runway 17", "Runway 09"
    };
    for (int i = 0; i < 11; i++) addSector(sectors[i]);

    addCorridor("Control Tower", "Runway 12", 2);
    addCorridor("Control Tower", "Air Segment (North)", 2);
    addCorridor("Control Tower", "Syntax Sector (West)", 2);
    addCorridor("Control Tower", "Holding Pattern Delta", 1);
    addCorridor("Air Segment (North)", "Runway 04", 1);
    addCorridor("Air Segment (North)", "Cache Fly (East)", 1);
    addCorridor("Cache Fly (East)", "Runway 09", 1);
    addCorridor("Syntax Sector (West)", "Runway 17", 1);
    addCorridor("Syntax Sector (West)", "Alpha Tree (South)", 2);
    addCorridor("Holding Pattern Delta", "Alpha Tree (South)", 3);
    addCorridor("Alpha Tree (South)", "Restricted Zone", 2);
}