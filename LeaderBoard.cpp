// ============================================================
// LeaderBoard.cpp  -  Module 11 (Member 2)
//
// scenario.txt - the manual's format (first line is a header):
//     Tick|EventType|Target
//     5|Hijack|BB-876
//     9|Cyber|Syntax Sector (West)
// EventType is a word: War, Hijack, Cyber, Missing, Fuel, Medical,
// Weather, Mechanical or Normal (case does not matter).
// Target is a sector name for Cyber, otherwise a callsign / flight name.
// The sector of every other event is filled in by the Game Loop when
// the event spawns (the manual maps events onto active flights).
// The older 5/6-field team format is still accepted:
//     tick|priority|callsign|aircraftType|sector|threatActor
//
// rules.txt - the manual's format, one "Key = Value" per line:
//     Max Ticks = 30
//     Starting Credibility = 100
//     ...
//     Win Condition = Survive All Ticks
// Keys ignore case, spaces and underscores ("Max Ticks" = "maxTicks").
//
// leaderboard.txt line format:
//     #|CRO|Result|Cred|Ticks|Crash|Hijack|Breach|Date
// ============================================================
#include "LeaderBoard.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <ctime>

using std::cout;
using std::endl;

// upper limit accepted for "Max Ticks" in rules.txt
const int MAX_RULE_TICKS = 100;

// ---------------- default rules ----------------

void setDefaultRules(GameRules& r) {
    r.maxTicks            = MAX_TICKS;
    r.startCredibility    = START_CREDIBILITY;
    r.wrongCommandPenalty = -PEN_WRONG_COMMAND;
    r.failedHijackPenalty = -PEN_HIJACK_FAIL;
    r.failedCyberPenalty  = -PEN_CYBER_FAIL;
    r.badRunwayPenalty    = -PEN_BAD_RUNWAY;
    r.crashPenalty        = -PEN_CRASH;
    r.hijackGain          = CRED_HIJACK_COUNTER;
    r.cyberGain           = CRED_CYBER_COUNTER;
    r.warGain             = CRED_WAR_COUNTER;
    r.missingGain         = CRED_MISSING_FOUND;
    r.landingGain         = CRED_LAND;
    r.winCondition        = "Survive All Ticks";
    r.loseCondition       = "Crash OR Hijack OR CyberBreach OR WarFailure OR CredibilityZero";
}

// ---------------- small utilities ----------------

LeaderBoard::LeaderBoard(const std::string& fileName) : leaderboardFile(fileName) {
}

// Removes leading/trailing spaces, tabs and carriage returns.
std::string LeaderBoard::trim(const std::string& s) {
    size_t start = 0;
    size_t end = s.length();
    while (start < end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        start++;
    }
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        end--;
    }
    return s.substr(start, end - start);
}

std::string LeaderBoard::toLower(const std::string& s) {
    std::string r = s;
    for (size_t i = 0; i < r.length(); i++) {
        if (r[i] >= 'A' && r[i] <= 'Z') {
            r[i] = (char)(r[i] - 'A' + 'a');
        }
    }
    return r;
}

// "Starting Credibility" -> "startingcredibility", "max_ticks" -> "maxticks"
std::string LeaderBoard::keyOf(const std::string& s) {
    std::string lower = toLower(s);
    std::string r = "";
    for (size_t i = 0; i < lower.length(); i++) {
        char c = lower[i];
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            r += c;
        }
    }
    return r;
}

// Safe integer parser (no exceptions). Returns false for anything that is
// not an optionally signed run of at most 9 digits.
bool LeaderBoard::parseInt(const std::string& text, int& value) {
    std::string s = trim(text);
    if (s.empty()) {
        return false;
    }
    size_t i = 0;
    bool negative = false;
    if (s[0] == '-' || s[0] == '+') {
        negative = (s[0] == '-');
        i = 1;
    }
    if (i >= s.length() || s.length() - i > 9) {
        return false;
    }
    int result = 0;
    for (; i < s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
        result = result * 10 + (s[i] - '0');
    }
    if (negative) {
        value = -result;
    } else {
        value = result;
    }
    return true;
}

