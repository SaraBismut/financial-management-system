#include <iostream>
#include <vector>
#include <string>
#include <sstream> // עבור המרות
#include <stdexcept> // עבור stod, stoi
#include "db_config.h" // עבור getCAPIConnection ו-mysql.h
#include <mysql.h> // לכלול את קובץ הכותרת של ה-C API

using namespace std;

// פונקציית עזר לטיפול בשגיאות של prepared statements
void print_stmt_error(MYSQL_STMT *stmt, const std::string& message) {
    std::cerr << message << ": " << mysql_stmt_error(stmt) << std::endl;
}

// Insert Product
void insertProduct(MYSQL* con, const string& productId, const string& productName,
                   double costPrice, double sellingPrice, int stock, const string& category) {
    MYSQL_STMT *stmt = mysql_stmt_init(con);
    if (!stmt) {
        cerr << "mysql_stmt_init failed" << endl;
        return;
    }

    const char* query = "INSERT INTO Product (product_id, name, category, cost_price, selling_price, stock_quantity) VALUES (?, ?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, query, strlen(query))) {
        print_stmt_error(stmt, "mysql_stmt_prepare failed for Product");
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND bind[6];
    memset(bind, 0, sizeof(bind)); // אתחול מערך ה-bind

    // קשירת פרמטרים
    // product_id
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = (char*)productId.c_str();
    bind[0].buffer_length = productId.length();

    // name
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = (char*)productName.c_str();
    bind[1].buffer_length = productName.length();

    // category
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = (char*)category.c_str();
    bind[2].buffer_length = category.length();

    // cost_price
    bind[3].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[3].buffer = (char*)&costPrice;
    bind[3].is_null = 0;
    bind[3].length = 0;

    // selling_price
    bind[4].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[4].buffer = (char*)&sellingPrice;
    bind[4].is_null = 0;
    bind[4].length = 0;

    // stock_quantity
    bind[5].buffer_type = MYSQL_TYPE_LONG;
    bind[5].buffer = (char*)&stock;
    bind[5].is_null = 0;
    bind[5].length = 0;

    if (mysql_stmt_bind_param(stmt, bind)) {
        print_stmt_error(stmt, "mysql_stmt_bind_param failed for Product");
        mysql_stmt_close(stmt);
        return;
    }

    if (mysql_stmt_execute(stmt)) {
        print_stmt_error(stmt, "mysql_stmt_execute failed for Product");
    } else {
        cout << "Product inserted successfully." << endl;
    }

    mysql_stmt_close(stmt);
}


// Insert Customer
void insertCustomer(MYSQL* con, const string& customerId, const string& name,
                    const string& email, const string& location, const string& preferredPayment) {
    MYSQL_STMT *stmt = mysql_stmt_init(con);
    if (!stmt) {
        cerr << "mysql_stmt_init failed" << endl;
        return;
    }

    const char* query = "INSERT INTO Customer (customer_id, name, email, location, preferred_payment) VALUES (?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, query, strlen(query))) {
        print_stmt_error(stmt, "mysql_stmt_prepare failed for Customer");
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND bind[5];
    memset(bind, 0, sizeof(bind));

    bind[0].buffer_type = MYSQL_TYPE_STRING; bind[0].buffer = (char*)customerId.c_str(); bind[0].buffer_length = customerId.length();
    bind[1].buffer_type = MYSQL_TYPE_STRING; bind[1].buffer = (char*)name.c_str(); bind[1].buffer_length = name.length();
    bind[2].buffer_type = MYSQL_TYPE_STRING; bind[2].buffer = (char*)email.c_str(); bind[2].buffer_length = email.length();
    bind[3].buffer_type = MYSQL_TYPE_STRING; bind[3].buffer = (char*)location.c_str(); bind[3].buffer_length = location.length();
    bind[4].buffer_type = MYSQL_TYPE_STRING; bind[4].buffer = (char*)preferredPayment.c_str(); bind[4].buffer_length = preferredPayment.length();

    if (mysql_stmt_bind_param(stmt, bind)) {
        print_stmt_error(stmt, "mysql_stmt_bind_param failed for Customer");
        mysql_stmt_close(stmt);
        return;
    }

    if (mysql_stmt_execute(stmt)) {
        print_stmt_error(stmt, "mysql_stmt_execute failed for Customer");
    } else {
        cout << "Customer inserted successfully." << endl;
    }

    mysql_stmt_close(stmt);
}

