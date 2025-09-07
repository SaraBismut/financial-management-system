// customers_loader.cpp
#include "db_config.h"
#include "Utils.h" // עבור cleanString
#include <fstream>
#include <sstream>
#include <vector>
#include <iostream>
#include <mysql.h> // עבור C API
#include <cstring> // עבור memcpy
#include <algorithm> // עבור std::min

using namespace std;

// הגדרת גודל מקסימלי לבאפרים של מחרוזות, בהתבסס על סכימת הטבלה ב-database1.cpp
// עבור VARCHAR(255), אנו צריכים 255 + 1 (עבור תו null)
const int MAX_STRING_LENGTH = 256;

struct Customer {
    string customer_id;
    string name;
    string email;
    string location;
    string preferred_payment;
};

vector<Customer> readCustomerCSV(const string& filename) {
    ifstream file(filename);
    vector<Customer> customers;
    string line;
    int lineNumber = 0; // לטיפול בשגיאות

    if (!file.is_open()) {
        // השתמש ב-cerr עבור הודעות שגיאה בקריאת קובץ
        cerr << "Error: Could not open file " << filename << endl;
        return customers;
    }

    // השתמש ב-cerr עבור הודעות DEBUG
    cerr << "DEBUG: File opened successfully: " << filename << endl;

    // קריאת כותרת
    if (!getline(file, line)) {
        // השתמש ב-cerr עבור הודעות שגיאה
        cerr << "Error: Could not read header line from " << filename << endl;
        return customers;
    }
    lineNumber++;

    while (getline(file, line)) {
        lineNumber++;
        stringstream ss(line);
        Customer c;
        string temp_val;

        getline(ss, temp_val, ','); c.customer_id = cleanString(temp_val);
        getline(ss, temp_val, ','); c.name = cleanString(temp_val);
        getline(ss, temp_val, ','); c.email = cleanString(temp_val);
        getline(ss, temp_val, ','); c.location = cleanString(temp_val);
        getline(ss, temp_val, ','); c.preferred_payment = cleanString(temp_val);

        // --- לוגיקות אימות וניקוי שנדרשו להחזרה ---
        if (c.customer_id.empty() || c.name.empty()) {
            // השתמש ב-cerr עבור הודעות אזהרה
            cerr << "Warning: Skipping row at line " << lineNumber << " due to empty customer_id or name: " << line << endl;
            continue;
        }

        if (c.preferred_payment.empty()) {
            c.preferred_payment = "Unknown";
        }
        if (c.email.empty()) {
            c.email = "unknown@domain.com";
        }
        // --- סוף לוגיקות אימות וניקוי ---

        customers.push_back(c);
    }
    return customers;
}