// Splits 'line' at 'delimiter' into at most maxFields trimmed fields.
// Returns the TOTAL number of fields in the line (it can be more than
// maxFields; only the first maxFields are stored).
int LeaderBoard::splitFields(const std::string& line, char delimiter,
                             std::string* fields, int maxFields) {
    int count = 0;
    std::string current = "";
    for (size_t i = 0; i <= line.length(); i++) {
        if (i == line.length() || line[i] == delimiter) {
            if (count < maxFields) {
                fields[count] = trim(current);
            }
            count++;
            current = "";
        } else {
            current += line[i];
        }
    }
    return count;
}

// Event word of scenario.txt -> priority level (-1 if unknown).
int LeaderBoard::eventPriority(const std::string& word) {
    std::string w = keyOf(word);
    if (w == "war")        { return PRI_WAR; }
    if (w == "hijack")     { return PRI_HIJACK; }
    if (w == "cyber")      { return PRI_CYBER; }
    if (w == "missing")    { return PRI_MISSING; }
    if (w == "fuel")       { return PRI_FUEL; }
    if (w == "medical")    { return PRI_MEDICAL; }
    if (w == "weather")    { return PRI_WEATHER; }
    if (w == "mechanical") { return PRI_MECHANICAL; }
    if (w == "normal" || w == "arrival") { return PRI_NORMAL; }
    return -1;
}

std::string LeaderBoard::twoDigits(int n) {
    std::string s = "";
    s += (char)('0' + (n / 10) % 10);
    s += (char)('0' + n % 10);
    return s;
}

// "YYYY-MM-DD HH:MM" - sorts correctly as plain text, so it can be used
// directly as the final leaderboard tiebreaker.
std::string LeaderBoard::currentDate() {
    time_t now = time(0);
    struct tm parts;
#ifdef _MSC_VER
    localtime_s(&parts, &now);
#else
    struct tm* p = localtime(&now);
    parts = *p;
#endif
    char buffer[32];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &parts);
    return std::string(buffer);
}

// ---------------- scenario.txt ----------------

bool LeaderBoard::loadScenario(const std::string& filename, ScenarioData& out) {
    out.count = 0;
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        cout << "[ATC Error] Cannot open scenario file '" << filename << "'." << endl;
        return false;
    }

    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        lineNumber++;
        line = trim(line);
        if (line.empty() || line[0] == '#' || (line.length() > 1 && line[0] == '/' && line[1] == '/')) {
            continue;                                   // blank line or comment
        }

        char delimiter = ',';
        if (line.find('|') != std::string::npos) {
            delimiter = '|';
        }
        std::string fields[6];
        int n = splitFields(line, delimiter, fields, 6);

        int tick = 0;
        if (!parseInt(fields[0], tick)) {
            if (keyOf(fields[0]) == "tick") {
                continue;                               // header row "Tick|EventType|Target"
            }
            cout << "[ATC Error] " << filename << " line " << lineNumber
                 << ": tick '" << fields[0] << "' is not a number. Line skipped." << endl;
            continue;
        }
        if (tick < 0) {
            cout << "[ATC Error] " << filename << " line " << lineNumber
                 << ": tick cannot be negative. Line skipped." << endl;
            continue;
        }

        ScenarioEvent e;
        e.tick          = tick;
        e.priorityLevel = 0;
        e.callsign      = "";
        e.aircraftType  = "";
        e.sector        = "";
        e.threatActor   = "";

        if (n == 3) {
            // manual format: Tick|EventType|Target
            int priority = eventPriority(fields[1]);
            if (priority < 0) {
                parseInt(fields[1], priority);          // a number 1-9 is accepted too
            }
            if (priority < PRI_WAR || priority > PRI_NORMAL) {
                cout << "[ATC Error] " << filename << " line " << lineNumber
                     << ": unknown event type '" << fields[1] << "'. Line skipped." << endl;
                continue;
            }
            if (fields[2].empty()) {
                cout << "[ATC Error] " << filename << " line " << lineNumber
                     << ": the target is empty. Line skipped." << endl;
                continue;
            }
            e.priorityLevel = priority;
            if (priority == PRI_CYBER) {
                e.sector   = fields[2];                 // a cyber attack targets a sector
                e.callsign = "CYBER-" + twoDigits(tick);
            } else {
                e.callsign = fields[2];                 // a flight; sector set at spawn time
            }
        } else if (n >= 5) {
            // older team format: tick|priority|callsign|aircraftType|sector|threatActor
            int priority = 0;
            if (!parseInt(fields[1], priority)) {
                priority = eventPriority(fields[1]);
            }
            if (priority < PRI_WAR || priority > PRI_NORMAL || fields[2].empty()) {
                cout << "[ATC Error] " << filename << " line " << lineNumber
                     << ": bad priority or empty callsign. Line skipped." << endl;
                continue;
            }
            e.priorityLevel = priority;
            e.callsign      = fields[2];
            e.aircraftType  = fields[3];
            e.sector        = fields[4];
            if (n >= 6) {
                e.threatActor = fields[5];
            }
        } else {
            cout << "[ATC Error] " << filename << " line " << lineNumber
                 << ": expected Tick|EventType|Target but found " << n
                 << " field(s). Line skipped." << endl;
            continue;
        }

        if (out.count >= MAX_SCENARIO_EVENTS) {
            cout << "[ATC Error] Scenario limit (" << MAX_SCENARIO_EVENTS
                 << " events) reached; ignoring the rest." << endl;
            break;
        }
        out.events[out.count] = e;
        out.count++;
    }
    file.close();
    return out.count > 0;
}

