// ============================================================
// CommandHistory.cpp  -  Module 3 (Member 2)
// ============================================================
#include "CommandHistory.h"
#include <iostream>

using std::cout;
using std::endl;

// ---------------- construction / destruction ----------------

CommandHistory::CommandHistory()
    : head(0), tail(0), commandCount(0), nextNumber(1),
      undoTop(0), redoTop(0), undoSize(0), redoSize(0),
      lastRestoredFlight(0), lastError("") {
}

CommandHistory::~CommandHistory() {
    while (head != 0) {
        CommandNode* victim = head;
        head = head->next;
        delete victim;
    }
    tail = 0;
    clearStack(undoTop, undoSize);
    clearStack(redoTop, redoSize);
}

// ---------------- snapshot helpers ----------------

// Copies the undoable fields of a flight into a snapshot.
FlightSnapshot CommandHistory::captureState(Flight* f) {
    FlightSnapshot s;
    s.callsign     = f->callsign;
    s.prevRunway   = f->assignedRunway;
    s.prevPriority = f->priorityLevel;
    s.prevSector   = f->currentSector;
    s.prevStatus   = f->status;
    return s;
}

FlightSnapshot CommandHistory::makeSnapshot(Flight* f) {
    return captureState(f);
}

// Writes a snapshot's values back into the flight.
void CommandHistory::applySnapshot(Flight* f, const FlightSnapshot& s) {
    f->assignedRunway = s.prevRunway;
    f->priorityLevel  = s.prevPriority;
    f->currentSector  = s.prevSector;
    f->status         = s.prevStatus;
}

void CommandHistory::pushNode(SnapshotNode*& top, int& size, Flight* f, const FlightSnapshot& s) {
    SnapshotNode* node = new SnapshotNode;
    node->flight = f;
    node->snap   = s;
    node->next   = top;
    top = node;
    size++;
}

CommandHistory::SnapshotNode* CommandHistory::popNode(SnapshotNode*& top, int& size) {
    if (top == 0) return 0;
    SnapshotNode* node = top;
    top = top->next;
    node->next = 0;
    size--;
    return node;
}

void CommandHistory::clearStack(SnapshotNode*& top, int& size) {
    while (top != 0) {
        SnapshotNode* victim = top;
        top = top->next;
        delete victim;
    }
    size = 0;
}

// ---------------- command log (doubly linked list) ----------------

void CommandHistory::logCommand(const std::string& action, const std::string& callsign) {
    CommandNode* node = new CommandNode;
    node->number   = nextNumber++;
    node->action   = action;
    node->callsign = callsign;
    node->next     = 0;
    node->prev     = tail;
    if (tail != 0) tail->next = node;
    else           head = node;
    tail = node;
    commandCount++;
}

// Prints the last 'count' commands, newest first (walks tail -> prev).
void CommandHistory::displayHistory(int count) {
    cout << "---------------- COMMAND HISTORY ----------------" << endl;
    if (tail == 0) {
        cout << "  (no commands issued yet)" << endl;
    } else {
        int shown = 0;
        for (CommandNode* cur = tail; cur != 0 && shown < count; cur = cur->prev) {
            cout << "  #" << cur->number << "  " << cur->action;
            if (!cur->callsign.empty()) cout << "  [" << cur->callsign << "]";
            cout << endl;
            shown++;
        }
    }
    cout << "-------------------------------------------------" << endl;
}

void CommandHistory::displayLastCommand() {
    if (tail == 0) {
        cout << "  No commands issued yet." << endl;
        return;
    }
    cout << "  Last command: #" << tail->number << "  " << tail->action;
    if (!tail->callsign.empty()) cout << "  [" << tail->callsign << "]";
    cout << endl;
}

// ---------------- undo / redo (stacks) ----------------

// A brand-new undoable command invalidates anything that was undone before.
void CommandHistory::pushSnapshot(Flight* f, const FlightSnapshot& priorState) {
    if (f == 0) return;
    pushNode(undoTop, undoSize, f, priorState);
    clearStack(redoTop, redoSize);
}

// Shared engine for undo and redo: pops one node from 'from', swaps the
// flight's current state with the snapshot, and pushes the swapped-out
// state onto 'to' so the opposite operation can reverse it.
bool CommandHistory::restoreFrom(SnapshotNode*& fromTop, int& fromSize,
                                 SnapshotNode*& toTop,   int& toSize,
                                 FlightLookup* lookup, const char* verb) {
    lastError = "";
    lastRestoredFlight = 0;

    SnapshotNode* node = popNode(fromTop, fromSize);
    if (node == 0) {
        lastError = std::string("Nothing to ") + verb + ".";
        return false;
    }

    // Re-find the flight if a lookup is supplied (it may have landed since).
    Flight* target = node->flight;
    if (lookup != 0) target = lookup->findByCallsign(node->snap.callsign);

    if (target == 0) {
        lastError = "Flight " + node->snap.callsign + " is no longer active; cannot " + verb + ".";
        delete node;
        return false;
    }

    FlightSnapshot current = captureState(target);   // state we are about to overwrite
    applySnapshot(target, node->snap);
    pushNode(toTop, toSize, target, current);

    lastRestoredFlight = target;
    cout << "  [" << verb << "] " << target->callsign
         << " -> runway '" << target->assignedRunway << "', priority " << target->priorityLevel
         << ", sector '" << target->currentSector << "'" << endl;
    delete node;
    return true;
}

bool CommandHistory::undo(FlightLookup* lookup) {
    return restoreFrom(undoTop, undoSize, redoTop, redoSize, lookup, "undo");
}

bool CommandHistory::redo(FlightLookup* lookup) {
    return restoreFrom(redoTop, redoSize, undoTop, undoSize, lookup, "redo");
}

// ---------------- small getters ----------------

Flight*     CommandHistory::getLastRestoredFlight() { return lastRestoredFlight; }
std::string CommandHistory::getLastError()          { return lastError; }
int         CommandHistory::undoDepth()             { return undoSize; }
int         CommandHistory::redoDepth()             { return redoSize; }
int         CommandHistory::totalCommands()         { return commandCount; }
