// ============================================================
// LeaderBoard.h  -  Module 11 (Member 2)
// Reads scenario.txt and rules.txt, appends results to leaderboard.txt
// and prints the ranked leaderboard (own sort, no STL).
// ============================================================
#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include <string>
#include "Types.h"

const int MAX_SCENARIO_EVENTS = 100;

// Filled by LeaderBoard::loadScenario
struct ScenarioData {
    ScenarioEvent events[MAX_SCENARIO_EVENTS];
    int           count;
};

// Filled from rules.txt (defaults are used if the file is missing/corrupt).
// Penalties and gains are stored the way rules.txt writes them:
// as POSITIVE numbers ("Crash Penalty = 50").
struct GameRules {
    int maxTicks;
    int startCredibility;
    int wrongCommandPenalty;
    int failedHijackPenalty;
    int failedCyberPenalty;
    int badRunwayPenalty;
    int crashPenalty;
    int hijackGain;
    int cyberGain;
    int warGain;
    int missingGain;
    int landingGain;
    std::string winCondition;
    std::string loseCondition;
};

// Fills every field of r with the built-in values (Types.h).
void setDefaultRules(GameRules& r);

class LeaderBoard {
private:
    // one parsed line of leaderboard.txt
    struct LeaderEntry {
        int         id;
        std::string cro;
        std::string result;
        int         cred;
        int         ticks;
        int         crashes;
        int         hijacks;
        int         breaches;
        std::string date;
    };

    std::string leaderboardFile;

    static std::string trim(const std::string& s);
    static std::string toLower(const std::string& s);
    static std::string keyOf(const std::string& s);     // lower case, letters/digits only
    static bool        parseInt(const std::string& s, int& value);
    static int         splitFields(const std::string& line, char delimiter,
                                   std::string* fields, int maxFields);
    static int         eventPriority(const std::string& word);   // "Hijack" -> 2, -1 if unknown
    static std::string twoDigits(int n);
    static std::string currentDate();
    static bool        ranksHigher(const LeaderEntry& a, const LeaderEntry& b);
    static void        sortEntries(LeaderEntry* entries, int count);
    int                countEntries();

public:
    LeaderBoard(const std::string& fileName = "leaderboard.txt");

    bool loadScenario(const std::string& filename, ScenarioData& out);
    bool loadRules(const std::string& filename, GameRules& out);
    void saveResult(const std::string& commander, const std::string& result,
                    int credibility, int ticks, int crashes, int hijacks,
                    int breaches);   // appends to leaderboard.txt
    void displayLeaderboard();       // sorted: Win > cred > ticks > date
};

#endif // LEADERBOARD_H
