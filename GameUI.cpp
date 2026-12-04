// ============================================================
// GameUI.cpp  -  Module 10, UI + game-flow half (Member 2)
// ============================================================
#include "GameUI.h"
#include "Interfaces.h"  // facades of Member 1 and Member 3
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdlib>
#include <ctime>

using std::cout;
using std::endl;

// ============================================================
// Local helpers (plain functions, no STL containers)
// ============================================================
namespace {

std::string toLowerText(const std::string& s) {
    std::string r = s;
    for (size_t i = 0; i < r.length(); i++)
        if (r[i] >= 'A' && r[i] <= 'Z') r[i] = (char)(r[i] - 'A' + 'a');
    return r;
}

std::string toUpperText(const std::string& s) {
    std::string r = s;
    for (size_t i = 0; i < r.length(); i++)
        if (r[i] >= 'a' && r[i] <= 'z') r[i] = (char)(r[i] - 'a' + 'A');
    return r;
}

// Exception-free integer parser: optional sign + up to 9 digits.
bool parseIntText(const std::string& text, int& value) {
    std::string s = trimText(text);
    if (s.empty()) return false;
    size_t i = 0;
    bool negative = false;
    if (s[0] == '-' || s[0] == '+') { negative = (s[0] == '-'); i = 1; }
    if (i >= s.length() || s.length() - i > 9) return false;
    int result = 0;
    for (; i < s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        result = result * 10 + (s[i] - '0');
    }
    value = negative ? -result : result;
    return true;
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) return false;
    return toLowerText(haystack).find(toLowerText(needle)) != std::string::npos;
}

std::string twoDigits(int n) {
    std::string s = "";
    s += (char)('0' + (n / 10) % 10);
    s += (char)('0' + n % 10);
    return s;
}

int randomBetween(int low, int high) {
    if (high <= low) return low;
    return low + rand() % (high - low + 1);
}

// Escalation windows from Table 7 (in ticks).
int escalationWindow(int p) {
    switch (p) {
        case PRI_WAR:        return 2;
        case PRI_HIJACK:     return 3;
        case PRI_CYBER:      return 3;
        case PRI_MISSING:    return 9;
        case PRI_FUEL:       return 5;
        case PRI_MEDICAL:    return 4;
        case PRI_WEATHER:    return 4;
        case PRI_MECHANICAL: return 5;
        default:             return 8;
    }
}

const char* AIRCRAFT_POOL[] = { "Airbus A320neo", "Viking (DHC-8)", "ATR 72", "Hercules (C-130)", "Boeing C-17 A" };
const int   AIRCRAFT_POOL_SIZE = 5;
const char* HIJACKERS[] = { "Dart Jet", "Overflow Jet", "Dangling Jet" };
const char* CYBER_GROUPS[] = { "Phantom Root", "Leak Air", "Crack Heap" };

// Gives every field of a Flight a safe value.
void blankFlight(Flight& f) {
    f.callsign = ""; f.aircraftType = ""; f.airline = "BlackBox";
    f.origin = "Remote"; f.destination = "BitLand";
    f.passengerCount = 0; f.fuelRemaining = 10;
    f.currentSector = ""; f.assignedRunway = "";
    f.arrivalTick = 0; f.priorityLevel = PRI_NORMAL; f.status = STATUS_ACTIVE;
    f.route.length = 0; f.route.totalCost = 0; f.route.valid = false;
    f.routeStep = 0; f.ticksUnresolved = 0;
}

// Adapter so CommandHistory can re-find flights through FlightManager.
class GameFlightLookup : public FlightLookup {
private:
    FlightManager* manager;
public:
    GameFlightLookup(FlightManager* m) : manager(m) {}
    Flight* findByCallsign(const std::string& callsign) { return manager->findFlight(callsign); }
};

// Random sector for a scenario event that names no sector (war hostiles,
// missing flights). Runways, the Control Tower and the Restricted Zone
// are left out. Returns "" only if the graph has no such sector at all.
std::string pickRandomSector(SpaceGraph* graph) {
    if (graph == 0) {
        return "";
    }
    int total = graph->getSectorCount();
    int tower = graph->indexOf("Control Tower");
    int zone  = graph->indexOf("Restricted Zone");
    int choices[MAX_SECTORS];
    int count = 0;
    for (int i = 0; i < total && count < MAX_SECTORS; i++) {
        if (!graph->isRunway(i) && i != tower && i != zone) {
            choices[count] = i;
            count++;
        }
    }
    if (count == 0) {
        return graph->nameOf(0);
    }
    return graph->nameOf(choices[randomBetween(0, count - 1)]);
}

// Random flight that is on radar and still waiting (ACTIVE, not already
// hijacked or in a threat state). NULL if there is none.
Flight* pickWaitingFlight(FlightManager* manager) {
    Flight* list[256];
    Flight* waiting[256];
    int n = manager->getActiveFlights(list, 256);
    int count = 0;
    for (int i = 0; i < n; i++) {
        if (list[i]->status == STATUS_ACTIVE && list[i]->priorityLevel >= PRI_FUEL) {
            waiting[count] = list[i];
            count++;
        }
    }
    if (count == 0) {
        return 0;
    }
    return waiting[randomBetween(0, count - 1)];
}

// Fallback menu if gamemenu.txt is missing or corrupt.
const char* DEFAULT_MENU =
"======================= MayDay-404 ===============================\n"
"[01] Register Aircraft               [13] Display Pending Arrivals\n"
"[02] Register Crew Member            [14] Display Crew Members\n"
"[03] Search Flight by Call Sign      [15] Display Flight Records\n"
"[04] Add Normal Arrival              [16] Display Airspace Network\n"
"[05] Add Emergency Arrival           [17] BFS Radar Sweep\n"
"[06] Process Next Landing            [18] DFS Sector Traversal\n"
"[07] Clear Flight for Runway         [19] Search for Missing Flight\n"
"[08] Reroute Flight                  [20] Find Fastest Route to Runway\n"
"[09] Intercept Aircraft              [21] Generate Minimum Radar Coverage\n"
"[10] Escalate Priority               [22] Compare BST and AVL Heights\n"
"[11] Counter Cyber Attack            [23] End Turn/Advance Tick\n"
"[12] Undo Last Command               [24] Exit to Main Menu\n"
"=================================================================\n";

} // namespace

// ============================================================
// Construction / destruction
// ============================================================

GameUI::GameUI()
    : inputClosed(false),
      landing(0), history(0), flights(0), graph(0), radar(0), router(0), mst(0), threats(0),
      tick(0), actionsLeft(ACTIONS_PER_TURN), credibility(START_CREDIBILITY), lastSpawnTick(0),
      flightsLanded(0), emergenciesResolved(0), crashes(0), hijacks(0), breaches(0),
      missingFound(0), warCountered(0), gameOver(false), playerWon(false), showFull(true) {
    setDefaultRules(rules);
    scenario.count = 0;
    for (int i = 0; i < MAX_SCENARIO_EVENTS; i++) {
        scenarioReleased[i] = false;
    }
}

GameUI::~GameUI() {
    destroyComponents();
}

