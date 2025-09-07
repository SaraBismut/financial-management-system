#include <iostream>
#include <string>
#include <map>
#include <memory>
#include <vector>
#include <sstream>
#include <ctime>
#include <iomanip>
#include <algorithm>
#include <iterator>

using namespace std;

// ----------- Data Classes ------------------
class Sale {
public:
    string productID;  // Product ID
    string customerID; // Customer ID
    string saleDate;   // Sale Date
    double amount;     // Sale Amount

    Sale(string pID, string cID, string sDate, double amt)
        : productID(pID), customerID(cID), saleDate(sDate), amount(amt) {}
};


class Product {
public:
    string productID;  // Product ID
    string name;       // Name
    string category;   // Category
    double price;      // Price
    int stockQuantity; // Stock Quantity

    Product(string pID, string nm, string cat, double pr, int stock)
        : productID(pID), name(nm), category(cat), price(pr), stockQuantity(stock) {}
};

class Customer {
public:
    string customerID; // Customer ID
    string name;       // Name
    string email;      // Email

    Customer(string cID, string nm, string em)
        : customerID(cID), name(nm), email(em) {}
};

class Expense {
public:
    string expenseID;  // Expense ID
    string category;   // Category
    string description;// Description
    double amount;     // Amount
    string date;       // Date

    Expense(string eID, string cat, string desc, double amt, string dt)
        : expenseID(eID), category(cat), description(desc), amount(amt), date(dt) {}
};

class Transaction {
public:
    string transactionID; // Transaction ID
    string customerID;    // Customer ID
    string transactionDate; // Transaction Date
    double amount;        // Amount

    Transaction(string tID, string cID, string tDate, double amt)
        : transactionID(tID), customerID(cID), transactionDate(tDate), amount(amt) {}
};

// ---------- Operator<< definitions ----------

ostream& operator<<(ostream& os, const Sale& sale) {
    os << "[ProductID: " << sale.productID
        << ", CustomerID: " << sale.customerID
        << ", SaleDate: " << sale.saleDate
        << ", Amount: " << sale.amount << "]";
    return os;
}

ostream& operator<<(ostream& os, const Product& product) {
    os << "[ProductID: " << product.productID
        << ", Name: " << product.name
        << ", Category: " << product.category
        << ", Price: " << product.price
        << ", Stock: " << product.stockQuantity << "]";
    return os;
}

ostream& operator<<(ostream& os, const Customer& customer) {
    os << "[CustomerID: " << customer.customerID
        << ", Name: " << customer.name
        << ", Email: " << customer.email << "]";
    return os;
}

ostream& operator<<(ostream& os, const Expense& expense) {
    os << "[ExpenseID: " << expense.expenseID
        << ", Category: " << expense.category
        << ", Description: " << expense.description
        << ", Amount: " << expense.amount
        << ", Date: " << expense.date << "]";
    return os;
}

ostream& operator<<(ostream& os, const Transaction& transaction) {
    os << "[TransactionID: " << transaction.transactionID
        << ", CustomerID: " << transaction.customerID
        << ", Date: " << transaction.transactionDate
        << ", Amount: " << transaction.amount << "]";
    return os;
}

template<typename Key, typename Value>
class AVLTree {
    map<Key, Value> tree;

public:
    void insert(const Key& key, const Value& value) {
        tree[key] = value;
    }

    Value* search(const Key& key) {
        auto it = tree.find(key);
        if (it != tree.end()) {
            return &(it->second);
        }
        return nullptr;
    }

    void print() {
        for (auto& pair : tree) {
            cout << "Key: " << pair.first << ", Value: " << pair.second << endl;
        }
    }

    auto begin() { return tree.begin(); }
    auto end() { return tree.end(); }
    auto begin() const { return tree.begin(); }
    auto end() const { return tree.end(); }

    // איטרטור למחלקה AVLTree
    class Iterator {
    private:
        typename map<Key, Value>::iterator it;

