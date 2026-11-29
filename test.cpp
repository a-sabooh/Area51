// ============================================================
// main_test.cpp  -  Complete Member 3 Test Driver
// Covers:
//   - Module 6: SpaceGraph + Section 4.3.1 Network Rules
//   - Module 7: RadarSweep (BFS 2-hop, DFS, reachability, missing)
//   - Module 8: RouteFinder (Dijkstra, emergency runway, cyber detour,
//               Floyd-Warshall cross-check, grid & hub stress tests)
//   - Module 9: RadarMST (Prim's MST + minimality connectivity check)
//   - Module 10 Part: ThreatManager (Missing flights, Hijack, War /
//               Furball, Cyber corridor disable & tower degradation)

#include <iostream>
#include "SpaceGraph.h"
#include "RadarSweep.h"
#include "RouteFinder.h"
#include "RadarMST.h"
#include "ThreatManager.h"

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(bool ok, const char* what) {
    if (ok) {
        passed++;
        cout << "  [PASS] " << what << "\n";
    }
    else {
        failed++;
        cout << "  [FAIL] " << what << "\n";
    }
}

static string intToStr(int v) {
    if (v == 0) return "0";
    string r;
    while (v > 0) {
        r = (char)('0' + v % 10) + r;
        v /= 10;
    }
    return r;
}

static void resetEventList(EventList& out) {
    out.count = 0;
    for (int i = 0; i < MAX_EVENTS_PER_TICK; i++) {
        out.items[i].type = EVT_NONE;
        out.items[i].callsign = "";
        out.items[i].message = "";
        out.items[i].credibilityDelta = 0;
        out.items[i].isLoseCondition = false;
    }
}

// ============================================================
// Section 4.3.1 Network Rules Verification (Module 6)
// ============================================================
static void testSection431NetworkRules(SpaceGraph& g,
    RadarSweep& radar,
    RouteFinder& finder) {
    cout << "\n====================================================\n";
    cout << "=== 1. Module 6: Section 4.3.1 Network Rules     ===\n";
    cout << "====================================================\n";

    g.displayAdjacencyList();
    g.displayAdjacencyMatrix();

    int n = g.getSectorCount();

    // Rule 1: Every sector has a valid path to at least one runway
    bool allCanReachRunway = true;
    for (int s = 0; s < n; s++) {
        bool reachesAnyRunway = false;
        for (int r = 0; r < n; r++) {
            if (!g.isRunway(r)) continue;
            Route route = finder.findFastestRoute(g.nameOf(s), g.nameOf(r));
            if (route.valid) {
                reachesAnyRunway = true;
                break;
            }
        }
        if (!reachesAnyRunway) {
            cout << "  [Error] Sector cannot reach any runway: " << g.nameOf(s) << "\n";
            allCanReachRunway = false;
        }
    }
    check(allCanReachRunway,
        "Rule 1: Every sector has at least one path to a runway");

    // Rule 2: At least one sector requires >= 2 hops from Control Tower
    int tower = g.indexOf("Control Tower");
    bool hasMultiHopSector = false;
    for (int s = 0; s < n; s++) {
        if (s == tower || g.isRunway(s)) continue;
        if (g.getWeight(tower, s) == NO_EDGE &&
            radar.isReachable("Control Tower", g.nameOf(s))) {
            hasMultiHopSector = true;
            cout << "  Multi-hop sector confirmed: " << g.nameOf(s) << "\n";
        }
    }
    check(hasMultiHopSector,
        "Rule 2: At least one sector is reachable only via >= 2 hops");

    // Rule 3: Enough weight variation across corridors
    int minW = 1000000000;
    int maxW = -1;
    for (int u = 0; u < n; u++) {
        for (int v = u + 1; v < n; v++) {
            int w = g.getWeight(u, v);
            if (w != NO_EDGE) {
                if (w < minW) minW = w;
                if (w > maxW) maxW = w;
            }
        }
    }
    cout << "  Corridor weight range: min = " << minW << " ticks, max = " << maxW << " ticks\n";
    check(maxW > minW,
        "Rule 3: Airspace corridors have varied weights (min < max)");

    // Rule 4: Restricted Zone is reachable ONLY through Alpha Tree
    int zone = g.indexOf("Restricted Zone");
    int alpha = g.indexOf("Alpha Tree (South)");

    int* nb = new int[n];
    int zoneDegree = g.getNeighbors(zone, nb, nullptr, n);
    bool onlyNeighborIsAlpha = (zoneDegree == 1 && nb[0] == alpha);
    delete[] nb;

    g.disableCorridor(alpha, zone);
    bool isolatedWithoutAlpha = !radar.isReachable("Control Tower", "Restricted Zone");
    g.enableCorridor(alpha, zone);

    check(onlyNeighborIsAlpha && isolatedWithoutAlpha,
        "Rule 4: Restricted Zone is reachable ONLY through Alpha Tree (South)");
}

