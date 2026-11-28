// ============================================================
// BSTflight.cpp
// ============================================================
#include <iostream>
#include <string>
#include <cstdlib>
#include "BSTflight.h"
#include "FlightUtil.h"

using namespace std;

BSTflight::BSTflight()
{
    root = NULL;
    nodeCount = 0;
}

BSTflight::~BSTflight()
{
    destroyTree();
}

// ------------------------------------------------------------
// insert: smaller callsign goes left, bigger goes right.
// A duplicate callsign is refused.
// ------------------------------------------------------------
BSTflight::BSTNode* BSTflight::insertNode(BSTNode* node, Flight* f, bool& inserted)
{
    if (node == NULL)
    {
        BSTNode* fresh = new BSTNode;
        fresh->data  = f;
        fresh->left  = NULL;
        fresh->right = NULL;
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
    }
    return node;
}

void BSTflight::insert(Flight* f)
{
    if (f == NULL)
    {
        cout << "[BST] Cannot insert a null flight." << endl;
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
        cout << "[BST] Callsign " << f->callsign << " is already in the tree." << endl;
    }
}

Flight* BSTflight::searchNode(BSTNode* node, const string& callsign)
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

Flight* BSTflight::search(const string& callsign)
{
    return searchNode(root, callsign);
}

// ------------------------------------------------------------
// remove: 3 cases
//   1) no left child  -> replace the node by its right child
//   2) no right child -> replace the node by its left child
//   3) two children   -> copy the SMALLEST flight of the right
//                        subtree (in-order successor) into this
//                        node, then delete that successor node.
// ------------------------------------------------------------
BSTflight::BSTNode* BSTflight::removeNode(BSTNode* node, const string& callsign, bool& removed)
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
            BSTNode* rightChild = node->right;
            delete node;
            return rightChild;
        }
        if (node->right == NULL)
        {
            BSTNode* leftChild = node->left;
            delete node;
            return leftChild;
        }

        BSTNode* successor = node->right;
        while (successor->left != NULL)
        {
            successor = successor->left;
        }
        node->data = successor->data;

        bool ignored = false;
        node->right = removeNode(node->right, node->data->callsign, ignored);
    }
    return node;
}

bool BSTflight::remove(const string& callsign)
{
    bool removed = false;
    root = removeNode(root, callsign, removed);
    if (removed)
    {
        nodeCount--;
    }
    return removed;
}

// ------------------------------------------------------------
// inorderTraversal: left, node, right  ->  alphabetical order
// ------------------------------------------------------------
void BSTflight::inorder(BSTNode* node)
{
    if (node == NULL)
    {
        return;
    }
    inorder(node->left);
    printFlightRow(node->data);
    inorder(node->right);
}

void BSTflight::inorderTraversal()
{
    cout << "===== FLIGHT MANIFEST (BST, A-Z by callsign) =====" << endl;
    if (root == NULL)
    {
        cout << "The tree is empty." << endl;
        return;
    }
    printFlightHeader();
    inorder(root);
}

// height = 1 + the taller child (empty tree = 0)
int BSTflight::heightOf(BSTNode* node)
{
    if (node == NULL)
    {
        return 0;
    }
    int leftHeight  = heightOf(node->left);
    int rightHeight = heightOf(node->right);
    if (leftHeight > rightHeight)
    {
        return leftHeight + 1;
    }
    return rightHeight + 1;
}

int BSTflight::height()
{
    return heightOf(root);
}

int BSTflight::getCount()
{
    return nodeCount;
}

// ------------------------------------------------------------
// destroyTree: post-order (children first, then the node).
// Only the NODES are deleted, never the Flights.
// ------------------------------------------------------------
void BSTflight::destroy(BSTNode* node)
{
    if (node == NULL)
    {
        return;
    }
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void BSTflight::destroyTree()
{
    destroy(root);
    root = NULL;
    nodeCount = 0;
}