    public:
        Iterator(typename map<Key, Value>::iterator iterator) : it(iterator) {}

        bool operator!=(const Iterator& other) const {
            return it != other.it;
        }

        void operator++() {
            ++it;
        }

        pair<const Key, Value>& operator*() {
            return *it;
        }
    };

    Iterator beginIterator() { return Iterator(tree.begin()); }
    Iterator endIterator() { return Iterator(tree.end()); }
};


// ----------- Hash Map ------------------
template<typename Key, typename Value>
class HashMap {
    map<Key, Value> hashMap;

public:
    void insert(const Key& key, const Value& value) {
        hashMap[key] = value;
    }

    Value* search(const Key& key) {
        auto it = hashMap.find(key);
        if (it != hashMap.end()) {
            return &(it->second);
        }
        return nullptr;
    }

    void print() {
        for (auto& pair : hashMap) {
            cout << "Key: " << pair.first << ", Value: " << pair.second << endl;
        }
    }
    auto begin() { return hashMap.begin(); }
    auto end() { return hashMap.end(); }
    auto begin() const { return hashMap.begin(); }
    auto end() const { return hashMap.end(); }


    // איטרטור פנימי
    class Iterator {
    private:
        typename map<Key, Value>::iterator it;

    public:
        Iterator(typename map<Key, Value>::iterator iterator) : it(iterator) {}

        bool operator!=(const Iterator& other) const {
            return it != other.it;
        }

        void operator++() {
            ++it;
        }

        pair<const Key, Value>& operator*() {
            return *it;
        }
    };

    Iterator beginIterator() { return Iterator(hashMap.begin()); }
    Iterator endIterator() { return Iterator(hashMap.end()); }
};

class SalesAVLTree {
public:
    AVLTree<string, AVLTree<string, Sale>> salesByProduct;

    void addSale(const Sale& sale) {
        salesByProduct.insert(sale.productID, AVLTree<string, Sale>());
        salesByProduct.search(sale.productID)->insert(sale.customerID, sale);
    }
    
    void printSales() {
        for (auto& productSales : salesByProduct) {
            cout << "Product ID: " << productSales.first << endl;
            productSales.second.print();
        }
    }

    vector<Sale> searchSalesByDateRange(const string& startDate, const string& endDate) {
        vector<Sale> result;
        for (auto& productSales : salesByProduct) {
            for (auto& customerSale : productSales.second) {
                string saleDate = customerSale.second.saleDate;
                if (saleDate >= startDate && saleDate <= endDate) {
                    result.push_back(customerSale.second);
                }
            }
        }
        return result;
    }

    vector<Sale> searchSalesByDateRangeWithIterator(const string& startDate, const string& endDate) {
        vector<Sale> result;

        // איטרציה על כל פריטי ה-AVLTree (salesByProduct)
        for (auto it = salesByProduct.begin(); it != salesByProduct.end(); ++it) {
            // במקרה הזה אנחנו מניחים של-it->second יש מבנה נתונים (כמו map או unordered_map) עם מכירות
            for (auto& customerSale : it->second) {
                string saleDate = customerSale.second.saleDate;

                // אם התאריך בטווח המבוקש, מוסיפים את המכירה לרשימה
                if (saleDate >= startDate && saleDate <= endDate) {
                    result.push_back(customerSale.second);
                }
            }
        }

        return result;
    }

};
class ProductAVLTree {
public:
    AVLTree<string, AVLTree<int, Product>> productsByCategory;

    // מוסיף מוצר לעץ AVL לפי קטגוריה וכמות המלאי
    void addProduct(const Product& product) {
        // אם הקטגוריה כבר קיימת, מוסיפים את המוצר לעץ של אותה קטגוריה
        // אחרת, ניצור עץ AVL חדש עבור הקטגוריה החדשה
        if (productsByCategory.search(product.category) == nullptr) {
            productsByCategory.insert(product.category, AVLTree<int, Product>());
        }

        // מוסיף את המוצר לעץ המסודר לפי כמות המלאי בתוך הקטגוריה
        productsByCategory.search(product.category)->insert(product.stockQuantity, product);
    }