// ============================================================
// Module 7: RadarSweep (BFS, DFS, Reachability)
// ============================================================
static void testModule7RadarSweep(SpaceGraph& g, RadarSweep& radar) {
    cout << "\n====================================================\n";
    cout << "=== 2. Module 7: RadarSweep (BFS & DFS)          ===\n";
    cout << "====================================================\n";

    int n = g.getSectorCount();
    int bfsVisited = radar.bfsFrom("Control Tower");
    check(bfsVisited == n, "BFS from Control Tower visits all 11 sectors");

    int dfsVisited = radar.dfsFrom("Control Tower");
    check(dfsVisited == n, "DFS from Control Tower visits all 11 sectors");

    check(!radar.isReachable("Alpha Tree (South)", "Runway 27"),
        "Runway 27 is not reachable (unknown runway handled)");
    check(radar.isReachable("Syntax Sector (West)", "Restricted Zone"),
        "Path exists from Syntax Sector to Restricted Zone");
}

// ============================================================
// Module 8 Helpers & Tests (RouteFinder)
// ============================================================
static bool routeIsConsistent(SpaceGraph& g, const Route& r, int from, int to) {
    if (!r.valid || r.length < 1) return false;
    if (r.sectorIndex[0] != from || r.sectorIndex[r.length - 1] != to) return false;
    int sum = 0;
    for (int i = 0; i + 1 < r.length; i++) {
        int w = g.getWeight(r.sectorIndex[i], r.sectorIndex[i + 1]);
        if (w == NO_EDGE) return false;
        sum += w;
    }
    return sum == r.totalCost;
}

static int* floydWarshall(SpaceGraph& g) {
    int n = g.getSectorCount();
    const int BIG = 1000000;
    int* d = new int[n * n];
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            int w = g.getWeight(i, j);
            d[i * n + j] = (i == j) ? 0 : (w == NO_EDGE ? BIG : w);
        }
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                if (d[i * n + k] + d[k * n + j] < d[i * n + j])
                    d[i * n + j] = d[i * n + k] + d[k * n + j];
    return d;
}

