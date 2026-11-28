// ============================================================
// HashTable.h  -  Module 1 (hash table part)
// Fast flight lookup by callsign.
// Open addressing with LINEAR PROBING (no chaining), size 101.
// Deleting uses a TOMBSTONE so probe chains are not broken.
// The table does NOT own the Flights; it only stores pointers.
// ============================================================
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
#include "Types.h"

class HashTable
{
private:
    enum SlotState { SLOT_EMPTY, SLOT_USED, SLOT_DELETED };

    std::string keys[HASH_TABLE_SIZE];      // callsign stored in each slot
    Flight*     values[HASH_TABLE_SIZE];    // pointer to the flight
    int         states[HASH_TABLE_SIZE];    // SlotState of each slot

    int itemCount;          // slots in use
    int deletedCount;       // tombstones
    int collisionCount;     // inserts that did not land in their home slot

    int hashFunction(const std::string& key) const;

public:
    HashTable();

    // Returns false for a duplicate callsign, a null pointer or a full table
    bool    insert(const std::string& callsign, Flight* f);
    Flight* find(const std::string& callsign);      // NULL if missing
    bool    remove(const std::string& callsign);    // tombstone
    void    displayStats();     // load factor, collisions, longest probe chain

    void    clear();            // empty the whole table (new game)
    int     getCount();
};

#endif // HASHTABLE_H
