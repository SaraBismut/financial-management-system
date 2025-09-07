// transactions_loader.cpp
#include "Utils.h"
#include "db_config.h" // עכשיו כולל mysql.h ומספק getCAPIConnection()
#include <fstream>
#include <sstream>
#include <vector>
#include <iostream>
#include <mysql.h> // נכלל כבר מתוך db_config.h
#include <algorithm> // נוסף עבור std::min
#include <cstring>   // נוסף עבור memcpy

using namespace std;

// הגדרת גודל מקסימלי לבאפרים של מחרוזות, בהתבסס על סכימת הטבלה ב-database1.cpp
const int MAX_TRANSACTION_STRING_LENGTH = 256; // transaction_id, date, customer_id (VARCHAR(255)), payment_method, status (VARCHAR(50))

struct Transaction {
    string transaction_id, date, customer_id, payment_method, status;
    double amount;
};

vector<Transaction> readTransactions(const string& filename) {
    ifstream file(filename);
    string line;
    vector<Transaction> transactions;
    int lineNumber = 0;
    
    if (!file.is_open()) {
        cerr << "Error: Could not open file " << filename << endl;
        return transactions;
    }
    cerr << "File opened successfully: " << filename << endl;

    getline(file, line); // קריאת כותרת
    lineNumber++;

    while (getline(file, line)) {
        lineNumber++;
        stringstream ss(line);
        Transaction t;
        string amount_str;
        string temp_val;
        
        getline(ss, temp_val, ','); t.transaction_id = cleanString(temp_val);
        getline(ss, temp_val, ','); t.date = cleanString(temp_val);
        getline(ss, temp_val, ','); t.customer_id = cleanString(temp_val);
        getline(ss, amount_str, ',');
        getline(ss, temp_val, ','); t.payment_method = cleanString(temp_val);
        getline(ss, temp_val, ','); t.status = cleanString(temp_val);

        if (t.transaction_id.empty() || t.customer_id.empty()) {
            cerr << "Warning: Skipping row at line " << lineNumber << " due to empty transaction_id or customer_id." << endl;
            continue;
        }

        try {
            t.amount = stod(amount_str);
        }
        catch (const std::exception& ex) {
            cerr << "Warning: Could not parse amount '" << amount_str << "' for transaction " << t.transaction_id << " at line " << lineNumber << ": " << ex.what() << ". Skipping row." << endl;
            continue;
        }

        transactions.push_back(t);
    }
    return transactions;
}