// Deletes every per-game component (reverse order of creation).
void GameUI::destroyComponents() {
    delete threats; threats = 0;
    delete mst;     mst = 0;
    delete router;  router = 0;
    delete radar;   radar = 0;
    delete graph;   graph = 0;
    delete flights; flights = 0;
    delete history; history = 0;
    delete landing; landing = 0;
}

// ============================================================
// Input helpers
// ============================================================

// Prints a prompt and reads one trimmed line. Sets inputClosed on EOF.
std::string GameUI::readLine(const std::string& prompt) {
    cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        inputClosed = true;
        return "";
    }
    return trimText(line);
}

std::string GameUI::askCallsign() {
    return toUpperText(readLine("Callsign: "));
}

bool GameUI::askInt(const std::string& prompt, int& value) {
    std::string text = readLine(prompt);
    return parseIntText(text, value);
}

// Turns what the CRO typed into the exact sector name used by the graph
// (exact match first, then a case-insensitive partial match). "" if unknown.
std::string GameUI::resolveSector(const std::string& text) {
    if (text.empty() || graph == 0) return "";
    int index = graph->indexOf(text);
    if (index >= 0) return graph->nameOf(index);
    int total = graph->getSectorCount();
    for (int i = 0; i < total; i++)
        if (containsIgnoreCase(graph->nameOf(i), text)) return graph->nameOf(i);
    return "";
}

// "12", "09", "9" or "Runway 12" -> index of the runway sector (or -1).
int GameUI::findRunwaySector(const std::string& text) {
    std::string digits = "";
    for (size_t i = 0; i < text.length(); i++)
        if (text[i] >= '0' && text[i] <= '9') digits += text[i];
    if (digits.empty() || digits.length() > 2) return -1;
    if (digits.length() == 1) digits = "0" + digits;

    int total = graph->getSectorCount();
    for (int i = 0; i < total; i++)
        if (graph->isRunway(i) && graph->nameOf(i).find(digits) != std::string::npos) return i;
    return -1;
}

// Extracts the two-digit runway number from a runway sector's name.
std::string GameUI::runwayNumber(int sectorIndex) {
    std::string name = graph->nameOf(sectorIndex);
    std::string digits = "";
    for (size_t i = 0; i < name.length(); i++) {
        if (name[i] >= '0' && name[i] <= '9') digits += name[i];
        else if (!digits.empty()) break;
    }
    if (digits.length() == 1) digits = "0" + digits;
    return digits.empty() ? name : digits;
}

// ============================================================
// Text files (about.txt, gamemenu.txt) and static screens
// ============================================================

bool GameUI::loadTextFile(const std::string& filename, std::string& out) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) return false;
    out = "";
    std::string line;
    while (std::getline(file, line)) out += line + "\n";
    return !out.empty();
}

void GameUI::mainMenu() {
    cout << "\n+==========================================================+" << endl;
    cout << "|                MAYDAY-404 - MAIN MENU                    |" << endl;
    cout << "+==========================================================+" << endl;
    cout << "|  [1] New Game                                            |" << endl;
    cout << "|  [2] View Leaderboard                                    |" << endl;
    cout << "|  [3] About                                               |" << endl;
    cout << "|  [4] Rules                                               |" << endl;
    cout << "|  [5] Exit                                                |" << endl;
    cout << "+==========================================================+" << endl;
}

void GameUI::showAbout() {
    std::string text;
    cout << "\n+=================== ABOUT MAYDAY-404 ===================+" << endl;
    if (loadTextFile("about.txt", text)) cout << text;
    else cout << "MayDay-404: a console ATC game built with custom data structures.\n"
                 "(about.txt could not be read)\n";
    cout << "+========================================================+" << endl;
}

void GameUI::showRules() {
    GameRules r;
    bool ok = board.loadRules("rules.txt", r);

    // "Crash_OR_Hijack" -> "Crash OR Hijack"
    std::string lose = r.loseCondition;
    for (size_t i = 0; i < lose.length(); i++) {
        if (lose[i] == '_') {
            lose[i] = ' ';
        }
    }

    cout << "\n+====================== RULES ===========================+" << endl;
    if (!ok) {
        cout << "[ATC Error] rules.txt missing or corrupt - default rules are used." << endl;
    }
    cout << "  Max Ticks            : " << r.maxTicks << "  (1 tick = 30 simulated seconds)" << endl;
    cout << "  Starting Credibility : " << r.startCredibility << "  (cap " << MAX_CREDIBILITY << ")" << endl;
    cout << "  Actions per turn     : " << ACTIONS_PER_TURN << endl;
    cout << "  Win Condition        : " << r.winCondition << endl;
    cout << "  Lose Condition       : " << lose << endl;
    cout << "  Penalties : wrong command -" << r.wrongCommandPenalty
         << " (x2 while the tower is degraded), failed hijack -" << r.failedHijackPenalty
         << ", failed cyber -" << r.failedCyberPenalty << "," << endl;
    cout << "              emergency on a non-emergency runway -" << r.badRunwayPenalty
         << ", crash -" << r.crashPenalty << endl;
    cout << "  Gains     : safe landing +" << r.landingGain << ", hijack countered +" << r.hijackGain
         << ", cyber countered +" << r.cyberGain << "," << endl;
    cout << "              war countered +" << r.warGain << ", missing flight found +" << r.missingGain << endl;

    // The engine applies the credibility values from Types.h. Say so if
    // rules.txt was edited to different numbers.
    bool differs = r.wrongCommandPenalty != -PEN_WRONG_COMMAND || r.failedHijackPenalty != -PEN_HIJACK_FAIL ||
                   r.failedCyberPenalty != -PEN_CYBER_FAIL || r.badRunwayPenalty != -PEN_BAD_RUNWAY ||
                   r.crashPenalty != -PEN_CRASH || r.hijackGain != CRED_HIJACK_COUNTER ||
                   r.cyberGain != CRED_CYBER_COUNTER || r.warGain != CRED_WAR_COUNTER ||
                   r.missingGain != CRED_MISSING_FOUND || r.landingGain != CRED_LAND;
    if (differs) {
        cout << "  Note: only Max Ticks and Starting Credibility are taken from rules.txt;" << endl;
        cout << "        the other values in play are the built-in ones from Types.h." << endl;
    }
    cout << "+========================================================+" << endl;
}

// Shows gamemenu.txt (loaded once, falls back to the built-in menu).
void GameUI::showGameMenu() {
    if (menuText.empty()) {
        std::string text;
        if (loadTextFile("gamemenu.txt", text) && text.find("[01]") != std::string::npos &&
            text.find("[24]") != std::string::npos)
            menuText = text;
        else
            menuText = DEFAULT_MENU;
    }
    cout << menuText;
}

// ============================================================
// Program entry + main menu loop
// ============================================================

void GameUI::run() {
    srand((unsigned)time(0));
    bool running = true;
    while (running && !inputClosed) {
        mainMenu();
        std::string line = readLine("Choice: ");
        if (inputClosed) break;
        int choice = 0;
        if (!parseIntText(line, choice)) {
            cout << "[ATC Error] Invalid menu choice. Enter a number from 1 to 5." << endl;
            continue;
        }
        switch (choice) {
            case 1: newGame();                 break;
            case 2: board.displayLeaderboard(); break;
            case 3: showAbout();               break;
            case 4: showRules();               break;
            case 5: cout << "Thank you for playing MayDay-404!" << endl; running = false; break;
            default: cout << "[ATC Error] Invalid menu choice. Enter a number from 1 to 5." << endl;
        }
    }
}

