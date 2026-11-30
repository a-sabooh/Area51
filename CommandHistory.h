// ============================================================
// CommandHistory.h  -  Module 3 (Member 2)
// Doubly linked command log + linked-list stacks for undo and redo.
// No STL containers are used.
// ============================================================
#ifndef COMMAND_HISTORY_H
#define COMMAND_HISTORY_H

#include <string>
#include "Types.h"

// Lets CommandHistory find a flight again by callsign at undo/redo time,
// so a flight that has since landed (and been freed) is never touched.
// GameUI implements this with a small adapter around FlightManager.
class FlightLookup {
public:
    virtual ~FlightLookup() {}
    virtual Flight* findByCallsign(const std::string& callsign) = 0;
};

class CommandHistory {
private:
    // Doubly linked list node: one logged command
    struct CommandNode {
        int          number;
        std::string  action;
        std::string  callsign;
        CommandNode* prev;
        CommandNode* next;
    };

    // Stack node (singly linked): a snapshot of one flight's state
    struct SnapshotNode {
        Flight*        flight;
        FlightSnapshot snap;
        SnapshotNode*  next;
    };

    CommandNode*  head;           // oldest command
    CommandNode*  tail;           // newest command
    int           commandCount;
    int           nextNumber;

    SnapshotNode* undoTop;        // undo stack
    SnapshotNode* redoTop;        // redo stack
    int           undoSize;
    int           redoSize;

    Flight*       lastRestoredFlight;
    std::string   lastError;

    CommandHistory(const CommandHistory&);
    CommandHistory& operator=(const CommandHistory&);

    static FlightSnapshot captureState(Flight* f);
    static void           applySnapshot(Flight* f, const FlightSnapshot& s);
    static void           pushNode(SnapshotNode*& top, int& size, Flight* f, const FlightSnapshot& s);
    static SnapshotNode*  popNode(SnapshotNode*& top, int& size);
    static void           clearStack(SnapshotNode*& top, int& size);
    bool                  restoreFrom(SnapshotNode*& fromTop, int& fromSize,
                                      SnapshotNode*& toTop,   int& toSize,
                                      FlightLookup* lookup, const char* verb);

public:
    CommandHistory();
    ~CommandHistory();

    // append one entry to the doubly linked log
    void logCommand(const std::string& action, const std::string& callsign);
    // remember the state a flight had BEFORE a command changed it
    void pushSnapshot(Flight* f, const FlightSnapshot& priorState);
    // pop and restore the previous state; false if nothing to undo
    bool undo(FlightLookup* lookup = 0);
    // re-apply the state that the last undo reverted
    bool redo(FlightLookup* lookup = 0);
    // print the last 'count' commands, newest first
    void displayHistory(int count);
    // print only the newest command
    void displayLastCommand();

    // helpers for GameUI
    static FlightSnapshot makeSnapshot(Flight* f);     // snapshot of current state
    Flight*  getLastRestoredFlight();                  // flight touched by last undo/redo
    std::string getLastError();                        // reason the last undo/redo failed
    int      undoDepth();
    int      redoDepth();
    int      totalCommands();
};

#endif // COMMAND_HISTORY_H