// Insert Transaction
void insertTransaction(MYSQL* con, const string& transactionId, const string& date,
                       const string& customerId, double amount, const string& paymentMethod,
                       const string& status) {
    MYSQL_STMT *stmt = mysql_stmt_init(con);
    if (!stmt) {
        cerr << "mysql_stmt_init failed" << endl;
        return;
    }

    const char* query = "INSERT INTO TransactionRecord (transaction_id, date, customer_id, amount, payment_method, status) VALUES (?, ?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, query, strlen(query))) {
        print_stmt_error(stmt, "mysql_stmt_prepare failed for TransactionRecord");
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND bind[6];
    memset(bind, 0, sizeof(bind));

    bind[0].buffer_type = MYSQL_TYPE_STRING; bind[0].buffer = (char*)transactionId.c_str(); bind[0].buffer_length = transactionId.length();
    bind[1].buffer_type = MYSQL_TYPE_STRING; bind[1].buffer = (char*)date.c_str(); bind[1].buffer_length = date.length();
    bind[2].buffer_type = MYSQL_TYPE_STRING; bind[2].buffer = (char*)customerId.c_str(); bind[2].buffer_length = customerId.length();
    bind[3].buffer_type = MYSQL_TYPE_DOUBLE; bind[3].buffer = (char*)&amount; bind[3].is_null = 0; bind[3].length = 0;
    bind[4].buffer_type = MYSQL_TYPE_STRING; bind[4].buffer = (char*)paymentMethod.c_str(); bind[4].buffer_length = paymentMethod.length();
    bind[5].buffer_type = MYSQL_TYPE_STRING; bind[5].buffer = (char*)status.c_str(); bind[5].buffer_length = status.length();

    if (mysql_stmt_bind_param(stmt, bind)) {
        print_stmt_error(stmt, "mysql_stmt_bind_param failed for TransactionRecord");
        mysql_stmt_close(stmt);
        return;
    }

    if (mysql_stmt_execute(stmt)) {
        print_stmt_error(stmt, "mysql_stmt_execute failed for TransactionRecord");
    } else {
        cout << "Transaction inserted successfully." << endl;
    }

    mysql_stmt_close(stmt);
}

// Insert Sale
void insertSale(MYSQL* con, const string& date, const string& productId,
                const string& customerId, int quantity, double pricePerUnit,
                double totalRevenue, const string& paymentMethod) {
    MYSQL_STMT *stmt = mysql_stmt_init(con);
    if (!stmt) {
        cerr << "mysql_stmt_init failed" << endl;
        return;
    }

    const char* query = "INSERT INTO Sale (date, product_id, customer_id, quantity, price_per_unit, total_revenue, payment_method) VALUES (?, ?, ?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, query, strlen(query))) {
        print_stmt_error(stmt, "mysql_stmt_prepare failed for Sale");
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND bind[7];
    memset(bind, 0, sizeof(bind));

    bind[0].buffer_type = MYSQL_TYPE_STRING; bind[0].buffer = (char*)date.c_str(); bind[0].buffer_length = date.length();
    bind[1].buffer_type = MYSQL_TYPE_STRING; bind[1].buffer = (char*)productId.c_str(); bind[1].buffer_length = productId.length();
    bind[2].buffer_type = MYSQL_TYPE_STRING; bind[2].buffer = (char*)customerId.c_str(); bind[2].buffer_length = customerId.length();
    bind[3].buffer_type = MYSQL_TYPE_LONG; bind[3].buffer = (char*)&quantity; bind[3].is_null = 0; bind[3].length = 0;
    bind[4].buffer_type = MYSQL_TYPE_DOUBLE; bind[4].buffer = (char*)&pricePerUnit; bind[4].is_null = 0; bind[4].length = 0;
    bind[5].buffer_type = MYSQL_TYPE_DOUBLE; bind[5].buffer = (char*)&totalRevenue; bind[5].is_null = 0; bind[5].length = 0;
    bind[6].buffer_type = MYSQL_TYPE_STRING; bind[6].buffer = (char*)paymentMethod.c_str(); bind[6].buffer_length = paymentMethod.length();

    if (mysql_stmt_bind_param(stmt, bind)) {
        print_stmt_error(stmt, "mysql_stmt_bind_param failed for Sale");
        mysql_stmt_close(stmt);
        return;
    }

    if (mysql_stmt_execute(stmt)) {
        print_stmt_error(stmt, "mysql_stmt_execute failed for Sale");
    } else {
        cout << "Sale inserted successfully." << endl;
    }

    mysql_stmt_close(stmt);
}