static void testModule8RouteFinder(SpaceGraph& g, RouteFinder& finder) {
    cout << "\n====================================================\n";
    cout << "=== 3. Module 8: RouteFinder (Dijkstra)          ===\n";
    cout << "====================================================\n";

    int alpha = g.indexOf("Alpha Tree (South)");
    int zone = g.indexOf("Restricted Zone");
    int syntax = g.indexOf("Syntax Sector (West)");
    int tower = g.indexOf("Control Tower");
    int r12 = g.indexOf("Runway 12");
    int r17 = g.indexOf("Runway 17");
    int r09 = g.indexOf("Runway 09");

    cout << "--- Demo 1: Alpha Tree -> Runway 12 ---\n";
    Route a = finder.findFastestRoute("Alpha Tree (South)", "Runway 12");
    finder.printRoute(a);
    check(a.valid && a.totalCost == 6 && a.length == 4, "Alpha Tree -> Runway 12: 6 ticks, 4 sectors");
    check(routeIsConsistent(g, a, alpha, r12), "Route legs are connected and sum to totalCost");

    cout << "\n--- Demo 2: Restricted Zone -> Nearest Emergency Runway ---\n";
    Route b = finder.findNearestEmergencyRoute("Restricted Zone");
    finder.printRoute(b);
    check(b.valid && b.sectorIndex[b.length - 1] == r12 && b.totalCost == 8,
        "Nearest emergency runway is Runway 12 in 8 ticks");
    check(routeIsConsistent(g, b, zone, r12), "Emergency route legs sum to totalCost");

    cout << "\n--- Demo 3: Detour After Cyber Alert Disables Corridor ---\n";
    Route before = finder.findFastestRoute("Syntax Sector (West)", "Runway 12");
    check(before.valid && before.totalCost == 4, "Before cyber attack: 4 ticks via Control Tower");

    g.disableCorridor(tower, syntax);
    Route after = finder.findFastestRoute("Syntax Sector (West)", "Runway 12");
    finder.printRoute(after);
    check(after.valid && after.totalCost == 8, "After cyber attack: 8 ticks detour via Holding Pattern Delta");
    check(routeIsConsistent(g, after, syntax, r12), "Detour legs sum to totalCost");

    g.enableCorridor(tower, syntax);
    Route restored = finder.findFastestRoute("Syntax Sector (West)", "Runway 12");
    check(restored.valid && restored.totalCost == 4, "Corridor restored: 4 ticks again");

    // Edge cases & invalid inputs
    check(finder.findFastestRoute("Syntax Sector", "Runway 17").sectorIndex[1] == r17,
        "Unambiguous sector prefix lookup works");
    check(finder.findNearestEmergencyRoute("Runway 09").totalCost == 0,
        "Already on emergency runway returns 0 ticks");
    check(!finder.findFastestRoute("Atlantis", "Runway 12").valid, "Unknown source rejected");
    check(!finder.findFastestRoute("Alpha Tree (South)", "Control Tower").valid,
        "Non-runway destination rejected");

    // Cross-check against Floyd-Warshall on sample network
    int n = g.getSectorCount();
    int* fw = floydWarshall(g);
    bool allMatch = true;
    for (int s = 0; s < n; s++) {
        for (int t = 0; t < n; t++) {
            if (!g.isRunway(t)) continue;
            Route r = finder.findFastestRoute(g.nameOf(s), g.nameOf(t));
            if (!routeIsConsistent(g, r, s, t) || r.totalCost != fw[s * n + t]) {
                allMatch = false;
            }
        }
    }
    delete[] fw;
    check(allMatch, "Dijkstra matches Floyd-Warshall on every sector-to-runway pair");

    // Hub graph stress test (forces MinHeap capacity growth > 16)
    SpaceGraph hub;
    for (int i = 0; i < 30; i++) hub.addSector("Runway " + intToStr(i));
    for (int i = 1; i < 30; i++)
        hub.addCorridor("Runway 0", "Runway " + intToStr(i), 20 + (i % 3));
    for (int i = 1; i + 1 < 30; i++)
        hub.addCorridor("Runway " + intToStr(i), "Runway " + intToStr(i + 1), 1 + (i % 4));
    RouteFinder hubFinder(&hub);
    int* hfw = floydWarshall(hub);
    bool hubOk = true;
    for (int s = 0; s < 30; s++) {
        for (int t = 0; t < 30; t++) {
            Route r = hubFinder.findFastestRoute("Runway " + intToStr(s), "Runway " + intToStr(t));
            if (!routeIsConsistent(hub, r, s, t) || r.totalCost != hfw[s * 30 + t]) {
                hubOk = false;
            }
        }
    }
    delete[] hfw;
    check(hubOk, "All 900 hub-graph routes match Floyd-Warshall (MinHeap growth verified)");
    (void)r09;
}

