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
#include "Types.h"
#include "EmergencyLanding.h"
#include "CommandHistory.h"
#include "LeaderBoard.h"
#include "RadarSweep.h"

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
    bool         scenarioReleased[MAX_SCENARIO_EVENTS];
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