// ============================================================
// New game
// ============================================================

// CRO name: non-empty, no spaces (use '_' or '.' instead).
bool GameUI::askCroName() {
    while (!inputClosed) {
        std::string name = readLine("Enter CRO name (use _ or . instead of spaces): ");
        if (inputClosed) return false;
        if (name.empty()) {
            cout << "[ATC Error] Name cannot be empty." << endl;
            continue;
        }
        bool bad = false;
        for (size_t i = 0; i < name.length(); i++)
            if (name[i] == ' ' || name[i] == '\t' || name[i] == '|') bad = true;
        if (bad) {
            cout << "[ATC Error] Name must not contain spaces or '|'. Use _ or . instead." << endl;
            continue;
        }
        croName = name;
        return true;
    }
    return false;
}

// Creates fresh Member 1 / Member 3 objects and loads their data files.
bool GameUI::createComponents() {
    destroyComponents();
    landing = new EmergencyLanding();
    history = new CommandHistory();

    flights = new FlightManager();
    if (!flights->init("flights.txt", "crew.txt")) {
        cout << "[ATC Error] Could not load flights.txt / crew.txt." << endl;
        destroyComponents();
        return false;
    }
    graph = new SpaceGraph();
    if (!graph->loadAirspace("airspace.txt")) {
        cout << "[ATC Error] Could not load airspace.txt." << endl;
        destroyComponents();
        return false;
    }
    radar   = new RadarSweep(graph);
    router  = new RouteFinder(graph);
    mst     = new RadarMST(graph);
    threats = new ThreatManager(graph, radar);
    return true;
}

// Makes every game different: jitters spawn ticks, shuffles threat actors
// and aircraft types between events, and fills in missing actor names.
void GameUI::randomizeScenario() {
    int n = scenario.count;
    int jitter[MAX_SCENARIO_EVENTS];
    for (int i = 0; i < n; i++) {
        jitter[i] = randomBetween(-1, 1);
    }

    // 0. The manual's scenario.txt gives no sector for war hostiles and
    //    missing flights, so pick one here. War events scheduled on the
    //    same tick share one sector (a furball) and one jitter value.
    for (int i = 0; i < n; i++) {
        ScenarioEvent& e = scenario.events[i];
        if (e.priorityLevel == PRI_WAR) {
            for (int j = 0; j < i; j++) {
                if (scenario.events[j].priorityLevel == PRI_WAR && scenario.events[j].tick == e.tick) {
                    jitter[i] = jitter[j];
                    if (e.sector.empty()) {
                        e.sector = scenario.events[j].sector;
                    }
                    break;
                }
            }
        }
        if ((e.priorityLevel == PRI_WAR || e.priorityLevel == PRI_MISSING) && e.sector.empty()) {
            e.sector = pickRandomSector(graph);
        }
    }

    // 1. jitter each spawn tick by -1..+1
    for (int i = 0; i < n; i++) {
        int t = scenario.events[i].tick + jitter[i];
        if (t < 0) {
            t = 0;
        }
        if (t >= rules.maxTicks) {
            t = rules.maxTicks - 1;
        }
        scenario.events[i].tick = t;
    }
    // 2. fill missing threat actors from Table 5
    for (int i = 0; i < n; i++) {
        ScenarioEvent& e = scenario.events[i];
        if (!e.threatActor.empty()) {
            continue;
        }
        if (e.priorityLevel == PRI_HIJACK) {
            e.threatActor = HIJACKERS[randomBetween(0, 2)];
        } else if (e.priorityLevel == PRI_CYBER) {
            e.threatActor = CYBER_GROUPS[randomBetween(0, 2)];
        }
    }
    // 3. shuffle threat actors between events of the same priority
    for (int i = 0; i < n; i++) {
        if (scenario.events[i].priorityLevel != PRI_HIJACK && scenario.events[i].priorityLevel != PRI_CYBER) {
            continue;
        }
        int j = randomBetween(0, n - 1);
        if (scenario.events[j].priorityLevel == scenario.events[i].priorityLevel) {
            std::string tmp = scenario.events[i].threatActor;
            scenario.events[i].threatActor = scenario.events[j].threatActor;
            scenario.events[j].threatActor = tmp;
        }
    }
    // 4. shuffle aircraft types between normal arrivals
    for (int i = 0; i < n; i++) {
        if (scenario.events[i].priorityLevel != PRI_NORMAL) {
            continue;
        }
        int j = randomBetween(0, n - 1);
        if (scenario.events[j].priorityLevel == PRI_NORMAL) {
            std::string tmp = scenario.events[i].aircraftType;
            scenario.events[i].aircraftType = scenario.events[j].aircraftType;
            scenario.events[j].aircraftType = tmp;
        }
    }
    // 5. keep the schedule ordered by tick (insertion sort)
    for (int i = 1; i < n; i++) {
        ScenarioEvent key = scenario.events[i];
        int j = i - 1;
        while (j >= 0 && scenario.events[j].tick > key.tick) {
            scenario.events[j + 1] = scenario.events[j];
            j--;
        }
        scenario.events[j + 1] = key;
    }
    for (int i = 0; i < MAX_SCENARIO_EVENTS; i++) {
        scenarioReleased[i] = false;
    }
}

// Flights loaded from flights.txt go straight into the queue / heap.
void GameUI::dispatchInitialFlights() {
    Flight* list[256];
    int n = flights->getActiveFlights(list, 256);
    for (int i = 0; i < n; i++)
        if (list[i]->priorityLevel >= PRI_FUEL) landing->dispatch(list[i]);
}

void GameUI::newGame() {
    if (!askCroName()) return;

    // rules.txt (defaults if missing/corrupt)
    if (!board.loadRules("rules.txt", rules)) {
        cout << "[ATC Error] rules.txt missing or corrupt - using default rules." << endl;
    }
    // scenario.txt
    if (!board.loadScenario("scenario.txt", scenario)) {
        cout << "[ATC Error] scenario.txt could not be loaded. Cannot start a game." << endl;
        return;
    }
    if (!createComponents()) return;

    // fresh game state
    tick = 0; actionsLeft = ACTIONS_PER_TURN; credibility = rules.startCredibility;
    lastSpawnTick = 0;
    flightsLanded = emergenciesResolved = crashes = hijacks = breaches = 0;
    missingFound = warCountered = 0;
    gameOver = false; playerWon = false; failureCause = ""; showFull = true;

    randomizeScenario();
    dispatchInitialFlights();
    spawnScheduledEvents();           // events scheduled for tick 0

    cout << "\nLoading scenario... " << flights->activeCount() << " flights active. "
         << rules.maxTicks << " ticks to survive." << endl;
    cout << "Good luck, CRO " << croName << "." << endl;

    playGame();
    finishGame();
}

// ============================================================
// Main game loop (one iteration = one command)
// ============================================================

