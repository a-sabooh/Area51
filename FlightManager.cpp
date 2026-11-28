// ============================================================
// FlightManager.cpp
// ============================================================
#include <iostream>
#include <iomanip>
#include <string>
#include <cstdlib>
#include "FlightManager.h"
#include "FlightUtil.h"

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
        out = trimText(out);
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
        text = trimText(text);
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
