// ============================================================
// main_test.cpp  -  Member 1 test driver (needs NO other member's code)
// Build:  g++ -Wall -Wextra main_test.cpp FlightUtil.cpp HashTable.cpp
//         Registration.cpp BSTflight.cpp AVLflight.cpp FlightManager.cpp
//         -o test_m1
// Run it in the folder that contains flights.txt and crew.txt
// ============================================================
#include <iostream>
#include <string>
#include "Types.h"
#include "HashTable.h"
#include "FlightManager.h"
#include "FlightUtil.h"

using namespace std;

int passed = 0;
int failed = 0;

void check(bool condition, const string& name)
{
    if (condition)
    {
        cout << "  [PASS] " << name << endl;
        passed++;
    }
    else
    {
        cout << "  [FAIL] " << name << endl;
        failed++;
    }
}

string makeName(int n)          // 1 -> "TS-001"
{
    string s = "TS-";
    s += (char)('0' + (n / 100) % 10);
    s += (char)('0' + (n / 10) % 10);
    s += (char)('0' + n % 10);
    return s;
}

void printEvents(EventList& ev)
{
    for (int i = 0; i < ev.count; i++)
    {
        cout << "  EVENT: " << ev.items[i].message << "  (cred "
             << ev.items[i].credibilityDelta << ", lose="
             << ev.items[i].isLoseCondition << ")" << endl;
    }
}