void GameUI::playGame() {
    while (!gameOver && !inputClosed) {
        if (showFull) {
            displayTurnHeader();
            showGameMenu();
            showFull = false;
        } else {
            cout << "\n[Tick " << tick << "/" << rules.maxTicks << " | Actions " << actionsLeft << "/"
                 << ACTIONS_PER_TURN << " | Cred " << credibility << "]" << endl;
        }

        std::string line = readLine("Choice: ");
        if (inputClosed) break;

        int choice = 0;
        if (!parseIntText(line, choice)) {
            wrongCommand("Invalid menu choice.");
            continue;
        }

        int cost = actionCost(choice);
        if (cost > actionsLeft) {
            cout << "[ATC Error] Not enough actions left this turn (this command costs " << cost
                 << "). Use option 23 to end the turn." << endl;
            continue;
        }

        bool used = handleChoice(choice);
        if (used && !gameOver) {
            actionsLeft -= cost;
            if (actionsLeft <= 0) {
                cout << "[No actions left - turn ends automatically]" << endl;
                advanceTick();
            }
        }
        checkGameOver();
    }

    // stdin closed during a game: count it as an exit
    if (inputClosed && !gameOver) setLose("Input closed - CRO left the game");
}

// Cost of a menu option in actions. Viewing options and 23/24 are free.
int GameUI::actionCost(int choice) {
    switch (choice) {
        case 13: case 14: case 15: case 16: case 22: case 23: case 24:
            return 0;
        case 6: case 7: case 8: case 20:      // routing operations
            return (threats != 0 && threats->isTowerDegraded()) ? 2 : 1;
        default:
            return 1;
    }
}

// Runs one menu option. Returns true when the option used up its action(s).
bool GameUI::handleChoice(int choice) {
    switch (choice) {
        case 1:  return cmdRegisterAircraft();
        case 2:  return cmdRegisterCrew();
        case 3:  return cmdSearchFlight();
        case 4:  return cmdAddArrival(false);
        case 5:  return cmdAddArrival(true);
        case 6:  return cmdProcessLanding();
        case 7:  return cmdClearFlight(false);
        case 8:  return cmdClearFlight(true);
        case 9:  return cmdIntercept();
        case 10: return cmdEscalate();
        case 11: return cmdCounterCyber();
        case 12: return cmdUndo();
        case 13: landing->displayPending(); return false;
        case 14: flights->displayCrew(); return false;
        case 15: flights->displayFlights(); return false;
        case 16: graph->displayAdjacencyList(); graph->displayAdjacencyMatrix(); return false;
        case 17: return cmdBfsDfs(true);
        case 18: return cmdBfsDfs(false);
        case 19: return cmdMissingFlight();
        case 20: return cmdFastestRoute();
        case 21: return cmdMinimumCoverage();
        case 22: flights->compareTreeHeights(); return false;
        case 23:
            cout << "[End Turn - advancing to next tick]" << endl;
            advanceTick();
            return false;
        case 24:
            cout << "Exiting to main menu. This counts as a LOSE with the current credibility and tick." << endl;
            setLose("CRO exited the game");
            return false;
        default:
            wrongCommand("Invalid menu choice (expected 1-24).");
            return false;
    }
}

// ============================================================
// Credibility and win/lose state
// ============================================================

void GameUI::changeCredibility(int delta) {
    int before = credibility;
    credibility += delta;
    if (credibility > MAX_CREDIBILITY) credibility = MAX_CREDIBILITY;
    if (credibility < 0) credibility = 0;
    if (credibility != before) {
        cout << "Credibility " << (credibility > before ? "+" : "") << (credibility - before)
             << " -> " << credibility << endl;
    }
}

// Prints an [ATC Error] and applies the wrong-command penalty
// (-5, or -10 while the Control Tower is degraded).
void GameUI::wrongCommand(const std::string& message) {
    cout << "[ATC Error] " << message << endl;
    int penalty = PEN_WRONG_COMMAND;
    if (threats != 0 && threats->isTowerDegraded()) penalty = PEN_WRONG_COMMAND * 2;
    changeCredibility(penalty);
    checkGameOver();
}

void GameUI::setLose(const std::string& cause) {
    if (gameOver) return;
    gameOver = true;
    playerWon = false;
    failureCause = cause;
}

void GameUI::checkGameOver() {
    if (!gameOver && credibility <= 0) setLose("Credibility reached zero");
}

// ============================================================
// Turn engine
// ============================================================

// Prints the status box + radar at the start of each turn.
void GameUI::displayTurnHeader() {
    int seconds = tick * 30;
    cout << "\n+==========================================================+" << endl;
    cout << "| TICK " << tick << " / " << rules.maxTicks << "   |   Time: "
         << twoDigits(seconds / 60) << ":" << twoDigits(seconds % 60)
         << "   |   Actions: " << actionsLeft << "/" << ACTIONS_PER_TURN << endl;
    cout << "+==========================================================+" << endl;
    cout << "| Credibility: " << credibility << "    Active Flights: " << flights->activeCount()
         << "    Pending Emergencies: " << landing->emergencyCount() << endl;
    if (threats->isTowerDegraded())
        cout << "| !! CONTROL TOWER DEGRADED: routing costs 2 actions, wrong commands cost "
             << PEN_WRONG_COMMAND * 2 << " !!" << endl;
    cout << "+==========================================================+" << endl;
    cout << "| RADAR" << endl;

    Flight* list[256];
    int n = flights->getActiveFlights(list, 256);
    if (n == 0) cout << "|   (no active flights)" << endl;
    for (int i = 0; i < n; i++) {
        Flight* f = list[i];
        cout << "|   [" << f->currentSector << "]  " << f->callsign << "  " << f->aircraftType
             << "  -> " << (f->assignedRunway.empty() ? "unassigned" : "Runway " + f->assignedRunway)
             << "  | fuel " << f->fuelRemaining << "  | " << priorityName(f->priorityLevel);
        if (f->fuelRemaining <= 3) cout << "  ** LOW FUEL **";
        cout << endl;
    }
    cout << "+==========================================================+" << endl;
    threats->displayThreats();
}

// One tick: flights move, escalation timers run, new events spawn.
void GameUI::advanceTick() {
    tick++;
    cout << "\n--- TICK " << tick << " / " << rules.maxTicks << " ---" << endl;

    EventList flightEvents;
    flightEvents.count = 0;
    flights->tickAdvance(tick, flightEvents);
    processEvents(flightEvents);

    // Cleared flights move one sector along their precomputed route.
    if (!gameOver) {
        Flight* list[256];
        int n = flights->getActiveFlights(list, 256);
        for (int i = 0; i < n; i++) {
            Flight* f = list[i];
            if (f->status != STATUS_CLEARED || !f->route.valid) continue;
            int step = f->routeStep;
            if (step >= f->route.length) step = f->route.length - 1;
            if (step >= 0) f->currentSector = graph->nameOf(f->route.sectorIndex[step]);
        }
    }

    if (!gameOver) {
        EventList threatEvents;
        threatEvents.count = 0;
        threats->tick(tick, threatEvents);
        processEvents(threatEvents);
    }
    if (!gameOver) spawnScheduledEvents();

    checkGameOver();
    if (!gameOver && tick >= rules.maxTicks) {
        gameOver = true;
        playerWon = true;
    }
    actionsLeft = ACTIONS_PER_TURN;
    showFull = true;
}

