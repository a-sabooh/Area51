// ============================================================
// EmergencyLanding.cpp  -  Module 2 (Member 2)
// ============================================================
#include "EmergencyLanding.h"
#include <iostream>
#include <iomanip>

using std::cout;
using std::endl;

// ---------------- construction / destruction ----------------

EmergencyLanding::EmergencyLanding()
    : qFront(0), qRear(0), qCount(0),
      heapArray(0), heapSize(0), heapCapacity(16) {
    heapArray = new PendingEntry[heapCapacity];
}

EmergencyLanding::~EmergencyLanding() {
    clear();
    delete[] heapArray;
    heapArray = 0;
}

// Frees every queue node and empties the heap.
void EmergencyLanding::clear() {
    while (qFront != 0) {
        QueueNode* victim = qFront;
        qFront = qFront->next;
        delete victim;
    }
    qRear = 0;
    qCount = 0;
    heapSize = 0;
}

// ---------------- private helpers ----------------

// Builds a PendingEntry from a flight (copies the sort keys).
EmergencyLanding::PendingEntry EmergencyLanding::makeEntry(Flight* f) {
    PendingEntry e;
    e.flight        = f;
    e.callsign      = f->callsign;
    e.priorityLevel = f->priorityLevel;
    e.arrivalTick   = f->arrivalTick;
    return e;
}

// Two-field comparison required by the manual:
// lower priorityLevel wins; on a tie the earlier arrivalTick wins.
bool EmergencyLanding::hasHigherPriority(const PendingEntry& a, const PendingEntry& b) {
    if (a.priorityLevel != b.priorityLevel)
        return a.priorityLevel < b.priorityLevel;
    return a.arrivalTick < b.arrivalTick;
}

// Doubles the heap array when it is full.
void EmergencyLanding::growHeap() {
    int newCapacity = heapCapacity * 2;
    PendingEntry* bigger = new PendingEntry[newCapacity];
    for (int i = 0; i < heapSize; i++)
        bigger[i] = heapArray[i];
    delete[] heapArray;
    heapArray = bigger;
    heapCapacity = newCapacity;
}

// Moves the element at 'index' up until the heap property holds.
// Returns the final index of the element.
int EmergencyLanding::siftUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (hasHigherPriority(heapArray[index], heapArray[parent])) {
            PendingEntry temp = heapArray[index];
            heapArray[index]  = heapArray[parent];
            heapArray[parent] = temp;
            index = parent;
        } else {
            break;
        }
    }
    return index;
}

// Moves the element at 'index' down until the heap property holds.
void EmergencyLanding::siftDown(int index) {
    while (true) {
        int left  = 2 * index + 1;
        int right = 2 * index + 2;
        if (left >= heapSize) break;

        int best = left;
        if (right < heapSize && hasHigherPriority(heapArray[right], heapArray[left]))
            best = right;

        if (hasHigherPriority(heapArray[best], heapArray[index])) {
            PendingEntry temp = heapArray[index];
            heapArray[index]  = heapArray[best];
            heapArray[best]   = temp;
            index = best;
        } else {
            break;
        }
    }
}

// Removes an arbitrary element: overwrite with the last one, then repair.
void EmergencyLanding::removeHeapAt(int index) {
    int last = heapSize - 1;
    if (index == last) {
        heapSize--;
        return;
    }
    heapArray[index] = heapArray[last];
    heapSize--;
    int moved = siftUp(index);
    siftDown(moved);
}

// ---------------- queue operations ----------------

// Appends a normal arrival at the rear of the FIFO queue.
void EmergencyLanding::enqueueNormal(Flight* f) {
    if (f == 0) return;
    QueueNode* node = new QueueNode;
    node->entry = makeEntry(f);
    node->next  = 0;
    if (qRear == 0) {
        qFront = node;
        qRear  = node;
    } else {
        qRear->next = node;
        qRear = node;
    }
    qCount++;
}

// Removes and returns the flight at the front (nullptr if empty).
Flight* EmergencyLanding::dequeueNormal() {
    if (qFront == 0) return 0;
    QueueNode* node = qFront;
    Flight* f = node->entry.flight;
    qFront = qFront->next;
    if (qFront == 0) qRear = 0;
    delete node;
    qCount--;
    return f;
}

// Returns the front flight without removing it.
Flight* EmergencyLanding::frontNormal() {
    return (qFront == 0) ? 0 : qFront->entry.flight;
}

bool EmergencyLanding::isEmptyNormal() {
    return qFront == 0;
}