// ============================================================
// Module 9: RadarMST (Prim's Algorithm + Connectivity Proof)
// ============================================================
static void testModule9RadarMST(SpaceGraph& g) {
    cout << "\n====================================================\n";
    cout << "=== 4. Module 9: Prim's MST & Connectivity Proof ===\n";
    cout << "====================================================\n";

    RadarMST mst(&g);
    mst.computeMST();
    mst.displayMST();

    check(mst.verifyConnectivity(),
        "Removing any single MST edge disconnects the airspace");

    int alpha = g.indexOf("Alpha Tree (South)");
    int zone = g.indexOf("Restricted Zone");
    g.disableCorridor(alpha, zone);

    RadarMST brokenMst(&g);
    brokenMst.computeMST();
    check(!brokenMst.verifyConnectivity(),
        "verifyConnectivity returns false when Restricted Zone is cut off");

    g.enableCorridor(alpha, zone);
}

// ============================================================
// Module 10 Part: ThreatManager (Missing, War, Hijack, Cyber)
// ============================================================
static void testModule10ThreatManager(SpaceGraph& g, RadarSweep& radar) {
    cout << "\n====================================================\n";
    cout << "=== 5. Module 10: ThreatManager & Missing Flights ===\n";
    cout << "====================================================\n";

    ThreatManager tm(&g, &radar);
    EventList events;

    // 1. Missing flight search (PK404: window = 9, credThreshold = 54)
    ScenarioEvent evMissing = { 18, PRI_MISSING, "PK404", "ATR 72", "Syntax Sector (West)", "" };
    tm.spawnThreat(evMissing, 18);

    resetEventList(events);
    check(!tm.searchMissing("PK404", 40, events) &&
        events.items[0].credibilityDelta == PEN_WRONG_COMMAND,
        "Missing search below credibility threshold (40 < 54) applies -5 penalty");

    resetEventList(events);
    check(tm.searchMissing("PK404", 143, events) &&
        events.items[0].type == EVT_MISSING_FOUND &&
        events.items[0].credibilityDelta == CRED_MISSING_FOUND,
        "BFS locates PK404 and awards +20 credibility");

    // 2. Missing flight breach (MH370: window = 6)
    ScenarioEvent evMH370 = { 1, PRI_MISSING, "MH370", "Airbus A320neo", "Restricted Zone", "" };
    tm.spawnThreat(evMH370, 1);

    resetEventList(events);
    tm.tick(6, events);
    check(events.count == 0, "MH370 still within 6-tick window at tick 6");

    tm.tick(7, events);
    check(events.count == 1 &&
        events.items[0].type == EVT_MISSING_BREACH &&
        events.items[0].isLoseCondition,
        "MH370 window expiration triggers EVT_MISSING_BREACH lose condition");

    // 3. Hijack & War (Furball)
    tm.reset();
    ScenarioEvent evHijack = { 5, PRI_HIJACK, "BB-876", "Airbus A320neo", "Air Segment (North)", "Dangling Jet" };
    tm.spawnThreat(evHijack, 5);
    resetEventList(events);
    check(tm.intercept("BB-876", events) &&
        events.items[0].credibilityDelta == CRED_HIJACK_COUNTER,
        "Hijack on BB-876 countered (+20 credibility)");

    ScenarioEvent war1 = { 25, PRI_WAR, "NA-640", "MiG-21", "Alpha Tree (South)", "NullAir" };
    ScenarioEvent war2 = { 25, PRI_WAR, "NA-429", "MiG-21", "Alpha Tree (South)", "NullAir" };
    tm.spawnThreat(war1, 25);
    tm.spawnThreat(war2, 25);
    resetEventList(events);
    check(tm.intercept("Alpha Tree (South)", events) &&
        events.items[0].credibilityDelta == CRED_WAR_COUNTER,
        "Furball in Alpha Tree intercepted in 1 action (+30 credibility)");

    ScenarioEvent warFail = { 10, PRI_WAR, "NA-999", "F-16", "Cache Fly (East)", "NullAir" };
    tm.spawnThreat(warFail, 10);
    resetEventList(events);
    tm.tick(12, events);
    check(events.count == 1 &&
        events.items[0].type == EVT_WAR_FAILED &&
        events.items[0].isLoseCondition,
        "Unhandled War hostile after 2 ticks triggers EVT_WAR_FAILED");

    tm.reset();
    ScenarioEvent evCyber = { 9, PRI_CYBER, "CYBER-01", "", "Syntax Sector (West)", "Phantom Root" };
    tm.spawnThreat(evCyber, 9);

    resetEventList(events);
    tm.tick(11, events);
    check(events.count == 1 &&
        events.items[0].type == EVT_CYBER_CORRIDOR_DISABLED &&
        events.items[0].credibilityDelta == PEN_CYBER_FAIL &&
        !tm.isTowerDegraded(),
        "Cyber at +2 ticks disables corridor (-15 credibility) without degrading tower yet");

    resetEventList(events);
    tm.tick(12, events);
    check(events.count == 1 &&
        events.items[0].type == EVT_CYBER_TOWER_DISABLED &&
        tm.isTowerDegraded(),
        "Cyber at +3 ticks degrades Control Tower (routing costs 2 actions)");

    resetEventList(events);
    tm.counterCyber("Control Tower", events); // wrong sector
    check(events.items[0].credibilityDelta == PEN_WRONG_COMMAND * 2,
        "Wrong command penalty doubles to -10 while tower is degraded");

    resetEventList(events);
    check(tm.counterCyber("Syntax Sector (West)", events) &&
        events.items[0].credibilityDelta == CRED_CYBER_COUNTER &&
        !tm.isTowerDegraded(),
        "Counter-cyber resolves alert (+15 credibility) and restores tower");

    // The cyber escalation above disabled a corridor of the shared graph.
    // reset() switches it back on so later tests start from a clean airspace.
    tm.reset();
}

