// ============================================================
// Registration.cpp
// ============================================================
#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include <cstdlib>
#include "Registration.h"
#include "FlightUtil.h"

using namespace std;

// ------------------------------------------------------------
// True for a line the loaders must skip without a message:
// a comment ("# ..." or "// ...") or the header row, recognised by
// its first field ("Callsign" / "EmployeeID", any letter case).
// ------------------------------------------------------------
static bool isCommentLine(const string& line)
{
    if (line.length() > 0 && line[0] == '#')
    {
        return true;
    }
    if (line.length() > 1 && line[0] == '/' && line[1] == '/')
    {
        return true;
    }
    return false;
}

static bool sameTextIgnoreCase(const string& a, const string& b)
{
    if (a.length() != b.length())
    {
        return false;
    }
    for (int i = 0; i < (int)a.length(); i++)
    {
        char x = a[i];
        char y = b[i];
        if (x >= 'A' && x <= 'Z')
        {
            x = (char)(x - 'A' + 'a');
        }
        if (y >= 'A' && y <= 'Z')
        {
            y = (char)(y - 'A' + 'a');
        }
        if (x != y)
        {
            return false;
        }
    }
    return true;
}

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
// Format (the header row and lines starting with # are skipped):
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
        line = trimText(line);
        if (line.length() == 0 || isCommentLine(line))
        {
            continue;                               // blank line or comment
        }

        string fields[11];
        int found = splitFields(line, '|', fields, 11);

        if (sameTextIgnoreCase(fields[0], "Callsign"))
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
// Format (header row and # comments skipped): EmployeeID|Name|Role|AssignedCallsign
// The same EmployeeID may appear more than once (the sample file has
// EBB91 twice), so the ID is NOT used as a unique key.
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
        line = trimText(line);
        if (line.length() == 0 || isCommentLine(line))
        {
            continue;                               // blank line or comment
        }

        string fields[4];
        int found = splitFields(line, '|', fields, 4);

        if (sameTextIgnoreCase(fields[0], "EmployeeID"))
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
