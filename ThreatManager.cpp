// ============================================================
// ThreatManager.cpp  -  Threat & Missing Flight Engine 
// ============================================================
#include "ThreatManager.h"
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