// Insert Expense
void insertExpense(MYSQL* con, const string& date, const string& category,
                   const string& description, double amount, const string& paymentMethod) {
    MYSQL_STMT *stmt = mysql_stmt_init(con);
    if (!stmt) {
        cerr << "mysql_stmt_init failed" << endl;
        return;
    }

    const char* query = "INSERT INTO Expense (date, category, description, amount, payment_method) VALUES (?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, query, strlen(query))) {
        print_stmt_error(stmt, "mysql_stmt_prepare failed for Expense");
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND bind[5];
    memset(bind, 0, sizeof(bind));

    bind[0].buffer_type = MYSQL_TYPE_STRING; bind[0].buffer = (char*)date.c_str(); bind[0].buffer_length = date.length();
    bind[1].buffer_type = MYSQL_TYPE_STRING; bind[1].buffer = (char*)category.c_str(); bind[1].buffer_length = category.length();
    bind[2].buffer_type = MYSQL_TYPE_STRING; bind[2].buffer = (char*)description.c_str(); bind[2].buffer_length = description.length();
    bind[3].buffer_type = MYSQL_TYPE_DOUBLE; bind[3].buffer = (char*)&amount; bind[3].is_null = 0; bind[3].length = 0;
    bind[4].buffer_type = MYSQL_TYPE_STRING; bind[4].buffer = (char*)paymentMethod.c_str(); bind[4].buffer_length = paymentMethod.length();

    if (mysql_stmt_bind_param(stmt, bind)) {
        print_stmt_error(stmt, "mysql_stmt_bind_param failed for Expense");
        mysql_stmt_close(stmt);
        return;
    }

    if (mysql_stmt_execute(stmt)) {
        print_stmt_error(stmt, "mysql_stmt_execute failed for Expense");
    } else {
        cout << "Expense inserted successfully." << endl;
    }

    mysql_stmt_close(stmt);
}