void insertTransactions(const vector<Transaction>& transactions) {
    MYSQL* conn = getCAPIConnection();
    if (conn == NULL) {
        cerr << "Failed to connect to MySQL server using C API." << endl;
        return;
    }

    if (mysql_select_db(conn, "BusinessDB")) {
        cerr << "SELECT DB failed: " << mysql_error(conn) << endl;
        mysql_close(conn);
        return;
    }

    MYSQL_STMT* stmt = mysql_stmt_init(conn);
    if (!stmt) {
        cerr << "mysql_stmt_init failed (C API): " << mysql_error(conn) << endl;
        mysql_close(conn);
        return;
    }

    string insert_query = "INSERT INTO TransactionRecord (transaction_id, date, customer_id, amount, payment_method, status) VALUES (?, ?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, insert_query.c_str(), insert_query.length())) {
        cerr << "mysql_stmt_prepare failed (C API): " << mysql_stmt_error(stmt) << endl;
        mysql_stmt_close(stmt);
        mysql_close(conn);
        return;
    }

    MYSQL_BIND bind[6];
    memset(bind, 0, sizeof(bind));

    double amount_val;

    // transaction_id
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer_length = MAX_TRANSACTION_STRING_LENGTH;
    bind[0].is_null = 0;

    // date
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer_length = MAX_TRANSACTION_STRING_LENGTH;
    bind[1].is_null = 0;

    // customer_id
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer_length = MAX_TRANSACTION_STRING_LENGTH;
    bind[2].is_null = 0;

    // amount
    bind[3].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[3].buffer = (char*)&amount_val;
    bind[3].is_null = 0;

    // payment_method
    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer_length = MAX_TRANSACTION_STRING_LENGTH;
    bind[4].is_null = 0;

    // status
    bind[5].buffer_type = MYSQL_TYPE_STRING;
    bind[5].buffer_length = MAX_TRANSACTION_STRING_LENGTH;
    bind[5].is_null = 0;

    cerr << "Starting transactions data insertion..." << endl;
    int inserted_count = 0;
    for (size_t i = 0; i < transactions.size(); ++i) {
        const Transaction& t = transactions[i];

        char* transaction_id_buf = new char[MAX_TRANSACTION_STRING_LENGTH];
        char* date_buf = new char[MAX_TRANSACTION_STRING_LENGTH];
        char* customer_id_buf = new char[MAX_TRANSACTION_STRING_LENGTH];
        char* payment_method_buf = new char[MAX_TRANSACTION_STRING_LENGTH];
        char* status_buf = new char[MAX_TRANSACTION_STRING_LENGTH];

        unsigned long len_transaction_id = min((size_t)MAX_TRANSACTION_STRING_LENGTH - 1, t.transaction_id.length());
        memcpy(transaction_id_buf, t.transaction_id.c_str(), len_transaction_id);
        transaction_id_buf[len_transaction_id] = '\0';
        bind[0].buffer = transaction_id_buf;
        bind[0].length = &len_transaction_id;

        unsigned long len_date = min((size_t)MAX_TRANSACTION_STRING_LENGTH - 1, t.date.length());
        memcpy(date_buf, t.date.c_str(), len_date);
        date_buf[len_date] = '\0';
        bind[1].buffer = date_buf;
        bind[1].length = &len_date;

        unsigned long len_customer_id = min((size_t)MAX_TRANSACTION_STRING_LENGTH - 1, t.customer_id.length());
        memcpy(customer_id_buf, t.customer_id.c_str(), len_customer_id);
        customer_id_buf[len_customer_id] = '\0';
        bind[2].buffer = customer_id_buf;
        bind[2].length = &len_customer_id;

        amount_val = t.amount;

        unsigned long len_payment_method = min((size_t)MAX_TRANSACTION_STRING_LENGTH - 1, t.payment_method.length());
        memcpy(payment_method_buf, t.payment_method.c_str(), len_payment_method);
        payment_method_buf[len_payment_method] = '\0';
        bind[4].buffer = payment_method_buf;
        bind[4].length = &len_payment_method;

        unsigned long len_status = min((size_t)MAX_TRANSACTION_STRING_LENGTH - 1, t.status.length());
        memcpy(status_buf, t.status.c_str(), len_status);
        status_buf[len_status] = '\0';
        bind[5].buffer = status_buf;
        bind[5].length = &len_status;
        
        if (mysql_stmt_bind_param(stmt, bind)) {
            cerr << "mysql_stmt_bind_param failed for transaction " << i << " (C API): " << mysql_stmt_error(stmt) << endl;
            delete[] transaction_id_buf; delete[] date_buf; delete[] customer_id_buf; delete[] payment_method_buf; delete[] status_buf;
            continue;
        }

        if (mysql_stmt_execute(stmt)) {
            cerr << "SQL Error while inserting transaction at index " << i << ": " << mysql_stmt_error(stmt) << endl;
        }
        inserted_count++;

        delete[] transaction_id_buf;
        delete[] date_buf;
        delete[] customer_id_buf;
        delete[] payment_method_buf;
        delete[] status_buf;

        if (i > 0 && i % 1000 == 0) {
            cerr << "Inserted " << i << " transactions records so far..." << endl;
        }
    }

    cerr << "Inserted " << inserted_count << " transactions records successfully." << endl;

    mysql_stmt_close(stmt);
    mysql_close(conn);
}

void loadTransactionData(const string& filename) {
    vector<Transaction> transactions = readTransactions(filename);
    if (!transactions.empty()) {
        insertTransactions(transactions);
    } else {
        cerr << "No transaction data to insert." << endl;
    }
}