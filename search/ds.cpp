#include <iostream>
#include <unordered_map>
#include <stack>
using namespace std;

// =================== AVL Tree ===================

template<typename Key, typename Value>
struct AVLNode {
    Key key;
    Value value;
    AVLNode* left;
    AVLNode* right;
    int height;
    AVLNode(Key k, Value v) : key(k), value(v), left(nullptr), right(nullptr), height(1) {}
};

template<typename Key, typename Value>
int height(AVLNode<Key, Value>* node) {
    return node ? node->height : 0;
}

template<typename Key, typename Value>
int getBalance(AVLNode<Key, Value>* node) {
    return node ? height(node->left) - height(node->right) : 0;
}

template<typename Key, typename Value>
AVLNode<Key, Value>* rightRotate(AVLNode<Key, Value>* y) {
    AVLNode<Key, Value>* x = y->left;
    AVLNode<Key, Value>* T2 = x->right;

    x->right = y;
    y->left = T2;

    y->height = max(height(y->left), height(y->right)) + 1;
    x->height = max(height(x->left), height(x->right)) + 1;

    return x;
}

template<typename Key, typename Value>
AVLNode<Key, Value>* leftRotate(AVLNode<Key, Value>* x) {
    AVLNode<Key, Value>* y = x->right;
    AVLNode<Key, Value>* T2 = y->left;

    y->left = x;
    x->right = T2;

    x->height = max(height(x->left), height(x->right)) + 1;
    y->height = max(height(y->left), height(y->right)) + 1;

    return y;
}

template<typename Key, typename Value>
AVLNode<Key, Value>* insertAVL(AVLNode<Key, Value>* node, Key key, Value value) {
    if (!node)
        return new AVLNode<Key, Value>(key, value);

    if (key < node->key)
        node->left = insertAVL(node->left, key, value);
    else if (key > node->key)
        node->right = insertAVL(node->right, key, value);
    else {
        // עדכון ערך אם המפתח כבר קיים
        node->value = value;
        return node;
    }

    node->height = 1 + max(height(node->left), height(node->right));
    int balance = getBalance(node);

    // Left Left Case
    if (balance > 1 && key < node->left->key)
        return rightRotate(node);

    // Right Right Case
    if (balance < -1 && key > node->right->key)
        return leftRotate(node);

    // Left Right Case
    if (balance > 1 && key > node->left->key) {
        node->left = leftRotate(node->left);
        return rightRotate(node);
    }

    // Right Left Case
    if (balance < -1 && key < node->right->key) {
        node->right = rightRotate(node->right);
        return leftRotate(node);
    }

    return node;
}

template<typename Key, typename Value>
AVLNode<Key, Value>* searchAVL(AVLNode<Key, Value>* root, Key key) {
    if (!root || root->key == key)
        return root;
    if (key < root->key)
        return searchAVL(root->left, key);
    else
        return searchAVL(root->right, key);
}

template<typename Key, typename Value>
void inorderAVL(AVLNode<Key, Value>* root) {
    if (root) {
        inorderAVL(root->left);
        cout << root->key << ": " << root->value << "\n";
        inorderAVL(root->right);
    }
}

// עץ AVL עם מחלקה נוחה

template<typename Key, typename Value>
class AVLTree {
private:
    AVLNode<Key, Value>* root;

public:
    AVLTree() : root(nullptr) {}

    void insert(Key key, Value value) {
        root = insertAVL(root, key, value);
    }

    Value* search(Key key) {
        AVLNode<Key, Value>* node = searchAVL(root, key);
        if (node)
            return &(node->value);
        return nullptr;
    }

    void inorder() {
        inorderAVL(root);
    }

    // איטרטור inorder בסיסי (פשוט)
    class Iterator {
        stack<AVLNode<Key, Value>*> st;
        void pushLeft(AVLNode<Key, Value>* node) {
            while (node) {
                st.push(node);
                node = node->left;
            }
        }

    public:
        Iterator(AVLNode<Key, Value>* root) {
            pushLeft(root);
        }

        bool hasNext() {
            return !st.empty();
        }

        pair<Key, Value> next() {
            AVLNode<Key, Value>* node = st.top();
            st.pop();
            pushLeft(node->right);
            return {node->key, node->value};
        }
    };

    Iterator begin() {
        return Iterator(root);
    }
};

// =================== HashMap גנרי עם unordered_map ===================

template<typename Key, typename Value>
class HashMap {
    unordered_map<Key, Value> map;

public:
    void insert(const Key& key, const Value& value) {
        map[key] = value;
    }

    Value* search(const Key& key) {
        auto it = map.find(key);
        if (it != map.end())
            return &(it->second);
        return nullptr;
    }

    void remove(const Key& key) {
        map.erase(key);
    }

    void print() {
        for (auto& pair : map) {
            cout << pair.first << ": " << pair.second << endl;
        }
    }

    // איטרטור בסיסי (להמחשה)
    auto begin() {
        return map.begin();
    }
    auto end() {
        return map.end();
    }
};