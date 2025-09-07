// products_loader.cpp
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
const int MAX_PRODUCT_STRING_LENGTH = 256; // עבור VARCHAR(255)

struct Product {
    string product_id;
    string name;
    string category;
    double cost_price;
    double selling_price;
    int stock_quantity;
};

vector<Product> readProducts(const string& filename) {
    ifstream file(filename);
    string line;
    vector<Product> products;
    int lineNumber = 0;

    if (!file.is_open()) {
        cerr << "Error: Could not open file " << filename << endl;
        return products;
    }
    cerr << "File opened successfully: " << filename << endl;

    getline(file, line); // דילוג על שורת הכותרת
    lineNumber++;

    while (getline(file, line)) {
        lineNumber++;
        stringstream ss(line);
        Product p;
        string cp_str, sp_str, sq_str; // מחרוזות זמניות לפני המרה
        string temp_val;

        getline(ss, temp_val, ','); p.product_id = cleanString(temp_val);
        getline(ss, temp_val, ','); p.name = cleanString(temp_val);
        getline(ss, temp_val, ','); p.category = cleanString(temp_val);
        getline(ss, cp_str, ',');
        getline(ss, sp_str, ',');
        getline(ss, sq_str, ',');

        // --- לוגיקת אימות שנדרשה להחזרה ---
        if (p.product_id.empty() || p.name.empty()) {
            cerr << "Warning: Skipping row at line " << lineNumber << " due to empty product_id or name: " << line << endl;
            continue;
        }
        // --- סוף לוגיקת אימות ---

        try {
            p.cost_price = stod(cp_str);
            p.selling_price = stod(sp_str);
            p.stock_quantity = stoi(sq_str);
        }
        catch (const std::exception& ex) {
            cerr << "Warning: Could not parse numeric data ('" << cp_str << "', '" << sp_str << "', '" << sq_str << "') for product " << p.product_id << " at line " << lineNumber << ": " << ex.what() << ". Skipping row." << endl;
            continue;
        }

        products.push_back(p);
    }
    return products;
}

void insertProducts(const vector<Product>& products) {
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

    string insert_query = "INSERT INTO Product (product_id, name, category, cost_price, selling_price, stock_quantity) VALUES (?, ?, ?, ?, ?, ?)";
    if (mysql_stmt_prepare(stmt, insert_query.c_str(), insert_query.length())) {
        cerr << "mysql_stmt_prepare failed (C API): " << mysql_stmt_error(stmt) << endl;
        mysql_stmt_close(stmt);
        mysql_close(conn);
        return;
    }

    MYSQL_BIND bind[6];
    memset(bind, 0, sizeof(bind));

    // הגדרת המשתנים שיועברו ל-bind (בתוך הלולאה)
    double cost_price_val;
    double selling_price_val;
    int stock_quantity_val;

    // product_id
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer_length = MAX_PRODUCT_STRING_LENGTH;
    bind[0].is_null = 0;

    // name
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer_length = MAX_PRODUCT_STRING_LENGTH;
    bind[1].is_null = 0;

    // category
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer_length = MAX_PRODUCT_STRING_LENGTH;
    bind[2].is_null = 0;

    // cost_price
    bind[3].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[3].buffer = (char*)&cost_price_val;
    bind[3].is_null = 0;

    // selling_price
    bind[4].buffer_type = MYSQL_TYPE_DOUBLE;
    bind[4].buffer = (char*)&selling_price_val;
    bind[4].is_null = 0;

    // stock_quantity
    bind[5].buffer_type = MYSQL_TYPE_LONG;
    bind[5].buffer = (char*)&stock_quantity_val;
    bind[5].is_null = 0;

    cerr << "Starting product data insertion..." << endl;
    for (size_t i = 0; i < products.size(); ++i) {
        const Product& p = products[i];

        char* product_id_buf = new char[MAX_PRODUCT_STRING_LENGTH];
        char* name_buf = new char[MAX_PRODUCT_STRING_LENGTH];
        char* category_buf = new char[MAX_PRODUCT_STRING_LENGTH];

        unsigned long len_product_id = min((size_t)MAX_PRODUCT_STRING_LENGTH - 1, p.product_id.length());
        memcpy(product_id_buf, p.product_id.c_str(), len_product_id);
        product_id_buf[len_product_id] = '\0';
        bind[0].buffer = product_id_buf;
        bind[0].length = &len_product_id;

        unsigned long len_name = min((size_t)MAX_PRODUCT_STRING_LENGTH - 1, p.name.length());
        memcpy(name_buf, p.name.c_str(), len_name);
        name_buf[len_name] = '\0';
        bind[1].buffer = name_buf;
        bind[1].length = &len_name;

        unsigned long len_category = min((size_t)MAX_PRODUCT_STRING_LENGTH - 1, p.category.length());
        memcpy(category_buf, p.category.c_str(), len_category);
        category_buf[len_category] = '\0';
        bind[2].buffer = category_buf;
        bind[2].length = &len_category;

        cost_price_val = p.cost_price;
        selling_price_val = p.selling_price;
        stock_quantity_val = p.stock_quantity;

        if (mysql_stmt_bind_param(stmt, bind)) {
            cerr << "mysql_stmt_bind_param failed for product " << i << " (C API): " << mysql_stmt_error(stmt) << endl;
            delete[] product_id_buf; delete[] name_buf; delete[] category_buf;
            continue;
        }

        if (mysql_stmt_execute(stmt)) {
            cerr << "SQL Error while inserting product at index " << i << ": " << mysql_stmt_error(stmt) << endl;
        }

        delete[] product_id_buf;
        delete[] name_buf;
        delete[] category_buf;

        if (i > 0 && i % 1000 == 0) {
            cerr << "Inserted " << i << " products so far..." << endl;
        }
    }

    cerr << "Products data inserted successfully." << endl;
    mysql_stmt_close(stmt);
    mysql_close(conn);
}

void loadProductData(const string& filename) {
    vector<Product> products = readProducts(filename);
    if (!products.empty()) {
        insertProducts(products);
    } else {
        cerr << "No product data to insert." << endl;
    }
}