// Releases scenario events whose tick has arrived. If nothing has spawned
// for 5 ticks, the next ordinary arrival is released early so a new flight
// always appears every 3-5 ticks.
void GameUI::spawnScheduledEvents() {
    bool spawned = false;
    for (int i = 0; i < scenario.count && !gameOver; i++) {
        if (!scenarioReleased[i] && scenario.events[i].tick <= tick) {
            scenarioReleased[i] = true;
            spawnEvent(scenario.events[i]);
            lastSpawnTick = tick;
            spawned = true;
        }
    }
    if (!spawned && !gameOver && tick - lastSpawnTick >= 5) {
        for (int i = 0; i < scenario.count; i++) {
            if (!scenarioReleased[i] && scenario.events[i].priorityLevel >= PRI_FUEL) {
                scenarioReleased[i] = true;
                spawnEvent(scenario.events[i]);
                lastSpawnTick = tick;
                break;
            }
        }
    }
}

// Creates a Flight from a scenario event and registers it in Member 1's
// structures (list, hash, BST, AVL). Returns nullptr on failure.
Flight* GameUI::buildAndRegister(const ScenarioEvent& e) {
    Flight f;
    blankFlight(f);
    f.callsign = e.callsign;
    f.aircraftType = e.aircraftType;
    f.currentSector = e.sector;
    f.arrivalTick = tick;
    f.priorityLevel = e.priorityLevel;
    f.passengerCount = randomBetween(37, 195);

    switch (e.priorityLevel) {
        case PRI_FUEL:       f.fuelRemaining = 6;  break;
        case PRI_MEDICAL:    f.fuelRemaining = 10; f.passengerCount = randomBetween(1, 6); break;
        case PRI_WEATHER:    f.fuelRemaining = 10; break;
        case PRI_MECHANICAL: f.fuelRemaining = 9;  break;
        case PRI_HIJACK:     f.fuelRemaining = 20; break;
        default:             f.fuelRemaining = randomBetween(12, 18); break;
    }
    return flights->registerFlight(f);
}

// Prints the announcement box for a newly spawned event.
void GameUI::announceEvent(const ScenarioEvent& e) {
    cout << "\n+==========================================================+" << endl;
    switch (e.priorityLevel) {
        case PRI_WAR:
            cout << "|  *** CHECK SIX - WAR EVENT ***" << endl;
            cout << "|  THREAT:   NullAir hostile " << e.callsign << " (" << e.aircraftType << ")" << endl;
            break;
        case PRI_HIJACK:
            cout << "|  *** MAYDAY MAYDAY MAYDAY ***" << endl;
            cout << "|  " << e.callsign << ": \"Suspected hijack, squawking 7500. Request assistance.\"" << endl;
            cout << "|  THREAT:   " << e.threatActor << endl;
            break;
        case PRI_CYBER:
            cout << "|  *** CYBER ALERT ***" << endl;
            cout << "|  Radar relay reports intrusion by " << e.threatActor << "." << endl;
            break;
        case PRI_MISSING:
            cout << "|  *** MISSING FLIGHT ***" << endl;
            cout << "|  " << e.callsign << " lost radar contact. Squawk 7600." << endl;
            break;
        case PRI_NORMAL:
            cout << "|  Incoming arrival: " << e.callsign << " (" << e.aircraftType << ")" << endl;
            break;
        default:
            cout << "|  *** PAN-PAN PAN-PAN PAN-PAN ***" << endl;
            cout << "|  " << e.callsign << ": \"" << priorityName(e.priorityLevel)
                 << " emergency, requesting immediate landing.\"" << endl;
    }
    cout << "|  LOCATION: " << e.sector << endl;
    cout << "|  PRIORITY: " << priorityName(e.priorityLevel) << " (Level " << e.priorityLevel
         << ")   WINDOW: " << escalationWindow(e.priorityLevel) << " ticks" << endl;
    cout << "+==========================================================+" << endl;
}

// Routes one scenario event to the right module:
//  war / cyber / missing -> ThreatManager only
//  hijack                -> flight registered (if new) + ThreatManager
//  fuel..normal          -> registered flight + queue (priority 9) or heap
void GameUI::spawnEvent(ScenarioEvent e) {
    bool threatOnly = (e.priorityLevel == PRI_WAR || e.priorityLevel == PRI_CYBER ||
                       e.priorityLevel == PRI_MISSING);

    // The manual's scenario.txt (Tick|EventType|Target) names a flight but
    // no sector. Use the flight's own sector; if that flight has already
    // landed, map the event onto a random flight that is still waiting.
    if (!threatOnly && e.sector.empty()) {
        Flight* target = flights->findFlight(e.callsign);
        if (target == 0) {
            Flight* other = pickWaitingFlight(flights);
            if (other != 0) {
                cout << "[Scenario] " << e.callsign << " is no longer in the airspace - "
                     << priorityName(e.priorityLevel) << " event mapped onto "
                     << other->callsign << "." << endl;
                e.callsign = other->callsign;
                target = other;
            }
        }
        if (target != 0) {
            e.sector = target->currentSector;
        } else {
            e.sector = pickRandomSector(graph);     // brand-new flight
            cout << "[Scenario] No flight is waiting - " << e.callsign
                 << " enters the airspace over " << e.sector << "." << endl;
        }
    }
    if (threatOnly && e.sector.empty()) {
        e.sector = pickRandomSector(graph);
    }

    if (e.aircraftType.empty()) {
        if (e.priorityLevel == PRI_MEDICAL) {
            e.aircraftType = "MedEvac-1";
        } else {
            e.aircraftType = AIRCRAFT_POOL[randomBetween(0, AIRCRAFT_POOL_SIZE - 1)];
        }
    }
    if (e.threatActor.empty()) {
        if (e.priorityLevel == PRI_HIJACK) {
            e.threatActor = HIJACKERS[randomBetween(0, 2)];
        } else if (e.priorityLevel == PRI_CYBER) {
            e.threatActor = CYBER_GROUPS[randomBetween(0, 2)];
        } else if (e.priorityLevel == PRI_WAR) {
            e.threatActor = "NullAir";              // the hostile air force (manual)
        }
    }
    // the sector must exist in the graph
    std::string sector = resolveSector(e.sector);
    if (sector.empty()) {
        cout << "[ATC Error] Scenario event " << e.callsign << " uses unknown sector '" << e.sector
             << "' - using Control Tower." << endl;
        sector = graph->nameOf(0);
    }
    e.sector = sector;

    // ThreatManager prints its own alert boxes for war / hijack / cyber /
    // missing events, so only the ordinary arrivals are announced here.
    bool isThreat = (e.priorityLevel == PRI_WAR || e.priorityLevel == PRI_HIJACK ||
                     e.priorityLevel == PRI_CYBER || e.priorityLevel == PRI_MISSING);
    if (!isThreat) {
        announceEvent(e);
    }

    if (e.priorityLevel == PRI_WAR || e.priorityLevel == PRI_CYBER || e.priorityLevel == PRI_MISSING) {
        threats->spawnThreat(e, tick);
        return;
    }

    Flight* existing = flights->findFlight(e.callsign);
    if (e.priorityLevel == PRI_HIJACK) {
        if (existing == 0) {
            existing = buildAndRegister(e);
        } else {
            existing->priorityLevel = PRI_HIJACK;       // an existing flight gets hijacked
        }
        threats->spawnThreat(e, tick);
        return;
    }

    if (existing != 0) {                                // existing flight develops an emergency
        existing->priorityLevel = e.priorityLevel;
        existing->ticksUnresolved = 0;
        landing->updatePriority(existing);
        return;
    }
    Flight* created = buildAndRegister(e);
    if (created != 0) {
        landing->dispatch(created);
    } else {
        cout << "[ATC Error] Could not register " << e.callsign << "." << endl;
    }
}

