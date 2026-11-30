// ============================================================
// mayday.cpp - MAYDAY-404, single-file build (everything in one .cpp)
// CL2001 Data Structures project. No STL containers are used.
// Build:  g++ -std=c++14 -Wall -Wextra -o mayday.exe mayday.cpp
// Run it from the folder that holds the .txt data files.
// ============================================================


// ============================================================
// MODULE 0 - shared types (Types.h)
// ============================================================

// ============================================================
// Types.h  -  MayDay-404 SHARED CONTRACT
// Agreed by all 3 members on Day 1. DO NOT edit alone.
// If a change is needed, tell the whole team and update together.
// Contains only plain data types and constants (no logic).
// ============================================================
#ifndef TYPES_H
#define TYPES_H

#include <string>   // TODO: confirm with instructor that std::string is allowed

// ---------------- Game constants ----------------
const int MAX_TICKS = 30;
const int ACTIONS_PER_TURN = 2;
const int START_CREDIBILITY = 100;
const int MAX_CREDIBILITY = 200;
const int HASH_TABLE_SIZE = 101;   // prime
const int MAX_SECTORS = 20;
const int MAX_ROUTE_LEN = 20;
const int MAX_EVENTS_PER_TICK = 32;

// Credibility rewards / penalties (manual section 7.2)
const int CRED_LAND = 2;
const int CRED_HIJACK_COUNTER = 20;
const int CRED_CYBER_COUNTER = 15;
const int CRED_WAR_COUNTER = 30;
const int CRED_MISSING_FOUND = 20;
const int PEN_WRONG_COMMAND = -5;    // -10 when tower is degraded
const int PEN_HIJACK_FAIL = -20;
const int PEN_CYBER_FAIL = -15;
const int PEN_BAD_RUNWAY = -10;   // emergency on runway 04 or 17
const int PEN_CRASH = -50;

// ---------------- Priority levels (1 = most urgent) ----------------
enum PriorityLevel {
    PRI_WAR = 1,
    PRI_HIJACK = 2,
    PRI_CYBER = 3,
    PRI_MISSING = 4,
    PRI_FUEL = 5,
    PRI_MEDICAL = 6,
    PRI_WEATHER = 7,
    PRI_MECHANICAL = 8,
    PRI_NORMAL = 9
};

// ---------------- Flight status ----------------
enum FlightStatus {
    STATUS_ACTIVE,
    STATUS_CLEARED,     // cleared for a runway
    STATUS_LANDED,
    STATUS_CRASHED,
    STATUS_INTERCEPTED
};

// ---------------- Route (filled by Member 3's RouteFinder,
// stored on the flight, consumed by Member 1's tick advance) ----------------
struct Route {
    int  sectorIndex[MAX_ROUTE_LEN];  // vertex indices in order
    int  length;                      // number of sectors used
    int  totalCost;                   // travel time (ticks)
    bool valid;                       // false if no path exists
};

// ---------------- Flight record (manual 4.1.1) ----------------
// Plain data. The linked-list NODE type is private to Member 1.
struct Flight {
    std::string callsign;
    std::string aircraftType;
    std::string airline;
    std::string origin;
    std::string destination;
    int         passengerCount;
    int         fuelRemaining;      // in ticks
    std::string currentSector;
    std::string assignedRunway;
    int         arrivalTick;
    int         priorityLevel;      // PriorityLevel
    int         status;             // FlightStatus
    Route       route;              // precomputed path
    int         routeStep;          // index into route
    int         ticksUnresolved;    // used for escalation timers
};

// ---------------- Crew record ----------------
struct Crew {
    std::string employeeID;
    std::string name;
    std::string role;               // Pilot / Co-Pilot / Cabin Crew
    std::string assignedCallsign;
};

// ---------------- Missing flight (manual 4.4.1 item 4) ----------------
struct MissingFlight {
    std::string flightName;
    std::string lastKnownSector;
    int         tickWindow;
    int         credThreshold;
    int         spawnTick;
    bool        resolved;
};

// ---------------- Undo snapshot (manual 4.1.3) ----------------
struct FlightSnapshot {
    std::string callsign;
    std::string prevRunway;
    int         prevPriority;
    std::string prevSector;
    int         prevStatus;
};

// ---------------- Scenario event (one line of scenario.txt) ----------------
struct ScenarioEvent {
    int         tick;               // when it spawns
    int         priorityLevel;      // PriorityLevel
    std::string callsign;
    std::string aircraftType;
    std::string sector;
    std::string threatActor;        // hijacker / cyber group / "" if none
};

// ---------------- Events returned by each module's tick() ----------------
// The Game Loop reads these and applies credibility / win-lose logic.
enum EventType {
    EVT_NONE,
    EVT_FLIGHT_SPAWNED,
    EVT_FLIGHT_LANDED,
    EVT_FLIGHT_CRASHED,
    EVT_CASUALTY,
    EVT_HIJACK_ALARM,
    EVT_HIJACK_FAILED,
    EVT_CYBER_CORRIDOR_DISABLED,
    EVT_CYBER_TOWER_DISABLED,
    EVT_WAR_FAILED,
    EVT_MISSING_BREACH,
    EVT_MISSING_FOUND,
    EVT_THREAT_RESOLVED
};

struct GameEvent {
    int         type;               // EventType
    std::string callsign;
    std::string message;            // text to print
    int         credibilityDelta;   // e.g. -50 for crash
    bool        isLoseCondition;    // true => game over
};

struct EventList {
    GameEvent items[MAX_EVENTS_PER_TICK];
    int       count;                // starts at 0
};

#endif // TYPES_H
// ============================================================
// FlightUtil.h  -  small helpers shared by all Member 1 files
// (printing a flight, trimming/splitting text, parsing numbers)
// Uses only <string>, <iostream>, <iomanip>.
// ============================================================
#ifndef FLIGHTUTIL_H
#define FLIGHTUTIL_H

#include <string>

// A Flight with every field set to a safe default value.
Flight      makeBlankFlight();

// Text for the enums in Types.h
std::string priorityName(int level);
std::string statusName(int status);

// One table header + one table row for a flight (used by all displays)
void        printFlightHeader();
void        printFlightRow(const Flight* f);

// Text helpers used by the file loaders and the menu prompts
std::string GameIUtrimText(const std::string& text);
int         splitFields(const std::string& line, char separator,
    std::string fields[], int maxFields);
bool        parseInt(const std::string& text, int& value);

#endif // FLIGHTUTIL_H


// ============================================================
// MODULE 10 helper - FlightUtil
// ============================================================
// ============================================================
// FlightUtil.cpp
// ============================================================
#include <iostream>
#include <iomanip>
#include <string>

using namespace std;

// ------------------------------------------------------------
// A Flight with every field initialised (plain ints in a struct
// are NOT zero by default, so we always start from this).
// ------------------------------------------------------------
Flight makeBlankFlight()
{
    Flight f;
    f.callsign        = "";
    f.aircraftType    = "";
    f.airline         = "";
    f.origin          = "";
    f.destination     = "";
    f.passengerCount  = 0;
    f.fuelRemaining   = 0;
    f.currentSector   = "";
    f.assignedRunway  = "";
    f.arrivalTick     = 0;
    f.priorityLevel   = PRI_NORMAL;
    f.status          = STATUS_ACTIVE;
    f.route.length    = 0;
    f.route.totalCost = 0;
    f.route.valid     = false;
    for (int i = 0; i < MAX_ROUTE_LEN; i++)
    {
        f.route.sectorIndex[i] = -1;
    }
    f.routeStep       = 0;
    f.ticksUnresolved = 0;
    return f;
}

string priorityName(int level)
{
    switch (level)
    {
        case PRI_WAR:        return "WAR";
        case PRI_HIJACK:     return "HIJACK";
        case PRI_CYBER:      return "CYBER";
        case PRI_MISSING:    return "MISSING";
        case PRI_FUEL:       return "FUEL";
        case PRI_MEDICAL:    return "MEDICAL";
        case PRI_WEATHER:    return "WEATHER";
        case PRI_MECHANICAL: return "MECHANICAL";
        case PRI_NORMAL:     return "NORMAL";
        default:             return "UNKNOWN";
    }
}

string statusName(int status)
{
    switch (status)
    {
        case STATUS_ACTIVE:      return "ACTIVE";
        case STATUS_CLEARED:     return "CLEARED";
        case STATUS_LANDED:      return "LANDED";
        case STATUS_CRASHED:     return "CRASHED";
        case STATUS_INTERCEPTED: return "INTERCEPTED";
        default:                 return "UNKNOWN";
    }
}

void printFlightHeader()
{
    cout << left
         << setw(10) << "Callsign"
         << setw(17) << "Type"
         << setw(23) << "Sector"
         << setw(17) << "Runway"
         << setw(6)  << "Fuel"
         << setw(12) << "Priority"
         << setw(13) << "Status"
         << "ArrTick" << right << endl;
    cout << string(98, '-') << endl;
}

void printFlightRow(const Flight* f)
{
    if (f == NULL)
    {
        return;
    }
    cout << left
         << setw(10) << f->callsign
         << setw(17) << f->aircraftType
         << setw(23) << f->currentSector
         << setw(17) << f->assignedRunway
         << setw(6)  << f->fuelRemaining
         << setw(12) << priorityName(f->priorityLevel)
         << setw(13) << statusName(f->status)
         << f->arrivalTick << right << endl;
}

// ------------------------------------------------------------
// Remove spaces / tabs / \r / \n from both ends of a string.
// (\r matters: files saved on Windows end every line with \r\n)
// ------------------------------------------------------------
string GameIUtrimText(const string& text)
{
    int start = 0;
    int end = (int)text.length() - 1;

    while (start <= end && (text[start] == ' ' || text[start] == '\t' ||
                            text[start] == '\r' || text[start] == '\n'))
    {
        start++;
    }
    while (end >= start && (text[end] == ' ' || text[end] == '\t' ||
                            text[end] == '\r' || text[end] == '\n'))
    {
        end--;
    }
    if (start > end)
    {
        return "";
    }
    return text.substr(start, end - start + 1);
}

// ------------------------------------------------------------
// Split "a|b|c" into fields[0]="a", fields[1]="b", fields[2]="c".
// Returns the TOTAL number of fields found (even if it is more
// than maxFields; only the first maxFields are stored).
// ------------------------------------------------------------
int splitFields(const string& line, char separator, string fields[], int maxFields)
{
    int count = 0;
    string current = "";

    for (int i = 0; i < (int)line.length(); i++)
    {
        if (line[i] == separator)
        {
            if (count < maxFields)
            {
                fields[count] = GameIUtrimText(current);
            }
            count++;
            current = "";
        }
        else
        {
            current += line[i];
        }
    }
    if (count < maxFields)
    {
        fields[count] = GameIUtrimText(current);
    }
    count++;
    return count;
}

// ------------------------------------------------------------
// Convert text to an int WITHOUT exceptions (no stoi).
// Accepts an optional leading '-', then digits only.
// ------------------------------------------------------------
bool parseInt(const string& text, int& value)
{
    if (text.length() == 0 || text.length() > 9)
    {
        return false;
    }

    int i = 0;
    bool negative = false;
    if (text[0] == '-')
    {
        negative = true;
        i = 1;
        if (text.length() == 1)
        {
            return false;
        }
    }

    int result = 0;
    while (i < (int)text.length())
    {
        if (text[i] < '0' || text[i] > '9')
        {
            return false;
        }
        result = result * 10 + (text[i] - '0');
        i++;
    }

    if (negative)
    {
        value = -result;
    }
    else
    {
        value = result;
    }
    return true;
}
// ============================================================
// HashTable.h  -  Module 1 (hash table part)
// Fast flight lookup by callsign.
// Open addressing with LINEAR PROBING (no chaining), size 101.
// Deleting uses a TOMBSTONE so probe chains are not broken.
// The table does NOT own the Flights; it only stores pointers.
// ============================================================
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>

class HashTable
{
private:
    enum SlotState { SLOT_EMPTY, SLOT_USED, SLOT_DELETED };

    std::string keys[HASH_TABLE_SIZE];      // callsign stored in each slot
    Flight* values[HASH_TABLE_SIZE];    // pointer to the flight
    int         states[HASH_TABLE_SIZE];    // SlotState of each slot

    int itemCount;          // slots in use
    int deletedCount;       // tombstones
    int collisionCount;     // inserts that did not land in their home slot

    int hashFunction(const std::string& key) const;

public:
    HashTable();

    // Returns false for a duplicate callsign, a null pointer or a full table
    bool    insert(const std::string& callsign, Flight* f);
    Flight* find(const std::string& callsign);      // NULL if missing
    bool    remove(const std::string& callsign);    // tombstone
    void    displayStats();     // load factor, collisions, longest probe chain

    void    clear();            // empty the whole table (new game)
    int     getCount();
};

#endif // HASHTABLE_H


// ============================================================
// MODULE 1 - HashTable
// ============================================================
// ============================================================
// HashTable.cpp
// ============================================================
#include <iostream>
#include <iomanip>
#include <cstdlib>

using namespace std;

HashTable::HashTable()
{
    clear();
}

void HashTable::clear()
{
    for (int i = 0; i < HASH_TABLE_SIZE; i++)
    {
        keys[i]   = "";
        values[i] = NULL;
        states[i] = SLOT_EMPTY;
    }
    itemCount      = 0;
    deletedCount   = 0;
    collisionCount = 0;
}

int HashTable::getCount()
{
    return itemCount;
}

// ------------------------------------------------------------
// Hash function: polynomial rolling hash, base 31.
//   hash = (hash * 31 + character) % 101
// Taking % 101 at every step keeps the number small (no overflow)
// and uses every character, so "BB-876" and "BB-867" differ.
// ------------------------------------------------------------
int HashTable::hashFunction(const string& key) const
{
    int hash = 0;
    for (int i = 0; i < (int)key.length(); i++)
    {
        hash = (hash * 31 + (unsigned char)key[i]) % HASH_TABLE_SIZE;
    }
    return hash;
}

// ------------------------------------------------------------
// insert: walk the probe sequence home, home+1, home+2 ... (wrap)
//  - stop at an EMPTY slot (the key cannot be further on)
//  - if the same callsign is found -> duplicate, refuse
//  - remember the FIRST tombstone so we can reuse it
// ------------------------------------------------------------
bool HashTable::insert(const string& callsign, Flight* f)
{
    if (f == NULL)
    {
        cout << "[HashTable] Cannot insert a null flight." << endl;
        return false;
    }

    int home = hashFunction(callsign);
    int firstDeleted = -1;
    int index = home;
    int step = 0;

    while (step < HASH_TABLE_SIZE)
    {
        index = (home + step) % HASH_TABLE_SIZE;

        if (states[index] == SLOT_EMPTY)
        {
            break;
        }
        if (states[index] == SLOT_USED && keys[index] == callsign)
        {
            cout << "[HashTable] Callsign " << callsign << " already exists." << endl;
            return false;
        }
        if (states[index] == SLOT_DELETED && firstDeleted == -1)
        {
            firstDeleted = index;
        }
        step++;
    }

    int target = -1;
    if (firstDeleted != -1)
    {
        target = firstDeleted;          // reuse a tombstone
    }
    else if (step < HASH_TABLE_SIZE)
    {
        target = index;                 // the empty slot we stopped at
    }
    else
    {
        cout << "[HashTable] Table is full. Cannot insert " << callsign << "." << endl;
        return false;
    }

    if (target != home)
    {
        collisionCount++;
    }
    if (states[target] == SLOT_DELETED)
    {
        deletedCount--;
    }

    keys[target]   = callsign;
    values[target] = f;
    states[target] = SLOT_USED;
    itemCount++;
    return true;
}

// ------------------------------------------------------------
// find: same probe sequence. Skip tombstones, stop at EMPTY.
// ------------------------------------------------------------
Flight* HashTable::find(const string& callsign)
{
    int home = hashFunction(callsign);

    for (int step = 0; step < HASH_TABLE_SIZE; step++)
    {
        int index = (home + step) % HASH_TABLE_SIZE;

        if (states[index] == SLOT_EMPTY)
        {
            return NULL;
        }
        if (states[index] == SLOT_USED && keys[index] == callsign)
        {
            return values[index];
        }
    }
    return NULL;
}

// ------------------------------------------------------------
// remove: find the slot, then mark it as a TOMBSTONE (not empty!)
// so other keys that probed past this slot can still be found.
// ------------------------------------------------------------
bool HashTable::remove(const string& callsign)
{
    int home = hashFunction(callsign);

    for (int step = 0; step < HASH_TABLE_SIZE; step++)
    {
        int index = (home + step) % HASH_TABLE_SIZE;

        if (states[index] == SLOT_EMPTY)
        {
            return false;
        }
        if (states[index] == SLOT_USED && keys[index] == callsign)
        {
            states[index] = SLOT_DELETED;
            keys[index]   = "";
            values[index] = NULL;
            itemCount--;
            deletedCount++;
            return true;
        }
    }
    return false;
}

// ------------------------------------------------------------
// displayStats: load factor, collisions, longest probe chain.
// Longest chain = for every used slot, how many slots were
// checked to reach it (distance from its home slot + 1).
// ------------------------------------------------------------
void HashTable::displayStats()
{
    int longest = 0;
    for (int i = 0; i < HASH_TABLE_SIZE; i++)
    {
        if (states[i] == SLOT_USED)
        {
            int home = hashFunction(keys[i]);
            int probes = ((i - home + HASH_TABLE_SIZE) % HASH_TABLE_SIZE) + 1;
            if (probes > longest)
            {
                longest = probes;
            }
        }
    }

    int hundredths = (itemCount * 100) / HASH_TABLE_SIZE;   // load factor x 100

    cout << "===== HASH TABLE STATS =====" << endl;
    cout << "Table size          : " << HASH_TABLE_SIZE << endl;
    cout << "Items stored        : " << itemCount << endl;
    cout << "Tombstones          : " << deletedCount << endl;
    cout << "Load factor         : " << hundredths / 100 << "."
         << setfill('0') << setw(2) << hundredths % 100 << setfill(' ')
         << "  (" << itemCount << "/" << HASH_TABLE_SIZE << ")" << endl;
    cout << "Collision count     : " << collisionCount << endl;
    cout << "Longest probe chain : " << longest << endl;
}
// ============================================================
// Registration.h  -  Module 1 (linked list part)
// Singly linked list that OWNS every Flight (and every Crew record).
// Owns the HashTable too, so list and hash table stay in sync.
//
// Removed flights are NOT deleted straight away. They are moved to
// a "retired" list and freed in the destructor / clearAll().
// Reason: other modules (the dispatch queue/heap) may still hold a
// Flight* for a flight that just landed. A retired flight stays valid
// memory with status LANDED / CRASHED, so that pointer never dangles.
// ============================================================
#ifndef REGISTRATION_H
#define REGISTRATION_H

#include <string>

class Registration
{
private:
    struct FlightNode
    {
        Flight      data;
        FlightNode* next;
    };

    struct CrewNode
    {
        Crew      data;
        CrewNode* next;
    };

    FlightNode* head;           // active flights
    FlightNode* tail;
    int         flightCount;
    FlightNode* retiredHead;    // removed flights (kept alive, see above)

    CrewNode* crewHead;
    CrewNode* crewTail;
    int         crewCount;

    HashTable   table;          // callsign -> Flight*

    // a list owns raw memory, so copying it is forbidden
    Registration(const Registration&);
    Registration& operator=(const Registration&);

public:
    Registration();
    ~Registration();                                    // frees every node

    Flight* addFlight(const Flight& f);                 // insert at tail; NULL if refused
    bool    removeFlight(const std::string& callsign);  // list + hash table
    void    updateAllFlights(int currentTick);          // one tick of counters
    void    displayAllFlights();
    void    addCrew(const Crew& c);                     // append
    void    displayAllCrew();
    bool    loadFlights(const std::string& filename);   // flights.txt
    bool    loadCrew(const std::string& filename);      // crew.txt
    Flight* findFlight(const std::string& callsign);    // via hash table

    // extras used by FlightManager / the Game Loop
    int     getFlightCount();
    Flight* flightAt(int index);                        // 0-based, NULL if out of range
    int     getCrewCount();
    void    displayCrewFor(const std::string& callsign);
    void    displayHashStats();
    void    purgeRetired();                             // free retired flights
    void    clearAll();                                 // empty everything (new game)
};

#endif // REGISTRATION_H


// ============================================================
// MODULE 1 - Registration
// ============================================================
// ============================================================
// Registration.cpp
// ============================================================
#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include <cstdlib>

using namespace std;

Registration::Registration()
{
    head        = NULL;
    tail        = NULL;
    flightCount = 0;
    retiredHead = NULL;
    crewHead    = NULL;
    crewTail    = NULL;
    crewCount   = 0;
}

Registration::~Registration()
{
    clearAll();
}

// ------------------------------------------------------------
// Free the retired flights (the ones already removed from the game)
// ------------------------------------------------------------
void Registration::purgeRetired()
{
    while (retiredHead != NULL)
    {
        FlightNode* temp = retiredHead;
        retiredHead = retiredHead->next;
        delete temp;
    }
}

// ------------------------------------------------------------
// Free everything: active flights, retired flights, crew, hash table
// ------------------------------------------------------------
void Registration::clearAll()
{
    while (head != NULL)
    {
        FlightNode* temp = head;
        head = head->next;
        delete temp;
    }
    tail = NULL;
    flightCount = 0;

    purgeRetired();

    while (crewHead != NULL)
    {
        CrewNode* temp = crewHead;
        crewHead = crewHead->next;
        delete temp;
    }
    crewTail = NULL;
    crewCount = 0;

    table.clear();
}

int Registration::getFlightCount()
{
    return flightCount;
}

int Registration::getCrewCount()
{
    return crewCount;
}

// ------------------------------------------------------------
// addFlight: new node at the TAIL, then register it in the hash
// table. Returns a pointer to the flight stored inside the node
// (this pointer stays valid until the flight is retired/freed).
// ------------------------------------------------------------
Flight* Registration::addFlight(const Flight& f)
{
    if (f.callsign.length() == 0)
    {
        cout << "[Registration] A flight needs a callsign." << endl;
        return NULL;
    }
    if (table.find(f.callsign) != NULL)
    {
        cout << "[Registration] Flight " << f.callsign << " is already registered." << endl;
        return NULL;
    }
    if (table.getCount() >= HASH_TABLE_SIZE)
    {
        cout << "[Registration] Registry is full (" << HASH_TABLE_SIZE
             << " flights). Cannot add " << f.callsign << "." << endl;
        return NULL;
    }

    FlightNode* node = new FlightNode;
    node->data = f;
    node->next = NULL;

    if (head == NULL)
    {
        head = node;
        tail = node;
    }
    else
    {
        tail->next = node;
        tail = node;
    }
    flightCount++;

    table.insert(f.callsign, &node->data);
    return &node->data;
}

// ------------------------------------------------------------
// removeFlight: unlink from the list, remove from the hash table,
// and move the node to the retired list (see Registration.h).
// ------------------------------------------------------------
bool Registration::removeFlight(const string& callsign)
{
    FlightNode* previous = NULL;
    FlightNode* current = head;

    while (current != NULL && current->data.callsign != callsign)
    {
        previous = current;
        current = current->next;
    }
    if (current == NULL)
    {
        return false;
    }

    if (previous == NULL)
    {
        head = current->next;           // removing the first node
    }
    else
    {
        previous->next = current->next;
    }
    if (current == tail)
    {
        tail = previous;                // removed the last node
    }
    flightCount--;

    table.remove(callsign);

    current->next = retiredHead;        // keep the memory alive
    retiredHead = current;
    return true;
}

