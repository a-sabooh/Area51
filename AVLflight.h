// ============================================================
// AVLflight.h  -  Module 5
// Self-balancing BST keyed by callsign. Same public interface as
// BSTflight. After every insert/remove the tree is re-balanced with
// single or double rotations, so height stays about log2(n) even
// when callsigns arrive in alphabetical order.
// Height counting: empty tree = 0, one node = 1.
// ============================================================
#ifndef AVLFLIGHT_H
#define AVLFLIGHT_H

#include <string>
#include "Types.h"

class AVLflight
{
private:
    struct AVLNode
    {
        Flight*  data;
        AVLNode* left;
        AVLNode* right;
        int      height;        // height of the subtree rooted here
    };

    AVLNode* root;
    int      nodeCount;

    // height / balance helpers
    int      nodeHeight(AVLNode* node);
    void     updateHeight(AVLNode* node);
    int      balanceFactor(AVLNode* node);      // left height - right height

    // the four rotations (each returns the new root of the subtree)
    AVLNode* rotateLeft(AVLNode* node);
    AVLNode* rotateRight(AVLNode* node);
    AVLNode* rotateLeftRight(AVLNode* node);
    AVLNode* rotateRightLeft(AVLNode* node);
    AVLNode* rebalance(AVLNode* node);          // picks the right rotation

    // recursive helpers
    AVLNode* insertNode(AVLNode* node, Flight* f, bool& inserted);
    AVLNode* removeNode(AVLNode* node, const std::string& callsign, bool& removed);
    Flight*  searchNode(AVLNode* node, const std::string& callsign);
    void     inorder(AVLNode* node);
    void     destroy(AVLNode* node);

    AVLflight(const AVLflight&);                // no copying (raw pointers)
    AVLflight& operator=(const AVLflight&);

public:
    AVLflight();
    ~AVLflight();

    void    insert(Flight* f);
    Flight* search(const std::string& callsign);
    bool    remove(const std::string& callsign);    // needed when a flight lands
    void    inorderTraversal();
    int     height();                               // stays logarithmic
    void    destroyTree();
    int     getCount();
};

#endif // AVLFLIGHT_H
