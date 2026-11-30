// ============================================================
// LeaderBoard.h  -  Module 11 (Member 2)
// Reads scenario.txt and rules.txt, appends results to leaderboard.txt
// and prints the ranked leaderboard (own sort, no STL).
// ============================================================
#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include <string>
#include "Types.h"

// Filled by LeaderBoard::loadScenario
struct ScenarioData {
    ScenarioEvent events[100];
    int           count;
};

// Filled from rules.txt (defaults are used if the file is missing/corrupt)
struct GameRules {
    int maxTicks;
    int startCredibility;
};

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
    static bool        parseInt(const std::string& s, int& value);
    static int         splitFields(const std::string& line, char delimiter,
                                   std::string* fields, int maxFields);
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