// ------------------------------------------------------------
// updateAllFlights: called once per tick. For every flight that
// has already arrived and is still flying:
//   fuel - 1
//   ACTIVE  flight -> ticksUnresolved + 1   (escalation timer)
//   CLEARED flight -> routeStep + 1         (ticks travelled)
// ------------------------------------------------------------
void Registration::updateAllFlights(int currentTick)
{
    FlightNode* current = head;

    while (current != NULL)
    {
        Flight* f = &current->data;

        if (f->arrivalTick <= currentTick &&
            (f->status == STATUS_ACTIVE || f->status == STATUS_CLEARED))
        {
            if (f->fuelRemaining > 0)
            {
                f->fuelRemaining--;
            }
            if (f->status == STATUS_ACTIVE)
            {
                f->ticksUnresolved++;
            }
            else
            {
                f->routeStep++;
            }
        }
        current = current->next;
    }
}

void Registration::displayAllFlights()
{
    cout << "===== FLIGHT RECORDS (" << flightCount << ") =====" << endl;
    if (head == NULL)
    {
        cout << "No flights registered." << endl;
        return;
    }
    printFlightHeader();
    FlightNode* current = head;
    while (current != NULL)
    {
        printFlightRow(&current->data);
        current = current->next;
    }
}

Flight* Registration::findFlight(const string& callsign)
{
    return table.find(callsign);
}

Flight* Registration::flightAt(int index)
{
    if (index < 0 || index >= flightCount)
    {
        return NULL;
    }
    FlightNode* current = head;
    for (int i = 0; i < index; i++)
    {
        current = current->next;
    }
    return &current->data;
}

void Registration::displayHashStats()
{
    table.displayStats();
}

// ------------------------------------------------------------
// Crew list (singly linked, append at tail)
// ------------------------------------------------------------
void Registration::addCrew(const Crew& c)
{
    CrewNode* node = new CrewNode;
    node->data = c;
    node->next = NULL;

    if (crewHead == NULL)
    {
        crewHead = node;
        crewTail = node;
    }
    else
    {
        crewTail->next = node;
        crewTail = node;
    }
    crewCount++;
}

void Registration::displayAllCrew()
{
    cout << "===== CREW MEMBERS (" << crewCount << ") =====" << endl;
    if (crewHead == NULL)
    {
        cout << "No crew registered." << endl;
        return;
    }
    cout << left << setw(10) << "ID" << setw(26) << "Name"
         << setw(22) << "Role" << "Callsign" << right << endl;
    cout << string(66, '-') << endl;

    CrewNode* current = crewHead;
    while (current != NULL)
    {
        cout << left << setw(10) << current->data.employeeID
             << setw(26) << current->data.name
             << setw(22) << current->data.role
             << current->data.assignedCallsign << right << endl;
        current = current->next;
    }
}

void Registration::displayCrewFor(const string& callsign)
{
    bool any = false;
    CrewNode* current = crewHead;
    while (current != NULL)
    {
        if (current->data.assignedCallsign == callsign)
        {
            if (!any)
            {
                cout << "Crew of " << callsign << ":" << endl;
                any = true;
            }
            cout << "  " << left << setw(8) << current->data.employeeID
                 << setw(26) << current->data.name
                 << current->data.role << right << endl;
        }
        current = current->next;
    }
    if (!any)
    {
        cout << "No crew registered for " << callsign << "." << endl;
    }
}

// ------------------------------------------------------------
// loadFlights: reads flights.txt
// Format (first line is a header):
//   Callsign|Type|Airline|From|To|Passengers|Fuel|CurrentSector|
//   AssignedRunway|Priority|ArrivalTick
// Bad lines are skipped with a message; the rest still load.
// ------------------------------------------------------------
bool Registration::loadFlights(const string& filename)
{
    ifstream in(filename.c_str());
    if (!in.is_open())
    {
        cout << "[ATC Error] Cannot open " << filename << "." << endl;
        return false;
    }

    string line;
    int lineNumber = 0;
    int loaded = 0;

    while (getline(in, line))
    {
        lineNumber++;
        line = GameIUtrimText(line);
        if (line.length() == 0 || line[0] == '#')
        {
            continue;                               // blank line or comment
        }

        string fields[11];
        int found = splitFields(line, '|', fields, 11);

        if (fields[0] == "Callsign")
        {
            continue;                               // header line
        }
        if (found != 11)
        {
            cout << "[ATC Error] " << filename << " line " << lineNumber
                 << ": expected 11 fields but found " << found << ". Line skipped." << endl;
            continue;
        }

        int passengers = 0;
        int fuel = 0;
        int priority = 0;
        int arrival = 0;

        if (!parseInt(fields[5], passengers) || !parseInt(fields[6], fuel) ||
            !parseInt(fields[9], priority)   || !parseInt(fields[10], arrival))
        {
            cout << "[ATC Error] " << filename << " line " << lineNumber
                 << ": a number field is not a valid number. Line skipped." << endl;
            continue;
        }
        if (fields[0].length() == 0 || passengers < 0 || fuel < 1 || arrival < 0 ||
            priority < PRI_WAR || priority > PRI_NORMAL)
        {
            cout << "[ATC Error] " << filename << " line " << lineNumber
                 << ": a value is out of range (fuel >= 1, priority 1-9). Line skipped." << endl;
            continue;
        }

        Flight f = makeBlankFlight();
        f.callsign       = fields[0];
        f.aircraftType   = fields[1];
        f.airline        = fields[2];
        f.origin         = fields[3];
        f.destination    = fields[4];
        f.passengerCount = passengers;
        f.fuelRemaining  = fuel;
        f.currentSector  = fields[7];
        f.assignedRunway = fields[8];
        f.priorityLevel  = priority;
        f.arrivalTick    = arrival;

        if (addFlight(f) != NULL)
        {
            loaded++;
        }
    }
    in.close();

    cout << "[Registration] " << loaded << " flight(s) loaded from " << filename << "." << endl;
    return loaded > 0;
}

// ------------------------------------------------------------
// loadCrew: reads crew.txt
// Format (first line is a header): EmployeeID|Name|Role|AssignedCallsign
// ------------------------------------------------------------
bool Registration::loadCrew(const string& filename)
{
    ifstream in(filename.c_str());
    if (!in.is_open())
    {
        cout << "[ATC Error] Cannot open " << filename << "." << endl;
        return false;
    }

    string line;
    int lineNumber = 0;
    int loaded = 0;

    while (getline(in, line))
    {
        lineNumber++;
        line = GameIUtrimText(line);
        if (line.length() == 0 || line[0] == '#')
        {
            continue;
        }

        string fields[4];
        int found = splitFields(line, '|', fields, 4);

        if (fields[0] == "EmployeeID")
        {
            continue;                               // header line
        }
        if (found != 4 || fields[0].length() == 0 || fields[3].length() == 0)
        {
            cout << "[ATC Error] " << filename << " line " << lineNumber
                 << ": expected 4 fields (ID|Name|Role|Callsign). Line skipped." << endl;
            continue;
        }

        Crew c;
        c.employeeID       = fields[0];
        c.name             = fields[1];
        c.role             = fields[2];
        c.assignedCallsign = fields[3];
        addCrew(c);
        loaded++;
    }
    in.close();

    cout << "[Registration] " << loaded << " crew record(s) loaded from " << filename << "." << endl;
    return loaded > 0;
}
// ============================================================
// BSTflight.h  -  Module 4
// Plain Binary Search Tree keyed by callsign.
// Gives the flights in ALPHABETICAL order (printed manifest).
// The tree does NOT own the Flights; it only owns its nodes.
// Height counting: empty tree = 0, one node = 1.
// ============================================================
#ifndef BSTFLIGHT_H
#define BSTFLIGHT_H

#include <string>

class BSTflight
{
private:
    struct BSTNode
    {
        Flight* data;
        BSTNode* left;
        BSTNode* right;
    };

    BSTNode* root;
    int      nodeCount;

    // recursive helpers
    BSTNode* insertNode(BSTNode* node, Flight* f, bool& inserted);
    BSTNode* removeNode(BSTNode* node, const std::string& callsign, bool& removed);
    Flight* searchNode(BSTNode* node, const std::string& callsign);
    void     inorder(BSTNode* node);
    int      heightOf(BSTNode* node);
    void     destroy(BSTNode* node);

    BSTflight(const BSTflight&);                // no copying (raw pointers)
    BSTflight& operator=(const BSTflight&);

public:
    BSTflight();
    ~BSTflight();

    void    insert(Flight* f);
    Flight* search(const std::string& callsign);
    bool    remove(const std::string& callsign);    // needed when a flight lands
    void    inorderTraversal();                     // prints A -> Z by callsign
    int     height();
    void    destroyTree();
    int     getCount();
};

#endif // BSTFLIGHT_H


// ============================================================
// MODULE 4 - BSTflight
// ============================================================
// ============================================================
// BSTflight.cpp
// ============================================================
#include <iostream>
#include <string>
#include <cstdlib>

using namespace std;

BSTflight::BSTflight()
{
    root = NULL;
    nodeCount = 0;
}

BSTflight::~BSTflight()
{
    destroyTree();
}

// ------------------------------------------------------------
// insert: smaller callsign goes left, bigger goes right.
// A duplicate callsign is refused.
// ------------------------------------------------------------
BSTflight::BSTNode* BSTflight::insertNode(BSTNode* node, Flight* f, bool& inserted)
{
    if (node == NULL)
    {
        BSTNode* fresh = new BSTNode;
        fresh->data  = f;
        fresh->left  = NULL;
        fresh->right = NULL;
        inserted = true;
        return fresh;
    }

    if (f->callsign < node->data->callsign)
    {
        node->left = insertNode(node->left, f, inserted);
    }
    else if (f->callsign > node->data->callsign)
    {
        node->right = insertNode(node->right, f, inserted);
    }
    else
    {
        inserted = false;               // same callsign
    }
    return node;
}

void BSTflight::insert(Flight* f)
{
    if (f == NULL)
    {
        cout << "[BST] Cannot insert a null flight." << endl;
        return;
    }
    bool inserted = false;
    root = insertNode(root, f, inserted);
    if (inserted)
    {
        nodeCount++;
    }
    else
    {
        cout << "[BST] Callsign " << f->callsign << " is already in the tree." << endl;
    }
}

Flight* BSTflight::searchNode(BSTNode* node, const string& callsign)
{
    if (node == NULL)
    {
        return NULL;
    }
    if (callsign < node->data->callsign)
    {
        return searchNode(node->left, callsign);
    }
    if (callsign > node->data->callsign)
    {
        return searchNode(node->right, callsign);
    }
    return node->data;
}

Flight* BSTflight::search(const string& callsign)
{
    return searchNode(root, callsign);
}

// ------------------------------------------------------------
// remove: 3 cases
//   1) no left child  -> replace the node by its right child
//   2) no right child -> replace the node by its left child
//   3) two children   -> copy the SMALLEST flight of the right
//                        subtree (in-order successor) into this
//                        node, then delete that successor node.
// ------------------------------------------------------------
BSTflight::BSTNode* BSTflight::removeNode(BSTNode* node, const string& callsign, bool& removed)
{
    if (node == NULL)
    {
        return NULL;
    }

    if (callsign < node->data->callsign)
    {
        node->left = removeNode(node->left, callsign, removed);
    }
    else if (callsign > node->data->callsign)
    {
        node->right = removeNode(node->right, callsign, removed);
    }
    else
    {
        removed = true;

        if (node->left == NULL)
        {
            BSTNode* rightChild = node->right;
            delete node;
            return rightChild;
        }
        if (node->right == NULL)
        {
            BSTNode* leftChild = node->left;
            delete node;
            return leftChild;
        }

        BSTNode* successor = node->right;
        while (successor->left != NULL)
        {
            successor = successor->left;
        }
        node->data = successor->data;

        bool ignored = false;
        node->right = removeNode(node->right, node->data->callsign, ignored);
    }
    return node;
}

bool BSTflight::remove(const string& callsign)
{
    bool removed = false;
    root = removeNode(root, callsign, removed);
    if (removed)
    {
        nodeCount--;
    }
    return removed;
}

// ------------------------------------------------------------
// inorderTraversal: left, node, right  ->  alphabetical order
// ------------------------------------------------------------
void BSTflight::inorder(BSTNode* node)
{
    if (node == NULL)
    {
        return;
    }
    inorder(node->left);
    printFlightRow(node->data);
    inorder(node->right);
}

void BSTflight::inorderTraversal()
{
    cout << "===== FLIGHT MANIFEST (BST, A-Z by callsign) =====" << endl;
    if (root == NULL)
    {
        cout << "The tree is empty." << endl;
        return;
    }
    printFlightHeader();
    inorder(root);
}

// height = 1 + the taller child (empty tree = 0)
int BSTflight::heightOf(BSTNode* node)
{
    if (node == NULL)
    {
        return 0;
    }
    int leftHeight  = heightOf(node->left);
    int rightHeight = heightOf(node->right);
    if (leftHeight > rightHeight)
    {
        return leftHeight + 1;
    }
    return rightHeight + 1;
}

int BSTflight::height()
{
    return heightOf(root);
}

int BSTflight::getCount()
{
    return nodeCount;
}

