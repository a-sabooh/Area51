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
#include "Types.h"
#include "HashTable.h"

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

    CrewNode*   crewHead;
    CrewNode*   crewTail;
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