int main()
{
    cout << "######## 1. Load files ########" << endl;
    FlightManager fm;
    check(fm.init("flights.txt", "crew.txt"), "init loads flights.txt and crew.txt");
    check(fm.flightTotal() == 6, "6 flights in registry");
    check(fm.activeCount() == 4, "4 flights active at tick 0 (hostiles arrive at 25)");
    Flight* radar[10];
    int onRadar = fm.getActiveFlights(radar, 10);
    check(onRadar == 4 && radar[0]->callsign == "BB-876", "getActiveFlights returns the 4 radar flights");
    check(fm.getActiveFlights(radar, 2) == 2, "getActiveFlights respects maxCount");
    fm.displayFlights();
    fm.displayCrew();
    fm.displayManifest();

    cout << endl << "######## 2. Hash table lookup ########" << endl;
    check(fm.findFlight("BB-211") != NULL, "find BB-211");
    check(fm.findFlight("NA-640") != NULL, "find NA-640");
    check(fm.findFlight("XX-000") == NULL, "missing flight returns NULL");

    cout << endl << "######## 3. Hash collisions, tombstones, removal ########" << endl;
    HashTable ht;
    Flight dummy[60];
    for (int i = 0; i < 60; i++)
    {
        dummy[i] = makeBlankFlight();
        dummy[i].callsign = makeName(i + 1);
        ht.insert(dummy[i].callsign, &dummy[i]);
    }
    bool allFound = true;
    for (int i = 0; i < 60; i++)
    {
        if (ht.find(makeName(i + 1)) != &dummy[i])
        {
            allFound = false;
        }
    }
    check(allFound, "all 60 callsigns found after inserting");
    check(ht.insert("TS-001", &dummy[0]) == false, "duplicate insert refused");
    ht.displayStats();

    for (int i = 0; i < 60; i += 2)
    {
        ht.remove(makeName(i + 1));             // remove every second one
    }
    allFound = true;
    for (int i = 1; i < 60; i += 2)
    {
        if (ht.find(makeName(i + 1)) != &dummy[i])
        {
            allFound = false;
        }
    }
    check(allFound, "survivors still found after tombstones");
    check(ht.find("TS-001") == NULL, "removed callsign not found");
    check(ht.remove("TS-001") == false, "removing twice returns false");
    ht.insert("TS-001", &dummy[0]);
    check(ht.find("TS-001") == &dummy[0], "tombstone slot reused on re-insert");
    ht.displayStats();

    cout << endl << "######## 4. BST vs AVL (option 22) ########" << endl;
    fm.compareTreeHeights();

    cout << endl << "######## 5. Tree removal ########" << endl;
    FlightManager fm2;
    for (int i = 1; i <= 31; i++)
    {
        Flight f = makeBlankFlight();
        f.callsign = makeName(i);
        fm2.registerFlight(f);
    }
    check(fm2.flightTotal() == 31, "31 sorted flights registered");
    fm2.compareTreeHeights();
    check(fm2.landFlight("TS-016"), "land root-ish flight TS-016");
    check(fm2.landFlight("TS-001"), "land TS-001");
    check(fm2.landFlight("TS-031"), "land TS-031");
    check(fm2.findFlight("TS-016") == NULL, "TS-016 gone from hash table");
    check(fm2.landFlight("TS-016") == false, "landing a missing flight fails");
    check(fm2.flightTotal() == 28, "28 flights left");
    fm2.compareTreeHeights();

    cout << endl << "######## 6. Tick simulation (matches the manual's sample) ########" << endl;
    FlightManager sim;
    sim.init("flights.txt", "crew.txt");
    EventList ev;

    Route r1;                       // BB-211: Syntax -> Runway 17, 1 tick
    r1.length = 2; r1.totalCost = 1; r1.valid = true;
    Route r2;                       // BB-940: Control Tower -> Runway 12, 2 ticks
    r2.length = 2; r2.totalCost = 2; r2.valid = true;

    check(sim.clearFlight("BB-211", "Runway 17", r1), "clear BB-211 (tick 1)");
    cout << "--- TICK 2 ---" << endl;
    ev.count = 0;
    sim.tickAdvance(2, ev);
    printEvents(ev);
    check(ev.count == 1 && ev.items[0].type == EVT_FLIGHT_LANDED, "BB-211 landed at tick 2");
    check(sim.findFlight("BB-211") == NULL, "BB-211 removed from registry");
    check(sim.getLandedCount() == 1, "landed counter = 1");

    check(sim.clearFlight("BB-940", "Runway 12", r2), "clear BB-940");
    for (int t = 3; t <= 4; t++)
    {
        cout << "--- TICK " << t << " ---" << endl;
        ev.count = 0;
        sim.tickAdvance(t, ev);
        printEvents(ev);
    }
    check(sim.findFlight("BB-940") == NULL, "BB-940 (2-tick route) landed after 2 ticks");

    cout << endl << "######## 7. Escalation: FUEL emergency not handled ########" << endl;
    sim.setPriority("BB-437", PRI_FUEL);
    for (int t = 5; t <= 9; t++)
    {
        cout << "--- TICK " << t << " ---" << endl;
        ev.count = 0;
        sim.tickAdvance(t, ev);
        printEvents(ev);
    }
    check(sim.findFlight("BB-437") == NULL, "BB-437 crashed after 5 unresolved ticks");
    check(sim.getCrashedCount() >= 1, "crash counter updated");

    cout << endl << "######## 8. Out-of-fuel crash ########" << endl;
    FlightManager s3;
    Flight lowFuel = makeBlankFlight();
    lowFuel.callsign = "LF-001";
    lowFuel.fuelRemaining = 2;
    lowFuel.priorityLevel = PRI_WAR;            // no timer, only fuel can kill it
    s3.registerFlight(lowFuel);
    for (int t = 1; t <= 2; t++)
    {
        ev.count = 0;
        s3.tickAdvance(t, ev);
        printEvents(ev);
    }
    check(s3.findFlight("LF-001") == NULL, "LF-001 removed after fuel hit 0");
    check(ev.count == 1 && ev.items[0].isLoseCondition, "crash is a lose condition");

    cout << endl << "######## 9. Bad input files ########" << endl;
    FlightManager s4;
    check(s4.init("no_such_file.txt", "no_such_crew.txt") == false, "missing file handled");

    cout << endl << "RESULT: " << passed << " passed, " << failed << " failed." << endl;
    return failed;
}