// ------------------------------------------------------------
// destroyTree: post-order (children first, then the node).
// Only the NODES are deleted, never the Flights.
// ------------------------------------------------------------
void BSTflight::destroy(BSTNode* node)
{
    if (node == NULL)
    {
        return;
    }
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void BSTflight::destroyTree()
{
    destroy(root);
    root = NULL;
    nodeCount = 0;
}
// ============================================================
// AVLflight.h  -  Module 5
// Self-balancing BST keyed by callsign. Same public interface as
// BSTflight. After every insert/remove the tree is re-balanced with
// single or double rotations, so height stays about log2(n) even
// when callsigns arrive in alphabetical order.
// Height counting: empty tree = 0, one node = 1.
// ============================================================
#ifndef AVLFLIGHT_H
#define AVLFLIGHT_H

#include <string>

class AVLflight
{
private:
    struct AVLNode
    {
        Flight* data;
        AVLNode* left;
        AVLNode* right;
        int      height;        // height of the subtree rooted here
    };

    AVLNode* root;
    int      nodeCount;

    // height / balance helpers
    int      nodeHeight(AVLNode* node);
    void     updateHeight(AVLNode* node);
    int      balanceFactor(AVLNode* node);      // left height - right height

    // the four rotations (each returns the new root of the subtree)
    AVLNode* rotateLeft(AVLNode* node);
    AVLNode* rotateRight(AVLNode* node);
    AVLNode* rotateLeftRight(AVLNode* node);
    AVLNode* rotateRightLeft(AVLNode* node);
    AVLNode* rebalance(AVLNode* node);          // picks the right rotation

    // recursive helpers
    AVLNode* insertNode(AVLNode* node, Flight* f, bool& inserted);
    AVLNode* removeNode(AVLNode* node, const std::string& callsign, bool& removed);
    Flight* searchNode(AVLNode* node, const std::string& callsign);
    void     inorder(AVLNode* node);
    void     destroy(AVLNode* node);

    AVLflight(const AVLflight&);                // no copying (raw pointers)
    AVLflight& operator=(const AVLflight&);

public:
    AVLflight();
    ~AVLflight();

    void    insert(Flight* f);
    Flight* search(const std::string& callsign);
    bool    remove(const std::string& callsign);    // needed when a flight lands
    void    inorderTraversal();
    int     height();                               // stays logarithmic
    void    destroyTree();
    int     getCount();
};

#endif // AVLFLIGHT_H


// ============================================================
// MODULE 5 - AVLflight
// ============================================================
// ============================================================
// AVLflight.cpp
// ============================================================
#include <iostream>
#include <string>
#include <cstdlib>

using namespace std;

AVLflight::AVLflight()
{
    root = NULL;
    nodeCount = 0;
}

AVLflight::~AVLflight()
{
    destroyTree();
}

// ------------------------------------------------------------
// Height helpers
// ------------------------------------------------------------
int AVLflight::nodeHeight(AVLNode* node)
{
    if (node == NULL)
    {
        return 0;
    }
    return node->height;
}

void AVLflight::updateHeight(AVLNode* node)
{
    int leftHeight  = nodeHeight(node->left);
    int rightHeight = nodeHeight(node->right);
    if (leftHeight > rightHeight)
    {
        node->height = leftHeight + 1;
    }
    else
    {
        node->height = rightHeight + 1;
    }
}

// positive = left side is taller, negative = right side is taller
int AVLflight::balanceFactor(AVLNode* node)
{
    if (node == NULL)
    {
        return 0;
    }
    return nodeHeight(node->left) - nodeHeight(node->right);
}

// ------------------------------------------------------------
// Rotations
//
//  rotateRight (left side too tall)      rotateLeft (right side too tall)
//
//        y                x                   x                  y
//       / \              / \                 / \                / \ |
//      x   C    ->      A   y               A   y      ->      x   C
//     / \                  / \                 / \            / \ |
//    A   B                B   C               B   C          A   B
// ------------------------------------------------------------
AVLflight::AVLNode* AVLflight::rotateRight(AVLNode* y)
{
    AVLNode* x = y->left;
    AVLNode* middle = x->right;

    x->right = y;
    y->left = middle;

    updateHeight(y);        // y is lower now, so update it first
    updateHeight(x);
    return x;
}

AVLflight::AVLNode* AVLflight::rotateLeft(AVLNode* x)
{
    AVLNode* y = x->right;
    AVLNode* middle = y->left;

    y->left = x;
    x->right = middle;

    updateHeight(x);        // x is lower now, so update it first
    updateHeight(y);
    return y;
}

// Left-Right case: the left child is heavy on ITS right side.
// First rotate the left child left, then rotate this node right.
AVLflight::AVLNode* AVLflight::rotateLeftRight(AVLNode* node)
{
    node->left = rotateLeft(node->left);
    return rotateRight(node);
}

// Right-Left case: the right child is heavy on ITS left side.
// First rotate the right child right, then rotate this node left.
AVLflight::AVLNode* AVLflight::rotateRightLeft(AVLNode* node)
{
    node->right = rotateRight(node->right);
    return rotateLeft(node);
}

// ------------------------------------------------------------
// rebalance: refresh the height, then if the balance factor is
// +2 or -2 pick the correct rotation.
// ------------------------------------------------------------
AVLflight::AVLNode* AVLflight::rebalance(AVLNode* node)
{
    updateHeight(node);
    int balance = balanceFactor(node);

    if (balance > 1)                                    // left side too tall
    {
        if (balanceFactor(node->left) >= 0)
        {
            return rotateRight(node);                   // Left-Left
        }
        return rotateLeftRight(node);                   // Left-Right
    }
    if (balance < -1)                                   // right side too tall
    {
        if (balanceFactor(node->right) <= 0)
        {
            return rotateLeft(node);                    // Right-Right
        }
        return rotateRightLeft(node);                   // Right-Left
    }
    return node;                                        // already balanced
}

// ------------------------------------------------------------
// insert: normal BST insert, then rebalance on the way back up
// ------------------------------------------------------------
AVLflight::AVLNode* AVLflight::insertNode(AVLNode* node, Flight* f, bool& inserted)
{
    if (node == NULL)
    {
        AVLNode* fresh = new AVLNode;
        fresh->data   = f;
        fresh->left   = NULL;
        fresh->right  = NULL;
        fresh->height = 1;
        inserted = true;
        return fresh;
    }

    if (f->callsign < node->data->callsign)
    {
        node->left = insertNode(node->left, f, inserted);
    }
    else if (f->callsign > node->data->callsign)
    {
        node->right = insertNode(node->right, f, inserted);
    }
    else
    {
        inserted = false;               // same callsign
        return node;
    }
    return rebalance(node);
}

void AVLflight::insert(Flight* f)
{
    if (f == NULL)
    {
        cout << "[AVL] Cannot insert a null flight." << endl;
        return;
    }
    bool inserted = false;
    root = insertNode(root, f, inserted);
    if (inserted)
    {
        nodeCount++;
    }
    else
    {
        cout << "[AVL] Callsign " << f->callsign << " is already in the tree." << endl;
    }
}

Flight* AVLflight::searchNode(AVLNode* node, const string& callsign)
{
    if (node == NULL)
    {
        return NULL;
    }
    if (callsign < node->data->callsign)
    {
        return searchNode(node->left, callsign);
    }
    if (callsign > node->data->callsign)
    {
        return searchNode(node->right, callsign);
    }
    return node->data;
}

Flight* AVLflight::search(const string& callsign)
{
    return searchNode(root, callsign);
}

// ------------------------------------------------------------
// remove: same 3 cases as the BST, then rebalance on the way up
// (removing a node can also make the tree lopsided)
// ------------------------------------------------------------
AVLflight::AVLNode* AVLflight::removeNode(AVLNode* node, const string& callsign, bool& removed)
{
    if (node == NULL)
    {
        return NULL;
    }

    if (callsign < node->data->callsign)
    {
        node->left = removeNode(node->left, callsign, removed);
    }
    else if (callsign > node->data->callsign)
    {
        node->right = removeNode(node->right, callsign, removed);
    }
    else
    {
        removed = true;

        if (node->left == NULL)
        {
            AVLNode* rightChild = node->right;
            delete node;
            return rightChild;
        }
        if (node->right == NULL)
        {
            AVLNode* leftChild = node->left;
            delete node;
            return leftChild;
        }

        AVLNode* successor = node->right;
        while (successor->left != NULL)
        {
            successor = successor->left;
        }
        node->data = successor->data;

        bool ignored = false;
        node->right = removeNode(node->right, node->data->callsign, ignored);
    }
    return rebalance(node);
}

bool AVLflight::remove(const string& callsign)
{
    bool removed = false;
    root = removeNode(root, callsign, removed);
    if (removed)
    {
        nodeCount--;
    }
    return removed;
}

void AVLflight::inorder(AVLNode* node)
{
    if (node == NULL)
    {
        return;
    }
    inorder(node->left);
    printFlightRow(node->data);
    inorder(node->right);
}

void AVLflight::inorderTraversal()
{
    cout << "===== FLIGHT INDEX (AVL, A-Z by callsign) =====" << endl;
    if (root == NULL)
    {
        cout << "The tree is empty." << endl;
        return;
    }
    printFlightHeader();
    inorder(root);
}

int AVLflight::height()
{
    return nodeHeight(root);
}

int AVLflight::getCount()
{
    return nodeCount;
}

void AVLflight::destroy(AVLNode* node)
{
    if (node == NULL)
    {
        return;
    }
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void AVLflight::destroyTree()
{
    destroy(root);
    root = NULL;
    nodeCount = 0;
}
// ============================================================
// FlightManager.h  -  Member 1 facade (flight lifecycle, Module 10)
// Owns Registration (list + hash table) + BSTflight + AVLflight and
// keeps all four structures in sync.
//
// Tick order (tickAdvance):
//   1. every flight that has arrived: fuel -1, timers +1
//   2. CLEARED flight whose trip time is over -> LANDED
//   3. fuel 0 -> CRASHED
//   4. escalation timers (fuel 5, medical 4, weather 4, mech 5, normal 8)
// ============================================================
#ifndef FLIGHTMANAGER_H
#define FLIGHTMANAGER_H

#include <string>

class FlightManager
{
private:
    Registration registry;
    BSTflight    bst;
    AVLflight    avl;

    int currentTick;        // last tick passed to tickAdvance (0 at game start)
    int landedTotal;        // flights removed with status LANDED
    int crashedTotal;       // flights removed with status CRASHED

    FlightManager(const FlightManager&);                // no copying
    FlightManager& operator=(const FlightManager&);

    // helpers
    void addEvent(EventList& out, int type, const std::string& callsign,
        const std::string& message, int delta, bool loseCondition);
    int  escalationLimit(int priority);
    void removeEverywhere(Flight* f);
    void landOnArrival(Flight* f, int travelTime, EventList& out);
    void crashFlight(Flight* f, const std::string& reason, EventList& out);
    void checkEscalation(Flight* f, EventList& out, bool& removeIt);

public:
    FlightManager();

    // ---- required by Interfaces.h ----
    bool    init(const std::string& flightsFile, const std::string& crewFile);
    Flight* registerFlight(const Flight& f);            // list + hash + BST + AVL
    Flight* findFlight(const std::string& callsign);    // NULL if missing
    bool    landFlight(const std::string& callsign);    // remove from all 4
    void    tickAdvance(int tick, EventList& out);      // appends to 'out'
    void    registerCrew(const Crew& c);
    void    displayFlights();                           // option 15
    void    displayCrew();                              // option 14
    void    compareTreeHeights();                       // option 22
    int     activeCount();
    // copies pointers to all active flights (on radar) into 'out',
    // at most maxCount of them. Returns how many were copied.
    int     getActiveFlights(Flight** out, int maxCount);

    // ---- extra helpers for the Game Loop (Member 2) ----
    void    reset();                                    // start a new game
    int     flightTotal();                              // flights in the registry
    Flight* flightAt(int index);                        // for the radar display
    bool    isOnRadar(const Flight* f);                 // arrived and still flying
    Flight* spawnFromEvent(const ScenarioEvent& e, int tick);
    bool    setPriority(const std::string& callsign, int newPriority);
    bool    clearFlight(const std::string& callsign, const std::string& runway,
        const Route& route);            // option 07 (status CLEARED)
    bool    rerouteFlight(const std::string& callsign, const std::string& runway,
        const Route& route);          // option 08
    int     getLandedCount();
    int     getCrashedCount();
    void    displayManifest();                          // BST, A-Z (free action)
    void    displayHashStats();

    // ---- menu input (options 01, 02, 03, 04, 05) ----
    // mode 0 = option 01 (any priority 1-9)
    // mode 1 = option 04 (normal arrival, priority 9)
    // mode 2 = option 05 (emergency arrival, priority 1-8)
    // Returns the registered flight (or NULL). For modes 1 and 2 the
    // Game Loop then calls EmergencyLanding::dispatch(flight).
    Flight* promptAndRegisterFlight(int mode);
    bool    promptAndRegisterCrew();                    // option 02
    void    promptSearchFlight();                       // option 03
};

#endif // FLIGHTMANAGER_H


// ============================================================
// MODULE 10 - FlightManager
// ============================================================
// ============================================================
// FlightManager.cpp
// ============================================================
#include <iostream>
#include <iomanip>
#include <string>
#include <cstdlib>

using namespace std;

// Not in the manual or Types.h: credibility lost when a MEDICAL flight
// is not landed in time ("passenger casualty (lose credibility)").
// Agree on this value with the team (or move it to Types.h).
const int PEN_MEDICAL_CASUALTY = -20;

// Emergency flights (fuel/medical/weather/mechanical) that land on
// Runway 04 or 17 lose credibility (manual section 6.3 / 7.2).
static bool isBadEmergencyRunway(const string& runway)
{
    return (runway.find("04") != string::npos || runway.find("17") != string::npos);
}

FlightManager::FlightManager()
{
    currentTick  = 0;
    landedTotal  = 0;
    crashedTotal = 0;
}

// ------------------------------------------------------------
// reset: wipe everything for a new game.
// Trees first (they only point at flights), then the registry.
// ------------------------------------------------------------
void FlightManager::reset()
{
    bst.destroyTree();
    avl.destroyTree();
    registry.clearAll();
    currentTick  = 0;
    landedTotal  = 0;
    crashedTotal = 0;
}

// ------------------------------------------------------------
// init: load flights.txt and crew.txt, then put every loaded
// flight into the BST and the AVL tree as well.
// ------------------------------------------------------------
bool FlightManager::init(const string& flightsFile, const string& crewFile)
{
    reset();

    bool flightsOk = registry.loadFlights(flightsFile);
    bool crewOk = registry.loadCrew(crewFile);

    int total = registry.getFlightCount();
    for (int i = 0; i < total; i++)
    {
        Flight* f = registry.flightAt(i);
        bst.insert(f);
        avl.insert(f);
    }

    if (!crewOk)
    {
        cout << "[FlightManager] Warning: no crew data loaded." << endl;
    }
    return flightsOk;
}

// ------------------------------------------------------------
// registerFlight: list + hash table (inside Registration), then BST, AVL
// ------------------------------------------------------------
Flight* FlightManager::registerFlight(const Flight& f)
{
    Flight* stored = registry.addFlight(f);
    if (stored != NULL)
    {
        bst.insert(stored);
        avl.insert(stored);
    }
    return stored;
}

Flight* FlightManager::findFlight(const string& callsign)
{
    return registry.findFlight(callsign);       // hash table, near-instant
}

void FlightManager::registerCrew(const Crew& c)
{
    registry.addCrew(c);
}

// ------------------------------------------------------------
// removeEverywhere: take a flight out of the BST, the AVL tree,
// the hash table and the list. (The Flight memory itself stays
// alive in the retired list, see Registration.h.)
// ------------------------------------------------------------
void FlightManager::removeEverywhere(Flight* f)
{
    string key = f->callsign;       // copy: safe to use after the removals

    if (f->status == STATUS_LANDED)
    {
        landedTotal++;
    }
    else if (f->status == STATUS_CRASHED)
    {
        crashedTotal++;
    }

    bst.remove(key);
    avl.remove(key);
    registry.removeFlight(key);
}

// ------------------------------------------------------------
// landFlight: land (or remove) one flight by callsign.
// If the Game Loop already set status to INTERCEPTED (hostile
// aircraft) or CRASHED, that status is kept.
// ------------------------------------------------------------
bool FlightManager::landFlight(const string& callsign)
{
    Flight* f = registry.findFlight(callsign);
    if (f == NULL)
    {
        cout << "[ATC Error] Flight " << callsign << " not found." << endl;
        return false;
    }
    if (f->status != STATUS_INTERCEPTED && f->status != STATUS_CRASHED)
    {
        f->status = STATUS_LANDED;
    }
    removeEverywhere(f);
    return true;
}

// ------------------------------------------------------------
// Counting / access helpers
// ------------------------------------------------------------
int FlightManager::flightTotal()
{
    return registry.getFlightCount();
}

Flight* FlightManager::flightAt(int index)
{
    return registry.flightAt(index);
}

bool FlightManager::isOnRadar(const Flight* f)
{
    if (f == NULL)
    {
        return false;
    }
    return (f->status == STATUS_ACTIVE || f->status == STATUS_CLEARED) &&
           f->arrivalTick <= currentTick;
}

int FlightManager::activeCount()
{
    int count = 0;
    int total = registry.getFlightCount();
    for (int i = 0; i < total; i++)
    {
        if (isOnRadar(registry.flightAt(i)))
        {
            count++;
        }
    }
    return count;
}

// ------------------------------------------------------------
// getActiveFlights: fills 'out' with pointers to every flight that is
// on the radar (arrived and still ACTIVE/CLEARED). Used by GameUI for
// the radar display and to dispatch the flights loaded from flights.txt.
// ------------------------------------------------------------
int FlightManager::getActiveFlights(Flight** out, int maxCount)
{
    if (out == NULL || maxCount <= 0)
    {
        return 0;
    }
    int copied = 0;
    int total = registry.getFlightCount();
    for (int i = 0; i < total && copied < maxCount; i++)
    {
        Flight* f = registry.flightAt(i);
        if (isOnRadar(f))
        {
            out[copied] = f;
            copied++;
        }
    }
    return copied;
}

int FlightManager::getLandedCount()
{
    return landedTotal;
}

int FlightManager::getCrashedCount()
{
    return crashedTotal;
}

// ------------------------------------------------------------
// Displays
// ------------------------------------------------------------
void FlightManager::displayFlights()
{
    registry.displayAllFlights();
}

void FlightManager::displayCrew()
{
    registry.displayAllCrew();
}

void FlightManager::displayManifest()
{
    bst.inorderTraversal();
}

void FlightManager::displayHashStats()
{
    registry.displayHashStats();
}

// ------------------------------------------------------------
// compareTreeHeights (option 22): the demo required by the manual.
// 15 callsigns in ALPHABETICAL order go into a fresh BST and a fresh
// AVL tree. The BST becomes a straight line (height 15), the AVL
// stays balanced (height 4).
// ------------------------------------------------------------
void FlightManager::compareTreeHeights()
{
    const int DEMO_COUNT = 15;
    Flight demo[DEMO_COUNT];

    for (int i = 0; i < DEMO_COUNT; i++)
    {
        demo[i] = makeBlankFlight();
        string name = "DM-";
        name += (char)('0' + (i + 1) / 10);
        name += (char)('0' + (i + 1) % 10);
        demo[i].callsign = name;                    // DM-01 ... DM-15
    }

    BSTflight demoBst;
    AVLflight demoAvl;
    for (int i = 0; i < DEMO_COUNT; i++)
    {
        demoBst.insert(&demo[i]);
        demoAvl.insert(&demo[i]);
    }

    cout << "===== BST vs AVL HEIGHTS =====" << endl;
    cout << "Inserted " << DEMO_COUNT << " callsigns in alphabetical order (DM-01 ... DM-15)" << endl;
    cout << left << setw(10) << "" << setw(8) << "BST" << "AVL" << endl;
    cout << setw(10) << "Nodes" << setw(8) << demoBst.getCount() << demoAvl.getCount() << endl;
    cout << setw(10) << "Height" << setw(8) << demoBst.height() << demoAvl.height() << right << endl;
    cout << "Live game trees: BST height " << bst.height()
         << ", AVL height " << avl.height()
         << " (" << avl.getCount() << " flights)" << endl;
}

// ------------------------------------------------------------
// addEvent: append one event to the list (ignored if the list is full)
// ------------------------------------------------------------
void FlightManager::addEvent(EventList& out, int type, const string& callsign,
                             const string& message, int delta, bool loseCondition)
{
    if (out.count < 0)
    {
        out.count = 0;
    }
    if (out.count >= MAX_EVENTS_PER_TICK)
    {
        return;
    }
    out.items[out.count].type            = type;
    out.items[out.count].callsign        = callsign;
    out.items[out.count].message         = message;
    out.items[out.count].credibilityDelta = delta;
    out.items[out.count].isLoseCondition = loseCondition;
    out.count++;
}

// ticks an ACTIVE flight may wait before its priority's failure happens
int FlightManager::escalationLimit(int priority)
{
    switch (priority)
    {
        case PRI_FUEL:       return 5;
        case PRI_MEDICAL:    return 4;
        case PRI_WEATHER:    return 4;
        case PRI_MECHANICAL: return 5;
        case PRI_NORMAL:     return 8;
        default:             return 0;      // war/hijack/cyber/missing = Member 3
    }
}

void FlightManager::crashFlight(Flight* f, const string& reason, EventList& out)
{
    f->status = STATUS_CRASHED;
    addEvent(out, EVT_FLIGHT_CRASHED, f->callsign,
             f->callsign + ": " + reason + " Flight CRASHED.", PEN_CRASH, true);
}

// ------------------------------------------------------------
// landOnArrival: a CLEARED flight finished its trip
// ------------------------------------------------------------
void FlightManager::landOnArrival(Flight* f, int travelTime, EventList& out)
{
    string unit = "ticks";
    if (travelTime == 1)
    {
        unit = "tick";
    }
    cout << "  " << f->callsign << " traversed " << f->currentSector << " -> "
         << f->assignedRunway << " (" << travelTime << " " << unit << "). LANDED." << endl;

    f->status = STATUS_LANDED;
    addEvent(out, EVT_FLIGHT_LANDED, f->callsign,
             f->callsign + " landed safely.", CRED_LAND, false);

    bool emergency = (f->priorityLevel >= PRI_FUEL && f->priorityLevel <= PRI_MECHANICAL);
    if (emergency && isBadEmergencyRunway(f->assignedRunway))
    {
        addEvent(out, EVT_NONE, f->callsign,
                 f->callsign + ": emergency landing on a non-emergency runway.",
                 PEN_BAD_RUNWAY, false);
    }
}

// ------------------------------------------------------------
// checkEscalation: has an unresolved flight waited too long?
//   fuel / weather / mechanical -> crash
//   medical                     -> passenger casualty (timer restarts)
//   normal                      -> develops a fuel problem (becomes FUEL)
// Sets removeIt = true when the flight crashed.
// ------------------------------------------------------------
void FlightManager::checkEscalation(Flight* f, EventList& out, bool& removeIt)
{
    int limit = escalationLimit(f->priorityLevel);
    if (limit == 0 || f->ticksUnresolved < limit)
    {
        return;
    }

    if (f->priorityLevel == PRI_FUEL)
    {
        crashFlight(f, "FUEL emergency not landed in time.", out);
        removeIt = true;
    }
    else if (f->priorityLevel == PRI_WEATHER)
    {
        crashFlight(f, "WEATHER diversion not rerouted in time.", out);
        removeIt = true;
    }
    else if (f->priorityLevel == PRI_MECHANICAL)
    {
        crashFlight(f, "MECHANICAL failure not landed in time.", out);
        removeIt = true;
    }
    else if (f->priorityLevel == PRI_MEDICAL)
    {
        addEvent(out, EVT_CASUALTY, f->callsign,
                 f->callsign + ": MEDICAL emergency not landed in time. Passenger casualty.",
                 PEN_MEDICAL_CASUALTY, false);
        f->ticksUnresolved = 0;
    }
    else if (f->priorityLevel == PRI_NORMAL)
    {
        f->priorityLevel = PRI_FUEL;
        f->ticksUnresolved = 0;
        addEvent(out, EVT_NONE, f->callsign,
                 f->callsign + " waited too long and now reports a FUEL problem.", 0, false);
    }
}

// ------------------------------------------------------------
// tickAdvance: one simulated tick (30 simulated seconds)
// 'tick' is the number of the tick that is starting.
// Prints one line per flight ("BB-876 fuel 15 -> 14"); the Game
// Loop prints the "--- TICK n / 30 ---" and "Simulation advance:"
// lines before calling this. Landings / crashes / casualties are
// appended to 'out' (the caller sets out.count = 0 first).
// ------------------------------------------------------------
void FlightManager::tickAdvance(int tick, EventList& out)
{
    currentTick = tick;

    int total = registry.getFlightCount();
    int oldFuel[HASH_TABLE_SIZE];
    for (int i = 0; i < total; i++)
    {
        oldFuel[i] = registry.flightAt(i)->fuelRemaining;
    }

    registry.updateAllFlights(tick);        // fuel - 1, timers + 1

    string doomed[HASH_TABLE_SIZE];         // callsigns to remove after the loop
    int doomedCount = 0;

    for (int i = 0; i < total; i++)
    {
        Flight* f = registry.flightAt(i);

        if (f->arrivalTick > tick)
        {
            continue;                       // has not entered the airspace yet
        }
        if (f->status != STATUS_ACTIVE && f->status != STATUS_CLEARED)
        {
            continue;
        }

        // trip time of a cleared flight (1 tick if no route was stored)
        int travelTime = 1;
        if (f->route.valid && f->route.totalCost > 0)
        {
            travelTime = f->route.totalCost;
        }

        if (f->status == STATUS_CLEARED && f->routeStep >= travelTime)
        {
            landOnArrival(f, travelTime, out);
            doomed[doomedCount] = f->callsign;
            doomedCount++;
            continue;
        }

        cout << "  " << f->callsign << " fuel " << setfill('0') << setw(2) << oldFuel[i]
             << " -> " << setw(2) << f->fuelRemaining << setfill(' ') << endl;

        if (f->fuelRemaining <= 0)
        {
            crashFlight(f, "out of fuel.", out);
            doomed[doomedCount] = f->callsign;
            doomedCount++;
            continue;
        }

        if (f->status == STATUS_ACTIVE)
        {
            bool removeIt = false;
            checkEscalation(f, out, removeIt);
            if (removeIt)
            {
                doomed[doomedCount] = f->callsign;
                doomedCount++;
            }
        }
    }

    for (int k = 0; k < doomedCount; k++)
    {
        Flight* f = registry.findFlight(doomed[k]);
        if (f != NULL)
        {
            removeEverywhere(f);
        }
    }
}

// ------------------------------------------------------------
// spawnFromEvent: a scenario line creates a flight. If the callsign
// already exists (e.g. "Hijack BB-876") the existing flight is
// returned. New flights get default values (fuel 10, 0 passengers).
// ------------------------------------------------------------
Flight* FlightManager::spawnFromEvent(const ScenarioEvent& e, int tick)
{
    Flight* existing = registry.findFlight(e.callsign);
    if (existing != NULL)
    {
        return existing;
    }

    Flight f = makeBlankFlight();
    f.callsign      = e.callsign;
    f.aircraftType  = e.aircraftType;
    f.airline       = "Unknown";
    f.origin        = "Unknown";
    f.destination   = "Unknown";
    f.currentSector = e.sector;
    f.fuelRemaining = 10;
    f.arrivalTick   = tick;
    if (e.priorityLevel >= PRI_WAR && e.priorityLevel <= PRI_NORMAL)
    {
        f.priorityLevel = e.priorityLevel;
    }
    return registerFlight(f);
}

// ------------------------------------------------------------
// setPriority: change a flight's priority and restart its timer
// (used by scenario events and by option 10 "Escalate Priority")
// ------------------------------------------------------------
bool FlightManager::setPriority(const string& callsign, int newPriority)
{
    Flight* f = registry.findFlight(callsign);
    if (f == NULL)
    {
        cout << "[ATC Error] Flight " << callsign << " not found." << endl;
        return false;
    }
    if (newPriority < PRI_WAR || newPriority > PRI_NORMAL)
    {
        cout << "[ATC Error] Priority must be between 1 and 9." << endl;
        return false;
    }
    f->priorityLevel = newPriority;
    f->ticksUnresolved = 0;
    return true;
}

// ------------------------------------------------------------
// clearFlight: "cleared for landing" (option 07).
// The flight keeps flying for route.totalCost ticks, then lands.
// The caller (Game Loop) saves an undo snapshot BEFORE calling.
// ------------------------------------------------------------
bool FlightManager::clearFlight(const string& callsign, const string& runway,
                                const Route& route)
{
    Flight* f = registry.findFlight(callsign);
    if (f == NULL)
    {
        cout << "[ATC Error] Flight " << callsign << " not found." << endl;
        return false;
    }
    if (f->status != STATUS_ACTIVE)
    {
        cout << "[ATC Error] " << callsign << " is not waiting for clearance." << endl;
        return false;
    }
    f->assignedRunway = runway;
    f->route = route;
    f->routeStep = 0;
    f->ticksUnresolved = 0;
    f->status = STATUS_CLEARED;
    return true;
}

// ------------------------------------------------------------
// rerouteFlight (option 08): new runway + new route, progress and
// timer restart. A WEATHER flight is considered handled (NORMAL).
// ------------------------------------------------------------
bool FlightManager::rerouteFlight(const string& callsign, const string& runway,
                                  const Route& route)
{
    Flight* f = registry.findFlight(callsign);
    if (f == NULL)
    {
        cout << "[ATC Error] Flight " << callsign << " not found." << endl;
        return false;
    }
    if (f->status != STATUS_ACTIVE && f->status != STATUS_CLEARED)
    {
        cout << "[ATC Error] " << callsign << " cannot be rerouted." << endl;
        return false;
    }
    f->assignedRunway = runway;
    f->route = route;
    f->routeStep = 0;
    f->ticksUnresolved = 0;
    if (f->priorityLevel == PRI_WEATHER)
    {
        f->priorityLevel = PRI_NORMAL;
    }
    return true;
}

// ============================================================
// Menu input. Everything is read with getline (never cin >>), so a
// bad entry cannot leave junk in the input buffer.
// ============================================================

// Ask for a non-empty text without '|'. Returns false if input ended.
static bool askText(const string& prompt, string& out)
{
    while (true)
    {
        cout << prompt;
        if (!getline(cin, out))
        {
            return false;
        }
        out = GameIUtrimText(out);
        if (out.length() == 0)
        {
            cout << "[ATC Error] Input cannot be empty." << endl;
        }
        else if (out.find('|') != string::npos)
        {
            cout << "[ATC Error] The '|' character is not allowed." << endl;
        }
        else
        {
            return true;
        }
    }
}

// Ask for a whole number between minValue and maxValue.
static bool askInt(const string& prompt, int minValue, int maxValue, int& out)
{
    string text;
    while (true)
    {
        cout << prompt;
        if (!getline(cin, text))
        {
            return false;
        }
        text = GameIUtrimText(text);
        if (!parseInt(text, out))
        {
            cout << "[ATC Error] Please enter a whole number." << endl;
        }
        else if (out < minValue || out > maxValue)
        {
            cout << "[ATC Error] Value must be between " << minValue
                 << " and " << maxValue << "." << endl;
        }
        else
        {
            return true;
        }
    }
}

Flight* FlightManager::promptAndRegisterFlight(int mode)
{
    Flight f = makeBlankFlight();
    string callsign;

    while (true)
    {
        if (!askText("Callsign: ", callsign))
        {
            return NULL;
        }
        if (callsign.find(' ') != string::npos)
        {
            cout << "[ATC Error] A callsign cannot contain spaces." << endl;
        }
        else if (registry.findFlight(callsign) != NULL)
        {
            cout << "[ATC Error] Callsign " << callsign << " is already registered." << endl;
        }
        else
        {
            break;
        }
    }
    f.callsign = callsign;

    if (!askText("Aircraft type: ", f.aircraftType) ||
        !askText("Airline: ", f.airline) ||
        !askText("Origin: ", f.origin) ||
        !askText("Destination: ", f.destination) ||
        !askInt("Passenger count (0-500): ", 0, 500, f.passengerCount) ||
        !askInt("Fuel remaining in ticks (1-99): ", 1, 99, f.fuelRemaining) ||
        !askText("Current sector: ", f.currentSector) ||
        !askText("Assigned runway: ", f.assignedRunway))
    {
        return NULL;
    }

    if (mode == 1)
    {
        f.priorityLevel = PRI_NORMAL;
    }
    else if (mode == 2)
    {
        if (!askInt("Emergency priority (1=War 2=Hijack 3=Cyber 4=Missing 5=Fuel "
                    "6=Medical 7=Weather 8=Mechanical): ", PRI_WAR, PRI_MECHANICAL,
                    f.priorityLevel))
        {
            return NULL;
        }
    }
    else
    {
        if (!askInt("Priority (1-9, 9 = normal): ", PRI_WAR, PRI_NORMAL, f.priorityLevel))
        {
            return NULL;
        }
    }

    f.arrivalTick = currentTick;
    f.status = STATUS_ACTIVE;

    Flight* stored = registerFlight(f);
    if (stored != NULL)
    {
        cout << "Flight " << stored->callsign << " registered." << endl;
    }
    return stored;
}

bool FlightManager::promptAndRegisterCrew()
{
    Crew c;
    if (!askText("Employee ID: ", c.employeeID) ||
        !askText("Name: ", c.name) ||
        !askText("Role (Pilot / Co-Pilot / Cabin Crew): ", c.role) ||
        !askText("Assigned callsign: ", c.assignedCallsign))
    {
        return false;
    }
    if (registry.findFlight(c.assignedCallsign) == NULL)
    {
        cout << "[ATC Error] Flight " << c.assignedCallsign
             << " is not registered. Crew not added." << endl;
        return false;
    }
    registerCrew(c);
    cout << "Crew member " << c.name << " registered." << endl;
    return true;
}

void FlightManager::promptSearchFlight()
{
    string callsign;
    if (!askText("Callsign to search: ", callsign))
    {
        return;
    }
    Flight* f = findFlight(callsign);
    if (f == NULL)
    {
        cout << "[ATC Error] Flight " << callsign << " not found." << endl;
        return;
    }
    printFlightHeader();
    printFlightRow(f);
    cout << "Airline: " << f->airline << "   Route: " << f->origin << " -> "
         << f->destination << "   Passengers: " << f->passengerCount << endl;
    registry.displayCrewFor(callsign);
}
// ============================================================
// EmergencyLanding.h  -  Module 2 (Member 2)
// Custom FIFO queue (linked list) for normal arrivals and a
// custom array-based min-heap for emergency arrivals.
// Heap order: priorityLevel first, then arrivalTick (earlier wins).
// No STL containers are used anywhere in this module.
// ============================================================
#ifndef EMERGENCY_LANDING_H
#define EMERGENCY_LANDING_H

#include <string>

class EmergencyLanding {
private:
    // A pending-arrival record. The callsign / priority / arrivalTick are
    // COPIED from the flight so that display, removal and heap ordering
    // never touch a Flight* that may already have been freed by Member 1.
    struct PendingEntry {
        Flight*     flight;
        std::string callsign;
        int         priorityLevel;
        int         arrivalTick;
    };

    // Singly linked queue node (normal arrivals, FIFO)
    struct QueueNode {
        PendingEntry entry;
        QueueNode*   next;
    };

    QueueNode*    qFront;        // dequeue side
    QueueNode*    qRear;         // enqueue side
    int           qCount;

    PendingEntry* heapArray;     // dynamic array, index 0 = root
    int           heapSize;
    int           heapCapacity;

    // copying is disabled (the class owns raw memory)
    EmergencyLanding(const EmergencyLanding&);
    EmergencyLanding& operator=(const EmergencyLanding&);

    static PendingEntry makeEntry(Flight* f);
    static bool hasHigherPriority(const PendingEntry& a, const PendingEntry& b);
    void growHeap();
    int  siftUp(int index);
    void siftDown(int index);
    void removeHeapAt(int index);

public:
    EmergencyLanding();
    ~EmergencyLanding();

    // ---- queue (normal arrivals, FIFO) ----
    void    enqueueNormal(Flight* f);
    Flight* dequeueNormal();
    Flight* frontNormal();
    bool    isEmptyNormal();
    void    displayNormalQueue();

    // ---- heap (emergencies: priorityLevel, then arrivalTick) ----
    void    insertEmergency(Flight* f);
    Flight* extractMin();
    Flight* peekMin();
    bool    isEmptyHeap();
    void    displayHeap();

    // ---- integration ----
    // queue first if non-empty, otherwise heap; nullptr if nothing pending
    Flight* processNextLanding();
    // normal (priority 9) -> queue, everything else -> heap
    void    dispatch(Flight* f);
    // option 13
    void    displayPending();

    // ---- extra helpers used by GameUI ----
    bool    removeByCallsign(const std::string& callsign);  // from queue or heap
    void    updatePriority(Flight* f);                      // re-dispatch after a priority change
    bool    contains(const std::string& callsign);
    int     normalCount();
    int     emergencyCount();
    void    clear();                                        // empties both structures
};

#endif // EMERGENCY_LANDING_H


// ============================================================
// MODULE 2 - EmergencyLanding
// ============================================================
// ============================================================
// EmergencyLanding.cpp  -  Module 2 (Member 2)
// ============================================================
#include <iostream>
#include <iomanip>

using std::cout;
using std::endl;

// ---------------- construction / destruction ----------------

EmergencyLanding::EmergencyLanding()
    : qFront(0), qRear(0), qCount(0),
      heapArray(0), heapSize(0), heapCapacity(16) {
    heapArray = new PendingEntry[heapCapacity];
}

EmergencyLanding::~EmergencyLanding() {
    clear();
    delete[] heapArray;
    heapArray = 0;
}

// Frees every queue node and empties the heap.
void EmergencyLanding::clear() {
    while (qFront != 0) {
        QueueNode* victim = qFront;
        qFront = qFront->next;
        delete victim;
    }
    qRear = 0;
    qCount = 0;
    heapSize = 0;
}

// ---------------- private helpers ----------------

// Builds a PendingEntry from a flight (copies the sort keys).
EmergencyLanding::PendingEntry EmergencyLanding::makeEntry(Flight* f) {
    PendingEntry e;
    e.flight        = f;
    e.callsign      = f->callsign;
    e.priorityLevel = f->priorityLevel;
    e.arrivalTick   = f->arrivalTick;
    return e;
}

// Two-field comparison required by the manual:
// lower priorityLevel wins; on a tie the earlier arrivalTick wins.
bool EmergencyLanding::hasHigherPriority(const PendingEntry& a, const PendingEntry& b) {
    if (a.priorityLevel != b.priorityLevel)
        return a.priorityLevel < b.priorityLevel;
    return a.arrivalTick < b.arrivalTick;
}

// Doubles the heap array when it is full.
void EmergencyLanding::growHeap() {
    int newCapacity = heapCapacity * 2;
    PendingEntry* bigger = new PendingEntry[newCapacity];
    for (int i = 0; i < heapSize; i++)
        bigger[i] = heapArray[i];
    delete[] heapArray;
    heapArray = bigger;
    heapCapacity = newCapacity;
}

// Moves the element at 'index' up until the heap property holds.
// Returns the final index of the element.
int EmergencyLanding::siftUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (hasHigherPriority(heapArray[index], heapArray[parent])) {
            PendingEntry temp = heapArray[index];
            heapArray[index]  = heapArray[parent];
            heapArray[parent] = temp;
            index = parent;
        } else {
            break;
        }
    }
    return index;
}