// ---------------- rules.txt ----------------

// Returns true if the file was read correctly. On any problem the safe
// defaults (Types.h) are put in 'out' and false is returned.
bool LeaderBoard::loadRules(const std::string& filename, GameRules& out) {
    setDefaultRules(out);

    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        return false;
    }

    GameRules r;
    setDefaultRules(r);
    bool gotTicks = false;
    bool gotCred = false;
    bool corrupt = false;
    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line)) {
        lineNumber++;
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        size_t eq = line.find('=');
        if (eq == std::string::npos) {
            cout << "[ATC Error] " << filename << " line " << lineNumber
                 << ": expected 'Key = Value'." << endl;
            corrupt = true;
            break;
        }

        std::string key = keyOf(line.substr(0, eq));
        std::string valueText = trim(line.substr(eq + 1));

        // the two text rules
        if (key == "wincondition") {
            r.winCondition = valueText;
            continue;
        }
        if (key == "losecondition") {
            r.loseCondition = valueText;
            continue;
        }

        // every other rule is a whole number
        int* target = 0;
        if (key == "maxticks") {
            target = &r.maxTicks;
            gotTicks = true;
        } else if (key == "startingcredibility" || key == "startcredibility") {
            target = &r.startCredibility;
            gotCred = true;
        } else if (key == "wrongcommandpenalty") {
            target = &r.wrongCommandPenalty;
        } else if (key == "failedhijackpenalty") {
            target = &r.failedHijackPenalty;
        } else if (key == "failedcyberpenalty") {
            target = &r.failedCyberPenalty;
        } else if (key == "nonemergencyrunwaypenalty") {
            target = &r.badRunwayPenalty;
        } else if (key == "crashpenalty") {
            target = &r.crashPenalty;
        } else if (key == "hijackcountergain") {
            target = &r.hijackGain;
        } else if (key == "cybercountergain") {
            target = &r.cyberGain;
        } else if (key == "warcountergain") {
            target = &r.warGain;
        } else if (key == "missingfoundgain") {
            target = &r.missingGain;
        } else if (key == "safelandinggain") {
            target = &r.landingGain;
        } else {
            cout << "[Rules] Unknown rule '" << trim(line.substr(0, eq)) << "' ignored." << endl;
            continue;
        }

        int value = 0;
        if (!parseInt(valueText, value) || value < 0) {
            cout << "[ATC Error] " << filename << " line " << lineNumber
                 << ": '" << valueText << "' is not a valid whole number." << endl;
            corrupt = true;
            break;
        }
        *target = value;
    }
    file.close();

    if (corrupt || !gotTicks || !gotCred) {
        return false;
    }
    if (r.maxTicks < 1 || r.maxTicks > MAX_RULE_TICKS ||
        r.startCredibility < 1 || r.startCredibility > MAX_CREDIBILITY) {
        cout << "[ATC Error] " << filename << ": Max Ticks must be 1-" << MAX_RULE_TICKS
             << " and Starting Credibility 1-" << MAX_CREDIBILITY << "." << endl;
        return false;
    }

    out = r;
    return true;
}

// ---------------- leaderboard.txt ----------------

