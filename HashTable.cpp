// ============================================================
// HashTable.cpp
// ============================================================
#include <iostream>
#include <iomanip>
#include <cstdlib>
#include "HashTable.h"

using namespace std;

HashTable::HashTable()
{
    clear();
}

void HashTable::clear()
{
    for (int i = 0; i < HASH_TABLE_SIZE; i++)
    {
        keys[i]   = "";
        values[i] = NULL;
        states[i] = SLOT_EMPTY;
    }
    itemCount      = 0;
    deletedCount   = 0;
    collisionCount = 0;
}

int HashTable::getCount()
{
    return itemCount;
}

// ------------------------------------------------------------
// Hash function: polynomial rolling hash, base 31.
//   hash = (hash * 31 + character) % 101
// Taking % 101 at every step keeps the number small (no overflow)
// and uses every character, so "BB-876" and "BB-867" differ.
// ------------------------------------------------------------
int HashTable::hashFunction(const string& key) const
{
    int hash = 0;
    for (int i = 0; i < (int)key.length(); i++)
    {
        hash = (hash * 31 + (unsigned char)key[i]) % HASH_TABLE_SIZE;
    }
    return hash;
}

// ------------------------------------------------------------
// insert: walk the probe sequence home, home+1, home+2 ... (wrap)
//  - stop at an EMPTY slot (the key cannot be further on)
//  - if the same callsign is found -> duplicate, refuse
//  - remember the FIRST tombstone so we can reuse it
// ------------------------------------------------------------
bool HashTable::insert(const string& callsign, Flight* f)
{
    if (f == NULL)
    {
        cout << "[HashTable] Cannot insert a null flight." << endl;
        return false;
    }

    int home = hashFunction(callsign);
    int firstDeleted = -1;
    int index = home;
    int step = 0;

    while (step < HASH_TABLE_SIZE)
    {
        index = (home + step) % HASH_TABLE_SIZE;

        if (states[index] == SLOT_EMPTY)
        {
            break;
        }
        if (states[index] == SLOT_USED && keys[index] == callsign)
        {
            cout << "[HashTable] Callsign " << callsign << " already exists." << endl;
            return false;
        }
        if (states[index] == SLOT_DELETED && firstDeleted == -1)
        {
            firstDeleted = index;
        }
        step++;
    }

    int target = -1;
    if (firstDeleted != -1)
    {
        target = firstDeleted;          // reuse a tombstone
    }
    else if (step < HASH_TABLE_SIZE)
    {
        target = index;                 // the empty slot we stopped at
    }
    else
    {
        cout << "[HashTable] Table is full. Cannot insert " << callsign << "." << endl;
        return false;
    }

    if (target != home)
    {
        collisionCount++;
    }
    if (states[target] == SLOT_DELETED)
    {
        deletedCount--;
    }

    keys[target]   = callsign;
    values[target] = f;
    states[target] = SLOT_USED;
    itemCount++;
    return true;
}

// ------------------------------------------------------------
// find: same probe sequence. Skip tombstones, stop at EMPTY.
// ------------------------------------------------------------
Flight* HashTable::find(const string& callsign)
{
    int home = hashFunction(callsign);

    for (int step = 0; step < HASH_TABLE_SIZE; step++)
    {
        int index = (home + step) % HASH_TABLE_SIZE;

        if (states[index] == SLOT_EMPTY)
        {
            return NULL;
        }
        if (states[index] == SLOT_USED && keys[index] == callsign)
        {
            return values[index];
        }
    }
    return NULL;
}

// ------------------------------------------------------------
// remove: find the slot, then mark it as a TOMBSTONE (not empty!)
// so other keys that probed past this slot can still be found.
// ------------------------------------------------------------
bool HashTable::remove(const string& callsign)
{
    int home = hashFunction(callsign);

    for (int step = 0; step < HASH_TABLE_SIZE; step++)
    {
        int index = (home + step) % HASH_TABLE_SIZE;

        if (states[index] == SLOT_EMPTY)
        {
            return false;
        }
        if (states[index] == SLOT_USED && keys[index] == callsign)
        {
            states[index] = SLOT_DELETED;
            keys[index]   = "";
            values[index] = NULL;
            itemCount--;
            deletedCount++;
            return true;
        }
    }
    return false;
}

// ------------------------------------------------------------
// displayStats: load factor, collisions, longest probe chain.
// Longest chain = for every used slot, how many slots were
// checked to reach it (distance from its home slot + 1).
// ------------------------------------------------------------
void HashTable::displayStats()
{
    int longest = 0;
    for (int i = 0; i < HASH_TABLE_SIZE; i++)
    {
        if (states[i] == SLOT_USED)
        {
            int home = hashFunction(keys[i]);
            int probes = ((i - home + HASH_TABLE_SIZE) % HASH_TABLE_SIZE) + 1;
            if (probes > longest)
            {
                longest = probes;
            }
        }
    }

    int hundredths = (itemCount * 100) / HASH_TABLE_SIZE;   // load factor x 100

    cout << "===== HASH TABLE STATS =====" << endl;
    cout << "Table size          : " << HASH_TABLE_SIZE << endl;
    cout << "Items stored        : " << itemCount << endl;
    cout << "Tombstones          : " << deletedCount << endl;
    cout << "Load factor         : " << hundredths / 100 << "."
         << setfill('0') << setw(2) << hundredths % 100 << setfill(' ')
         << "  (" << itemCount << "/" << HASH_TABLE_SIZE << ")" << endl;
    cout << "Collision count     : " << collisionCount << endl;
    cout << "Longest probe chain : " << longest << endl;
}