// Moves the element at 'index' down until the heap property holds.
void EmergencyLanding::siftDown(int index) {
    while (true) {
        int left  = 2 * index + 1;
        int right = 2 * index + 2;
        if (left >= heapSize) break;

        int best = left;
        if (right < heapSize && hasHigherPriority(heapArray[right], heapArray[left]))
            best = right;

        if (hasHigherPriority(heapArray[best], heapArray[index])) {
            PendingEntry temp = heapArray[index];
            heapArray[index]  = heapArray[best];
            heapArray[best]   = temp;
            index = best;
        } else {
            break;
        }
    }
}

// Removes an arbitrary element: overwrite with the last one, then repair.
void EmergencyLanding::removeHeapAt(int index) {
    int last = heapSize - 1;
    if (index == last) {
        heapSize--;
        return;
    }
    heapArray[index] = heapArray[last];
    heapSize--;
    int moved = siftUp(index);
    siftDown(moved);
}

// ---------------- queue operations ----------------

// Appends a normal arrival at the rear of the FIFO queue.
void EmergencyLanding::enqueueNormal(Flight* f) {
    if (f == 0) return;
    QueueNode* node = new QueueNode;
    node->entry = makeEntry(f);
    node->next  = 0;
    if (qRear == 0) {
        qFront = node;
        qRear  = node;
    } else {
        qRear->next = node;
        qRear = node;
    }
    qCount++;
}

// Removes and returns the flight at the front (nullptr if empty).
Flight* EmergencyLanding::dequeueNormal() {
    if (qFront == 0) return 0;
    QueueNode* node = qFront;
    Flight* f = node->entry.flight;
    qFront = qFront->next;
    if (qFront == 0) qRear = 0;
    delete node;
    qCount--;
    return f;
}

// Returns the front flight without removing it.
Flight* EmergencyLanding::frontNormal() {
    return (qFront == 0) ? 0 : qFront->entry.flight;
}

bool EmergencyLanding::isEmptyNormal() {
    return qFront == 0;
}

void EmergencyLanding::displayNormalQueue() {
    cout << "  Normal landing queue (FIFO): " << qCount << " flight(s)" << endl;
    if (qFront == 0) {
        cout << "    (empty)" << endl;
        return;
    }
    int position = 1;
    for (QueueNode* cur = qFront; cur != 0; cur = cur->next) {
        cout << "    " << position << ". " << std::left << std::setw(10) << cur->entry.callsign
             << " arrived tick " << cur->entry.arrivalTick << endl;
        position++;
    }
}

// ---------------- heap operations ----------------

void EmergencyLanding::insertEmergency(Flight* f) {
    if (f == 0) return;
    if (heapSize == heapCapacity) growHeap();
    heapArray[heapSize] = makeEntry(f);
    siftUp(heapSize);
    heapSize++;
}

// Removes and returns the most urgent emergency (nullptr if empty).
Flight* EmergencyLanding::extractMin() {
    if (heapSize == 0) return 0;
    Flight* top = heapArray[0].flight;
    heapSize--;
    if (heapSize > 0) {
        heapArray[0] = heapArray[heapSize];
        siftDown(0);
    }
    return top;
}

Flight* EmergencyLanding::peekMin() {
    return (heapSize == 0) ? 0 : heapArray[0].flight;
}

bool EmergencyLanding::isEmptyHeap() {
    return heapSize == 0;
}

// Prints the emergencies in dispatch order. The heap array itself is only
// partially ordered, so a temporary copy is selection-sorted for display.
void EmergencyLanding::displayHeap() {
    cout << "  Emergency heap (priority, then arrival): " << heapSize << " flight(s)" << endl;
    if (heapSize == 0) {
        cout << "    (empty)" << endl;
        return;
    }
    PendingEntry* temp = new PendingEntry[heapSize];
    for (int i = 0; i < heapSize; i++) temp[i] = heapArray[i];

    for (int i = 0; i < heapSize; i++) {
        int best = i;
        for (int j = i + 1; j < heapSize; j++)
            if (hasHigherPriority(temp[j], temp[best])) best = j;
        PendingEntry swap = temp[i];
        temp[i] = temp[best];
        temp[best] = swap;

        cout << "    " << (i + 1) << ". " << std::left << std::setw(10) << temp[i].callsign
             << " priority " << temp[i].priorityLevel
             << "  arrived tick " << temp[i].arrivalTick << endl;
    }
    delete[] temp;
}

// ---------------- integration ----------------

// Manual rule: queue first if non-empty, otherwise the heap.
Flight* EmergencyLanding::processNextLanding() {
    if (!isEmptyNormal()) return dequeueNormal();
    if (!isEmptyHeap())   return extractMin();
    return 0;
}

// Normal arrivals go to the queue; every other priority goes to the heap.
void EmergencyLanding::dispatch(Flight* f) {
    if (f == 0) return;
    if (f->priorityLevel >= PRI_NORMAL) enqueueNormal(f);
    else                                insertEmergency(f);
}

// Option 13: show everything that is waiting for a landing.
void EmergencyLanding::displayPending() {
    cout << "---------------- PENDING ARRIVALS ----------------" << endl;
    displayHeap();
    displayNormalQueue();
    cout << "--------------------------------------------------" << endl;
}

// ---------------- extra helpers ----------------

// Removes a flight (by callsign) from the queue or heap. True if found.
bool EmergencyLanding::removeByCallsign(const std::string& callsign) {
    QueueNode* prev = 0;
    for (QueueNode* cur = qFront; cur != 0; prev = cur, cur = cur->next) {
        if (cur->entry.callsign == callsign) {
            if (prev == 0) qFront = cur->next;
            else           prev->next = cur->next;
            if (cur == qRear) qRear = prev;
            delete cur;
            qCount--;
            return true;
        }
    }
    for (int i = 0; i < heapSize; i++) {
        if (heapArray[i].callsign == callsign) {
            removeHeapAt(i);
            return true;
        }
    }
    return false;
}

// Called after a flight's priority changed (escalate / undo):
// pulls it out of the old place and dispatches it again. A flight that is
// already flying (CLEARED) is only removed - it must not wait again.
void EmergencyLanding::updatePriority(Flight* f) {
    if (f == 0) return;
    removeByCallsign(f->callsign);
    if (f->status == STATUS_ACTIVE) dispatch(f);
}

bool EmergencyLanding::contains(const std::string& callsign) {
    for (QueueNode* cur = qFront; cur != 0; cur = cur->next)
        if (cur->entry.callsign == callsign) return true;
    for (int i = 0; i < heapSize; i++)
        if (heapArray[i].callsign == callsign) return true;
    return false;
}

int EmergencyLanding::normalCount()    { return qCount; }
int EmergencyLanding::emergencyCount() { return heapSize; }
// ============================================================
// CommandHistory.h  -  Module 3 (Member 2)
// Doubly linked command log + linked-list stacks for undo and redo.
// No STL containers are used.
// ============================================================
#ifndef COMMAND_HISTORY_H
#define COMMAND_HISTORY_H

#include <string>

// Lets CommandHistory find a flight again by callsign at undo/redo time,
// so a flight that has since landed (and been freed) is never touched.
// GameUI implements this with a small adapter around FlightManager.
class FlightLookup {
public:
    virtual ~FlightLookup() {}
    virtual Flight* findByCallsign(const std::string& callsign) = 0;
};

class CommandHistory {
private:
    // Doubly linked list node: one logged command
    struct CommandNode {
        int          number;
        std::string  action;
        std::string  callsign;
        CommandNode* prev;
        CommandNode* next;
    };

    // Stack node (singly linked): a snapshot of one flight's state
    struct SnapshotNode {
        Flight*        flight;
        FlightSnapshot snap;
        SnapshotNode*  next;
    };

    CommandNode*  head;           // oldest command
    CommandNode*  tail;           // newest command
    int           commandCount;
    int           nextNumber;

    SnapshotNode* undoTop;        // undo stack
    SnapshotNode* redoTop;        // redo stack
    int           undoSize;
    int           redoSize;

    Flight*       lastRestoredFlight;
    std::string   lastError;

    CommandHistory(const CommandHistory&);
    CommandHistory& operator=(const CommandHistory&);

    static FlightSnapshot captureState(Flight* f);
    static void           applySnapshot(Flight* f, const FlightSnapshot& s);
    static void           pushNode(SnapshotNode*& top, int& size, Flight* f, const FlightSnapshot& s);
    static SnapshotNode*  popNode(SnapshotNode*& top, int& size);
    static void           clearStack(SnapshotNode*& top, int& size);
    bool                  restoreFrom(SnapshotNode*& fromTop, int& fromSize,
                                      SnapshotNode*& toTop,   int& toSize,
                                      FlightLookup* lookup, const char* verb);

public:
    CommandHistory();
    ~CommandHistory();

    // append one entry to the doubly linked log
    void logCommand(const std::string& action, const std::string& callsign);
    // remember the state a flight had BEFORE a command changed it
    void pushSnapshot(Flight* f, const FlightSnapshot& priorState);
    // pop and restore the previous state; false if nothing to undo
    bool undo(FlightLookup* lookup = 0);
    // re-apply the state that the last undo reverted
    bool redo(FlightLookup* lookup = 0);
    // print the last 'count' commands, newest first
    void displayHistory(int count);
    // print only the newest command
    void displayLastCommand();

    // helpers for GameUI
    static FlightSnapshot makeSnapshot(Flight* f);     // snapshot of current state
    Flight*  getLastRestoredFlight();                  // flight touched by last undo/redo
    std::string getLastError();                        // reason the last undo/redo failed
    int      undoDepth();
    int      redoDepth();
    int      totalCommands();
};

#endif // COMMAND_HISTORY_H


// ============================================================
// MODULE 3 - CommandHistory
// ============================================================
// ============================================================
// CommandHistory.cpp  -  Module 3 (Member 2)
// ============================================================
#include <iostream>

using std::cout;
using std::endl;

// ---------------- construction / destruction ----------------

CommandHistory::CommandHistory()
    : head(0), tail(0), commandCount(0), nextNumber(1),
      undoTop(0), redoTop(0), undoSize(0), redoSize(0),
      lastRestoredFlight(0), lastError("") {
}

CommandHistory::~CommandHistory() {
    while (head != 0) {
        CommandNode* victim = head;
        head = head->next;
        delete victim;
    }
    tail = 0;
    clearStack(undoTop, undoSize);
    clearStack(redoTop, redoSize);
}

// ---------------- snapshot helpers ----------------

// Copies the undoable fields of a flight into a snapshot.
FlightSnapshot CommandHistory::captureState(Flight* f) {
    FlightSnapshot s;
    s.callsign     = f->callsign;
    s.prevRunway   = f->assignedRunway;
    s.prevPriority = f->priorityLevel;
    s.prevSector   = f->currentSector;
    s.prevStatus   = f->status;
    return s;
}

FlightSnapshot CommandHistory::makeSnapshot(Flight* f) {
    return captureState(f);
}

// Writes a snapshot's values back into the flight.
void CommandHistory::applySnapshot(Flight* f, const FlightSnapshot& s) {
    f->assignedRunway = s.prevRunway;
    f->priorityLevel  = s.prevPriority;
    f->currentSector  = s.prevSector;
    f->status         = s.prevStatus;
}

void CommandHistory::pushNode(SnapshotNode*& top, int& size, Flight* f, const FlightSnapshot& s) {
    SnapshotNode* node = new SnapshotNode;
    node->flight = f;
    node->snap   = s;
    node->next   = top;
    top = node;
    size++;
}

CommandHistory::SnapshotNode* CommandHistory::popNode(SnapshotNode*& top, int& size) {
    if (top == 0) return 0;
    SnapshotNode* node = top;
    top = top->next;
    node->next = 0;
    size--;
    return node;
}

void CommandHistory::clearStack(SnapshotNode*& top, int& size) {
    while (top != 0) {
        SnapshotNode* victim = top;
        top = top->next;
        delete victim;
    }
    size = 0;
}

// ---------------- command log (doubly linked list) ----------------

void CommandHistory::logCommand(const std::string& action, const std::string& callsign) {
    CommandNode* node = new CommandNode;
    node->number   = nextNumber++;
    node->action   = action;
    node->callsign = callsign;
    node->next     = 0;
    node->prev     = tail;
    if (tail != 0) tail->next = node;
    else           head = node;
    tail = node;
    commandCount++;
}

// Prints the last 'count' commands, newest first (walks tail -> prev).
void CommandHistory::displayHistory(int count) {
    cout << "---------------- COMMAND HISTORY ----------------" << endl;
    if (tail == 0) {
        cout << "  (no commands issued yet)" << endl;
    } else {
        int shown = 0;
        for (CommandNode* cur = tail; cur != 0 && shown < count; cur = cur->prev) {
            cout << "  #" << cur->number << "  " << cur->action;
            if (!cur->callsign.empty()) cout << "  [" << cur->callsign << "]";
            cout << endl;
            shown++;
        }
    }
    cout << "-------------------------------------------------" << endl;
}

void CommandHistory::displayLastCommand() {
    if (tail == 0) {
        cout << "  No commands issued yet." << endl;
        return;
    }
    cout << "  Last command: #" << tail->number << "  " << tail->action;
    if (!tail->callsign.empty()) cout << "  [" << tail->callsign << "]";
    cout << endl;
}

// ---------------- undo / redo (stacks) ----------------

// A brand-new undoable command invalidates anything that was undone before.
void CommandHistory::pushSnapshot(Flight* f, const FlightSnapshot& priorState) {
    if (f == 0) return;
    pushNode(undoTop, undoSize, f, priorState);
    clearStack(redoTop, redoSize);
}

// Shared engine for undo and redo: pops one node from 'from', swaps the
// flight's current state with the snapshot, and pushes the swapped-out
// state onto 'to' so the opposite operation can reverse it.
bool CommandHistory::restoreFrom(SnapshotNode*& fromTop, int& fromSize,
                                 SnapshotNode*& toTop,   int& toSize,
                                 FlightLookup* lookup, const char* verb) {
    lastError = "";
    lastRestoredFlight = 0;

    SnapshotNode* node = popNode(fromTop, fromSize);
    if (node == 0) {
        lastError = std::string("Nothing to ") + verb + ".";
        return false;
    }

    // Re-find the flight if a lookup is supplied (it may have landed since).
    Flight* target = node->flight;
    if (lookup != 0) target = lookup->findByCallsign(node->snap.callsign);

    if (target == 0) {
        lastError = "Flight " + node->snap.callsign + " is no longer active; cannot " + verb + ".";
        delete node;
        return false;
    }

    FlightSnapshot current = captureState(target);   // state we are about to overwrite
    applySnapshot(target, node->snap);
    pushNode(toTop, toSize, target, current);

    lastRestoredFlight = target;
    cout << "  [" << verb << "] " << target->callsign
         << " -> runway '" << target->assignedRunway << "', priority " << target->priorityLevel
         << ", sector '" << target->currentSector << "'" << endl;
    delete node;
    return true;
}

bool CommandHistory::undo(FlightLookup* lookup) {
    return restoreFrom(undoTop, undoSize, redoTop, redoSize, lookup, "undo");
}

bool CommandHistory::redo(FlightLookup* lookup) {
    return restoreFrom(redoTop, redoSize, undoTop, undoSize, lookup, "redo");
}

// ---------------- small getters ----------------

Flight*     CommandHistory::getLastRestoredFlight() { return lastRestoredFlight; }
std::string CommandHistory::getLastError()          { return lastError; }
int         CommandHistory::undoDepth()             { return undoSize; }
int         CommandHistory::redoDepth()             { return redoSize; }
int         CommandHistory::totalCommands()         { return commandCount; }
// ============================================================
// LeaderBoard.h  -  Module 11 (Member 2)
// Reads scenario.txt and rules.txt, appends results to leaderboard.txt
// and prints the ranked leaderboard (own sort, no STL).
// ============================================================
#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include <string>

// Filled by LeaderBoard::loadScenario
struct ScenarioData {
    ScenarioEvent events[100];
    int           count;
};

// Filled from rules.txt (defaults are used if the file is missing/corrupt)
struct GameRules {
    int maxTicks;
    int startCredibility;
};

class LeaderBoard {
private:
    // one parsed line of leaderboard.txt
    struct LeaderEntry {
        int         id;
        std::string cro;
        std::string result;
        int         cred;
        int         ticks;
        int         crashes;
        int         hijacks;
        int         breaches;
        std::string date;
    };

    std::string leaderboardFile;

    static std::string trim(const std::string& s);
    static bool        parseInt(const std::string& s, int& value);
    static int         splitFields(const std::string& line, char delimiter,
                                   std::string* fields, int maxFields);
    static std::string currentDate();
    static bool        ranksHigher(const LeaderEntry& a, const LeaderEntry& b);
    static void        sortEntries(LeaderEntry* entries, int count);
    int                countEntries();

public:
    LeaderBoard(const std::string& fileName = "leaderboard.txt");

