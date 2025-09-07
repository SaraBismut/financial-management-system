#include "Utils.h" // ודא שקובץ זה מכיל את הגדרת cleanString, או השתמש בזו המצורפת
#include "db_config.h" // עכשיו כולל mysql.h ומספק getCAPIConnection()
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <algorithm> // נוסף עבור std::min ו-std::find_if
#include <cstring>   // נוסף עבור memcpy
#include <iostream>
#include <mysql.h>   // נכלל מתוך db_config.h, אבל נשאיר כאן להדגשה
#include <cctype>    // נוסף עבור isdigit ו-isspace

using namespace std;

// הגדרת גודל מקסימלי לבאפרים של מחרוזות, בהתבסס על סכימת הטבלה ב-database1.cpp
const int MAX_SALE_STRING_LENGTH = 256; // עבור תאריכים ואמצעי תשלום בלבד

std::string cleanString(const std::string& str);

struct SaleRecord {
    string date;
    int product_id;
    int customer_id;
    int quantity;
    double price_per_unit;
    string payment_method;
};

// פונקציית עזר לאימות פורמט תאריך YYYY-MM-DD
bool isValidDate(const string& date) {
    if (date.length() != 10) return false;
    if (date[4] != '-' || date[7] != '-') return false;
    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue; // דילוג על מקפי ההפרדה '-'
        if (!isdigit(date[i])) return false; // בדיקה שכל התווים הם ספרות
    }
    // ניתן להוסיף כאן בדיקות לטווחים חוקיים של חודשים וימים (לדוגמה, חודש 1-12, יום 1-31)
    return true;
}

// פונקציה לקריאת נתוני מכירות מקובץ CSV
vector<SaleRecord> readSalesCSV(const string& filename) {
    ifstream file(filename);
    vector<SaleRecord> records;
    string line;
    map<string, int> payment_method_freq; // למעקב אחר תדירות אמצעי תשלום
    int lineNumber = 0;

    if (!file.is_open()) {
        cerr << "Error: Could not open file " << filename << endl;
        return records;
    }

    cerr << "File opened successfully: " << filename << endl;
    getline(file, line); // דילוג על שורת הכותרת (header row)
    lineNumber++;

    while (getline(file, line)) {
        lineNumber++;
        stringstream ss(line);
        string sale_id_str, date_str, product_id_str, customer_id_str, quantity_str, price_str, total_revenue_str, payment_method_str;
        SaleRecord sr;

        // **תיקון קריאת העמודות בהתאם למבנה ה-CSV:**
        // סדר העמודות ב-CSV: sale_id,date,product_id,customer_id,quantity,price_per_unit,total_revenue,payment_method
        getline(ss, sale_id_str, ','); // קריאת sale_id (לא נשמר, רק נצרך מהזרם)
        getline(ss, date_str, ','); sr.date = cleanString(date_str);
        getline(ss, product_id_str, ',');
        getline(ss, customer_id_str, ',');
        getline(ss, quantity_str, ','); 
        getline(ss, price_str, ','); 
        getline(ss, total_revenue_str, ','); // קריאת total_revenue (לא נשמר, רק נצרך מהזרם, מחושב מחדש מאוחר יותר)
        getline(ss, payment_method_str, ','); sr.payment_method = cleanString(payment_method_str);

        // לוגיקת אימות נתונים חיוניים
        if (product_id_str.empty() || customer_id_str.empty() || !isValidDate(sr.date)) {
            cerr << "Warning: Skipping row at line " << lineNumber << " due to invalid/empty essential data: Product ID '" << product_id_str 
                 << "', Customer ID '" << customer_id_str << "', Date '" << sr.date << "'" << endl;
            continue; // דילוג על שורה זו אם הנתונים אינם תקינים
        }

        try {
            sr.product_id = stoi(product_id_str);
            sr.customer_id = stoi(customer_id_str);
            sr.quantity = stoi(quantity_str);
            sr.price_per_unit = stod(price_str);
        }
        catch (const std::exception& ex) {
            cerr << "Warning: Could not parse numeric data for sale at line " << lineNumber << ": " << ex.what() << ". Skipping row." << endl;
            continue; // דילוג על שורה זו אם יש שגיאה בהמרת מספרים
        }

        records.push_back(sr);
        payment_method_freq[sr.payment_method]++;
    }

    cerr << "Most common payment methods: " << endl;
    for (const auto& entry : payment_method_freq) {
        cerr << entry.first << ": " << entry.second << " times" << endl;
    }
    return records;
}