    // מדפיס את כל המוצרים בכל הקטגוריות
    void printProducts() {
        for (auto& categoryProducts : productsByCategory) {
            cout << "קטגוריה: " << categoryProducts.first << endl;
            categoryProducts.second.print();  // מדפיס את המוצרים בתוך הקטגוריה הזו
        }
    }


    vector<Product> searchProductsByCategoryAndStockQuantity(const string& category, int minStock, int maxStock) {
        vector<Product> result;
        auto categoryTree = productsByCategory.search(category);
        if (categoryTree) {
            for (auto it = categoryTree->begin(); it != categoryTree->end(); ++it) {
                int stock = it->first;
                Product product = it->second;
                if (stock >= minStock && stock <= maxStock) {
                    result.push_back(product);
                }
            }
        }
        return result;
    }
};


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
        for (auto& transaction : transactions) {
            string transactionDate = transaction.second.transactionDate;
            if (transactionDate >= startDate && transactionDate <= endDate) {
                result.push_back(transaction.second);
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
        for (auto& expense : expenses) {
            string expenseDate = expense.second.date;
            if (expenseDate >= startDate && expenseDate <= endDate) {
                result.push_back(expense.second);
            }
        }
        return result;
    }
};

// ----------- User Interface ------------------
void showMenu() {
    cout << "Select the action you want to perform:\n";
    cout << "1. Search sale by product ID and customer ID\n";
    cout << "2. Search product by category and stock quantity\n";
    cout << "3. Search customer by customer ID\n";
    cout << "4. Search transaction by transaction ID\n";
    cout << "5. Search sales by date range\n";
    cout << "6. Search transactions by date range\n";
    cout << "7. Search expense by expense ID\n";
    cout << "8. Search expenses by date range\n";
    cout << "9. Print sales\n";
    cout << "10. Print products\n";
    cout << "11. Print customers\n";
    cout << "12. Print transactions\n";
    cout << "13. Print expenses\n";
    cout << "14. Exit\n";
}

