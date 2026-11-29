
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
#include "Types.h"
#include "SpaceGraph.h"
#include "RadarSweep.h"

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