    bool loadScenario(const std::string& filename, ScenarioData& out);
    bool loadRules(const std::string& filename, GameRules& out);
    void saveResult(const std::string& commander, const std::string& result,
                    int credibility, int ticks, int crashes, int hijacks,
                    int breaches);   // appends to leaderboard.txt
    void displayLeaderboard();       // sorted: Win > cred > ticks > date
};

#endif // LEADERBOARD_H


// ============================================================
// MODULE 11 - LeaderBoard
// ============================================================
// ============================================================
// LeaderBoard.cpp  -  Module 11 (Member 2)
//
// scenario.txt format (one event per line, '#' starts a comment):
//     tick|priority|callsign|aircraftType|sector|threatActor
// (a comma may be used instead of '|'; threatActor is optional)
//
// rules.txt format:
//     maxTicks=30
//     startCredibility=100
//
// leaderboard.txt line format:
//     #|CRO|Result|Cred|Ticks|Crash|Hijack|Breach|Date
// ============================================================
#include <iostream>
#include <fstream>
#include <iomanip>
#include <ctime>

using std::cout;
using std::endl;

// ---------------- small utilities ----------------

LeaderBoard::LeaderBoard(const std::string& fileName) : leaderboardFile(fileName) {
}

// Removes leading/trailing spaces, tabs and carriage returns.
std::string LeaderBoard::trim(const std::string& s) {
    size_t start = 0;
    size_t end = s.length();
    while (start < end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n'))
        start++;
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n'))
        end--;
    return s.substr(start, end - start);
}

// Safe integer parser (no exceptions). Returns false for anything that is
// not an optionally signed run of at most 9 digits.
bool LeaderBoard::parseInt(const std::string& text, int& value) {
    std::string s = trim(text);
    if (s.empty()) return false;
    size_t i = 0;
    bool negative = false;
    if (s[0] == '-' || s[0] == '+') {
        negative = (s[0] == '-');
        i = 1;
    }
    if (i >= s.length() || s.length() - i > 9) return false;
    int result = 0;
    for (; i < s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        result = result * 10 + (s[i] - '0');
    }
    value = negative ? -result : result;
    return true;
}

// Splits 'line' at 'delimiter' into at most maxFields trimmed fields.
// Returns the number of fields stored. A trailing empty field counts.
int LeaderBoard::splitFields(const std::string& line, char delimiter,
                             std::string* fields, int maxFields) {
    int count = 0;
    std::string current = "";
    for (size_t i = 0; i <= line.length(); i++) {
        if (i == line.length() || line[i] == delimiter) {
            if (count < maxFields) fields[count] = trim(current);
            count++;
            current = "";
        } else {
            current += line[i];
        }
    }
    return (count < maxFields) ? count : maxFields;
}

// "YYYY-MM-DD HH:MM" - sorts correctly as plain text, so it can be used
// directly as the final leaderboard tiebreaker.
std::string LeaderBoard::currentDate() {
    time_t now = time(0);
    struct tm parts;
#ifdef _MSC_VER
    localtime_s(&parts, &now);
#else
    struct tm* p = localtime(&now);
    parts = *p;
#endif
    char buffer[32];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &parts);
    return std::string(buffer);
}

// ---------------- scenario.txt ----------------

bool LeaderBoard::loadScenario(const std::string& filename, ScenarioData& out) {
    out.count = 0;
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        cout << "[ATC Error] Cannot open scenario file '" << filename << "'." << endl;
        return false;
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        lineNumber++;
        line = trim(line);
        if (line.empty() || line[0] == '#' || (line.length() > 1 && line[0] == '/' && line[1] == '/'))
            continue;

        char delimiter = (line.find('|') != std::string::npos) ? '|' : ',';
        std::string fields[6];
        int n = splitFields(line, delimiter, fields, 6);

        int tick = 0, priority = 0;
        if (n < 5 || !parseInt(fields[0], tick) || !parseInt(fields[1], priority) ||
            tick < 0 || priority < PRI_WAR || priority > PRI_NORMAL || fields[2].empty()) {
            cout << "[ATC Error] Skipping malformed line " << lineNumber
                 << " in " << filename << "." << endl;
            continue;
        }
        if (out.count >= 100) {
            cout << "[ATC Error] Scenario limit (100 events) reached; ignoring the rest." << endl;
            break;
        }

        ScenarioEvent& e = out.events[out.count];
        e.tick          = tick;
        e.priorityLevel = priority;
        e.callsign      = fields[2];
        e.aircraftType  = fields[3];
        e.sector        = fields[4];
        e.threatActor   = (n >= 6) ? fields[5] : "";
        out.count++;
    }
    file.close();
    return out.count > 0;
}

// ---------------- rules.txt ----------------

// Returns true if the file was read correctly. On any problem the safe
// defaults (30 ticks, 100 credibility) are used and false is returned.
bool LeaderBoard::loadRules(const std::string& filename, GameRules& out) {
    out.maxTicks = MAX_TICKS;
    out.startCredibility = START_CREDIBILITY;

    std::ifstream file(filename.c_str());
    if (!file.is_open()) return false;

    int ticks = MAX_TICKS;
    int cred = START_CREDIBILITY;
    bool gotTicks = false, gotCred = false, corrupt = false;
    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) { corrupt = true; break; }

        std::string key = trim(line.substr(0, eq));
        std::string valueText = line.substr(eq + 1);
        for (size_t i = 0; i < key.length(); i++)           // lower-case the key
            if (key[i] >= 'A' && key[i] <= 'Z') key[i] = (char)(key[i] - 'A' + 'a');

        int value = 0;
        if (!parseInt(valueText, value)) { corrupt = true; break; }
        if (key == "maxticks")              { ticks = value; gotTicks = true; }
        else if (key == "startcredibility") { cred  = value; gotCred  = true; }
        // unknown keys are ignored
    }
    file.close();

    if (corrupt || !gotTicks || !gotCred || ticks < 1 || ticks > 100 || cred < 1 || cred > MAX_CREDIBILITY)
        return false;

    out.maxTicks = ticks;
    out.startCredibility = cred;
    return true;
}

// ---------------- leaderboard.txt ----------------

// Number of valid result lines already stored (used for the '#' column).
int LeaderBoard::countEntries() {
    std::ifstream file(leaderboardFile.c_str());
    if (!file.is_open()) return 0;
    int count = 0;
    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        count++;
    }
    return count;
}

void LeaderBoard::saveResult(const std::string& commander, const std::string& result,
                             int credibility, int ticks, int crashes, int hijacks,
                             int breaches) {
    int id = countEntries() + 1;
    std::ofstream file(leaderboardFile.c_str(), std::ios::app);
    if (!file.is_open()) {
        cout << "[ATC Error] Could not open " << leaderboardFile << " to save the result." << endl;
        return;
    }
    file << id << '|' << commander << '|' << result << '|' << credibility << '|'
         << ticks << '|' << crashes << '|' << hijacks << '|' << breaches << '|'
         << currentDate() << endl;
    file.close();
    cout << "Result saved to leaderboard." << endl;
}

// Ranking rules from the manual (section 7.2):
// WIN above LOSE, then higher credibility, then more ticks, then newer date.
bool LeaderBoard::ranksHigher(const LeaderEntry& a, const LeaderEntry& b) {
    int ra = (a.result == "WIN") ? 1 : 0;
    int rb = (b.result == "WIN") ? 1 : 0;
    if (ra != rb) return ra > rb;
    if (a.cred != b.cred) return a.cred > b.cred;
    if (a.ticks != b.ticks) return a.ticks > b.ticks;
    return a.date > b.date;
}

// Own insertion sort (the manual forbids std::sort).
void LeaderBoard::sortEntries(LeaderEntry* entries, int count) {
    for (int i = 1; i < count; i++) {
        LeaderEntry key = entries[i];
        int j = i - 1;
        while (j >= 0 && ranksHigher(key, entries[j])) {
            entries[j + 1] = entries[j];
            j--;
        }
        entries[j + 1] = key;
    }
}

void LeaderBoard::displayLeaderboard() {
    std::ifstream file(leaderboardFile.c_str());
    cout << "\n+=================== LEADERBOARD ===================+" << endl;
    if (!file.is_open()) {
        cout << "  No results saved yet." << endl;
        cout << "+===================================================+" << endl;
        return;
    }

    int capacity = 16, count = 0;
    LeaderEntry* entries = new LeaderEntry[capacity];

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        std::string f[9];
        int n = splitFields(line, '|', f, 9);
        LeaderEntry e;
        if (n < 9 || !parseInt(f[0], e.id) || !parseInt(f[3], e.cred) || !parseInt(f[4], e.ticks) ||
            !parseInt(f[5], e.crashes) || !parseInt(f[6], e.hijacks) || !parseInt(f[7], e.breaches))
            continue;                                   // skip corrupt lines
        e.cro = f[1];
        e.result = f[2];
        e.date = f[8];

        if (count == capacity) {                        // grow the dynamic array
            LeaderEntry* bigger = new LeaderEntry[capacity * 2];
            for (int i = 0; i < count; i++) bigger[i] = entries[i];
            delete[] entries;
            entries = bigger;
            capacity *= 2;
        }
        entries[count++] = e;
    }
    file.close();

    if (count == 0) {
        cout << "  No results saved yet." << endl;
    } else {
        sortEntries(entries, count);
        cout << "  " << std::left << std::setw(5) << "Rank" << std::setw(14) << "CRO"
             << std::setw(7) << "Result" << std::setw(6) << "Cred" << std::setw(7) << "Ticks"
             << std::setw(7) << "Crash" << std::setw(7) << "Hijack" << std::setw(7) << "Breach"
             << "Date" << endl;
        cout << "  ---------------------------------------------------------------------" << endl;
        for (int i = 0; i < count; i++) {
            cout << "  " << std::left << std::setw(5) << (i + 1)
                 << std::setw(14) << entries[i].cro
                 << std::setw(7) << entries[i].result
                 << std::setw(6) << entries[i].cred
                 << std::setw(7) << entries[i].ticks
                 << std::setw(7) << entries[i].crashes
                 << std::setw(7) << entries[i].hijacks
                 << std::setw(7) << entries[i].breaches
                 << entries[i].date << endl;
        }
    }
    cout << "+===================================================+" << endl;
    delete[] entries;
}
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


// ============================================================
// MODULE 6 - SpaceGraph
// ============================================================
// ============================================================
// SpaceGraph.cpp  -  Module 6: Airspace Network 
// ============================================================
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