// Removes a flight from the pending queue/heap and (optionally) from
// Member 1's structures if it is still registered.
void GameUI::purgeFlight(const std::string& callsign, bool removeFromManager) {
    landing->removeByCallsign(callsign);
    if (removeFromManager && flights->findFlight(callsign) != 0)
        flights->landFlight(callsign);
}

// Applies the events returned by FlightManager::tickAdvance and
// ThreatManager::tick / commands: prints them, updates credibility,
// statistics and the lose condition.
void GameUI::processEvents(EventList& ev) {
    if (ev.count < 0) ev.count = 0;
    if (ev.count > MAX_EVENTS_PER_TICK) ev.count = MAX_EVENTS_PER_TICK;

    for (int i = 0; i < ev.count; i++) {
        GameEvent& e = ev.items[i];
        int delta = e.credibilityDelta;
        bool forceLose = false;
        std::string cause = e.message;

        switch (e.type) {
            case EVT_FLIGHT_LANDED: {
                if (delta == 0) delta = CRED_LAND;
                flightsLanded++;
                Flight* f = flights->findFlight(e.callsign);
                if (f != 0 && f->priorityLevel < PRI_NORMAL) emergenciesResolved++;
                purgeFlight(e.callsign, true);
                if (e.message.empty()) e.message = e.callsign + " landed safely.";
                break;
            }
            case EVT_FLIGHT_CRASHED:
                if (delta == 0) delta = PEN_CRASH;
                crashes++;
                purgeFlight(e.callsign, true);
                forceLose = true;
                cause = "Flight " + e.callsign + " crashed";
                break;
            case EVT_CASUALTY:
                break;
            case EVT_HIJACK_FAILED:
                hijacks++;
                forceLose = true;
                cause = "Hijack was not intercepted in time";
                break;
            case EVT_CYBER_TOWER_DISABLED:
                breaches++;
                forceLose = true;
                cause = "Cyber breach: Control Tower was disabled";
                break;
            case EVT_WAR_FAILED:
                forceLose = true;
                cause = "War aircraft were not handled in time";
                break;
            case EVT_MISSING_BREACH:
                breaches++;
                forceLose = true;
                cause = "Missing flight breached the Restricted Zone";
                break;
            case EVT_MISSING_FOUND:
                missingFound++;
                emergenciesResolved++;
                break;
            case EVT_THREAT_RESOLVED:
                emergenciesResolved++;
                if (delta == CRED_WAR_COUNTER) warCountered++;
                break;
            default:
                break;
        }

        if (!e.message.empty()) cout << e.message << endl;
        if (delta != 0) changeCredibility(delta);
        if (forceLose || e.isLoseCondition) {
            if (cause.empty()) cause = "Mission failed";
            setLose(cause);
        }
    }
    checkGameOver();
}

// ============================================================
// Win / lose modal + leaderboard save
// ============================================================

void GameUI::finishGame() {
    cout << "\n+==========================================================+" << endl;
    cout << "|                        " << (playerWon ? "YOU WIN" : "YOU LOSE") << endl;
    cout << "+==========================================================+" << endl;
    cout << "|  CRO:                  " << croName << endl;
    cout << "|  Final Credibility:    " << credibility << endl;
    cout << "|  Ticks Used:           " << tick << endl;
    cout << "|  Flights Landed:       " << flightsLanded << endl;
    cout << "|  Emergencies Resolved: " << emergenciesResolved << endl;
    cout << "|  Crashes:              " << crashes << endl;
    cout << "|  Hijacks:              " << hijacks << endl;
    cout << "|  Cyber/Zone Breaches:  " << breaches << endl;
    cout << "|  Missing Found:        " << missingFound << endl;
    cout << "|  War Countered:        " << warCountered << endl;
    if (!playerWon) cout << "|  Failure cause:        " << failureCause << endl;
    cout << "+==========================================================+" << endl;

    board.saveResult(croName, playerWon ? "WIN" : "LOSE", credibility, tick, crashes, hijacks, breaches);
    destroyComponents();
}

// ============================================================
// Routing helpers
// ============================================================

// Finds the cheapest reachable runway from 'from' (optionally only
// emergency-capable runways).
bool GameUI::nearestRunway(const std::string& from, bool emergencyOnly, Route& best, int& bestIndex) {
    bool found = false;
    int total = graph->getSectorCount();
    for (int i = 0; i < total; i++) {
        if (!graph->isRunway(i)) continue;
        if (emergencyOnly && !graph->isEmergencyRunway(i)) continue;
        Route r = router->findFastestRoute(from, graph->nameOf(i));
        if (r.valid && (!found || r.totalCost < best.totalCost)) {
            best = r;
            bestIndex = i;
            found = true;
        }
    }
    return found;
}

// Clears a flight for a runway: computes the route, snapshots the old
// state for undo, updates the flight and applies the bad-runway penalty.
bool GameUI::applyClearance(Flight* f, int runwayIndex, const std::string& label) {
    Route r = router->findFastestRoute(f->currentSector, graph->nameOf(runwayIndex));
    if (!r.valid) {
        wrongCommand(f->callsign + " cannot reach " + graph->nameOf(runwayIndex) + " from " + f->currentSector + ".");
        return false;
    }

    FlightSnapshot before = CommandHistory::makeSnapshot(f);
    std::string number = runwayNumber(runwayIndex);

    f->assignedRunway = number;
    f->route = r;
    f->routeStep = 0;
    f->status = STATUS_CLEARED;
    landing->removeByCallsign(f->callsign);               // it is no longer waiting

    history->pushSnapshot(f, before);
    history->logCommand(label + " Runway " + number, f->callsign);

    cout << "CRO: \"" << f->callsign << ", cleared for landing Runway " << number << ". Vector via "
         << r.length << " sector(s), " << r.totalCost << " tick(s).\"" << endl;
    cout << f->callsign << ": \"Wilco, cleared Runway " << number << ", " << f->callsign << ".\"" << endl;

    // emergencies are only allowed on emergency-capable runways (09, 12)
    bool isEmergency = f->priorityLevel >= PRI_FUEL && f->priorityLevel < PRI_NORMAL;
    if (isEmergency && !graph->isEmergencyRunway(runwayIndex)) {
        cout << "[ATC Error] Emergency flight sent to non-emergency Runway " << number << "." << endl;
        changeCredibility(PEN_BAD_RUNWAY);
    }
    // a rerouted weather diversion has been handled
    if (f->priorityLevel == PRI_WEATHER) f->ticksUnresolved = 0;
    return true;
}