void EmergencyLanding::displayNormalQueue() {
    cout << "  Normal landing queue (FIFO): " << qCount << " flight(s)" << endl;
    if (qFront == 0) {
        cout << "    (empty)" << endl;
        return;
    }
    int position = 1;
    for (QueueNode* cur = qFront; cur != 0; cur = cur->next) {
        cout << "    " << position << ". " << std::left << std::setw(10) << cur->entry.callsign
             << " arrived tick " << cur->entry.arrivalTick << endl;
        position++;
    }
}

// ---------------- heap operations ----------------

void EmergencyLanding::insertEmergency(Flight* f) {
    if (f == 0) return;
    if (heapSize == heapCapacity) growHeap();
    heapArray[heapSize] = makeEntry(f);
    siftUp(heapSize);
    heapSize++;
}

// Removes and returns the most urgent emergency (nullptr if empty).
Flight* EmergencyLanding::extractMin() {
    if (heapSize == 0) return 0;
    Flight* top = heapArray[0].flight;
    heapSize--;
    if (heapSize > 0) {
        heapArray[0] = heapArray[heapSize];
        siftDown(0);
    }
    return top;
}

Flight* EmergencyLanding::peekMin() {
    return (heapSize == 0) ? 0 : heapArray[0].flight;
}

bool EmergencyLanding::isEmptyHeap() {
    return heapSize == 0;
}

// Prints the emergencies in dispatch order. The heap array itself is only
// partially ordered, so a temporary copy is selection-sorted for display.
void EmergencyLanding::displayHeap() {
    cout << "  Emergency heap (priority, then arrival): " << heapSize << " flight(s)" << endl;
    if (heapSize == 0) {
        cout << "    (empty)" << endl;
        return;
    }
    PendingEntry* temp = new PendingEntry[heapSize];
    for (int i = 0; i < heapSize; i++) temp[i] = heapArray[i];

    for (int i = 0; i < heapSize; i++) {
        int best = i;
        for (int j = i + 1; j < heapSize; j++)
            if (hasHigherPriority(temp[j], temp[best])) best = j;
        PendingEntry swap = temp[i];
        temp[i] = temp[best];
        temp[best] = swap;

        cout << "    " << (i + 1) << ". " << std::left << std::setw(10) << temp[i].callsign
             << " priority " << temp[i].priorityLevel
             << "  arrived tick " << temp[i].arrivalTick << endl;
    }
    delete[] temp;
}

// ---------------- integration ----------------

// Manual rule: queue first if non-empty, otherwise the heap.
Flight* EmergencyLanding::processNextLanding() {
    if (!isEmptyNormal()) return dequeueNormal();
    if (!isEmptyHeap())   return extractMin();
    return 0;
}

// Normal arrivals go to the queue; every other priority goes to the heap.
void EmergencyLanding::dispatch(Flight* f) {
    if (f == 0) return;
    if (f->priorityLevel >= PRI_NORMAL) enqueueNormal(f);
    else                                insertEmergency(f);
}

// Option 13: show everything that is waiting for a landing.
void EmergencyLanding::displayPending() {
    cout << "---------------- PENDING ARRIVALS ----------------" << endl;
    displayHeap();
    displayNormalQueue();
    cout << "--------------------------------------------------" << endl;
}

// ---------------- extra helpers ----------------

// Removes a flight (by callsign) from the queue or heap. True if found.
bool EmergencyLanding::removeByCallsign(const std::string& callsign) {
    QueueNode* prev = 0;
    for (QueueNode* cur = qFront; cur != 0; prev = cur, cur = cur->next) {
        if (cur->entry.callsign == callsign) {
            if (prev == 0) qFront = cur->next;
            else           prev->next = cur->next;
            if (cur == qRear) qRear = prev;
            delete cur;
            qCount--;
            return true;
        }
    }
    for (int i = 0; i < heapSize; i++) {
        if (heapArray[i].callsign == callsign) {
            removeHeapAt(i);
            return true;
        }
    }
    return false;
}

// Called after a flight's priority changed (escalate / undo):
// pulls it out of the old place and dispatches it again. A flight that is
// already flying (CLEARED) is only removed - it must not wait again.
void EmergencyLanding::updatePriority(Flight* f) {
    if (f == 0) return;
    removeByCallsign(f->callsign);
    if (f->status == STATUS_ACTIVE) dispatch(f);
}

bool EmergencyLanding::contains(const std::string& callsign) {
    for (QueueNode* cur = qFront; cur != 0; cur = cur->next)
        if (cur->entry.callsign == callsign) return true;
    for (int i = 0; i < heapSize; i++)
        if (heapArray[i].callsign == callsign) return true;
    return false;
}

int EmergencyLanding::normalCount()    { return qCount; }
int EmergencyLanding::emergencyCount() { return heapSize; }
