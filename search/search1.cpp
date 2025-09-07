#include <iostream>
#include <unordered_map>
#include <stack>
#include <vector>
#include <string>
using namespace std;

// ----------------- מבני נתונים לדוגמה -----------------
struct Sale {
    string productID;
    string customerID;
    string saleDate;
    double amount;
};

struct Product {
    string category;
    int stockQuantity;
    string productID;
    string productName;
};

struct Customer {
    string customerID;
    string name;
};

struct Transaction {
    string transactionID;
    string transactionDate;
    double amount;
};

struct Expense {
    string expenseID;
    string date;
    double amount;
};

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

// ===================== מחלקות ניהול נתונים =====================

// מחלקה לניהול מכירות עם AVLTree מקונן
class SalesAVLTree {
public:
    AVLTree<string, AVLTree<string, Sale>> salesByProduct;

    void addSale(const Sale& sale) {
        // אם לא קיים עץ עבור מוצר זה, צור חדש
        if (salesByProduct.search(sale.productID) == nullptr) {
            salesByProduct.insert(sale.productID, AVLTree<string, Sale>());
        }
        salesByProduct.search(sale.productID)->insert(sale.customerID, sale);
    }

    void printSales() {
        auto it = salesByProduct.begin();
        while (it.hasNext()) {
            auto productSales = it.next();
            cout << "Product ID: " << productSales.first << endl;

            auto innerIt = productSales.second.begin();
            while (innerIt.hasNext()) {
                auto customerSale = innerIt.next();
                cout << "\tCustomer ID: " << customerSale.first
                     << ", Sale Date: " << customerSale.second.saleDate
                     << ", Amount: " << customerSale.second.amount << endl;
            }
        }
    }

    vector<Sale> searchSalesByDateRange(const string& startDate, const string& endDate) {
        vector<Sale> result;
        auto it = salesByProduct.begin();
        while (it.hasNext()) {
            auto productSales = it.next();
            auto innerIt = productSales.second.begin();
            while (innerIt.hasNext()) {
                auto customerSale = innerIt.next();
                string saleDate = customerSale.second.saleDate;
                if (saleDate >= startDate && saleDate <= endDate) {
                    result.push_back(customerSale.second);
                }
            }
        }
        return result;
    }
};

// מחלקה לניהול מוצרים עם AVLTree מקונן לפי קטגוריה וכמות מלאי
class ProductAVLTree {
public:
    AVLTree<string, AVLTree<int, Product>> productsByCategory;

    void addProduct(const Product& product) {
        if (productsByCategory.search(product.category) == nullptr) {
            productsByCategory.insert(product.category, AVLTree<int, Product>());
        }
        productsByCategory.search(product.category)->insert(product.stockQuantity, product);
    }

    void printProducts() {
        auto it = productsByCategory.begin();
        while (it.hasNext()) {
            auto categoryProducts = it.next();
            cout << "קטגוריה: " << categoryProducts.first << endl;

            auto innerIt = categoryProducts.second.begin();
            while (innerIt.hasNext()) {
                auto product = innerIt.next();
                cout << "\tProductID: " << product.second.productID
                     << ", Name: " << product.second.productName
                     << ", Stock: " << product.first << endl;
            }
        }
    }

    vector<Product> searchProductsByCategoryAndStockQuantity(const string& category, int minStock, int maxStock) {
        vector<Product> result;
        auto categoryTree = productsByCategory.search(category);
        if (categoryTree) {
            auto it = categoryTree->begin();
            while (it.hasNext()) {
                auto p = it.next();
                int stock = p.first;
                if (stock >= minStock && stock <= maxStock) {
                    result.push_back(p.second);
                }
            }
        }
        return result;
    }
};

// מחלקות מבוססות HashMap

class CustomerHashMap {
public:
    HashMap<string, Customer> customers;

    void addCustomer(const Customer& customer) {
        customers.insert(customer.customerID, customer);
    }

    Customer* searchCustomer(const string& customerID) {
        return customers.search(customerID);
    }

    void printCustomers() {
        customers.print();
    }
};

class TransactionHashMap {
public:
    HashMap<string, Transaction> transactions;

    void addTransaction(const Transaction& transaction) {
        transactions.insert(transaction.transactionID, transaction);
    }

    Transaction* searchTransaction(const string& transactionID) {
        return transactions.search(transactionID);
    }

    void printTransactions() {
        transactions.print();
    }

    vector<Transaction> searchTransactionsByDateRange(const string& startDate, const string& endDate) {
        vector<Transaction> result;
        for (auto it = transactions.begin(); it != transactions.end(); ++it) {
            string transactionDate = it->second.transactionDate;
            if (transactionDate >= startDate && transactionDate <= endDate) {
                result.push_back(it->second);
            }
        }
        return result;
    }
};

class ExpenseHashMap {
public:
    HashMap<string, Expense> expenses;

    void addExpense(const Expense& expense) {
        expenses.insert(expense.expenseID, expense);
    }

    Expense* searchExpense(const string& expenseID) {
        return expenses.search(expenseID);
    }

    void printExpenses() {
        expenses.print();
    }

    vector<Expense> searchExpensesByDateRange(const string& startDate, const string& endDate) {
        vector<Expense> result;
        for (auto it = expenses.begin(); it != expenses.end(); ++it) {
            string expenseDate = it->second.date;
            if (expenseDate >= startDate && expenseDate <= endDate) {
                result.push_back(it->second);
            }
        }
        return result;
    }
};