void insertCustomers(const vector<Customer>& customers) {
    MYSQL* conn = getCAPIConnection();
    if (conn == NULL) {
        // השתמש ב-cerr עבור הודעות שגיאה
        cerr << "Failed to connect to MySQL server using C API." << endl;
        return;
    }

    // בחירת הסכימה (database)
    if (mysql_select_db(conn, "BusinessDB")) {
        // השתמש ב-cerr עבור הודעות שגיאה
        cerr << "SELECT DB failed: " << mysql_error(conn) << endl;
        mysql_close(conn);
        return;
    }

    MYSQL_STMT* stmt = mysql_stmt_init(conn);
    if (!stmt) {
        // השתמש ב-cerr עבור הודעות שגיאה
        cerr << "mysql_stmt_init failed (C API): " << mysql_error(conn) << endl;
        mysql_close(conn);
        return;
    }

    string insert_query = "INSERT INTO Customer (customer_id, name, email, location, preferred_payment) VALUES (?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, insert_query.c_str(), insert_query.length())) {
        // השתמש ב-cerr עבור הודעות שגיאה
        cerr << "mysql_stmt_prepare failed (C API): " << mysql_stmt_error(stmt) << endl;
        mysql_stmt_close(stmt);
        mysql_close(conn);
        return;
    }

    MYSQL_BIND bind[5];
    memset(bind, 0, sizeof(bind)); // אתחול כל המבנה לאפס

    // הגדרת המשתנים שיועברו ל-bind
    // שימו לב: buffer ו-length יוגדרו בתוך הלולאה עבור כל רשומה
    // customer_id
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer_length = MAX_STRING_LENGTH; // גודל הבאפר המקסימלי
    bind[0].is_null = 0; // לא null

    // name
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer_length = MAX_STRING_LENGTH;
    bind[1].is_null = 0;

    // email
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer_length = MAX_STRING_LENGTH;
    bind[2].is_null = 0;

    // location
    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer_length = MAX_STRING_LENGTH;
    bind[3].is_null = 0;

    // preferred_payment
    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer_length = MAX_STRING_LENGTH;
    bind[4].is_null = 0;

    // הודעת התחלה - שונה ל-std::cerr
    std::cerr << "Starting customer data insertion..." << std::endl;
    for (size_t i = 0; i < customers.size(); ++i) {
        const Customer& c = customers[i];

        // הקצאת באפרים זמניים עבור כל רשומה והעתקת הנתונים
        // זה חיוני כי string::c_str() עלול להחזיר מצביע לא יציב
        char* customer_id_buf = new char[MAX_STRING_LENGTH];
        char* name_buf = new char[MAX_STRING_LENGTH];
        char* email_buf = new char[MAX_STRING_LENGTH];
        char* location_buf = new char[MAX_STRING_LENGTH];
        char* preferred_payment_buf = new char[MAX_STRING_LENGTH];

        unsigned long len_customer_id = min((size_t)MAX_STRING_LENGTH - 1, c.customer_id.length());
        memcpy(customer_id_buf, c.customer_id.c_str(), len_customer_id);
        customer_id_buf[len_customer_id] = '\0';
        bind[0].buffer = customer_id_buf;
        bind[0].length = &len_customer_id; // מצביע לאורך בפועל

        unsigned long len_name = min((size_t)MAX_STRING_LENGTH - 1, c.name.length());
        memcpy(name_buf, c.name.c_str(), len_name);
        name_buf[len_name] = '\0';
        bind[1].buffer = name_buf;
        bind[1].length = &len_name;

        unsigned long len_email = min((size_t)MAX_STRING_LENGTH - 1, c.email.length());
        memcpy(email_buf, c.email.c_str(), len_email);
        email_buf[len_email] = '\0';
        bind[2].buffer = email_buf;
        bind[2].length = &len_email;

        unsigned long len_location = min((size_t)MAX_STRING_LENGTH - 1, c.location.length());
        memcpy(location_buf, c.location.c_str(), len_location);
        location_buf[len_location] = '\0';
        bind[3].buffer = location_buf;
        bind[3].length = &len_location;

        unsigned long len_preferred_payment = min((size_t)MAX_STRING_LENGTH - 1, c.preferred_payment.length());
        memcpy(preferred_payment_buf, c.preferred_payment.c_str(), len_preferred_payment);
        preferred_payment_buf[len_preferred_payment] = '\0';
        bind[4].buffer = preferred_payment_buf;
        bind[4].length = &len_preferred_payment;

        // קשירת הפרמטרים מחדש (הבאפרים השתנו)
        if (mysql_stmt_bind_param(stmt, bind)) {
            // השתמש ב-cerr עבור הודעות שגיאה
            cerr << "mysql_stmt_bind_param failed for customer " << i << " (C API): " << mysql_stmt_error(stmt) << endl;
            // שחרור הזיכרון גם במקרה של כישלון
            delete[] customer_id_buf;
            delete[] name_buf;
            delete[] email_buf;
            delete[] location_buf;
            delete[] preferred_payment_buf;
            continue; // נמשיך לשורה הבאה אם יש בעיה בקשירה
        }

        // ביצוע השאילתה
        if (mysql_stmt_execute(stmt)) {
            // השתמש ב-cerr עבור הודעות שגיאה
            cerr << "SQL Error while inserting customer at index " << i << ": " << mysql_stmt_error(stmt) << endl;
        }

        // שחרור הזיכרון עבור הבאפרים של המחרוזות
        delete[] customer_id_buf;
        delete[] name_buf;
        delete[] email_buf;
        delete[] location_buf;
        delete[] preferred_payment_buf;

        if (i > 0 && i % 1000 == 0) {
            // השתמש ב-cerr עבור הודעות התקדמות
            cerr << "Inserted " << i << " customers so far..." << endl;
        }
    }

    // השתמש ב-cerr עבור הודעות הצלחה/סיום
    cerr << "Customers data inserted successfully." << endl;

    mysql_stmt_close(stmt);
    mysql_close(conn);
}

void loadCustomerData(const string& filename) {
    vector<Customer> customers = readCustomerCSV(filename);
    if (!customers.empty()) {
        insertCustomers(customers);
    } else {
        // השתמש ב-cerr עבור הודעות שגיאה/מידע
        cerr << "No customer data to insert." << endl;
    }
}