static bool sgParseInt(const string& s, int& out) {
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
static int sgSplitFields(const string& line, string* parts, int maxParts) {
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
        int fields = sgSplitFields(line, parts, 4);
        string kind = toLower(parts[0]);

        if (kind == "sector" && fields == 2) {
            addSector(parts[1]);
        }
        else if (kind == "corridor" && fields == 4) {
            int w = 0;
            if (!sgParseInt(parts[3], w) || w <= 0) {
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


// ============================================================
// MODULE 7 - RadarSweep
// ============================================================
// RadarSweep.cpp  -  Module 7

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


// ============================================================
// MODULE 8 - RouteFinder
// ============================================================
// ============================================================
// RouteFinder.cpp  -  Module 8: Fastest Intercept Route 
// ============================================================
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

// ============================================================
// RadarMST.h  -  Module 9: Minimum Radar Coverage (Member 3)
// Prim's Minimum Spanning Tree over SpaceGraph (Module 6).
// Uses a custom array-based Min-Heap (no STL containers) to
// greedily expand minimum-cost radar coverage from Control Tower.
// ============================================================
#ifndef RADARMST_H
#define RADARMST_H

#include <string>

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


// ============================================================
// MODULE 9 - RadarMST
// ============================================================
// ============================================================
// RadarMST.cpp  -  Module 9: Minimum Radar Coverage (Member 3)
// Prim's Algorithm using a custom Min-Heap
// ============================================================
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

// ============================================================
// ThreatManager.h  -  Module 10 Threat & Missing Flight Engine
// Handles:
//   - Separate linked list of MissingFlight records (Manual 4.4 / 6.5)
//   - Active War, Hijack, and Cyber threats (Manual 6.4 / 6.6 / 7.2)
//   - Corridor disable & Control Tower degradation escalation
// No STL containers used.
// ============================================================
#ifndef THREATMANAGER_H
#define THREATMANAGER_H

#include <string>

struct MissingNode {
    MissingFlight data;
    MissingNode* next;
    MissingNode(const MissingFlight& mf) : data(mf), next(nullptr) {}
};

struct ActiveThreat {
    int         priorityLevel;   // PRI_WAR (1), PRI_HIJACK (2), PRI_CYBER (3)
    std::string callsign;        // e.g., "BB-876" or "NA-640"
    std::string sector;          // affected sector
    std::string threatActor;     // e.g., "NullAir", "Phantom Root", "Dangling Jet"
    int         spawnTick;
    int         windowTicks;     // 2 for War, 3 for Hijack, 3 for Cyber
    bool        corridorDisabled;
    bool        towerDegraded;
    bool        resolved;
    int         disabledFrom;    // corridor this threat disabled (-1 = none),
    int         disabledTo;      // remembered so reset() can switch it back on
};

struct ThreatNode {
    ActiveThreat data;
    ThreatNode* next;
    ThreatNode(const ActiveThreat& t) : data(t), next(nullptr) {}
};

class ThreatManager {
private:
    SpaceGraph* graph;
    RadarSweep* radar;
    MissingNode* missingHead;
    ThreatNode* threatHead;
    bool         towerDegradedState;

    void clearAll();                 // frees the lists (does not touch the graph)
    void restoreCorridors();         // re-enables corridors disabled by cyber threats
    std::string normalizeSector(const std::string& name);  // scenario/CRO spelling -> graph name
    static void pushEvent(EventList& out, int type, const std::string& callsign,
        const std::string& msg, int credDelta, bool lose);
    static void lookupMissingDefaults(const std::string& flightName,
        int& outWindow, int& outCredThreshold);
    bool disableOneCorridorInSector(const std::string& sectorName,
        std::string& outDisabledDesc, int& outFrom, int& outTo);
    static std::string toLowerCopy(const std::string& s);
    static bool equalsIgnoreCase(const std::string& a, const std::string& b);
    static std::string intToString(int v);

    ThreatManager(const ThreatManager&) = delete;
    ThreatManager& operator=(const ThreatManager&) = delete;

public:
    ThreatManager(SpaceGraph* g, RadarSweep* r);
    ~ThreatManager();

    // Reset state for a new game. Also switches back on every corridor that
    // a cyber threat of this manager had disabled.
    void reset();

    // [integration] Spawn a threat or missing flight from a ScenarioEvent
    void spawnThreat(const ScenarioEvent& e, int currentTick);

    // [integration] Advance timers each tick; appends failures/alarms to 'out'
    void tick(int currentTick, EventList& out);

    // Option 19: checks credibility threshold, runs BFS, returns result
    bool searchMissing(const std::string& flightName, int currentCred,
        EventList& out);

    // Option 09: intercept hijack (by callsign) or war hostiles (by callsign or sector)
    bool intercept(const std::string& callsignOrSector, EventList& out);

    // Option 07 on a war hostile: clears (lands/diverts) the hostile with this
    // callsign for the same +30 credibility as an intercept. Returns false and
    // adds no event if the callsign is not an active war hostile, so the
    // caller can carry on with the normal clear-for-runway logic.
    bool clearHostile(const std::string& callsign, EventList& out);

    // Option 11: counter cyber intrusion in a sector
    bool counterCyber(const std::string& sector, EventList& out);

    // True when an uncountered cyber attack has degraded the Control Tower
    bool isTowerDegraded();

    // Prints active threats and unresolved missing flights
    void displayThreats();
};

#endif // THREATMANAGER_H


// ============================================================
// MODULE 10 - ThreatManager
// ============================================================
// ============================================================
// ThreatManager.cpp  -  Threat & Missing Flight Engine 
// ============================================================
#include <iostream>

using namespace std;

string ThreatManager::toLowerCopy(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.size(); i++) {
        if (r[i] >= 'A' && r[i] <= 'Z') r[i] = (char)(r[i] - 'A' + 'a');
    }
    return r;
}

bool ThreatManager::equalsIgnoreCase(const string& a, const string& b) {
    return toLowerCopy(a) == toLowerCopy(b);
}

string ThreatManager::intToString(int v) {
    if (v == 0) return "0";
    bool negative = v < 0;
    if (negative) v = -v;
    string r;
    while (v > 0) {
        r = (char)('0' + v % 10) + r;
        v /= 10;
    }
    return negative ? "-" + r : r;
}

// One line of an alert box, padded so the right border lines up with the
// top/bottom edge ("+" + 60 "=" + "+" = 62 characters wide).
static string boxLine(const string& text) {
    string line = "| " + text;
    while (line.size() < 60) line += ' ';
    return line + " |";
}

static const char* BOX_EDGE = "+============================================================+";

string ThreatManager::normalizeSector(const string& name) {
    if (graph == nullptr) return name;
    int idx = graph->indexOf(name);
    return (idx >= 0) ? graph->nameOf(idx) : name;
}

void ThreatManager::pushEvent(EventList& out, int type, const string& callsign,
    const string& msg, int credDelta, bool lose) {
    if (out.count >= MAX_EVENTS_PER_TICK) return;
    GameEvent& ev = out.items[out.count++];
    ev.type = type;
    ev.callsign = callsign;
    ev.message = msg;
    ev.credibilityDelta = credDelta;
    ev.isLoseCondition = lose;
}
void ThreatManager::lookupMissingDefaults(const string& flightName,
    int& outWindow, int& outCredThreshold) {
    string key = toLowerCopy(flightName);
    if (key == "mh370") {
        outWindow = 6;
        outCredThreshold = 63;
    }
    else if (key == "pk404") {
        outWindow = 9;
        outCredThreshold = 54;
    }
    else if (key == "ft739") {
        outWindow = 13;
        outCredThreshold = 40;
    }
    else if (key == "ga542") {
        outWindow = 15;
        outCredThreshold = 38;
    }
    else {
        outWindow = 9;
        outCredThreshold = 50;
    }
}

// ------------------------------------------------------------
// Construction / Destruction / Reset
// ------------------------------------------------------------
ThreatManager::ThreatManager(SpaceGraph* g, RadarSweep* r) {
    graph = g;
    radar = r;
    missingHead = nullptr;
    threatHead = nullptr;
    towerDegradedState = false;
}

ThreatManager::~ThreatManager() {
    clearAll();
}

void ThreatManager::clearAll() {
    while (missingHead != nullptr) {
        MissingNode* old = missingHead;
        missingHead = missingHead->next;
        delete old;
    }
    while (threatHead != nullptr) {
        ThreatNode* old = threatHead;
        threatHead = threatHead->next;
        delete old;
    }
    towerDegradedState = false;
}

void ThreatManager::restoreCorridors() {
    if (graph == nullptr) return;
    for (ThreatNode* cur = threatHead; cur != nullptr; cur = cur->next) {
        if (cur->data.disabledFrom >= 0 && cur->data.disabledTo >= 0) {
            graph->enableCorridor(cur->data.disabledFrom, cur->data.disabledTo);
        }
    }
}

void ThreatManager::reset() {
    restoreCorridors();      
    clearAll();
}

// ------------------------------------------------------------
// Spawning Threats & Missing Flights from ScenarioEvent

void ThreatManager::spawnThreat(const ScenarioEvent& e, int currentTick) {
    string sectorName = normalizeSector(e.sector);

    if (e.priorityLevel == PRI_MISSING) {
        MissingFlight mf;
        mf.flightName = e.callsign;
        mf.lastKnownSector = sectorName;
        mf.spawnTick = currentTick;
        mf.resolved = false;
        lookupMissingDefaults(e.callsign, mf.tickWindow, mf.credThreshold);

        MissingNode* node = new MissingNode(mf);
        node->next = missingHead;
        missingHead = node;

        cout << BOX_EDGE << "\n";
        cout << boxLine("*** MISSING FLIGHT ***") << "\n";
        cout << boxLine(mf.flightName + " lost radar contact over " + mf.lastKnownSector + ".") << "\n";
        cout << boxLine("Last known position recorded.") << "\n";
        cout << boxLine("BFS search window: " + intToString(mf.tickWindow) + " ticks.") << "\n";
        cout << boxLine("Credibility threshold: " + intToString(mf.credThreshold)) << "\n";
        cout << BOX_EDGE << "\n";
        return;
    }

    if (e.priorityLevel == PRI_WAR ||
        e.priorityLevel == PRI_HIJACK ||
        e.priorityLevel == PRI_CYBER) {

        ActiveThreat t;
        t.priorityLevel = e.priorityLevel;
        t.callsign = e.callsign;
        t.sector = sectorName;
        t.threatActor = e.threatActor.empty() ? "Unknown" : e.threatActor;
        t.spawnTick = currentTick;
        t.corridorDisabled = false;
        t.towerDegraded = false;
        t.resolved = false;
        t.disabledFrom = -1;
        t.disabledTo = -1;

        if (e.priorityLevel == PRI_WAR)         t.windowTicks = 2;
        else if (e.priorityLevel == PRI_HIJACK) t.windowTicks = 3;
        else                                    t.windowTicks = 3; 

        string others;
        if (e.priorityLevel == PRI_WAR) {
            for (ThreatNode* cur = threatHead; cur != nullptr; cur = cur->next) {
                if (!cur->data.resolved && cur->data.priorityLevel == PRI_WAR &&
                    equalsIgnoreCase(cur->data.sector, t.sector)) {
                    others = cur->data.callsign + (others.empty() ? "" : ", " + others);
                }
            }
        }

        ThreatNode* node = new ThreatNode(t);
        node->next = threatHead;
        threatHead = node;

        if (e.priorityLevel == PRI_WAR && !others.empty()) {
            string how = (others.find(',') == string::npos) ? "both" : "all";
            cout << BOX_EDGE << "\n";
            cout << boxLine("*** CHECK SIX - WAR EVENT - FURBALL ***") << "\n";
            cout << boxLine("THREAT:   " + t.threatActor + " hostiles - " + others + " AND " + t.callsign) << "\n";
            cout << boxLine("LOCATION: " + t.sector + " - " + how + " in same sector") << "\n";
            cout << boxLine("PRIORITY: WAR (Level 1) | WINDOW: " + intToString(t.windowTicks) + " ticks") << "\n";
            cout << boxLine("Failure:  Mission fail if not handled.") << "\n";
            cout << BOX_EDGE << "\n";
        }
        else if (e.priorityLevel == PRI_WAR) {
            cout << BOX_EDGE << "\n";
            cout << boxLine("*** CHECK SIX - WAR EVENT ***") << "\n";
            cout << boxLine("THREAT:   " + t.threatActor + " hostile - " + t.callsign) << "\n";
            cout << boxLine("LOCATION: " + t.sector) << "\n";
            cout << boxLine("PRIORITY: WAR (Level 1) | WINDOW: " + intToString(t.windowTicks) + " ticks") << "\n";
            cout << boxLine("Failure:  Mission fail if not handled.") << "\n";
            cout << BOX_EDGE << "\n";
        }
        else if (e.priorityLevel == PRI_HIJACK) {
            cout << BOX_EDGE << "\n";
            cout << boxLine("*** MAYDAY MAYDAY MAYDAY ***") << "\n";
            cout << boxLine(t.callsign + ": Suspected hijack, squawking 7500.") << "\n";
            cout << boxLine("THREAT:   " + t.threatActor) << "\n";
            cout << boxLine("PRIORITY: HIJACK (Level 2) | WINDOW: " + intToString(t.windowTicks) + " ticks") << "\n";
            cout << BOX_EDGE << "\n";
        }
        else if (e.priorityLevel == PRI_CYBER) {
            cout << BOX_EDGE << "\n";
            cout << boxLine("*** CYBER ALERT ***") << "\n";
            cout << boxLine("Radar Relay (" + t.sector + ") reports") << "\n";
            cout << boxLine("intrusion by " + t.threatActor + ".") << "\n";
            cout << boxLine("PRIORITY: CYBER (Level 3) | WINDOW: " + intToString(t.windowTicks) + " ticks") << "\n";
            cout << boxLine("If not countered: corridor disabled / tower degraded.") << "\n";
            cout << BOX_EDGE << "\n";
        }
    }
}

// ------------------------------------------------------------
// Helper: Disable one enabled corridor connected to sectorName
// ------------------------------------------------------------
bool ThreatManager::disableOneCorridorInSector(const string& sectorName,
    string& outDisabledDesc, int& outFrom, int& outTo) {
    if (graph == nullptr) return false;
    int u = graph->indexOf(sectorName);
    if (u < 0) return false;

    int n = graph->getSectorCount();
    int* nb = new int[n];
    int count = graph->getNeighbors(u, nb, nullptr, n);
    bool disabled = false;

    if (count > 0) {
        int v = nb[0];
        graph->disableCorridor(u, v);
        outFrom = u;
        outTo = v;
        outDisabledDesc = graph->nameOf(u) + " <-> " + graph->nameOf(v);
        disabled = true;
    }
    delete[] nb;
    return disabled;
}

// ------------------------------------------------------------
// Tick Escalation
// ------------------------------------------------------------
void ThreatManager::tick(int currentTick, EventList& out) {
    for (MissingNode* cur = missingHead; cur != nullptr; cur = cur->next) {
        if (cur->data.resolved) continue;
        int elapsed = currentTick - cur->data.spawnTick;
        if (elapsed >= cur->data.tickWindow) {
            cur->data.resolved = true;
            string msg = "CRITICAL: Missing flight " + cur->data.flightName +
                " breached Restricted Zone! Hijack-style alarm triggered.";
            cout << "[ALARM] " << msg << "\n";
            pushEvent(out, EVT_MISSING_BREACH, cur->data.flightName,
                msg, PEN_HIJACK_FAIL, true);
        }
    }

    bool anyTowerDegraded = false;
    for (ThreatNode* cur = threatHead; cur != nullptr; cur = cur->next) {
        if (cur->data.resolved) continue;
        int elapsed = currentTick - cur->data.spawnTick;

        if (cur->data.priorityLevel == PRI_WAR) {
            if (elapsed >= cur->data.windowTicks) {
                cur->data.resolved = true;
                string msg = "MISSION FAIL: Hostile aircraft " + cur->data.callsign +
                    " (" + cur->data.threatActor + ") was not intercepted in time.";
                cout << "[ALARM] " << msg << "\n";
                pushEvent(out, EVT_WAR_FAILED, cur->data.callsign, msg, 0, true);
            }
        }
        else if (cur->data.priorityLevel == PRI_HIJACK) {
            if (elapsed >= cur->data.windowTicks) {
                cur->data.resolved = true;
                string msg = "MISSION FAIL: Hijacked flight " + cur->data.callsign +
                    " disappeared from airspace!";
                cout << "[ALARM] " << msg << "\n";
                pushEvent(out, EVT_HIJACK_FAILED, cur->data.callsign,
                    msg, PEN_HIJACK_FAIL, true);
            }
        }
        else if (cur->data.priorityLevel == PRI_CYBER) {
            // Escalation stage 1 (2 ticks): disable one corridor
            if (elapsed >= 2 && !cur->data.corridorDisabled) {
                cur->data.corridorDisabled = true;
                string desc;
                int fromIdx = -1, toIdx = -1;
                if (disableOneCorridorInSector(cur->data.sector, desc, fromIdx, toIdx)) {
                    cur->data.disabledFrom = fromIdx;     
                    cur->data.disabledTo = toIdx;
                    string msg = "CYBER ESCALATION: Corridor " + desc +
                        " disabled due to intrusion in " + cur->data.sector + "!";
                    cout << "[CYBER ALERT] " << msg << "\n";
                    pushEvent(out, EVT_CYBER_CORRIDOR_DISABLED, cur->data.sector,
                        msg, PEN_CYBER_FAIL, false);
                }
            }
            // Escalation stage 2 (3 ticks): Control Tower degraded
            if (elapsed >= 3 && !cur->data.towerDegraded) {
                cur->data.towerDegraded = true;
                string msg = "CYBER CRITICAL: Control Tower degraded! Routing now costs 2 actions.";
                cout << "[CYBER ALERT] " << msg << "\n";
                pushEvent(out, EVT_CYBER_TOWER_DISABLED, cur->data.sector,
                    msg, 0, false);
            }
            if (cur->data.towerDegraded) {
                anyTowerDegraded = true;
            }
        }
    }
    towerDegradedState = anyTowerDegraded;
}

// ------------------------------------------------------------
// Option 19: Search for Missing Flight
// ------------------------------------------------------------
bool ThreatManager::searchMissing(const string& flightName, int currentCred,
    EventList& out) {
    MissingNode* target = nullptr;
    string wantedSector = normalizeSector(flightName);   
    for (MissingNode* cur = missingHead; cur != nullptr; cur = cur->next) {
        if (cur->data.resolved) continue;
        if (equalsIgnoreCase(cur->data.flightName, flightName) ||
            equalsIgnoreCase(cur->data.lastKnownSector, wantedSector)) {
            target = cur;
            break;
        }
    }

    int wrongPenalty = towerDegradedState ? (PEN_WRONG_COMMAND * 2) : PEN_WRONG_COMMAND;

    if (target == nullptr) {
        string msg = "No active missing flight matching '" + flightName + "'.";
        cout << "[ATC Error] " << msg << "\n";
        pushEvent(out, EVT_NONE, flightName, msg, wrongPenalty, false);
        return false;
    }

    if (currentCred < target->data.credThreshold) {
        string msg = "Insufficient credibility (" + intToString(currentCred) +
            " < " + intToString(target->data.credThreshold) +
            ") to launch BFS search for " + target->data.flightName + ".";
        cout << "[ATC Error] " << msg << "\n";
        pushEvent(out, EVT_NONE, target->data.flightName, msg, wrongPenalty, false);
        return false;
    }

    bool found = (radar != nullptr) &&
        radar->searchMissingFlight(target->data.lastKnownSector);

    if (found) {
        target->data.resolved = true;
        string msg = "Flight " + target->data.flightName + " located in " +
            target->data.lastKnownSector + ". Credibility +" +
            intToString(CRED_MISSING_FOUND) + ".";
        cout << msg << "\n";
        pushEvent(out, EVT_MISSING_FOUND, target->data.flightName,
            msg, CRED_MISSING_FOUND, false);
        return true;
    }
    else {
        string msg = "BFS search failed: " + target->data.lastKnownSector +
            " is unreachable from Control Tower!";
        cout << "[ATC Warning] " << msg << "\n";
        pushEvent(out, EVT_NONE, target->data.flightName, msg, 0, false);
        return false;
    }
}

// ------------------------------------------------------------
// Option 09: Intercept Hijack or War Hostile(s)
// ------------------------------------------------------------
bool ThreatManager::intercept(const string& callsignOrSector, EventList& out) {
    int wrongPenalty = towerDegradedState ? (PEN_WRONG_COMMAND * 2) : PEN_WRONG_COMMAND;

    int matchedSectorIdx = (graph != nullptr) ? graph->indexOf(callsignOrSector) : -1;
    string resolvedSectorName = (matchedSectorIdx >= 0) ? graph->nameOf(matchedSectorIdx) : "";

    int warResolvedCount = 0;
    bool hijackResolved = false;
    string resolvedCallsigns;

    for (ThreatNode* cur = threatHead; cur != nullptr; cur = cur->next) {
        if (cur->data.resolved) continue;

        bool matchCallsign = equalsIgnoreCase(cur->data.callsign, callsignOrSector);
        bool matchSector = !resolvedSectorName.empty() &&
            equalsIgnoreCase(cur->data.sector, resolvedSectorName);

        if (cur->data.priorityLevel == PRI_WAR && (matchCallsign || matchSector)) {
            cur->data.resolved = true;
            if (!resolvedCallsigns.empty()) resolvedCallsigns += ", ";
            resolvedCallsigns += cur->data.callsign;
            warResolvedCount++;
        }
        else if (cur->data.priorityLevel == PRI_HIJACK && matchCallsign) {
            cur->data.resolved = true;
            resolvedCallsigns = cur->data.callsign;
            hijackResolved = true;
            break;
        }
    }

    if (warResolvedCount > 0) {
        string msg = (warResolvedCount > 1)
            ? "Furball countered in " + resolvedSectorName + "! Hostiles (" +
            resolvedCallsigns + ") intercepted."
            : "Hostile aircraft " + resolvedCallsigns + " intercepted.";
        cout << msg << " Credibility +" << CRED_WAR_COUNTER << ".\n";
        pushEvent(out, EVT_THREAT_RESOLVED, resolvedCallsigns,
            msg, CRED_WAR_COUNTER, false);
        return true;
    }

    if (hijackResolved) {
        string msg = "Intercept team dispatched. Hijack on " + resolvedCallsigns + " countered.";
        cout << msg << " Credibility +" << CRED_HIJACK_COUNTER << ".\n";
        pushEvent(out, EVT_THREAT_RESOLVED, resolvedCallsigns,
            msg, CRED_HIJACK_COUNTER, false);
        return true;
    }

    string msg = "No active War or Hijack threat matching '" + callsignOrSector + "'.";
    cout << "[ATC Error] " << msg << "\n";
    pushEvent(out, EVT_NONE, callsignOrSector, msg, wrongPenalty, false);
    return false;
}

// ------------------------------------------------------------
// Option 07 on a war hostile: clear it 
// ------------------------------------------------------------
bool ThreatManager::clearHostile(const string& callsign, EventList& out) {
    for (ThreatNode* cur = threatHead; cur != nullptr; cur = cur->next) {
        if (cur->data.resolved) continue;
        if (cur->data.priorityLevel == PRI_WAR &&
            equalsIgnoreCase(cur->data.callsign, callsign)) {
            cur->data.resolved = true;
            string msg = "Hostile aircraft " + cur->data.callsign + " cleared.";
            cout << msg << " Credibility +" << CRED_WAR_COUNTER << ".\n";
            pushEvent(out, EVT_THREAT_RESOLVED, cur->data.callsign,
                msg, CRED_WAR_COUNTER, false);
            return true;
        }
    }
    return false;       
}

// ------------------------------------------------------------
// Option 11: Counter Cyber Attack in Sector
// ------------------------------------------------------------
bool ThreatManager::counterCyber(const string& sector, EventList& out) {
    int wrongPenalty = towerDegradedState ? (PEN_WRONG_COMMAND * 2) : PEN_WRONG_COMMAND;

    int secIdx = (graph != nullptr) ? graph->indexOf(sector) : -1;
    string targetSector = (secIdx >= 0) ? graph->nameOf(secIdx) : sector;

    ThreatNode* target = nullptr;
    for (ThreatNode* cur = threatHead; cur != nullptr; cur = cur->next) {
        if (cur->data.resolved) continue;
        if (cur->data.priorityLevel == PRI_CYBER &&
            (equalsIgnoreCase(cur->data.sector, targetSector) ||
                equalsIgnoreCase(cur->data.sector, sector))) {
            target = cur;
            break;
        }
    }

    if (target == nullptr) {
        string msg = "No active cyber intrusion detected in '" + sector + "'.";
        cout << "[ATC Error] " << msg << "\n";
        pushEvent(out, EVT_NONE, sector, msg, wrongPenalty, false);
        return false;
    }

    target->data.resolved = true;

    bool stillDegraded = false;
    for (ThreatNode* cur = threatHead; cur != nullptr; cur = cur->next) {
        if (!cur->data.resolved && cur->data.towerDegraded) {
            stillDegraded = true;
            break;
        }
    }
    towerDegradedState = stillDegraded;

    cout << "CRO: \"Counter-cyber protocol engaged on " << target->data.sector << ".\"\n";
    string msg = "Cyber alert in " + target->data.sector + " resolved.";
    cout << msg << " Credibility +" << CRED_CYBER_COUNTER << ".\n";
    pushEvent(out, EVT_THREAT_RESOLVED, target->data.sector,
        msg, CRED_CYBER_COUNTER, false);
    return true;
}

bool ThreatManager::isTowerDegraded() {
    return towerDegradedState;
}

void ThreatManager::displayThreats() {
    cout << "\n===== ACTIVE THREATS & MISSING FLIGHTS =====\n";
    bool any = false;

    for (ThreatNode* cur = threatHead; cur != nullptr; cur = cur->next) {
        if (cur->data.resolved) continue;
        any = true;
        string kind = (cur->data.priorityLevel == PRI_WAR) ? "WAR (Pri 1)" :
            (cur->data.priorityLevel == PRI_HIJACK) ? "HIJACK (Pri 2)" :
            "CYBER (Pri 3)";
        cout << "  [" << kind << "] " << cur->data.callsign
            << " | Sector: " << cur->data.sector
            << " | Actor: " << cur->data.threatActor
            << " | Spawned Tick: " << cur->data.spawnTick
            << " | Window: " << cur->data.windowTicks << " ticks\n";
    }

    for (MissingNode* cur = missingHead; cur != nullptr; cur = cur->next) {
        if (cur->data.resolved) continue;
        any = true;
        cout << "  [MISSING (Pri 4)] " << cur->data.flightName
            << " | Last Sector: " << cur->data.lastKnownSector
            << " | Window: " << cur->data.tickWindow << " ticks"
            << " | Min Cred: " << cur->data.credThreshold << "\n";
    }

    if (!any) {
        cout << "  (no active threats or missing flights)\n";
    }
    cout << "============================================\n";
}
// ============================================================
// GameUI.h  -  Module 10, UI + game-flow half (Member 2)
// Main menu, new-game flow, turn/tick/action handling, credibility,
// command handlers and the win/lose modal. Calls the facades of
// Member 1 (FlightManager) and Member 3 (SpaceGraph, RadarSweep,
// RouteFinder, RadarMST, ThreatManager).
// ============================================================
#ifndef GAMEUI_H
#define GAMEUI_H

#include <string>

// forward declarations: the full classes are only needed in GameUI.cpp
class FlightManager;
class SpaceGraph;
class RadarSweep;
class RouteFinder;
class RadarMST;
class ThreatManager;

class GameUI {
private:
    // ---- persistent settings ----
    LeaderBoard  board;
    GameRules    rules;
    ScenarioData scenario;
    bool         scenarioReleased[100];
    std::string  menuText;               // cached gamemenu.txt
    bool         inputClosed;            // stdin hit EOF

    // ---- per-game components (created fresh for every new game) ----
    EmergencyLanding* landing;
    CommandHistory*   history;
    FlightManager*    flights;
    SpaceGraph*       graph;
    RadarSweep*       radar;
    RouteFinder*      router;
    RadarMST*         mst;
    ThreatManager*    threats;

    // ---- per-game state ----
    std::string croName;
    int  tick;
    int  actionsLeft;
    int  credibility;
    int  lastSpawnTick;
    int  flightsLanded, emergenciesResolved, crashes, hijacks, breaches;
    int  missingFound, warCountered;
    bool gameOver;
    bool playerWon;
    bool showFull;                       // redraw the full radar + menu
    std::string failureCause;

    GameUI(const GameUI&);
    GameUI& operator=(const GameUI&);

    // ---- input helpers ----
    std::string readLine(const std::string& prompt);
    std::string askCallsign();
    bool        askInt(const std::string& prompt, int& value);
    std::string resolveSector(const std::string& text);
    int         findRunwaySector(const std::string& text);
    std::string runwayNumber(int sectorIndex);

    // ---- text files ----
    bool loadTextFile(const std::string& filename, std::string& out);
    void showAbout();
    void showRules();
    void showGameMenu();

    // ---- game setup / teardown ----
    void newGame();
    bool askCroName();
    bool createComponents();
    void destroyComponents();
    void randomizeScenario();
    void dispatchInitialFlights();
    void playGame();
    void finishGame();

    // ---- turn engine ----
    void displayTurnHeader();
    void advanceTick();
    void spawnScheduledEvents();
    void spawnEvent(ScenarioEvent e);
    Flight* buildAndRegister(const ScenarioEvent& e);
    void announceEvent(const ScenarioEvent& e);
    void processEvents(EventList& ev);
    void purgeFlight(const std::string& callsign, bool removeFromManager);

    // ---- credibility / game state ----
    void changeCredibility(int delta);
    void wrongCommand(const std::string& message);
    void setLose(const std::string& cause);
    void checkGameOver();
    int  actionCost(int choice);

    // ---- routing helpers ----
    bool nearestRunway(const std::string& from, bool emergencyOnly, Route& best, int& bestIndex);
    bool applyClearance(Flight* f, int runwayIndex, const std::string& label);
    void afterRestore(Flight* f);

    // ---- menu dispatch + command handlers (return true if the action was used) ----
    bool handleChoice(int choice);
    bool cmdRegisterAircraft();   // 01
    bool cmdRegisterCrew();       // 02
    bool cmdSearchFlight();       // 03
    bool cmdAddArrival(bool emergency);   // 04 / 05
    bool cmdProcessLanding();     // 06
    bool cmdClearFlight(bool reroute);    // 07 / 08
    bool cmdIntercept();          // 09
    bool cmdEscalate();           // 10
    bool cmdCounterCyber();       // 11
    bool cmdUndo();               // 12
    bool cmdBfsDfs(bool bfs);     // 17 / 18
    bool cmdMissingFlight();      // 19
    bool cmdFastestRoute();       // 20
    bool cmdMinimumCoverage();    // 21

public:
    GameUI();
    ~GameUI();
    void mainMenu();                     // prints the main menu
    void run();                          // program entry
};

#endif // GAMEUI_H


// ============================================================
// MODULE 10 - GameUI (game loop)
// ============================================================
// ============================================================
// GameUI.cpp  -  Module 10, UI + game-flow half (Member 2)
// ============================================================
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdlib>
#include <ctime>

using std::cout;
using std::endl;

// ============================================================
// Local helpers (plain functions, no STL containers)
// ============================================================
namespace {

std::string toLowerText(const std::string& s) {
    std::string r = s;
    for (size_t i = 0; i < r.length(); i++)
        if (r[i] >= 'A' && r[i] <= 'Z') r[i] = (char)(r[i] - 'A' + 'a');
    return r;
}

std::string toUpperText(const std::string& s) {
    std::string r = s;
    for (size_t i = 0; i < r.length(); i++)
        if (r[i] >= 'a' && r[i] <= 'z') r[i] = (char)(r[i] - 'a' + 'A');
    return r;
}

// Exception-free integer parser: optional sign + up to 9 digits.
bool parseIntText(const std::string& text, int& value) {
    std::string s = GameIUtrimText(text);
    if (s.empty()) return false;
    size_t i = 0;
    bool negative = false;
    if (s[0] == '-' || s[0] == '+') { negative = (s[0] == '-'); i = 1; }
    if (i >= s.length() || s.length() - i > 9) return false;
    int result = 0;
    for (; i < s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        result = result * 10 + (s[i] - '0');
    }
    value = negative ? -result : result;
    return true;
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) return false;
    return toLowerText(haystack).find(toLowerText(needle)) != std::string::npos;
}

std::string twoDigits(int n) {
    std::string s = "";
    s += (char)('0' + (n / 10) % 10);
    s += (char)('0' + n % 10);
    return s;
}

int randomBetween(int low, int high) {
    if (high <= low) return low;
    return low + rand() % (high - low + 1);
}

// Escalation windows from Table 7 (in ticks).
int escalationWindow(int p) {
    switch (p) {
        case PRI_WAR:        return 2;
        case PRI_HIJACK:     return 3;
        case PRI_CYBER:      return 3;
        case PRI_MISSING:    return 9;
        case PRI_FUEL:       return 5;
        case PRI_MEDICAL:    return 4;
        case PRI_WEATHER:    return 4;
        case PRI_MECHANICAL: return 5;
        default:             return 8;
    }
}

const char* AIRCRAFT_POOL[] = { "Airbus A320neo", "Viking (DHC-8)", "ATR 72", "Hercules (C-130)", "Boeing C-17 A" };
const int   AIRCRAFT_POOL_SIZE = 5;
const char* HIJACKERS[] = { "Dart Jet", "Overflow Jet", "Dangling Jet" };
const char* CYBER_GROUPS[] = { "Phantom Root", "Leak Air", "Crack Heap" };

// Gives every field of a Flight a safe value.
void blankFlight(Flight& f) {
    f.callsign = ""; f.aircraftType = ""; f.airline = "BlackBox";
    f.origin = "Remote"; f.destination = "BitLand";
    f.passengerCount = 0; f.fuelRemaining = 10;
    f.currentSector = ""; f.assignedRunway = "";
    f.arrivalTick = 0; f.priorityLevel = PRI_NORMAL; f.status = STATUS_ACTIVE;
    f.route.length = 0; f.route.totalCost = 0; f.route.valid = false;
    f.routeStep = 0; f.ticksUnresolved = 0;
}

// Adapter so CommandHistory can re-find flights through FlightManager.
class GameFlightLookup : public FlightLookup {
private:
    FlightManager* manager;
public:
    GameFlightLookup(FlightManager* m) : manager(m) {}
    Flight* findByCallsign(const std::string& callsign) { return manager->findFlight(callsign); }
};

// Fallback menu if gamemenu.txt is missing or corrupt.
const char* DEFAULT_MENU =
"======================= MayDay-404 ===============================\n"
"[01] Register Aircraft               [13] Display Pending Arrivals\n"
"[02] Register Crew Member            [14] Display Crew Members\n"
"[03] Search Flight by Call Sign      [15] Display Flight Records\n"
"[04] Add Normal Arrival              [16] Display Airspace Network\n"
"[05] Add Emergency Arrival           [17] BFS Radar Sweep\n"
"[06] Process Next Landing            [18] DFS Sector Traversal\n"
"[07] Clear Flight for Runway         [19] Search for Missing Flight\n"
"[08] Reroute Flight                  [20] Find Fastest Route to Runway\n"
"[09] Intercept Aircraft              [21] Generate Minimum Radar Coverage\n"
"[10] Escalate Priority               [22] Compare BST and AVL Heights\n"
"[11] Counter Cyber Attack            [23] End Turn/Advance Tick\n"
"[12] Undo Last Command               [24] Exit to Main Menu\n"
"=================================================================\n";

} // namespace

// ============================================================
// Construction / destruction
// ============================================================

GameUI::GameUI()
    : inputClosed(false),
      landing(0), history(0), flights(0), graph(0), radar(0), router(0), mst(0), threats(0),
      tick(0), actionsLeft(ACTIONS_PER_TURN), credibility(START_CREDIBILITY), lastSpawnTick(0),
      flightsLanded(0), emergenciesResolved(0), crashes(0), hijacks(0), breaches(0),
      missingFound(0), warCountered(0), gameOver(false), playerWon(false), showFull(true) {
    rules.maxTicks = MAX_TICKS;
    rules.startCredibility = START_CREDIBILITY;
    scenario.count = 0;
    for (int i = 0; i < 100; i++) scenarioReleased[i] = false;
}

GameUI::~GameUI() {
    destroyComponents();
}

// Deletes every per-game component (reverse order of creation).
void GameUI::destroyComponents() {
    delete threats; threats = 0;
    delete mst;     mst = 0;
    delete router;  router = 0;
    delete radar;   radar = 0;
    delete graph;   graph = 0;
    delete flights; flights = 0;
    delete history; history = 0;
    delete landing; landing = 0;
}

// ============================================================
// Input helpers
// ============================================================

// Prints a prompt and reads one trimmed line. Sets inputClosed on EOF.
std::string GameUI::readLine(const std::string& prompt) {
    cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        inputClosed = true;
        return "";
    }
    return GameIUtrimText(line);
}

std::string GameUI::askCallsign() {
    return toUpperText(readLine("Callsign: "));
}

bool GameUI::askInt(const std::string& prompt, int& value) {
    std::string text = readLine(prompt);
    return parseIntText(text, value);
}

// Turns what the CRO typed into the exact sector name used by the graph
// (exact match first, then a case-insensitive partial match). "" if unknown.
std::string GameUI::resolveSector(const std::string& text) {
    if (text.empty() || graph == 0) return "";
    int index = graph->indexOf(text);
    if (index >= 0) return graph->nameOf(index);
    int total = graph->getSectorCount();
    for (int i = 0; i < total; i++)
        if (containsIgnoreCase(graph->nameOf(i), text)) return graph->nameOf(i);
    return "";
}

// "12", "09", "9" or "Runway 12" -> index of the runway sector (or -1).
int GameUI::findRunwaySector(const std::string& text) {
    std::string digits = "";
    for (size_t i = 0; i < text.length(); i++)
        if (text[i] >= '0' && text[i] <= '9') digits += text[i];
    if (digits.empty() || digits.length() > 2) return -1;
    if (digits.length() == 1) digits = "0" + digits;

    int total = graph->getSectorCount();
    for (int i = 0; i < total; i++)
        if (graph->isRunway(i) && graph->nameOf(i).find(digits) != std::string::npos) return i;
    return -1;
}

// Extracts the two-digit runway number from a runway sector's name.
std::string GameUI::runwayNumber(int sectorIndex) {
    std::string name = graph->nameOf(sectorIndex);
    std::string digits = "";
    for (size_t i = 0; i < name.length(); i++) {
        if (name[i] >= '0' && name[i] <= '9') digits += name[i];
        else if (!digits.empty()) break;
    }
    if (digits.length() == 1) digits = "0" + digits;
    return digits.empty() ? name : digits;
}

// ============================================================
// Text files (about.txt, gamemenu.txt) and static screens
// ============================================================

bool GameUI::loadTextFile(const std::string& filename, std::string& out) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) return false;
    out = "";
    std::string line;
    while (std::getline(file, line)) out += line + "\n";
    return !out.empty();
}

