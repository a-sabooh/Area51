#pragma once
// ============================================================
// Types.h  -  MayDay-404 SHARED CONTRACT
// Agreed by all 3 members on Day 1. DO NOT edit alone.
// If a change is needed, tell the whole team and update together.
// Contains only plain data types and constants (no logic).
// ============================================================
#ifndef TYPES_H
#define TYPES_H

#include <string>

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
// Penalties are NEGATIVE: always ADD them (credibility += PEN_CRASH),
// never subtract them.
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
