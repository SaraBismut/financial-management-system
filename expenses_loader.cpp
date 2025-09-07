#include "Utils.h" // עבור cleanString
#include "db_config.h" // עבור getCAPIConnection
#include <fstream>
#include <sstream>
#include <vector>
#include <iostream>
#include <mysql.h> // עבור C API
#include <cstring> // עבור memcpy
#include <algorithm> // עבור std::min

using namespace std;

// הגדרת גודל מקסימלי לבאפרים של מחרוזות, בהתבסס על סכימת הטבלה ב-database1.cpp
const int MAX_STRING_LENGTH_EXPENSE = 256; // date, category, payment_method (VARCHAR(50)-100), נשתמש ב-256 כמקסימום כללי
const int MAX_DESCRIPTION_LENGTH = 1024; // עבור TEXT

struct Expense {
    string date, category, description, payment_method;
    double amount;
};

vector<Expense> readExpenses(const string& filename) {
    ifstream file(filename);
    string line;
    vector<Expense> expenses;
    int lineNumber = 0;

    if (!file.is_open()) {
        cerr << "Error: Could not open file " << filename << endl;
        return expenses;
    }
    cerr << "File opened successfully: " << filename << endl;

    getline(file, line); // דילוג על שורת הכותרת
    lineNumber++;

    while (getline(file, line)) {
        lineNumber++;
        stringstream ss(line);
        Expense e;
        string amount_str;
        string temp_val;
        string expense_id_str; // הוספנו משתנה לקריאת ה-expense_id

        // קרא וזרוק את ה-expense_id, מכיוון שהוא AUTO_INCREMENT במסד הנתונים
        getline(ss, expense_id_str, ',');

        getline(ss, temp_val, ','); e.date = cleanString(temp_val);
        getline(ss, temp_val, ','); e.category = cleanString(temp_val);
        getline(ss, temp_val, ','); e.description = cleanString(temp_val);
        getline(ss, amount_str, ','); // עכשיו זה יקרא נכון את עמודת ה-amount
        getline(ss, temp_val, ','); e.payment_method = cleanString(temp_val);

        try {
            e.amount = stod(amount_str);
        }
        catch (const std::exception& ex) {
            cerr << "Warning: Could not parse amount '" << amount_str << "' at line " << lineNumber << ": " << ex.what() << ". Skipping row." << endl;
            continue;
        }

        expenses.push_back(e);
    }
    return expenses;
}

void insertExpenses(const vector<Expense>& expenses) {
    MYSQL* conn = getCAPIConnection();
    if (conn == NULL) {
        cerr << "Failed to connect to MySQL server using C API." << endl;
        return;
    }

    if (mysql_select_db(conn, "BusinessDB")) { // ודא שימוש בסכימה הנכונה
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

    string insert_query = "INSERT INTO Expense (date, category, description, amount, payment_method) VALUES (?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, insert_query.c_str(), insert_query.length())) {
        cerr << "mysql_stmt_prepare failed (C API): " << mysql_stmt_error(stmt) << endl;
        mysql_stmt_close(stmt);
        mysql_close(conn);
        return;
    }

    MYSQL_BIND bind[5];
    memset(bind, 0, sizeof(bind));

    double amount_val; // עבור double

    // date
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer_length = MAX_STRING_LENGTH_EXPENSE;
    bind[0].is_null = 0;

    // category
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer_length = MAX_STRING_LENGTH_EXPENSE;
    bind[1].is_null = 0;

    // description
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer_length = MAX_DESCRIPTION_LENGTH;
    bind[2].is_null = 0;

    // amount
    bind[3].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[3].buffer = (char*)&amount_val; // מצביע ישירות למשתנה
    bind[3].is_null = 0;

    // payment_method
    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer_length = MAX_STRING_LENGTH_EXPENSE;
    bind[4].is_null = 0;

    cerr << "Starting expense data insertion..." << endl;
    for (size_t i = 0; i < expenses.size(); ++i) {
        const Expense& e = expenses[i];

        char* date_buf = new char[MAX_STRING_LENGTH_EXPENSE];
        char* category_buf = new char[MAX_STRING_LENGTH_EXPENSE];
        char* description_buf = new char[MAX_DESCRIPTION_LENGTH];
        char* payment_method_buf = new char[MAX_STRING_LENGTH_EXPENSE];

        unsigned long len_date = min((size_t)MAX_STRING_LENGTH_EXPENSE - 1, e.date.length());
        memcpy(date_buf, e.date.c_str(), len_date);
        date_buf[len_date] = '\0';
        bind[0].buffer = date_buf;
        bind[0].length = &len_date;

        unsigned long len_category = min((size_t)MAX_STRING_LENGTH_EXPENSE - 1, e.category.length());
        memcpy(category_buf, e.category.c_str(), len_category);
        category_buf[len_category] = '\0';
        bind[1].buffer = category_buf;
        bind[1].length = &len_category;

        unsigned long len_description = min((size_t)MAX_DESCRIPTION_LENGTH - 1, e.description.length());
        memcpy(description_buf, e.description.c_str(), len_description);
        description_buf[len_description] = '\0';
        bind[2].buffer = description_buf;
        bind[2].length = &len_description;

        amount_val = e.amount; // השמת ערך double ישירות למשתנה

        unsigned long len_payment_method = min((size_t)MAX_STRING_LENGTH_EXPENSE - 1, e.payment_method.length());
        memcpy(payment_method_buf, e.payment_method.c_str(), len_payment_method);
        payment_method_buf[len_payment_method] = '\0';
        bind[4].buffer = payment_method_buf;
        bind[4].length = &len_payment_method;

        if (mysql_stmt_bind_param(stmt, bind)) {
            cerr << "mysql_stmt_bind_param failed for expense " << i << " (C API): " << mysql_stmt_error(stmt) << endl;
            delete[] date_buf; delete[] category_buf; delete[] description_buf; delete[] payment_method_buf;
            continue;
        }

        if (mysql_stmt_execute(stmt)) {
            cerr << "SQL Error while inserting expense at index " << i << ": " << mysql_stmt_error(stmt) << endl;
        }

        delete[] date_buf;
        delete[] category_buf;
        delete[] description_buf;
        delete[] payment_method_buf;

        if (i > 0 && i % 1000 == 0) {
            cerr << "Inserted " << i << " expenses so far..." << endl;
        }
    }

    cerr << "Expenses data inserted successfully." << endl;
    mysql_stmt_close(stmt);
    mysql_close(conn);
}

void loadExpenseData(const string& filename) {
    vector<Expense> expenses = readExpenses(filename);
    if (!expenses.empty()) {
        insertExpenses(expenses);
    } else {
        cerr << "No expense data to insert." << endl;
    }
}