void GameUI::mainMenu() {
    cout << "\n+==========================================================+" << endl;
    cout << "|                MAYDAY-404 - MAIN MENU                    |" << endl;
    cout << "+==========================================================+" << endl;
    cout << "|  [1] New Game                                            |" << endl;
    cout << "|  [2] View Leaderboard                                    |" << endl;
    cout << "|  [3] About                                               |" << endl;
    cout << "|  [4] Rules                                               |" << endl;
    cout << "|  [5] Exit                                                |" << endl;
    cout << "+==========================================================+" << endl;
}

void GameUI::showAbout() {
    std::string text;
    cout << "\n+=================== ABOUT MAYDAY-404 ===================+" << endl;
    if (loadTextFile("about.txt", text)) cout << text;
    else cout << "MayDay-404: a console ATC game built with custom data structures.\n"
                 "(about.txt could not be read)\n";
    cout << "+========================================================+" << endl;
}

void GameUI::showRules() {
    GameRules r;
    bool ok = board.loadRules("rules.txt", r);
    cout << "\n+====================== RULES ===========================+" << endl;
    if (!ok) cout << "[ATC Error] rules.txt missing or corrupt - default rules are used." << endl;
    cout << "  Maximum ticks      : " << r.maxTicks << "  (1 tick = 30 simulated seconds)" << endl;
    cout << "  Starting credibility: " << r.startCredibility << "  (cap " << MAX_CREDIBILITY << ")" << endl;
    cout << "  Actions per turn   : " << ACTIONS_PER_TURN << endl;
    cout << "  WIN  : survive all ticks with no crash, hijack, cyber breach or war failure." << endl;
    cout << "  LOSE : any crash, hijack, cyber breach, war failure, or credibility reaching 0." << endl;
    cout << "  Wrong command: " << PEN_WRONG_COMMAND << " credibility (" << PEN_WRONG_COMMAND * 2
         << " while the tower is degraded)." << endl;
    cout << "  Gains: land +" << CRED_LAND << ", hijack +" << CRED_HIJACK_COUNTER
         << ", cyber +" << CRED_CYBER_COUNTER << ", war +" << CRED_WAR_COUNTER
         << ", missing found +" << CRED_MISSING_FOUND << endl;
    cout << "  Penalties: crash " << PEN_CRASH << ", failed hijack " << PEN_HIJACK_FAIL
         << ", failed cyber " << PEN_CYBER_FAIL << ", emergency on rwy 04/17 " << PEN_BAD_RUNWAY << endl;
    cout << "+========================================================+" << endl;
}

// Shows gamemenu.txt (loaded once, falls back to the built-in menu).
void GameUI::showGameMenu() {
    if (menuText.empty()) {
        std::string text;
        if (loadTextFile("gamemenu.txt", text) && text.find("[01]") != std::string::npos &&
            text.find("[24]") != std::string::npos)
            menuText = text;
        else
            menuText = DEFAULT_MENU;
    }
    cout << menuText;
}

// ============================================================
// Program entry + main menu loop
// ============================================================

void GameUI::run() {
    srand((unsigned)time(0));
    bool running = true;
    while (running && !inputClosed) {
        mainMenu();
        std::string line = readLine("Choice: ");
        if (inputClosed) break;
        int choice = 0;
        if (!parseIntText(line, choice)) {
            cout << "[ATC Error] Invalid menu choice. Enter a number from 1 to 5." << endl;
            continue;
        }
        switch (choice) {
            case 1: newGame();                 break;
            case 2: board.displayLeaderboard(); break;
            case 3: showAbout();               break;
            case 4: showRules();               break;
            case 5: cout << "Thank you for playing MayDay-404!" << endl; running = false; break;
            default: cout << "[ATC Error] Invalid menu choice. Enter a number from 1 to 5." << endl;
        }
    }
}

// ============================================================
// New game
// ============================================================

// CRO name: non-empty, no spaces (use '_' or '.' instead).
bool GameUI::askCroName() {
    while (!inputClosed) {
        std::string name = readLine("Enter CRO name (use _ or . instead of spaces): ");
        if (inputClosed) return false;
        if (name.empty()) {
            cout << "[ATC Error] Name cannot be empty." << endl;
            continue;
        }
        bool bad = false;
        for (size_t i = 0; i < name.length(); i++)
            if (name[i] == ' ' || name[i] == '\t' || name[i] == '|') bad = true;
        if (bad) {
            cout << "[ATC Error] Name must not contain spaces or '|'. Use _ or . instead." << endl;
            continue;
        }
        croName = name;
        return true;
    }
    return false;
}

// Creates fresh Member 1 / Member 3 objects and loads their data files.
bool GameUI::createComponents() {
    destroyComponents();
    landing = new EmergencyLanding();
    history = new CommandHistory();

    flights = new FlightManager();
    if (!flights->init("flights.txt", "crew.txt")) {
        cout << "[ATC Error] Could not load flights.txt / crew.txt." << endl;
        destroyComponents();
        return false;
    }
    graph = new SpaceGraph();
    if (!graph->loadAirspace("airspace.txt")) {
        cout << "[ATC Error] Could not load airspace.txt." << endl;
        destroyComponents();
        return false;
    }
    radar   = new RadarSweep(graph);
    router  = new RouteFinder(graph);
    mst     = new RadarMST(graph);
    threats = new ThreatManager(graph, radar);
    return true;
}

// Makes every game different: jitters spawn ticks, shuffles threat actors
// and aircraft types between events, and fills in missing actor names.
void GameUI::randomizeScenario() {
    int n = scenario.count;

    // 1. jitter each spawn tick by -1..+1
    for (int i = 0; i < n; i++) {
        int t = scenario.events[i].tick + randomBetween(-1, 1);
        if (t < 0) t = 0;
        if (t >= rules.maxTicks) t = rules.maxTicks - 1;
        scenario.events[i].tick = t;
    }
    // 2. fill missing threat actors from Table 5
    for (int i = 0; i < n; i++) {
        ScenarioEvent& e = scenario.events[i];
        if (!e.threatActor.empty()) continue;
        if (e.priorityLevel == PRI_HIJACK) e.threatActor = HIJACKERS[randomBetween(0, 2)];
        else if (e.priorityLevel == PRI_CYBER) e.threatActor = CYBER_GROUPS[randomBetween(0, 2)];
    }
    // 3. shuffle threat actors between events of the same priority
    for (int i = 0; i < n; i++) {
        if (scenario.events[i].priorityLevel != PRI_HIJACK && scenario.events[i].priorityLevel != PRI_CYBER) continue;
        int j = randomBetween(0, n - 1);
        if (scenario.events[j].priorityLevel == scenario.events[i].priorityLevel) {
            std::string tmp = scenario.events[i].threatActor;
            scenario.events[i].threatActor = scenario.events[j].threatActor;
            scenario.events[j].threatActor = tmp;
        }
    }
    // 4. shuffle aircraft types between normal arrivals
    for (int i = 0; i < n; i++) {
        if (scenario.events[i].priorityLevel != PRI_NORMAL) continue;
        int j = randomBetween(0, n - 1);
        if (scenario.events[j].priorityLevel == PRI_NORMAL) {
            std::string tmp = scenario.events[i].aircraftType;
            scenario.events[i].aircraftType = scenario.events[j].aircraftType;
            scenario.events[j].aircraftType = tmp;
        }
    }
    // 5. keep the schedule ordered by tick (insertion sort)
    for (int i = 1; i < n; i++) {
        ScenarioEvent key = scenario.events[i];
        int j = i - 1;
        while (j >= 0 && scenario.events[j].tick > key.tick) {
            scenario.events[j + 1] = scenario.events[j];
            j--;
        }
        scenario.events[j + 1] = key;
    }
    for (int i = 0; i < 100; i++) scenarioReleased[i] = false;
}

// Flights loaded from flights.txt go straight into the queue / heap.
void GameUI::dispatchInitialFlights() {
    Flight* list[256];
    int n = flights->getActiveFlights(list, 256);
    for (int i = 0; i < n; i++)
        if (list[i]->priorityLevel >= PRI_FUEL) landing->dispatch(list[i]);
}

void GameUI::newGame() {
    if (!askCroName()) return;

    // rules.txt (defaults if missing/corrupt)
    if (!board.loadRules("rules.txt", rules))
        cout << "[ATC Error] rules.txt missing or corrupt - using default rules." << endl;
    // scenario.txt
    if (!board.loadScenario("scenario.txt", scenario)) {
        cout << "[ATC Error] scenario.txt could not be loaded. Cannot start a game." << endl;
        return;
    }
    if (!createComponents()) return;

    // fresh game state
    tick = 0; actionsLeft = ACTIONS_PER_TURN; credibility = rules.startCredibility;
    lastSpawnTick = 0;
    flightsLanded = emergenciesResolved = crashes = hijacks = breaches = 0;
    missingFound = warCountered = 0;
    gameOver = false; playerWon = false; failureCause = ""; showFull = true;

    randomizeScenario();
    dispatchInitialFlights();
    spawnScheduledEvents();           // events scheduled for tick 0

    cout << "\nLoading scenario... " << flights->activeCount() << " flights active. "
         << rules.maxTicks << " ticks to survive." << endl;
    cout << "Good luck, CRO " << croName << "." << endl;

    playGame();
    finishGame();
}

// ============================================================
// Main game loop (one iteration = one command)
// ============================================================

void GameUI::playGame() {
    while (!gameOver && !inputClosed) {
        if (showFull) {
            displayTurnHeader();
            showGameMenu();
            showFull = false;
        } else {
            cout << "\n[Tick " << tick << "/" << rules.maxTicks << " | Actions " << actionsLeft << "/"
                 << ACTIONS_PER_TURN << " | Cred " << credibility << "]" << endl;
        }

        std::string line = readLine("Choice: ");
        if (inputClosed) break;

        int choice = 0;
        if (!parseIntText(line, choice)) {
            wrongCommand("Invalid menu choice.");
            continue;
        }

        int cost = actionCost(choice);
        if (cost > actionsLeft) {
            cout << "[ATC Error] Not enough actions left this turn (this command costs " << cost
                 << "). Use option 23 to end the turn." << endl;
            continue;
        }

        bool used = handleChoice(choice);
        if (used && !gameOver) {
            actionsLeft -= cost;
            if (actionsLeft <= 0) {
                cout << "[No actions left - turn ends automatically]" << endl;
                advanceTick();
            }
        }
        checkGameOver();
    }

    // stdin closed during a game: count it as an exit
    if (inputClosed && !gameOver) setLose("Input closed - CRO left the game");
}

// Cost of a menu option in actions. Viewing options and 23/24 are free.
int GameUI::actionCost(int choice) {
    switch (choice) {
        case 13: case 14: case 15: case 16: case 22: case 23: case 24:
            return 0;
        case 6: case 7: case 8: case 20:      // routing operations
            return (threats != 0 && threats->isTowerDegraded()) ? 2 : 1;
        default:
            return 1;
    }
}

// Runs one menu option. Returns true when the option used up its action(s).
bool GameUI::handleChoice(int choice) {
    switch (choice) {
        case 1:  return cmdRegisterAircraft();
        case 2:  return cmdRegisterCrew();
        case 3:  return cmdSearchFlight();
        case 4:  return cmdAddArrival(false);
        case 5:  return cmdAddArrival(true);
        case 6:  return cmdProcessLanding();
        case 7:  return cmdClearFlight(false);
        case 8:  return cmdClearFlight(true);
        case 9:  return cmdIntercept();
        case 10: return cmdEscalate();
        case 11: return cmdCounterCyber();
        case 12: return cmdUndo();
        case 13: landing->displayPending(); return false;
        case 14: flights->displayCrew(); return false;
        case 15: flights->displayFlights(); return false;
        case 16: graph->displayAdjacencyList(); graph->displayAdjacencyMatrix(); return false;
        case 17: return cmdBfsDfs(true);
        case 18: return cmdBfsDfs(false);
        case 19: return cmdMissingFlight();
        case 20: return cmdFastestRoute();
        case 21: return cmdMinimumCoverage();
        case 22: flights->compareTreeHeights(); return false;
        case 23:
            cout << "[End Turn - advancing to next tick]" << endl;
            advanceTick();
            return false;
        case 24:
            cout << "Exiting to main menu. This counts as a LOSE with the current credibility and tick." << endl;
            setLose("CRO exited the game");
            return false;
        default:
            wrongCommand("Invalid menu choice (expected 1-24).");
            return false;
    }
}

// ============================================================
// Credibility and win/lose state
// ============================================================

void GameUI::changeCredibility(int delta) {
    int before = credibility;
    credibility += delta;
    if (credibility > MAX_CREDIBILITY) credibility = MAX_CREDIBILITY;
    if (credibility < 0) credibility = 0;
    if (credibility != before) {
        cout << "Credibility " << (credibility > before ? "+" : "") << (credibility - before)
             << " -> " << credibility << endl;
    }
}

// Prints an [ATC Error] and applies the wrong-command penalty
// (-5, or -10 while the Control Tower is degraded).
void GameUI::wrongCommand(const std::string& message) {
    cout << "[ATC Error] " << message << endl;
    int penalty = PEN_WRONG_COMMAND;
    if (threats != 0 && threats->isTowerDegraded()) penalty = PEN_WRONG_COMMAND * 2;
    changeCredibility(penalty);
    checkGameOver();
}

void GameUI::setLose(const std::string& cause) {
    if (gameOver) return;
    gameOver = true;
    playerWon = false;
    failureCause = cause;
}

void GameUI::checkGameOver() {
    if (!gameOver && credibility <= 0) setLose("Credibility reached zero");
}

// ============================================================
// Turn engine
// ============================================================

// Prints the status box + radar at the start of each turn.
void GameUI::displayTurnHeader() {
    int seconds = tick * 30;
    cout << "\n+==========================================================+" << endl;
    cout << "| TICK " << tick << " / " << rules.maxTicks << "   |   Time: "
         << twoDigits(seconds / 60) << ":" << twoDigits(seconds % 60)
         << "   |   Actions: " << actionsLeft << "/" << ACTIONS_PER_TURN << endl;
    cout << "+==========================================================+" << endl;
    cout << "| Credibility: " << credibility << "    Active Flights: " << flights->activeCount()
         << "    Pending Emergencies: " << landing->emergencyCount() << endl;
    if (threats->isTowerDegraded())
        cout << "| !! CONTROL TOWER DEGRADED: routing costs 2 actions, wrong commands cost "
             << PEN_WRONG_COMMAND * 2 << " !!" << endl;
    cout << "+==========================================================+" << endl;
    cout << "| RADAR" << endl;

    Flight* list[256];
    int n = flights->getActiveFlights(list, 256);
    if (n == 0) cout << "|   (no active flights)" << endl;
    for (int i = 0; i < n; i++) {
        Flight* f = list[i];
        cout << "|   [" << f->currentSector << "]  " << f->callsign << "  " << f->aircraftType
             << "  -> " << (f->assignedRunway.empty() ? "unassigned" : "Runway " + f->assignedRunway)
             << "  | fuel " << f->fuelRemaining << "  | " << priorityName(f->priorityLevel);
        if (f->fuelRemaining <= 3) cout << "  ** LOW FUEL **";
        cout << endl;
    }
    cout << "+==========================================================+" << endl;
    threats->displayThreats();
}

// One tick: flights move, escalation timers run, new events spawn.
void GameUI::advanceTick() {
    tick++;
    cout << "\n--- TICK " << tick << " / " << rules.maxTicks << " ---" << endl;

    EventList flightEvents;
    flightEvents.count = 0;
    flights->tickAdvance(tick, flightEvents);
    processEvents(flightEvents);

    // Cleared flights move one sector along their precomputed route.
    if (!gameOver) {
        Flight* list[256];
        int n = flights->getActiveFlights(list, 256);
        for (int i = 0; i < n; i++) {
            Flight* f = list[i];
            if (f->status != STATUS_CLEARED || !f->route.valid) continue;
            int step = f->routeStep;
            if (step >= f->route.length) step = f->route.length - 1;
            if (step >= 0) f->currentSector = graph->nameOf(f->route.sectorIndex[step]);
        }
    }

    if (!gameOver) {
        EventList threatEvents;
        threatEvents.count = 0;
        threats->tick(tick, threatEvents);
        processEvents(threatEvents);
    }
    if (!gameOver) spawnScheduledEvents();

    checkGameOver();
    if (!gameOver && tick >= rules.maxTicks) {
        gameOver = true;
        playerWon = true;
    }
    actionsLeft = ACTIONS_PER_TURN;
    showFull = true;
}

// Releases scenario events whose tick has arrived. If nothing has spawned
// for 5 ticks, the next ordinary arrival is released early so a new flight
// always appears every 3-5 ticks.
void GameUI::spawnScheduledEvents() {
    bool spawned = false;
    for (int i = 0; i < scenario.count && !gameOver; i++) {
        if (!scenarioReleased[i] && scenario.events[i].tick <= tick) {
            scenarioReleased[i] = true;
            spawnEvent(scenario.events[i]);
            lastSpawnTick = tick;
            spawned = true;
        }
    }
    if (!spawned && !gameOver && tick - lastSpawnTick >= 5) {
        for (int i = 0; i < scenario.count; i++) {
            if (!scenarioReleased[i] && scenario.events[i].priorityLevel >= PRI_FUEL) {
                scenarioReleased[i] = true;
                spawnEvent(scenario.events[i]);
                lastSpawnTick = tick;
                break;
            }
        }
    }
}

// Creates a Flight from a scenario event and registers it in Member 1's
// structures (list, hash, BST, AVL). Returns nullptr on failure.
Flight* GameUI::buildAndRegister(const ScenarioEvent& e) {
    Flight f;
    blankFlight(f);
    f.callsign = e.callsign;
    f.aircraftType = e.aircraftType;
    f.currentSector = e.sector;
    f.arrivalTick = tick;
    f.priorityLevel = e.priorityLevel;
    f.passengerCount = randomBetween(37, 195);

    switch (e.priorityLevel) {
        case PRI_FUEL:       f.fuelRemaining = 6;  break;
        case PRI_MEDICAL:    f.fuelRemaining = 10; f.passengerCount = randomBetween(1, 6); break;
        case PRI_WEATHER:    f.fuelRemaining = 10; break;
        case PRI_MECHANICAL: f.fuelRemaining = 9;  break;
        case PRI_HIJACK:     f.fuelRemaining = 20; break;
        default:             f.fuelRemaining = randomBetween(12, 18); break;
    }
    return flights->registerFlight(f);
}

// Prints the announcement box for a newly spawned event.
void GameUI::announceEvent(const ScenarioEvent& e) {
    cout << "\n+==========================================================+" << endl;
    switch (e.priorityLevel) {
        case PRI_WAR:
            cout << "|  *** CHECK SIX - WAR EVENT ***" << endl;
            cout << "|  THREAT:   NullAir hostile " << e.callsign << " (" << e.aircraftType << ")" << endl;
            break;
        case PRI_HIJACK:
            cout << "|  *** MAYDAY MAYDAY MAYDAY ***" << endl;
            cout << "|  " << e.callsign << ": \"Suspected hijack, squawking 7500. Request assistance.\"" << endl;
            cout << "|  THREAT:   " << e.threatActor << endl;
            break;
        case PRI_CYBER:
            cout << "|  *** CYBER ALERT ***" << endl;
            cout << "|  Radar relay reports intrusion by " << e.threatActor << "." << endl;
            break;
        case PRI_MISSING:
            cout << "|  *** MISSING FLIGHT ***" << endl;
            cout << "|  " << e.callsign << " lost radar contact. Squawk 7600." << endl;
            break;
        case PRI_NORMAL:
            cout << "|  Incoming arrival: " << e.callsign << " (" << e.aircraftType << ")" << endl;
            break;
        default:
            cout << "|  *** PAN-PAN PAN-PAN PAN-PAN ***" << endl;
            cout << "|  " << e.callsign << ": \"" << priorityName(e.priorityLevel)
                 << " emergency, requesting immediate landing.\"" << endl;
    }
    cout << "|  LOCATION: " << e.sector << endl;
    cout << "|  PRIORITY: " << priorityName(e.priorityLevel) << " (Level " << e.priorityLevel
         << ")   WINDOW: " << escalationWindow(e.priorityLevel) << " ticks" << endl;
    cout << "+==========================================================+" << endl;
}

