// ============================================================
// EmergencyLanding.h  -  Module 2 (Member 2)
// Custom FIFO queue (linked list) for normal arrivals and a
// custom array-based min-heap for emergency arrivals.
// Heap order: priorityLevel first, then arrivalTick (earlier wins).
// No STL containers are used anywhere in this module.
// ============================================================
#ifndef EMERGENCY_LANDING_H
#define EMERGENCY_LANDING_H

#include <string>
#include "Types.h"

class EmergencyLanding {
private:
    // A pending-arrival record. The callsign / priority / arrivalTick are
    // COPIED from the flight so that display, removal and heap ordering
    // never touch a Flight* that may already have been freed by Member 1.
    struct PendingEntry {
        Flight*     flight;
        std::string callsign;
        int         priorityLevel;
        int         arrivalTick;
    };

    // Singly linked queue node (normal arrivals, FIFO)
    struct QueueNode {
        PendingEntry entry;
        QueueNode*   next;
    };

    QueueNode*    qFront;        // dequeue side
    QueueNode*    qRear;         // enqueue side
    int           qCount;

    PendingEntry* heapArray;     // dynamic array, index 0 = root
    int           heapSize;
    int           heapCapacity;

    // copying is disabled (the class owns raw memory)
    EmergencyLanding(const EmergencyLanding&);
    EmergencyLanding& operator=(const EmergencyLanding&);

    static PendingEntry makeEntry(Flight* f);
    static bool hasHigherPriority(const PendingEntry& a, const PendingEntry& b);
    void growHeap();
    int  siftUp(int index);
    void siftDown(int index);
    void removeHeapAt(int index);

public:
    EmergencyLanding();
    ~EmergencyLanding();

    // ---- queue (normal arrivals, FIFO) ----
    void    enqueueNormal(Flight* f);
    Flight* dequeueNormal();
    Flight* frontNormal();
    bool    isEmptyNormal();
    void    displayNormalQueue();

    // ---- heap (emergencies: priorityLevel, then arrivalTick) ----
    void    insertEmergency(Flight* f);
    Flight* extractMin();
    Flight* peekMin();
    bool    isEmptyHeap();
    void    displayHeap();

    // ---- integration ----
    // queue first if non-empty, otherwise heap; nullptr if nothing pending
    Flight* processNextLanding();
    // normal (priority 9) -> queue, everything else -> heap
    void    dispatch(Flight* f);
    // option 13
    void    displayPending();

    // ---- extra helpers used by GameUI ----
    bool    removeByCallsign(const std::string& callsign);  // from queue or heap
    void    updatePriority(Flight* f);                      // re-dispatch after a priority change
    bool    contains(const std::string& callsign);
    int     normalCount();
    int     emergencyCount();
    void    clear();                                        // empties both structures
};

#endif // EMERGENCY_LANDING_H
