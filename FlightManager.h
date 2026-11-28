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
#include "Types.h"
#include "Registration.h"
#include "BSTflight.h"
#include "AVLflight.h"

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
