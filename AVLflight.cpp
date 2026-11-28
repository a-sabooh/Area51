// ============================================================
// AVLflight.cpp
// ============================================================
#include <iostream>
#include <string>
#include <cstdlib>
#include "AVLflight.h"
#include "FlightUtil.h"

using namespace std;

AVLflight::AVLflight()
{
    root = NULL;
    nodeCount = 0;
}

AVLflight::~AVLflight()
{
    destroyTree();
}

// ------------------------------------------------------------
// Height helpers
// ------------------------------------------------------------
int AVLflight::nodeHeight(AVLNode* node)
{
    if (node == NULL)
    {
        return 0;
    }
    return node->height;
}

void AVLflight::updateHeight(AVLNode* node)
{
    int leftHeight  = nodeHeight(node->left);
    int rightHeight = nodeHeight(node->right);
    if (leftHeight > rightHeight)
    {
        node->height = leftHeight + 1;
    }
    else
    {
        node->height = rightHeight + 1;
    }
}

// positive = left side is taller, negative = right side is taller
int AVLflight::balanceFactor(AVLNode* node)
{
    if (node == NULL)
    {
        return 0;
    }
    return nodeHeight(node->left) - nodeHeight(node->right);
}

// ------------------------------------------------------------
// Rotations
//
//  rotateRight (left side too tall)      rotateLeft (right side too tall)
//
//        y                x                   x                  y
//       / \              / \                 / \                / \ |
//      x   C    ->      A   y               A   y      ->      x   C
//     / \                  / \                 / \            / \ |
//    A   B                B   C               B   C          A   B
// ------------------------------------------------------------
AVLflight::AVLNode* AVLflight::rotateRight(AVLNode* y)
{
    AVLNode* x = y->left;
    AVLNode* middle = x->right;

    x->right = y;
    y->left = middle;

    updateHeight(y);        // y is lower now, so update it first
    updateHeight(x);
    return x;
}

AVLflight::AVLNode* AVLflight::rotateLeft(AVLNode* x)
{
    AVLNode* y = x->right;
    AVLNode* middle = y->left;

    y->left = x;
    x->right = middle;

    updateHeight(x);        // x is lower now, so update it first
    updateHeight(y);
    return y;
}

// Left-Right case: the left child is heavy on ITS right side.
// First rotate the left child left, then rotate this node right.
AVLflight::AVLNode* AVLflight::rotateLeftRight(AVLNode* node)
{
    node->left = rotateLeft(node->left);
    return rotateRight(node);
}

// Right-Left case: the right child is heavy on ITS left side.
// First rotate the right child right, then rotate this node left.
AVLflight::AVLNode* AVLflight::rotateRightLeft(AVLNode* node)
{
    node->right = rotateRight(node->right);
    return rotateLeft(node);
}

// ------------------------------------------------------------
// rebalance: refresh the height, then if the balance factor is
// +2 or -2 pick the correct rotation.
// ------------------------------------------------------------
AVLflight::AVLNode* AVLflight::rebalance(AVLNode* node)
{
    updateHeight(node);
    int balance = balanceFactor(node);

    if (balance > 1)                                    // left side too tall
    {
        if (balanceFactor(node->left) >= 0)
        {
            return rotateRight(node);                   // Left-Left
        }
        return rotateLeftRight(node);                   // Left-Right
    }
    if (balance < -1)                                   // right side too tall
    {
        if (balanceFactor(node->right) <= 0)
        {
            return rotateLeft(node);                    // Right-Right
        }
        return rotateRightLeft(node);                   // Right-Left
    }
    return node;                                        // already balanced
}

// ------------------------------------------------------------
// insert: normal BST insert, then rebalance on the way back up
// ------------------------------------------------------------
AVLflight::AVLNode* AVLflight::insertNode(AVLNode* node, Flight* f, bool& inserted)
{
    if (node == NULL)
    {
        AVLNode* fresh = new AVLNode;
        fresh->data   = f;
        fresh->left   = NULL;
        fresh->right  = NULL;
        fresh->height = 1;
        inserted = true;
        return fresh;
    }

    if (f->callsign < node->data->callsign)
    {
        node->left = insertNode(node->left, f, inserted);
    }
    else if (f->callsign > node->data->callsign)
    {
        node->right = insertNode(node->right, f, inserted);
    }
    else
    {
        inserted = false;               // same callsign
        return node;
    }
    return rebalance(node);
}

void AVLflight::insert(Flight* f)
{
    if (f == NULL)
    {
        cout << "[AVL] Cannot insert a null flight." << endl;
        return;
    }
    bool inserted = false;
    root = insertNode(root, f, inserted);
    if (inserted)
    {
        nodeCount++;
    }
    else
    {
        cout << "[AVL] Callsign " << f->callsign << " is already in the tree." << endl;
    }
}

Flight* AVLflight::searchNode(AVLNode* node, const string& callsign)
{
    if (node == NULL)
    {
        return NULL;
    }
    if (callsign < node->data->callsign)
    {
        return searchNode(node->left, callsign);
    }
    if (callsign > node->data->callsign)
    {
        return searchNode(node->right, callsign);
    }
    return node->data;
}

Flight* AVLflight::search(const string& callsign)
{
    return searchNode(root, callsign);
}

// ------------------------------------------------------------
// remove: same 3 cases as the BST, then rebalance on the way up
// (removing a node can also make the tree lopsided)
// ------------------------------------------------------------
AVLflight::AVLNode* AVLflight::removeNode(AVLNode* node, const string& callsign, bool& removed)
{
    if (node == NULL)
    {
        return NULL;
    }

    if (callsign < node->data->callsign)
    {
        node->left = removeNode(node->left, callsign, removed);
    }
    else if (callsign > node->data->callsign)
    {
        node->right = removeNode(node->right, callsign, removed);
    }
    else
    {
        removed = true;

        if (node->left == NULL)
        {
            AVLNode* rightChild = node->right;
            delete node;
            return rightChild;
        }
        if (node->right == NULL)
        {
            AVLNode* leftChild = node->left;
            delete node;
            return leftChild;
        }

        AVLNode* successor = node->right;
        while (successor->left != NULL)
        {
            successor = successor->left;
        }
        node->data = successor->data;

        bool ignored = false;
        node->right = removeNode(node->right, node->data->callsign, ignored);
    }
    return rebalance(node);
}

bool AVLflight::remove(const string& callsign)
{
    bool removed = false;
    root = removeNode(root, callsign, removed);
    if (removed)
    {
        nodeCount--;
    }
    return removed;
}

void AVLflight::inorder(AVLNode* node)
{
    if (node == NULL)
    {
        return;
    }
    inorder(node->left);
    printFlightRow(node->data);
    inorder(node->right);
}

void AVLflight::inorderTraversal()
{
    cout << "===== FLIGHT INDEX (AVL, A-Z by callsign) =====" << endl;
    if (root == NULL)
    {
        cout << "The tree is empty." << endl;
        return;
    }
    printFlightHeader();
    inorder(root);
}

int AVLflight::height()
{
    return nodeHeight(root);
}

int AVLflight::getCount()
{
    return nodeCount;
}

void AVLflight::destroy(AVLNode* node)
{
    if (node == NULL)
    {
        return;
    }
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void AVLflight::destroyTree()
{
    destroy(root);
    root = NULL;
    nodeCount = 0;
}