// After undo: rebuild the route and the pending queue/heap entry so
// the flight's visible state and its movement agree again.
void GameUI::afterRestore(Flight* f) {
    if (f == 0) return;
    int runwayIndex = f->assignedRunway.empty() ? -1 : findRunwaySector(f->assignedRunway);
    if (runwayIndex >= 0) {
        f->route = router->findFastestRoute(f->currentSector, graph->nameOf(runwayIndex));
    } else {
        f->route.valid = false;
        f->route.length = 0;
    }
    f->routeStep = 0;

    if (f->status == STATUS_ACTIVE && f->priorityLevel >= PRI_FUEL) landing->updatePriority(f);
    else landing->removeByCallsign(f->callsign);
}

// ============================================================
// Command handlers (each returns true when the action is spent)
// ============================================================

// [01] Register Aircraft
bool GameUI::cmdRegisterAircraft() {
    Flight f;
    blankFlight(f);
    f.callsign = askCallsign();
    if (f.callsign.empty()) { wrongCommand("Callsign cannot be empty."); return false; }
    if (flights->findFlight(f.callsign) != 0) { wrongCommand("Callsign " + f.callsign + " is already registered."); return false; }

    f.aircraftType = readLine("Aircraft type: ");
    f.airline      = readLine("Airline: ");
    f.origin       = readLine("Origin: ");
    f.destination  = readLine("Destination: ");
    if (f.aircraftType.empty() || f.airline.empty()) { wrongCommand("Aircraft type and airline are required."); return false; }

    int passengers = 0, fuel = 0, priority = 0;
    if (!askInt("Passenger count: ", passengers) || passengers < 0 || passengers > 500) { wrongCommand("Invalid passenger count (0-500)."); return false; }
    if (!askInt("Fuel remaining (ticks): ", fuel) || fuel < 1 || fuel > 99) { wrongCommand("Invalid fuel (1-99 ticks)."); return false; }
    std::string sector = resolveSector(readLine("Current sector: "));
    if (sector.empty()) { wrongCommand("Unknown sector."); return false; }
    if (!askInt("Priority level (2 or 5-9): ", priority) || (priority != PRI_HIJACK && (priority < PRI_FUEL || priority > PRI_NORMAL))) {
        wrongCommand("Invalid priority (use 2 or 5-9; war/cyber/missing are threat events - use option 05).");
        return false;
    }
    f.passengerCount = passengers; f.fuelRemaining = fuel; f.currentSector = sector;
    f.priorityLevel = priority; f.arrivalTick = tick;

    Flight* registered = flights->registerFlight(f);
    if (registered == 0) { wrongCommand("Registration failed."); return false; }
    if (priority >= PRI_FUEL) landing->dispatch(registered);
    history->logCommand("REGISTER AIRCRAFT", f.callsign);
    cout << "Aircraft " << f.callsign << " registered." << endl;
    return true;
}

// [02] Register Crew Member
bool GameUI::cmdRegisterCrew() {
    Crew c;
    c.employeeID = readLine("Employee ID: ");
    c.name       = readLine("Name: ");
    c.role       = readLine("Role (Pilot / Co-Pilot / Cabin Crew): ");
    c.assignedCallsign = toUpperText(readLine("Assigned callsign: "));

    std::string role = toLowerText(c.role);
    if (c.employeeID.empty() || c.name.empty()) { wrongCommand("Employee ID and name are required."); return false; }
    if (role != "pilot" && role != "co-pilot" && role != "cabin crew") { wrongCommand("Role must be Pilot, Co-Pilot or Cabin Crew."); return false; }
    if (flights->findFlight(c.assignedCallsign) == 0) { wrongCommand("Assigned flight " + c.assignedCallsign + " does not exist."); return false; }

    flights->registerCrew(c);
    history->logCommand("REGISTER CREW " + c.employeeID, c.assignedCallsign);
    cout << "Crew member " << c.name << " registered on " << c.assignedCallsign << "." << endl;
    return true;
}

// [03] Search Flight by Call Sign (uses the hash table through Member 1)
bool GameUI::cmdSearchFlight() {
    std::string cs = askCallsign();
    Flight* f = flights->findFlight(cs);
    if (f == 0) { wrongCommand("Flight '" + cs + "' not found."); return false; }
    cout << "  Callsign : " << f->callsign << "\n  Type     : " << f->aircraftType
         << "\n  Airline  : " << f->airline << "\n  Route    : " << f->origin << " -> " << f->destination
         << "\n  Sector   : " << f->currentSector << "\n  Runway   : " << (f->assignedRunway.empty() ? "unassigned" : f->assignedRunway)
         << "\n  Fuel     : " << f->fuelRemaining << " ticks\n  Priority : " << priorityName(f->priorityLevel)
         << " (" << f->priorityLevel << ")\n  Passengers: " << f->passengerCount << endl;
    history->logCommand("SEARCH FLIGHT", cs);
    return true;
}

// [04] Add Normal Arrival / [05] Add Emergency Arrival (manual testing)
bool GameUI::cmdAddArrival(bool emergency) {
    ScenarioEvent e;
    e.tick = tick;
    e.callsign = askCallsign();
    e.priorityLevel = PRI_NORMAL;
    if (e.callsign.empty()) { wrongCommand("Callsign cannot be empty."); return false; }
    if (flights->findFlight(e.callsign) != 0) { wrongCommand("Callsign " + e.callsign + " is already registered."); return false; }

    if (emergency) {
        int p = 0;
        cout << "  1=War 2=Hijack 3=Cyber 4=Missing 5=Fuel 6=Medical 7=Weather 8=Mechanical" << endl;
        if (!askInt("Emergency priority (1-8): ", p) || p < PRI_WAR || p > PRI_MECHANICAL) { wrongCommand("Invalid emergency priority."); return false; }
        e.priorityLevel = p;
    }
    e.sector = resolveSector(readLine("Sector: "));
    if (e.sector.empty()) { wrongCommand("Unknown sector."); return false; }
    e.aircraftType = ""; e.threatActor = "";

    spawnEvent(e);
    history->logCommand(emergency ? "ADD EMERGENCY ARRIVAL" : "ADD NORMAL ARRIVAL", e.callsign);
    return true;
}

// [06] Process Next Landing: queue first, otherwise the heap
bool GameUI::cmdProcessLanding() {
    Flight* f = landing->processNextLanding();
    if (f == 0) { wrongCommand("No pending arrivals to process."); return false; }

    bool emergency = f->priorityLevel < PRI_NORMAL;
    Route best; best.valid = false; best.length = 0; best.totalCost = 0;
    int runwayIndex = -1;
    bool found = nearestRunway(f->currentSector, emergency, best, runwayIndex);
    if (!found && emergency) found = nearestRunway(f->currentSector, false, best, runwayIndex);
    if (!found) {
        landing->dispatch(f);                         // put it back
        wrongCommand("No runway reachable from " + f->currentSector + ".");
        return false;
    }
    cout << "Processing next landing: " << f->callsign << " (" << priorityName(f->priorityLevel) << ")" << endl;
    if (!applyClearance(f, runwayIndex, "PROCESS LANDING")) {
        landing->dispatch(f);
        return false;
    }
    return true;
}

