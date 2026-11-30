// ============================================================
// LeaderBoard.cpp  -  Module 11 (Member 2)
//
// scenario.txt format (one event per line, '#' starts a comment):
//     tick|priority|callsign|aircraftType|sector|threatActor
// (a comma may be used instead of '|'; threatActor is optional)
//
// rules.txt format:
//     maxTicks=30
//     startCredibility=100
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

// ---------------- small utilities ----------------

LeaderBoard::LeaderBoard(const std::string& fileName) : leaderboardFile(fileName) {
}

// Removes leading/trailing spaces, tabs and carriage returns.
std::string LeaderBoard::trim(const std::string& s) {
    size_t start = 0;
    size_t end = s.length();
    while (start < end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n'))
        start++;
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n'))
        end--;
    return s.substr(start, end - start);
}

// Safe integer parser (no exceptions). Returns false for anything that is
// not an optionally signed run of at most 9 digits.
bool LeaderBoard::parseInt(const std::string& text, int& value) {
    std::string s = trim(text);
    if (s.empty()) return false;
    size_t i = 0;
    bool negative = false;
    if (s[0] == '-' || s[0] == '+') {
        negative = (s[0] == '-');
        i = 1;
    }
    if (i >= s.length() || s.length() - i > 9) return false;
    int result = 0;
    for (; i < s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        result = result * 10 + (s[i] - '0');
    }
    value = negative ? -result : result;
    return true;
}

// Splits 'line' at 'delimiter' into at most maxFields trimmed fields.
// Returns the number of fields stored. A trailing empty field counts.
int LeaderBoard::splitFields(const std::string& line, char delimiter,
                             std::string* fields, int maxFields) {
    int count = 0;
    std::string current = "";
    for (size_t i = 0; i <= line.length(); i++) {
        if (i == line.length() || line[i] == delimiter) {
            if (count < maxFields) fields[count] = trim(current);
            count++;
            current = "";
        } else {
            current += line[i];
        }
    }
    return (count < maxFields) ? count : maxFields;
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
        if (line.empty() || line[0] == '#' || (line.length() > 1 && line[0] == '/' && line[1] == '/'))
            continue;

        char delimiter = (line.find('|') != std::string::npos) ? '|' : ',';
        std::string fields[6];
        int n = splitFields(line, delimiter, fields, 6);

        int tick = 0, priority = 0;
        if (n < 5 || !parseInt(fields[0], tick) || !parseInt(fields[1], priority) ||
            tick < 0 || priority < PRI_WAR || priority > PRI_NORMAL || fields[2].empty()) {
            cout << "[ATC Error] Skipping malformed line " << lineNumber
                 << " in " << filename << "." << endl;
            continue;
        }
        if (out.count >= 100) {
            cout << "[ATC Error] Scenario limit (100 events) reached; ignoring the rest." << endl;
            break;
        }

        ScenarioEvent& e = out.events[out.count];
        e.tick          = tick;
        e.priorityLevel = priority;
        e.callsign      = fields[2];
        e.aircraftType  = fields[3];
        e.sector        = fields[4];
        e.threatActor   = (n >= 6) ? fields[5] : "";
        out.count++;
    }
    file.close();
    return out.count > 0;
}

// ---------------- rules.txt ----------------

// Returns true if the file was read correctly. On any problem the safe
// defaults (30 ticks, 100 credibility) are used and false is returned.
bool LeaderBoard::loadRules(const std::string& filename, GameRules& out) {
    out.maxTicks = MAX_TICKS;
    out.startCredibility = START_CREDIBILITY;

    std::ifstream file(filename.c_str());
    if (!file.is_open()) return false;

    int ticks = MAX_TICKS;
    int cred = START_CREDIBILITY;
    bool gotTicks = false, gotCred = false, corrupt = false;
    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) { corrupt = true; break; }

        std::string key = trim(line.substr(0, eq));
        std::string valueText = line.substr(eq + 1);
        for (size_t i = 0; i < key.length(); i++)           // lower-case the key
            if (key[i] >= 'A' && key[i] <= 'Z') key[i] = (char)(key[i] - 'A' + 'a');

        int value = 0;
        if (!parseInt(valueText, value)) { corrupt = true; break; }
        if (key == "maxticks")              { ticks = value; gotTicks = true; }
        else if (key == "startcredibility") { cred  = value; gotCred  = true; }
        // unknown keys are ignored
    }
    file.close();

    if (corrupt || !gotTicks || !gotCred || ticks < 1 || ticks > 100 || cred < 1 || cred > MAX_CREDIBILITY)
        return false;

    out.maxTicks = ticks;
    out.startCredibility = cred;
    return true;
}

// ---------------- leaderboard.txt ----------------

// Number of valid result lines already stored (used for the '#' column).
int LeaderBoard::countEntries() {
    std::ifstream file(leaderboardFile.c_str());
    if (!file.is_open()) return 0;
    int count = 0;
    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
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
    int ra = (a.result == "WIN") ? 1 : 0;
    int rb = (b.result == "WIN") ? 1 : 0;
    if (ra != rb) return ra > rb;
    if (a.cred != b.cred) return a.cred > b.cred;
    if (a.ticks != b.ticks) return a.ticks > b.ticks;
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

    int capacity = 16, count = 0;
    LeaderEntry* entries = new LeaderEntry[capacity];

    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        std::string f[9];
        int n = splitFields(line, '|', f, 9);
        LeaderEntry e;
        if (n < 9 || !parseInt(f[0], e.id) || !parseInt(f[3], e.cred) || !parseInt(f[4], e.ticks) ||
            !parseInt(f[5], e.crashes) || !parseInt(f[6], e.hijacks) || !parseInt(f[7], e.breaches))
            continue;                                   // skip corrupt lines
        e.cro = f[1];
        e.result = f[2];
        e.date = f[8];

        if (count == capacity) {                        // grow the dynamic array
            LeaderEntry* bigger = new LeaderEntry[capacity * 2];
            for (int i = 0; i < count; i++) bigger[i] = entries[i];
            delete[] entries;
            entries = bigger;
            capacity *= 2;
        }
        entries[count++] = e;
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
                 << entries[i].date << endl;
        }
    }
    cout << "+===================================================+" << endl;
    delete[] entries;
}