// פונקציית עדכון גנרית (תדרוש שינוי מהותי)
void updateTableField(MYSQL* con, const string& tableName, const string& fieldName,
                      const string& newValue, const string& idField,
                      const string& idValue, const string& fieldType) {
    MYSQL_STMT *stmt = mysql_stmt_init(con);
    if (!stmt) {
        cerr << "mysql_stmt_init failed" << endl;
        return;
    }

    string query_str = "UPDATE " + tableName + " SET " + fieldName + " = ? WHERE " + idField + " = ?";
    if (mysql_stmt_prepare(stmt, query_str.c_str(), query_str.length())) {
        print_stmt_error(stmt, "mysql_stmt_prepare failed for update");
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND bind[2];
    memset(bind, 0, sizeof(bind));

    // קשירת newValue
    if (fieldType == "int") {
        int int_val = stoi(newValue);
        bind[0].buffer_type = MYSQL_TYPE_LONG;
        bind[0].buffer = (char*)&int_val;
        bind[0].is_null = 0;
        bind[0].length = 0;
    } else if (fieldType == "double") {
        double double_val = stod(newValue);
        bind[0].buffer_type = MYSQL_TYPE_DOUBLE;
        bind[0].buffer = (char*)&double_val;
        bind[0].is_null = 0;
        bind[0].length = 0;
    } else { // string
        bind[0].buffer_type = MYSQL_TYPE_STRING;
        bind[0].buffer = (char*)newValue.c_str();
        bind[0].buffer_length = newValue.length();
    }

    // קשירת idValue
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = (char*)idValue.c_str();
    bind[1].buffer_length = idValue.length();

    if (mysql_stmt_bind_param(stmt, bind)) {
        print_stmt_error(stmt, "mysql_stmt_bind_param failed for update");
        mysql_stmt_close(stmt);
        return;
    }

    if (mysql_stmt_execute(stmt)) {
        print_stmt_error(stmt, "mysql_stmt_execute failed for update");
    } else {
        my_ulonglong rowsAffected = mysql_stmt_affected_rows(stmt);
        if (rowsAffected > 0)
            cout << tableName << " updated successfully." << endl;
        else
            cout << "No record found in " << tableName << " with ID: " << idValue << endl;
    }

    mysql_stmt_close(stmt);
}

// Delete Item by ID (General Function for Product, Customer, TransactionRecord, Sale, Expense)
void deleteItemById(MYSQL* con, const std::string& tableName, const std::string& idColumnName, const std::string& idValue) {
    MYSQL_STMT *stmt = mysql_stmt_init(con);
    if (!stmt) {
        std::cerr << "mysql_stmt_init failed" << std::endl;
        return;
    }

    // Construct the query dynamically for the specified table and ID column
    std::string query_str = "DELETE FROM " + tableName + " WHERE " + idColumnName + " = ?";
    const char* query = query_str.c_str();

    if (mysql_stmt_prepare(stmt, query, strlen(query))) {
        print_stmt_error(stmt, "mysql_stmt_prepare failed for delete operation on " + tableName);
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND bind[1];
    memset(bind, 0, sizeof(bind));

    // Bind the ID value
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = (char*)idValue.c_str();
    bind[0].buffer_length = idValue.length();

    if (mysql_stmt_bind_param(stmt, bind)) {
        print_stmt_error(stmt, "mysql_stmt_bind_param failed for delete operation on " + tableName);
        mysql_stmt_close(stmt);
        return;
    }

    if (mysql_stmt_execute(stmt)) {
        print_stmt_error(stmt, "mysql_stmt_execute failed for delete operation on " + tableName);
    } else {
        if (mysql_stmt_affected_rows(stmt) > 0) {
            std::cout << "Successfully deleted " << mysql_stmt_affected_rows(stmt) << " row(s) from " << tableName << " where " << idColumnName << " = '" << idValue << "'." << std::endl;
        } else {
            std::cout << "No row found with " << idColumnName << " = '" << idValue << "' in " << tableName << ". Nothing deleted." << std::endl;
        }
    }

    mysql_stmt_close(stmt);
}

void DataBase2() {
    MYSQL* conn = NULL;
    try {
        conn = getCAPIConnection();
        if (conn == NULL) {
            cerr << "Failed to connect to MySQL server using C API." << endl;
            return;
        }

        // ודא שהסכמה BusinessDB קיימת ונבחרה לפני ביצוע פעולות INSERT/UPDATE
        if (mysql_select_db(conn, "BusinessDB")) {
            cerr << "SELECT DB failed: " << mysql_error(conn) << endl;
            mysql_close(conn);
            return;
        }
        cout << "Switched to 'BusinessDB' schema for DataBase2 operations." << endl;

        // דוגמאות לשימוש בפונקציות ההכנסה והעדכון
        insertProduct(conn, "P1001", "Laptop", 1200.00, 1500.00, 15, "Electronics");
        insertCustomer(conn, "C2001", "Alice Smith", "alice@example.com", "New York", "Credit Card");
        insertTransaction(conn, "T3001", "2023-01-15", "C2001", 1500.00, "Credit Card", "Completed");
        insertSale(conn, "2023-01-15", "P1001", "C2001", 1, 1500.00, 1500.00, "Credit Card");
        insertExpense(conn, "2023-01-20", "Rent", "Monthly office rent", 2500.00, "Bank Transfer");

        updateTableField(conn, "Product", "selling_price", "1550.00", "product_id", "P1001", "double");
        updateTableField(conn, "Customer", "location", "Los Angeles", "customer_id", "C2001", "string");

    } catch (const exception& e) {
        cerr << "General error in DataBase2: " << e.what() << endl;
    }

    if (conn) {
        mysql_close(conn);
    }
}