// [07] Clear Flight for Runway / [08] Reroute Flight
bool GameUI::cmdClearFlight(bool reroute) {
    std::string cs = askCallsign();
    Flight* f = flights->findFlight(cs);

    // A hostile war aircraft is not in the flight registry: option 07 can
    // still "clear" it through ThreatManager (manual: war resolves via 07/09).
    if (f == 0) {
        EventList ev;
        ev.count = 0;
        if (threats->clearHostile(cs, ev)) {
            processEvents(ev);
            history->logCommand("CLEAR HOSTILE", cs);
            return true;
        }
    }
    if (f == 0) { wrongCommand("Flight '" + cs + "' does not exist."); return false; }

    std::string runwayText = readLine("Runway: ");
    int runwayIndex = findRunwaySector(runwayText);
    if (runwayIndex < 0) { wrongCommand("Runway '" + runwayText + "' does not exist."); return false; }

    if (reroute && runwayNumber(runwayIndex) == f->assignedRunway) {
        wrongCommand(cs + " is already assigned to Runway " + f->assignedRunway + ".");
        return false;
    }
    return applyClearance(f, runwayIndex, reroute ? "REROUTE" : "CLEAR");
}

// [09] Intercept Aircraft (hijack, war, furball)
bool GameUI::cmdIntercept() {
    std::string input = toUpperText(readLine("Callsign or sector to intercept: "));
    Flight* f = flights->findFlight(input);
    std::string target = input;
    if (f == 0) {
        target = resolveSector(input);
        if (target.empty()) target = input;           // let ThreatManager decide (war callsigns)
    }
    FlightSnapshot before;
    if (f != 0) before = CommandHistory::makeSnapshot(f);

    EventList ev;
    ev.count = 0;
    bool ok = threats->intercept(target, ev);
    processEvents(ev);
    if (!ok && ev.count == 0) { wrongCommand("Nothing to intercept at '" + input + "'."); return false; }

    if (ok) {
        if (f != 0 && flights->findFlight(input) != 0) history->pushSnapshot(f, before);
        history->logCommand("INTERCEPT", target);
        cout << "CRO: \"Interceptors engaged on " << target << ".\"" << endl;
        // A hijacked flight still on radar returns to normal operations.
        if (f != 0 && f->priorityLevel == PRI_HIJACK) {
            f->priorityLevel = PRI_NORMAL;
            f->ticksUnresolved = 0;
            if (f->status == STATUS_ACTIVE) landing->updatePriority(f);
            cout << f->callsign << ": \"Wilco. Hijack neutralised, resuming normal flight.\"" << endl;
        }
    }
    return ok || ev.count > 0;
}

// [10] Escalate Priority (one level more urgent, flights only: 8 -> 5)
bool GameUI::cmdEscalate() {
    std::string cs = askCallsign();
    Flight* f = flights->findFlight(cs);
    if (f == 0) { wrongCommand("Flight '" + cs + "' does not exist."); return false; }
    if (f->priorityLevel <= PRI_FUEL) {
        wrongCommand(cs + " is already at the highest flight priority.");
        return false;
    }
    FlightSnapshot before = CommandHistory::makeSnapshot(f);
    f->priorityLevel = f->priorityLevel - 1;
    history->pushSnapshot(f, before);
    history->logCommand(std::string("ESCALATE to ") + priorityName(f->priorityLevel), cs);
    if (f->status == STATUS_ACTIVE) landing->updatePriority(f);
    cout << "Roger. " << cs << " escalated to " << priorityName(f->priorityLevel) << " (Level " << f->priorityLevel << ")." << endl;
    return true;
}

// [11] Counter Cyber Attack
bool GameUI::cmdCounterCyber() {
    std::string input = readLine("Sector under attack: ");
    std::string sector = resolveSector(input);
    if (sector.empty()) { wrongCommand("Unknown sector '" + input + "'."); return false; }

    EventList ev;
    ev.count = 0;
    bool ok = threats->counterCyber(sector, ev);
    processEvents(ev);
    if (!ok && ev.count == 0) { wrongCommand("No active cyber alert in " + sector + "."); return false; }
    if (ok) {
        history->logCommand("COUNTER CYBER", sector);
        cout << "CRO: \"Counter-cyber protocol engaged on " << sector << ".\"" << endl;
    }
    return ok || ev.count > 0;
}

// [12] Undo Last Command (costs 1 action)
bool GameUI::cmdUndo() {
    GameFlightLookup lookup(flights);
    bool ok = history->undo(&lookup);
    if (!ok) {
        wrongCommand(history->getLastError());
        return false;
    }
    afterRestore(history->getLastRestoredFlight());
    history->logCommand("UNDO", history->getLastRestoredFlight()->callsign);
    return true;
}

// [17] BFS radar sweep / [18] DFS traversal
bool GameUI::cmdBfsDfs(bool bfs) {
    std::string input = readLine("Source sector (blank = Control Tower): ");
    std::string sector = input.empty() ? resolveSector("Control Tower") : resolveSector(input);
    if (sector.empty()) { wrongCommand("Unknown sector '" + input + "'."); return false; }

    if (bfs) {
        int visited = radar->bfsFrom(sector);
        cout << "BFS visited " << visited << " sector(s)." << endl;
    } else {
        radar->dfsFrom(sector);
    }
    history->logCommand(bfs ? "BFS RADAR SWEEP" : "DFS TRAVERSAL", sector);
    return true;
}

// [19] Search for Missing Flight (threshold check is done by ThreatManager)
bool GameUI::cmdMissingFlight() {
    std::string name = toUpperText(readLine("Missing flight name: "));
    EventList ev;
    ev.count = 0;
    bool ok = threats->searchMissing(name, credibility, ev);
    processEvents(ev);
    if (!ok && ev.count == 0) { wrongCommand("Cannot search for '" + name + "' (unknown flight or credibility too low)."); return false; }
    history->logCommand("SEARCH MISSING FLIGHT", name);
    return true;
}

// [20] Find Fastest Route to Runway (Dijkstra)
bool GameUI::cmdFastestRoute() {
    std::string fromText = readLine("Source sector: ");
    std::string from = resolveSector(fromText);
    if (from.empty()) { wrongCommand("Unknown sector '" + fromText + "'."); return false; }

    std::string runwayText = readLine("Destination runway (blank = nearest emergency runway): ");
    Route route;
    route.valid = false; route.length = 0; route.totalCost = 0;
    if (runwayText.empty()) {
        int index = -1;
        if (!nearestRunway(from, true, route, index)) { wrongCommand("No emergency runway reachable from " + from + "."); return false; }
    } else {
        int index = findRunwaySector(runwayText);
        if (index < 0) { wrongCommand("Runway '" + runwayText + "' does not exist."); return false; }
        route = router->findFastestRoute(from, graph->nameOf(index));
        if (!route.valid) { wrongCommand("No route from " + from + " to " + graph->nameOf(index) + "."); return false; }
    }
    router->printRoute(route);
    history->logCommand("FASTEST ROUTE from " + from, "");
    return true;
}

// [21] Generate Minimum Radar Coverage (MST)
bool GameUI::cmdMinimumCoverage() {
    mst->computeMST();
    mst->displayMST();
    mst->verifyConnectivity();
    history->logCommand("MINIMUM RADAR COVERAGE", "");
    return true;
}