int main() {
    ProductAVLTree productTree;
    SalesAVLTree salesTree;
    CustomerHashMap customerMap;
    TransactionHashMap transactionMap;
    ExpenseHashMap expenseMap;

    // Add sample data
    productTree.addProduct(Product("P001", "Laptop", "Electronics", 1200.0, 50));
    salesTree.addSale(Sale("P001", "C001", "2023-04-01", 150.0));
    customerMap.addCustomer(Customer("C001", "John Doe", "john@example.com"));
    transactionMap.addTransaction(Transaction("T001", "C001", "2023-04-01", 150.0));
    expenseMap.addExpense(Expense("E001", "Office Supplies", "Pens and paper", 20.0, "2023-04-01"));

    int choice;
    while (true) {
        showMenu();
        cin >> choice;
        switch (choice) {
        case 1: {
            string productID, customerID;
            cout << "Enter product ID: ";
            cin >> productID;
            cout << "Enter customer ID: ";
            cin >> customerID;
            Sale* sale = salesTree.salesByProduct.search(productID)->search(customerID);
            if (sale) {
                cout << "Sale found! Sale details: " << endl;
                cout << "Product ID: " << sale->productID << ", Customer ID: " << sale->customerID << ", Date: " << sale->saleDate << ", Amount: " << sale->amount << endl;
            }
            else {
                cout << "Sale not found." << endl;
            }
            break;
        }
        case 2: {
            string category;
            int stockQuantity;
            cout << "Enter category: ";
            cin >> category;
            cout << "Enter stock quantity: ";
            cin >> stockQuantity;
            Product* product = productTree.productsByCategory.search(category)->search(stockQuantity);
            if (product) {
                cout << "Product found! Product details: " << endl;
                cout << "Product ID: " << product->productID << ", Name: " << product->name << ", Category: " << product->category << ", Price: " << product->price << ", Stock Quantity: " << product->stockQuantity << endl;
            }
            else {
                cout << "Product not found." << endl;
            }
            break;
        }
        case 3: {
            string customerID;
            cout << "Enter customer ID: ";
            cin >> customerID;
            Customer* customer = customerMap.searchCustomer(customerID);
            if (customer) {
                cout << "Customer details: " << endl;
                cout << "Customer ID: " << customer->customerID << ", Name: " << customer->name << ", Email: " << customer->email << endl;
            }
            else {
                cout << "Customer not found." << endl;
            }
            break;
        }
        case 4: {
            string transactionID;
            cout << "Enter transaction ID: ";
            cin >> transactionID;
            Transaction* transaction = transactionMap.searchTransaction(transactionID);
            if (transaction) {
                cout << "Transaction found! Transaction details: " << endl;
                cout << "Transaction ID: " << transaction->transactionID << ", Customer ID: " << transaction->customerID << ", Amount: " << transaction->amount << endl;
            }
            else {
                cout << "Transaction not found." << endl;
            }
            break;
        }
        case 5: {
            string startDate, endDate;
            cout << "Enter start date (yyyy-mm-dd): ";
            cin >> startDate;
            cout << "Enter end date (yyyy-mm-dd): ";
            cin >> endDate;
            vector<Sale> sales = salesTree.searchSalesByDateRange(startDate, endDate);
            for (const Sale& sale : sales) {
                cout << "Sale details: " << endl;
                cout << "Product ID: " << sale.productID << ", Customer ID: " << sale.customerID << ", Date: " << sale.saleDate << ", Amount: " << sale.amount << endl;
            }
            break;
        }
        case 6: {
            string startDate, endDate;
            cout << "Enter start date (yyyy-mm-dd): ";
            cin >> startDate;
            cout << "Enter end date (yyyy-mm-dd): ";
            cin >> endDate;
            vector<Transaction> transactions = transactionMap.searchTransactionsByDateRange(startDate, endDate);
            for (const Transaction& transaction : transactions) {
                cout << "Transaction details: " << endl;
                cout << "Transaction ID: " << transaction.transactionID << ", Customer ID: " << transaction.customerID << ", Amount: " << transaction.amount << endl;
            }
            break;
        }
        case 7: {
            string expenseID;
            cout << "Enter expense ID: ";
            cin >> expenseID;
            Expense* expense = expenseMap.expenses.search(expenseID);
            if (expense) {
                cout << "Expense found! Expense details: " << endl;
                cout << "Expense ID: " << expense->expenseID << ", Category: " << expense->category << ", Description: " << expense->description << ", Amount: " << expense->amount << ", Date: " << expense->date << endl;
            }
            else {
                cout << "Expense not found." << endl;
            }
            break;
        }
        case 8: {
            string startDate, endDate;
            cout << "Enter start date (yyyy-mm-dd): ";
            cin >> startDate;
            cout << "Enter end date (yyyy-mm-dd): ";
            cin >> endDate;
            vector<Expense> expenses = expenseMap.searchExpensesByDateRange(startDate, endDate);
            for (const Expense& expense : expenses) {
                cout << "Expense details: " << endl;
                cout << "Expense ID: " << expense.expenseID << ", Category: " << expense.category << ", Description: " << expense.description << ", Amount: " << expense.amount << ", Date: " << expense.date << endl;
            }
            break;
        }
        case 9:
            salesTree.printSales();
            break;
        case 10:
            productTree.printProducts();
            break;
        case 11:
            customerMap.printCustomers();
            break;
        case 12:
            transactionMap.printTransactions();
            break;
        case 13:
            expenseMap.printExpenses();
            break;
        case 14:
            cout << "Exiting program..." << endl;
            return 0;
        default:
            cout << "Invalid choice, please try again." << endl;
        }
    }

    return 0;
}