// פונקציה להכנסת רשומות מכירה למסד הנתונים
void insertSalesToDatabase(const vector<SaleRecord>& sales) {
    MYSQL* conn = getCAPIConnection(); // קבלת חיבור למסד הנתונים
    if (conn == NULL) {
        cerr << "Failed to connect to MySQL server using C API." << endl;
        return;
    }

    if (mysql_select_db(conn, "BusinessDB")) { // בחירת מסד הנתונים
        cerr << "SELECT DB failed: " << mysql_error(conn) << endl;
        mysql_close(conn);
        return;
    }

    MYSQL_STMT* stmt = mysql_stmt_init(conn); // הכנת הצהרה מוכנה (prepared statement)
    if (!stmt) {
        cerr << "mysql_stmt_init failed (C API): " << mysql_error(conn) << endl;
        mysql_close(conn);
        return;
    }

    string insert_query = "INSERT INTO Sale (date, product_id, customer_id, quantity, price_per_unit, total_revenue, payment_method) VALUES (?, ?, ?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, insert_query.c_str(), insert_query.length())) {
        cerr << "mysql_stmt_prepare failed (C API): " << mysql_stmt_error(stmt) << endl;
        mysql_stmt_close(stmt);
        mysql_close(conn);
        return;
    }

    MYSQL_BIND bind[7]; // מערך קשירה עבור הפרמטרים
    memset(bind, 0, sizeof(bind)); // איפוס המערך

    // משתנים זמניים לקשירה ל-MYSQL_BIND
    int product_id_val, customer_id_val, quantity_val;
    double price_per_unit_val, total_revenue_val;
    char date_buf[MAX_SALE_STRING_LENGTH];
    char payment_method_buf[MAX_SALE_STRING_LENGTH];
    unsigned long len_date, len_payment_method;


    // הגדרת קשירת הפרמטרים:
    // bind[0]: תאריך
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = (char*)date_buf; // מצביע לבאפר שיוכשר עם התאריך
    bind[0].buffer_length = MAX_SALE_STRING_LENGTH;
    bind[0].is_null = 0;
    bind[0].length = &len_date; // מצביע לאורך המחרוזת

    // bind[1]: product_id
    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = (char*)&product_id_val;
    bind[1].is_null = 0;

    // bind[2]: customer_id
    bind[2].buffer_type = MYSQL_TYPE_LONG;
    bind[2].buffer = (char*)&customer_id_val;
    bind[2].is_null = 0;

    // bind[3]: quantity
    bind[3].buffer_type = MYSQL_TYPE_LONG;
    bind[3].buffer = (char*)&quantity_val;
    bind[3].is_null = 0;

    // bind[4]: price_per_unit
    bind[4].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[4].buffer = (char*)&price_per_unit_val;
    bind[4].is_null = 0;

    // bind[5]: total_revenue
    bind[5].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[5].buffer = (char*)&total_revenue_val;
    bind[5].is_null = 0;

    // bind[6]: payment_method
    bind[6].buffer_type = MYSQL_TYPE_STRING;
    bind[6].buffer = (char*)payment_method_buf; // מצביע לבאפר שיוכשר עם אמצעי התשלום
    bind[6].buffer_length = MAX_SALE_STRING_LENGTH;
    bind[6].is_null = 0;
    bind[6].length = &len_payment_method; // מצביע לאורך המחרוזת

    cerr << "Starting sales data insertion..." << endl;
    int inserted_count = 0;
    for (size_t i = 0; i < sales.size(); ++i) {
        const SaleRecord& sr = sales[i];

        // העתקת נתוני מחרוזת לבאפרים וקביעת אורך
        len_date = min((size_t)MAX_SALE_STRING_LENGTH - 1, sr.date.length());
        memcpy(date_buf, sr.date.c_str(), len_date);
        date_buf[len_date] = '\0'; // סיום מחרוזת ב-null

        product_id_val = sr.product_id;
        customer_id_val = sr.customer_id;
        quantity_val = sr.quantity;
        price_per_unit_val = sr.price_per_unit;
        total_revenue_val = sr.quantity * sr.price_per_unit;

        len_payment_method = min((size_t)MAX_SALE_STRING_LENGTH - 1, sr.payment_method.length());
        memcpy(payment_method_buf, sr.payment_method.c_str(), len_payment_method);
        payment_method_buf[len_payment_method] = '\0'; // סיום מחרוזת ב-null

        // קשירת הפרמטרים המעודכנים להצהרה
        if (mysql_stmt_bind_param(stmt, bind)) {
            cerr << "mysql_stmt_bind_param failed for sale record " << i << " (C API): " << mysql_stmt_error(stmt) << endl;
            continue; // דילוג על רשומה זו
        }

        // ביצוע ההכנסה למסד הנתונים
        if (mysql_stmt_execute(stmt)) {
            cerr << "SQL Error while inserting sale record at index " << i << ": " << mysql_stmt_error(stmt) << endl;
        } else {
            inserted_count++; // הגדל את המונה רק אם ההכנסה הצליחה
        }
        
        if (i > 0 && i % 1000 == 0) {
            cerr << "Inserted " << i << " sales records so far..." << endl;
        }
    }

    cerr << "Inserted " << inserted_count << " sales records successfully." << endl;

    mysql_stmt_close(stmt); // סגירת ההצהרה
    mysql_close(conn); // סגירת החיבור למסד הנתונים
}

// פונקציה ראשית לטעינת נתוני מכירות
void loadSalesData(const string& filename) {
    vector<SaleRecord> sales = readSalesCSV(filename);
    if (!sales.empty()) {
        insertSalesToDatabase(sales);
    } else {
        cerr << "No sales data to insert." << endl;
    }
}