// Routes one scenario event to the right module:
//  war / cyber / missing -> ThreatManager only
//  hijack                -> flight registered (if new) + ThreatManager
//  fuel..normal          -> registered flight + queue (priority 9) or heap
void GameUI::spawnEvent(ScenarioEvent e) {
    if (e.aircraftType.empty()) {
        e.aircraftType = (e.priorityLevel == PRI_MEDICAL) ? "MedEvac-1" : AIRCRAFT_POOL[randomBetween(0, AIRCRAFT_POOL_SIZE - 1)];
    }
    if (e.threatActor.empty()) {
        if (e.priorityLevel == PRI_HIJACK) e.threatActor = HIJACKERS[randomBetween(0, 2)];
        else if (e.priorityLevel == PRI_CYBER) e.threatActor = CYBER_GROUPS[randomBetween(0, 2)];
    }
    // the sector must exist in the graph
    std::string sector = resolveSector(e.sector);
    if (sector.empty()) {
        cout << "[ATC Error] Scenario event " << e.callsign << " uses unknown sector '" << e.sector
             << "' - using Control Tower." << endl;
        sector = graph->nameOf(0);
    }
    e.sector = sector;

    // ThreatManager prints its own alert boxes for war / hijack / cyber /
    // missing events, so only the ordinary arrivals are announced here.
    bool isThreat = (e.priorityLevel == PRI_WAR || e.priorityLevel == PRI_HIJACK ||
                     e.priorityLevel == PRI_CYBER || e.priorityLevel == PRI_MISSING);
    if (!isThreat) announceEvent(e);

    if (e.priorityLevel == PRI_WAR || e.priorityLevel == PRI_CYBER || e.priorityLevel == PRI_MISSING) {
        threats->spawnThreat(e, tick);
        return;
    }

    Flight* existing = flights->findFlight(e.callsign);
    if (e.priorityLevel == PRI_HIJACK) {
        if (existing == 0) existing = buildAndRegister(e);
        else existing->priorityLevel = PRI_HIJACK;      // an existing flight gets hijacked
        threats->spawnThreat(e, tick);
        return;
    }

    if (existing != 0) {                                // existing flight develops an emergency
        existing->priorityLevel = e.priorityLevel;
        existing->ticksUnresolved = 0;
        landing->updatePriority(existing);
        return;
    }
    Flight* created = buildAndRegister(e);
    if (created != 0) landing->dispatch(created);
    else cout << "[ATC Error] Could not register " << e.callsign << "." << endl;
}

// Removes a flight from the pending queue/heap and (optionally) from
// Member 1's structures if it is still registered.
void GameUI::purgeFlight(const std::string& callsign, bool removeFromManager) {
    landing->removeByCallsign(callsign);
    if (removeFromManager && flights->findFlight(callsign) != 0)
        flights->landFlight(callsign);
}

// Applies the events returned by FlightManager::tickAdvance and
// ThreatManager::tick / commands: prints them, updates credibility,
// statistics and the lose condition.
void GameUI::processEvents(EventList& ev) {
    if (ev.count < 0) ev.count = 0;
    if (ev.count > MAX_EVENTS_PER_TICK) ev.count = MAX_EVENTS_PER_TICK;

    for (int i = 0; i < ev.count; i++) {
        GameEvent& e = ev.items[i];
        int delta = e.credibilityDelta;
        bool forceLose = false;
        std::string cause = e.message;

        switch (e.type) {
            case EVT_FLIGHT_LANDED: {
                if (delta == 0) delta = CRED_LAND;
                flightsLanded++;
                Flight* f = flights->findFlight(e.callsign);
                if (f != 0 && f->priorityLevel < PRI_NORMAL) emergenciesResolved++;
                purgeFlight(e.callsign, true);
                if (e.message.empty()) e.message = e.callsign + " landed safely.";
                break;
            }
            case EVT_FLIGHT_CRASHED:
                if (delta == 0) delta = PEN_CRASH;
                crashes++;
                purgeFlight(e.callsign, true);
                forceLose = true;
                cause = "Flight " + e.callsign + " crashed";
                break;
            case EVT_CASUALTY:
                break;
            case EVT_HIJACK_FAILED:
                hijacks++;
                forceLose = true;
                cause = "Hijack was not intercepted in time";
                break;
            case EVT_CYBER_TOWER_DISABLED:
                breaches++;
                forceLose = true;
                cause = "Cyber breach: Control Tower was disabled";
                break;
            case EVT_WAR_FAILED:
                forceLose = true;
                cause = "War aircraft were not handled in time";
                break;
            case EVT_MISSING_BREACH:
                breaches++;
                forceLose = true;
                cause = "Missing flight breached the Restricted Zone";
                break;
            case EVT_MISSING_FOUND:
                missingFound++;
                emergenciesResolved++;
                break;
            case EVT_THREAT_RESOLVED:
                emergenciesResolved++;
                if (delta == CRED_WAR_COUNTER) warCountered++;
                break;
            default:
                break;
        }

        if (!e.message.empty()) cout << e.message << endl;
        if (delta != 0) changeCredibility(delta);
        if (forceLose || e.isLoseCondition) {
            if (cause.empty()) cause = "Mission failed";
            setLose(cause);
        }
    }
    checkGameOver();
}

// ============================================================
// Win / lose modal + leaderboard save
// ============================================================

void GameUI::finishGame() {
    cout << "\n+==========================================================+" << endl;
    cout << "|                        " << (playerWon ? "YOU WIN" : "YOU LOSE") << endl;
    cout << "+==========================================================+" << endl;
    cout << "|  CRO:                  " << croName << endl;
    cout << "|  Final Credibility:    " << credibility << endl;
    cout << "|  Ticks Used:           " << tick << endl;
    cout << "|  Flights Landed:       " << flightsLanded << endl;
    cout << "|  Emergencies Resolved: " << emergenciesResolved << endl;
    cout << "|  Crashes:              " << crashes << endl;
    cout << "|  Hijacks:              " << hijacks << endl;
    cout << "|  Cyber/Zone Breaches:  " << breaches << endl;
    cout << "|  Missing Found:        " << missingFound << endl;
    cout << "|  War Countered:        " << warCountered << endl;
    if (!playerWon) cout << "|  Failure cause:        " << failureCause << endl;
    cout << "+==========================================================+" << endl;

    board.saveResult(croName, playerWon ? "WIN" : "LOSE", credibility, tick, crashes, hijacks, breaches);
    destroyComponents();
}

// ============================================================
// Routing helpers
// ============================================================

// Finds the cheapest reachable runway from 'from' (optionally only
// emergency-capable runways).
bool GameUI::nearestRunway(const std::string& from, bool emergencyOnly, Route& best, int& bestIndex) {
    bool found = false;
    int total = graph->getSectorCount();
    for (int i = 0; i < total; i++) {
        if (!graph->isRunway(i)) continue;
        if (emergencyOnly && !graph->isEmergencyRunway(i)) continue;
        Route r = router->findFastestRoute(from, graph->nameOf(i));
        if (r.valid && (!found || r.totalCost < best.totalCost)) {
            best = r;
            bestIndex = i;
            found = true;
        }
    }
    return found;
}

// Clears a flight for a runway: computes the route, snapshots the old
// state for undo, updates the flight and applies the bad-runway penalty.
bool GameUI::applyClearance(Flight* f, int runwayIndex, const std::string& label) {
    Route r = router->findFastestRoute(f->currentSector, graph->nameOf(runwayIndex));
    if (!r.valid) {
        wrongCommand(f->callsign + " cannot reach " + graph->nameOf(runwayIndex) + " from " + f->currentSector + ".");
        return false;
    }

    FlightSnapshot before = CommandHistory::makeSnapshot(f);
    std::string number = runwayNumber(runwayIndex);

    f->assignedRunway = number;
    f->route = r;
    f->routeStep = 0;
    f->status = STATUS_CLEARED;
    landing->removeByCallsign(f->callsign);               // it is no longer waiting

    history->pushSnapshot(f, before);
    history->logCommand(label + " Runway " + number, f->callsign);

    cout << "CRO: \"" << f->callsign << ", cleared for landing Runway " << number << ". Vector via "
         << r.length << " sector(s), " << r.totalCost << " tick(s).\"" << endl;
    cout << f->callsign << ": \"Wilco, cleared Runway " << number << ", " << f->callsign << ".\"" << endl;

    // emergencies are only allowed on emergency-capable runways (09, 12)
    bool isEmergency = f->priorityLevel >= PRI_FUEL && f->priorityLevel < PRI_NORMAL;
    if (isEmergency && !graph->isEmergencyRunway(runwayIndex)) {
        cout << "[ATC Error] Emergency flight sent to non-emergency Runway " << number << "." << endl;
        changeCredibility(PEN_BAD_RUNWAY);
    }
    // a rerouted weather diversion has been handled
    if (f->priorityLevel == PRI_WEATHER) f->ticksUnresolved = 0;
    return true;
}

// After undo: rebuild the route and the pending queue/heap entry so
// the flight's visible state and its movement agree again.
void GameUI::afterRestore(Flight* f) {
    if (f == 0) return;
    int runwayIndex = f->assignedRunway.empty() ? -1 : findRunwaySector(f->assignedRunway);
    if (runwayIndex >= 0) {
        f->route = router->findFastestRoute(f->currentSector, graph->nameOf(runwayIndex));
    } else {
        f->route.valid = false;
        f->route.length = 0;
    }
    f->routeStep = 0;

    if (f->status == STATUS_ACTIVE && f->priorityLevel >= PRI_FUEL) landing->updatePriority(f);
    else landing->removeByCallsign(f->callsign);
}

// ============================================================
// Command handlers (each returns true when the action is spent)
// ============================================================

// [01] Register Aircraft
bool GameUI::cmdRegisterAircraft() {
    Flight f;
    blankFlight(f);
    f.callsign = askCallsign();
    if (f.callsign.empty()) { wrongCommand("Callsign cannot be empty."); return false; }
    if (flights->findFlight(f.callsign) != 0) { wrongCommand("Callsign " + f.callsign + " is already registered."); return false; }

    f.aircraftType = readLine("Aircraft type: ");
    f.airline      = readLine("Airline: ");
    f.origin       = readLine("Origin: ");
    f.destination  = readLine("Destination: ");
    if (f.aircraftType.empty() || f.airline.empty()) { wrongCommand("Aircraft type and airline are required."); return false; }

    int passengers = 0, fuel = 0, priority = 0;
    if (!askInt("Passenger count: ", passengers) || passengers < 0 || passengers > 500) { wrongCommand("Invalid passenger count (0-500)."); return false; }
    if (!askInt("Fuel remaining (ticks): ", fuel) || fuel < 1 || fuel > 99) { wrongCommand("Invalid fuel (1-99 ticks)."); return false; }
    std::string sector = resolveSector(readLine("Current sector: "));
    if (sector.empty()) { wrongCommand("Unknown sector."); return false; }
    if (!askInt("Priority level (2 or 5-9): ", priority) || (priority != PRI_HIJACK && (priority < PRI_FUEL || priority > PRI_NORMAL))) {
        wrongCommand("Invalid priority (use 2 or 5-9; war/cyber/missing are threat events - use option 05).");
        return false;
    }
    f.passengerCount = passengers; f.fuelRemaining = fuel; f.currentSector = sector;
    f.priorityLevel = priority; f.arrivalTick = tick;

    Flight* registered = flights->registerFlight(f);
    if (registered == 0) { wrongCommand("Registration failed."); return false; }
    if (priority >= PRI_FUEL) landing->dispatch(registered);
    history->logCommand("REGISTER AIRCRAFT", f.callsign);
    cout << "Aircraft " << f.callsign << " registered." << endl;
    return true;
}

// [02] Register Crew Member
bool GameUI::cmdRegisterCrew() {
    Crew c;
    c.employeeID = readLine("Employee ID: ");
    c.name       = readLine("Name: ");
    c.role       = readLine("Role (Pilot / Co-Pilot / Cabin Crew): ");
    c.assignedCallsign = toUpperText(readLine("Assigned callsign: "));

    std::string role = toLowerText(c.role);
    if (c.employeeID.empty() || c.name.empty()) { wrongCommand("Employee ID and name are required."); return false; }
    if (role != "pilot" && role != "co-pilot" && role != "cabin crew") { wrongCommand("Role must be Pilot, Co-Pilot or Cabin Crew."); return false; }
    if (flights->findFlight(c.assignedCallsign) == 0) { wrongCommand("Assigned flight " + c.assignedCallsign + " does not exist."); return false; }

    flights->registerCrew(c);
    history->logCommand("REGISTER CREW " + c.employeeID, c.assignedCallsign);
    cout << "Crew member " << c.name << " registered on " << c.assignedCallsign << "." << endl;
    return true;
}

// [03] Search Flight by Call Sign (uses the hash table through Member 1)
bool GameUI::cmdSearchFlight() {
    std::string cs = askCallsign();
    Flight* f = flights->findFlight(cs);
    if (f == 0) { wrongCommand("Flight '" + cs + "' not found."); return false; }
    cout << "  Callsign : " << f->callsign << "\n  Type     : " << f->aircraftType
         << "\n  Airline  : " << f->airline << "\n  Route    : " << f->origin << " -> " << f->destination
         << "\n  Sector   : " << f->currentSector << "\n  Runway   : " << (f->assignedRunway.empty() ? "unassigned" : f->assignedRunway)
         << "\n  Fuel     : " << f->fuelRemaining << " ticks\n  Priority : " << priorityName(f->priorityLevel)
         << " (" << f->priorityLevel << ")\n  Passengers: " << f->passengerCount << endl;
    history->logCommand("SEARCH FLIGHT", cs);
    return true;
}

// [04] Add Normal Arrival / [05] Add Emergency Arrival (manual testing)
bool GameUI::cmdAddArrival(bool emergency) {
    ScenarioEvent e;
    e.tick = tick;
    e.callsign = askCallsign();
    e.priorityLevel = PRI_NORMAL;
    if (e.callsign.empty()) { wrongCommand("Callsign cannot be empty."); return false; }
    if (flights->findFlight(e.callsign) != 0) { wrongCommand("Callsign " + e.callsign + " is already registered."); return false; }

    if (emergency) {
        int p = 0;
        cout << "  1=War 2=Hijack 3=Cyber 4=Missing 5=Fuel 6=Medical 7=Weather 8=Mechanical" << endl;
        if (!askInt("Emergency priority (1-8): ", p) || p < PRI_WAR || p > PRI_MECHANICAL) { wrongCommand("Invalid emergency priority."); return false; }
        e.priorityLevel = p;
    }
    e.sector = resolveSector(readLine("Sector: "));
    if (e.sector.empty()) { wrongCommand("Unknown sector."); return false; }
    e.aircraftType = ""; e.threatActor = "";

    spawnEvent(e);
    history->logCommand(emergency ? "ADD EMERGENCY ARRIVAL" : "ADD NORMAL ARRIVAL", e.callsign);
    return true;
}

// [06] Process Next Landing: queue first, otherwise the heap
bool GameUI::cmdProcessLanding() {
    Flight* f = landing->processNextLanding();
    if (f == 0) { wrongCommand("No pending arrivals to process."); return false; }

    bool emergency = f->priorityLevel < PRI_NORMAL;
    Route best; best.valid = false; best.length = 0; best.totalCost = 0;
    int runwayIndex = -1;
    bool found = nearestRunway(f->currentSector, emergency, best, runwayIndex);
    if (!found && emergency) found = nearestRunway(f->currentSector, false, best, runwayIndex);
    if (!found) {
        landing->dispatch(f);                         // put it back
        wrongCommand("No runway reachable from " + f->currentSector + ".");
        return false;
    }
    cout << "Processing next landing: " << f->callsign << " (" << priorityName(f->priorityLevel) << ")" << endl;
    if (!applyClearance(f, runwayIndex, "PROCESS LANDING")) {
        landing->dispatch(f);
        return false;
    }
    return true;
}

// [07] Clear Flight for Runway / [08] Reroute Flight
bool GameUI::cmdClearFlight(bool reroute) {
    std::string cs = askCallsign();
    Flight* f = flights->findFlight(cs);

    // A hostile war aircraft is not in the flight registry: option 07 can
    // still "clear" it through ThreatManager (manual: war resolves via 07/09).
    if (f == 0) {
        EventList ev;
        ev.count = 0;
        if (threats->clearHostile(cs, ev)) {
            processEvents(ev);
            history->logCommand("CLEAR HOSTILE", cs);
            return true;
        }
    }
    if (f == 0) { wrongCommand("Flight '" + cs + "' does not exist."); return false; }

    std::string runwayText = readLine("Runway: ");
    int runwayIndex = findRunwaySector(runwayText);
    if (runwayIndex < 0) { wrongCommand("Runway '" + runwayText + "' does not exist."); return false; }

    if (reroute && runwayNumber(runwayIndex) == f->assignedRunway) {
        wrongCommand(cs + " is already assigned to Runway " + f->assignedRunway + ".");
        return false;
    }
    return applyClearance(f, runwayIndex, reroute ? "REROUTE" : "CLEAR");
}

// [09] Intercept Aircraft (hijack, war, furball)
bool GameUI::cmdIntercept() {
    std::string input = toUpperText(readLine("Callsign or sector to intercept: "));
    Flight* f = flights->findFlight(input);
    std::string target = input;
    if (f == 0) {
        target = resolveSector(input);
        if (target.empty()) target = input;           // let ThreatManager decide (war callsigns)
    }
    FlightSnapshot before;
    if (f != 0) before = CommandHistory::makeSnapshot(f);

    EventList ev;
    ev.count = 0;
    bool ok = threats->intercept(target, ev);
    processEvents(ev);
    if (!ok && ev.count == 0) { wrongCommand("Nothing to intercept at '" + input + "'."); return false; }

    if (ok) {
        if (f != 0 && flights->findFlight(input) != 0) history->pushSnapshot(f, before);
        history->logCommand("INTERCEPT", target);
        cout << "CRO: \"Interceptors engaged on " << target << ".\"" << endl;
        // A hijacked flight still on radar returns to normal operations.
        if (f != 0 && f->priorityLevel == PRI_HIJACK) {
            f->priorityLevel = PRI_NORMAL;
            f->ticksUnresolved = 0;
            if (f->status == STATUS_ACTIVE) landing->updatePriority(f);
            cout << f->callsign << ": \"Wilco. Hijack neutralised, resuming normal flight.\"" << endl;
        }
    }
    return ok || ev.count > 0;
}

// [10] Escalate Priority (one level more urgent, flights only: 8 -> 5)
bool GameUI::cmdEscalate() {
    std::string cs = askCallsign();
    Flight* f = flights->findFlight(cs);
    if (f == 0) { wrongCommand("Flight '" + cs + "' does not exist."); return false; }
    if (f->priorityLevel <= PRI_FUEL) {
        wrongCommand(cs + " is already at the highest flight priority.");
        return false;
    }
    FlightSnapshot before = CommandHistory::makeSnapshot(f);
    f->priorityLevel = f->priorityLevel - 1;
    history->pushSnapshot(f, before);
    history->logCommand(std::string("ESCALATE to ") + priorityName(f->priorityLevel), cs);
    if (f->status == STATUS_ACTIVE) landing->updatePriority(f);
    cout << "Roger. " << cs << " escalated to " << priorityName(f->priorityLevel) << " (Level " << f->priorityLevel << ")." << endl;
    return true;
}

// [11] Counter Cyber Attack
bool GameUI::cmdCounterCyber() {
    std::string input = readLine("Sector under attack: ");
    std::string sector = resolveSector(input);
    if (sector.empty()) { wrongCommand("Unknown sector '" + input + "'."); return false; }

    EventList ev;
    ev.count = 0;
    bool ok = threats->counterCyber(sector, ev);
    processEvents(ev);
    if (!ok && ev.count == 0) { wrongCommand("No active cyber alert in " + sector + "."); return false; }
    if (ok) {
        history->logCommand("COUNTER CYBER", sector);
        cout << "CRO: \"Counter-cyber protocol engaged on " << sector << ".\"" << endl;
    }
    return ok || ev.count > 0;
}

// [12] Undo Last Command (costs 1 action)
bool GameUI::cmdUndo() {
    GameFlightLookup lookup(flights);
    bool ok = history->undo(&lookup);
    if (!ok) {
        wrongCommand(history->getLastError());
        return false;
    }
    afterRestore(history->getLastRestoredFlight());
    history->logCommand("UNDO", history->getLastRestoredFlight()->callsign);
    return true;
}

// [17] BFS radar sweep / [18] DFS traversal
bool GameUI::cmdBfsDfs(bool bfs) {
    std::string input = readLine("Source sector (blank = Control Tower): ");
    std::string sector = input.empty() ? resolveSector("Control Tower") : resolveSector(input);
    if (sector.empty()) { wrongCommand("Unknown sector '" + input + "'."); return false; }

    if (bfs) {
        int visited = radar->bfsFrom(sector);
        cout << "BFS visited " << visited << " sector(s)." << endl;
    } else {
        radar->dfsFrom(sector);
    }
    history->logCommand(bfs ? "BFS RADAR SWEEP" : "DFS TRAVERSAL", sector);
    return true;
}

// [19] Search for Missing Flight (threshold check is done by ThreatManager)
bool GameUI::cmdMissingFlight() {
    std::string name = toUpperText(readLine("Missing flight name: "));
    EventList ev;
    ev.count = 0;
    bool ok = threats->searchMissing(name, credibility, ev);
    processEvents(ev);
    if (!ok && ev.count == 0) { wrongCommand("Cannot search for '" + name + "' (unknown flight or credibility too low)."); return false; }
    history->logCommand("SEARCH MISSING FLIGHT", name);
    return true;
}

// [20] Find Fastest Route to Runway (Dijkstra)
bool GameUI::cmdFastestRoute() {
    std::string fromText = readLine("Source sector: ");
    std::string from = resolveSector(fromText);
    if (from.empty()) { wrongCommand("Unknown sector '" + fromText + "'."); return false; }

    std::string runwayText = readLine("Destination runway (blank = nearest emergency runway): ");
    Route route;
    route.valid = false; route.length = 0; route.totalCost = 0;
    if (runwayText.empty()) {
        int index = -1;
        if (!nearestRunway(from, true, route, index)) { wrongCommand("No emergency runway reachable from " + from + "."); return false; }
    } else {
        int index = findRunwaySector(runwayText);
        if (index < 0) { wrongCommand("Runway '" + runwayText + "' does not exist."); return false; }
        route = router->findFastestRoute(from, graph->nameOf(index));
        if (!route.valid) { wrongCommand("No route from " + from + " to " + graph->nameOf(index) + "."); return false; }
    }
    router->printRoute(route);
    history->logCommand("FASTEST ROUTE from " + from, "");
    return true;
}

// [21] Generate Minimum Radar Coverage (MST)
bool GameUI::cmdMinimumCoverage() {
    mst->computeMST();
    mst->displayMST();
    mst->verifyConnectivity();
    history->logCommand("MINIMUM RADAR COVERAGE", "");
    return true;
}


// ============================================================
// ENTRY POINT - main()
// ============================================================

#include <iostream>

using namespace std;

// Starts the MayDay-404 game.
int main()
{
    GameUI game;

    // Display the main menu and start the game.
    game.run();

    return 0;
}
