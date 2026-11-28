// ============================================================
// BSTflight.h  -  Module 4
// Plain Binary Search Tree keyed by callsign.
// Gives the flights in ALPHABETICAL order (printed manifest).
// The tree does NOT own the Flights; it only owns its nodes.
// Height counting: empty tree = 0, one node = 1.
// ============================================================
#ifndef BSTFLIGHT_H
#define BSTFLIGHT_H

#include <string>
#include "Types.h"

class BSTflight
{
private:
    struct BSTNode
    {
        Flight*  data;
        BSTNode* left;
        BSTNode* right;
    };

    BSTNode* root;
    int      nodeCount;

    // recursive helpers
    BSTNode* insertNode(BSTNode* node, Flight* f, bool& inserted);
    BSTNode* removeNode(BSTNode* node, const std::string& callsign, bool& removed);
    Flight*  searchNode(BSTNode* node, const std::string& callsign);
    void     inorder(BSTNode* node);
    int      heightOf(BSTNode* node);
    void     destroy(BSTNode* node);

    BSTflight(const BSTflight&);                // no copying (raw pointers)
    BSTflight& operator=(const BSTflight&);

public:
    BSTflight();
    ~BSTflight();

    void    insert(Flight* f);
    Flight* search(const std::string& callsign);
    bool    remove(const std::string& callsign);    // needed when a flight lands
    void    inorderTraversal();                     // prints A -> Z by callsign
    int     height();
    void    destroyTree();
    int     getCount();
};

#endif // BSTFLIGHT_H