// Number of valid result lines already stored (used for the '#' column).
int LeaderBoard::countEntries() {
    std::ifstream file(leaderboardFile.c_str());
    if (!file.is_open()) {
        return 0;
    }
    int count = 0;
    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        count++;
    }
    return count;
}

void LeaderBoard::saveResult(const std::string& commander, const std::string& result,
                             int credibility, int ticks, int crashes, int hijacks,
                             int breaches) {
    int id = countEntries() + 1;
    std::ofstream file(leaderboardFile.c_str(), std::ios::app);
    if (!file.is_open()) {
        cout << "[ATC Error] Could not open " << leaderboardFile << " to save the result." << endl;
        return;
    }
    file << id << '|' << commander << '|' << result << '|' << credibility << '|'
         << ticks << '|' << crashes << '|' << hijacks << '|' << breaches << '|'
         << currentDate() << endl;
    file.close();
    cout << "Result saved to leaderboard." << endl;
}

// Ranking rules from the manual (section 7.2):
// WIN above LOSE, then higher credibility, then more ticks, then newer date.
bool LeaderBoard::ranksHigher(const LeaderEntry& a, const LeaderEntry& b) {
    int ra = 0;
    int rb = 0;
    if (a.result == "WIN") {
        ra = 1;
    }
    if (b.result == "WIN") {
        rb = 1;
    }
    if (ra != rb) {
        return ra > rb;
    }
    if (a.cred != b.cred) {
        return a.cred > b.cred;
    }
    if (a.ticks != b.ticks) {
        return a.ticks > b.ticks;
    }
    return a.date > b.date;
}

// Own insertion sort (the manual forbids std::sort).
void LeaderBoard::sortEntries(LeaderEntry* entries, int count) {
    for (int i = 1; i < count; i++) {
        LeaderEntry key = entries[i];
        int j = i - 1;
        while (j >= 0 && ranksHigher(key, entries[j])) {
            entries[j + 1] = entries[j];
            j--;
        }
        entries[j + 1] = key;
    }
}

void LeaderBoard::displayLeaderboard() {
    std::ifstream file(leaderboardFile.c_str());
    cout << "\n+=================== LEADERBOARD ===================+" << endl;
    if (!file.is_open()) {
        cout << "  No results saved yet." << endl;
        cout << "+===================================================+" << endl;
        return;
    }

    int capacity = 16;
    int count = 0;
    LeaderEntry* entries = new LeaderEntry[capacity];

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::string f[9];
        int n = splitFields(line, '|', f, 9);
        LeaderEntry e;
        if (n < 9 || !parseInt(f[0], e.id) || !parseInt(f[3], e.cred) || !parseInt(f[4], e.ticks) ||
            !parseInt(f[5], e.crashes) || !parseInt(f[6], e.hijacks) || !parseInt(f[7], e.breaches)) {
            continue;                                   // skip corrupt lines
        }
        e.cro = f[1];
        e.result = f[2];
        e.date = f[8];

        if (count == capacity) {                        // grow the dynamic array
            LeaderEntry* bigger = new LeaderEntry[capacity * 2];
            for (int i = 0; i < count; i++) {
                bigger[i] = entries[i];
            }
            delete[] entries;
            entries = bigger;
            capacity *= 2;
        }
        entries[count] = e;
        count++;
    }
    file.close();

    if (count == 0) {
        cout << "  No results saved yet." << endl;
    } else {
        sortEntries(entries, count);
        cout << "  " << std::left << std::setw(5) << "Rank" << std::setw(14) << "CRO"
             << std::setw(7) << "Result" << std::setw(6) << "Cred" << std::setw(7) << "Ticks"
             << std::setw(7) << "Crash" << std::setw(7) << "Hijack" << std::setw(7) << "Breach"
             << "Date" << endl;
        cout << "  ---------------------------------------------------------------------" << endl;
        for (int i = 0; i < count; i++) {
            cout << "  " << std::left << std::setw(5) << (i + 1)
                 << std::setw(14) << entries[i].cro
                 << std::setw(7) << entries[i].result
                 << std::setw(6) << entries[i].cred
                 << std::setw(7) << entries[i].ticks
                 << std::setw(7) << entries[i].crashes
                 << std::setw(7) << entries[i].hijacks
                 << std::setw(7) << entries[i].breaches
                 << entries[i].date << std::right << endl;
        }
    }
    cout << "+===================================================+" << endl;
    delete[] entries;
}