// ============================================================
// Regression tests for the logic fixes
//   1. sector names are normalized (scenario spelling vs graph spelling)
//   2. ThreatManager::reset() re-enables corridors it disabled
//   3. RadarMST always uses the current airspace
//   4. RadarMST minimality proof (cycle property)
//   5. furball announcement + option 07 on a war hostile
// ============================================================
static int countNeighbors(SpaceGraph& g, int v) {
    int n = g.getSectorCount();
    int* nb = new int[n];
    int k = g.getNeighbors(v, nb, nullptr, n);
    delete[] nb;
    return k;
}

static void testRegressionFixes(SpaceGraph& g, RadarSweep& radar) {
    cout << "\n====================================================\n";
    cout << "=== 6. Regression tests for the logic fixes      ===\n";
    cout << "====================================================\n";

    EventList events;
    int syntax = g.indexOf("Syntax Sector (West)");
    int alpha = g.indexOf("Alpha Tree (South)");
    int zone = g.indexOf("Restricted Zone");

    cout << "\n--- Fix 1: scenario uses short sector names, CRO types full names ---\n";
    {
        ThreatManager tm(&g, &radar);
        ScenarioEvent cyber = { 9, PRI_CYBER, "CYBER-01", "", "Syntax Sector", "Phantom Root" };
        tm.spawnThreat(cyber, 9);
        resetEventList(events);
        check(tm.counterCyber("Syntax Sector (West)", events) &&
            events.items[0].credibilityDelta == CRED_CYBER_COUNTER,
            "counterCyber finds a cyber alert spawned with a short sector name");

        ScenarioEvent w1 = { 25, PRI_WAR, "NA-640", "MiG-21", "Alpha Tree", "NullAir" };
        ScenarioEvent w2 = { 25, PRI_WAR, "NA-429", "MiG-21", "Alpha Tree", "NullAir" };
        tm.spawnThreat(w1, 25);
        tm.spawnThreat(w2, 25);   // second hostile in the same sector: FURBALL callout above
        resetEventList(events);
        check(tm.intercept("Alpha Tree (South)", events) &&
            events.items[0].credibilityDelta == CRED_WAR_COUNTER,
            "furball intercept by full sector name works with short scenario names");

        ScenarioEvent missing = { 18, PRI_MISSING, "PK404", "ATR 72", "Syntax Sector", "" };
        tm.spawnThreat(missing, 18);
        resetEventList(events);
        check(tm.searchMissing("Syntax Sector (West)", 143, events) &&
            events.items[0].type == EVT_MISSING_FOUND,
            "missing flight found by typing its sector's full name");
    }

    cout << "\n--- Fix 2: reset() re-enables corridors disabled by cyber threats ---\n";
    {
        ThreatManager tm(&g, &radar);
        int before = countNeighbors(g, syntax);
        ScenarioEvent cyber = { 1, PRI_CYBER, "CYBER-02", "", "Syntax Sector (West)", "Phantom Root" };
        tm.spawnThreat(cyber, 1);
        resetEventList(events);
        tm.tick(3, events);
        check(countNeighbors(g, syntax) == before - 1,
            "cyber escalation disabled one corridor of Syntax Sector");
        tm.reset();
        check(countNeighbors(g, syntax) == before,
            "reset() switched the corridor back on");

        g.disableCorridor(alpha, zone);           // disabled by someone else
        ThreatManager other(&g, &radar);
        other.reset();
        check(g.getWeight(alpha, zone) == NO_EDGE,
            "reset() leaves corridors it did not disable alone");
        g.enableCorridor(alpha, zone);
    }

    cout << "\n--- Fix 3: MST always uses the current airspace ---\n";
    {
        RadarMST mst(&g);
        mst.computeMST();
        check(mst.getEdgeCount() == 10 && mst.getTotalCost() == 15, "full network: 10 corridors, cost 15");
        g.disableCorridor(alpha, zone);           // cyber attack after the MST was computed
        mst.displayMST();
        check(mst.getEdgeCount() == 9 && mst.getTotalCost() == 13,
            "displayMST recomputed: Restricted Zone is cut off (9 corridors, cost 13)");
        g.enableCorridor(alpha, zone);
        mst.displayMST();
        check(mst.getEdgeCount() == 10 && mst.getTotalCost() == 15,
            "displayMST recomputed again after the corridor returned");
    }

    cout << "\n--- Fix 4: minimality proof on a 3 x 3 grid ---\n";
    {
        SpaceGraph grid;
        grid.addSector("Control Tower");
        for (int i = 1; i < 9; i++) grid.addSector("Sector " + intToStr(i));
        for (int row = 0; row < 3; row++) {
            for (int col = 0; col < 3; col++) {
                int id = row * 3 + col;
                string a = (id == 0) ? "Control Tower" : "Sector " + intToStr(id);
                if (col + 1 < 3)
                    grid.addCorridor(a, "Sector " + intToStr(id + 1), (id * 7 + 3) % 5 + 1);
                if (row + 1 < 3)
                    grid.addCorridor(a, "Sector " + intToStr(id + 3), (id * 3 + 1) % 5 + 1);
            }
        }
        RadarMST gridMst(&grid);
        check(gridMst.verifyConnectivity(), "grid: tree is connected-minimal and passes the cycle check");
    }

    cout << "\n--- Fix 5: option 07 on a war hostile ---\n";
    {
        ThreatManager tm(&g, &radar);
        ScenarioEvent war = { 25, PRI_WAR, "NA-640", "MiG-21", "Alpha Tree (South)", "NullAir" };
        tm.spawnThreat(war, 25);
        resetEventList(events);
        check(!tm.clearHostile("BB-100", events) && events.count == 0,
            "ordinary flight: clearHostile returns false, no event, no penalty");
        check(tm.clearHostile("NA-640", events) &&
            events.items[0].credibilityDelta == CRED_WAR_COUNTER,
            "clearing the war hostile with option 07 gives +30 credibility");
        resetEventList(events);
        tm.tick(27, events);
        check(events.count == 0, "a cleared hostile no longer causes a war failure");
    }
}

int main() {
    SpaceGraph g;
    if (!g.loadAirspace("airspace.txt")) g.loadDefaultAirspace();
    RadarSweep radar(&g);
    RouteFinder finder(&g);

    testSection431NetworkRules(g, radar, finder);
    testModule7RadarSweep(g, radar);
    testModule8RouteFinder(g, finder);
    testModule9RadarMST(g);
    testModule10ThreatManager(g, radar);
    testRegressionFixes(g, radar);

    cout << "\n====================================================\n";
    cout << "=== FINAL RESULT: " << passed << " passed, " << failed << " failed ===\n";
    cout << "====================================================\n";
    return (failed == 0) ? 0 : 1;
}