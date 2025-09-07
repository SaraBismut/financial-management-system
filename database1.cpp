#include "db_config.h" // וודא שזה קיים
#include "database1.h" // וודא שזה קיים ומכיל את ההצהרה על initializeDatabase
#include <iostream>    // עבור cerr ו-endl
#include <mysql.h>     // עבור MYSQL* ופונקציות MySQL

// אין צורך ב: <cppconn/driver.h>, <cppconn/exception.h>, <cppconn/statement.h>, <mysql_connection.h>, <mysql_driver.h>
// אלא אם אתה משתמש ב-MySQL Connector/C++ (ה-C++ API) בחלקים אחרים של הקוד.
// עבור C API, רק mysql.h ו-db_config.h אמורים להספיק כאן.

using namespace std;

// ... (השאר את כל שאר הפונקציות שלך כמו insertProduct, updateProduct וכו' כאן) ...

// הפונקציה initializeDatabase המתוקנת
void initializeDatabase(MYSQL* conn) { // שינוי: שם הפונקציה וקבלת פרמטר חיבור
    if (!conn) {
        cerr << "Error: MySQL connection is NULL in initializeDatabase." << endl;
        return; // חזור אם החיבור לא תקין
    }

    try {
        // 1. צור את מסד הנתונים אם הוא לא קיים
        if (mysql_query(conn, "CREATE DATABASE IF NOT EXISTS BusinessDB")) {
            cerr << "CREATE DATABASE failed: " << mysql_error(conn) << endl;
            return; // חזור במקרה של שגיאה
        }
        cerr << "Ensured 'BusinessDB' database exists." << endl;

        // 2. הגדר את החיבור הנוכחי להשתמש ב-BusinessDB
        if (mysql_select_db(conn, "BusinessDB")) {
            cerr << "SELECT DB failed: " << mysql_error(conn) << endl;
            return; // חזור במקרה של שגיאה
        }
        cerr << "Switched to 'BusinessDB' schema." << endl;

        // 3. כעת צור את הטבלאות בתוך BusinessDB
        // יצירת טבלה Product
        if (mysql_query(conn, "CREATE TABLE IF NOT EXISTS Product ("
                               "product_id VARCHAR(50) PRIMARY KEY,"
                               "name VARCHAR(100) NOT NULL,"
                               "category VARCHAR(100),"
                               "cost_price DOUBLE,"
                               "selling_price DOUBLE,"
                               "stock_quantity INT)")) {
            cerr << "CREATE TABLE Product failed: " << mysql_error(conn) << endl;
            return; // חזור במקרה של שגיאה
        }

        // יצירת טבלה Customer
        if (mysql_query(conn, "CREATE TABLE IF NOT EXISTS Customer ("
                               "customer_id VARCHAR(50) PRIMARY KEY,"
                               "name VARCHAR(100) NOT NULL,"
                               "email VARCHAR(100),"
                               "location VARCHAR(100),"
                               "preferred_payment VARCHAR(50))")) {
            cerr << "CREATE TABLE Customer failed: " << mysql_error(conn) << endl;
            return; // חזור במקרה של שגיאה
        }

        // יצירת טבלה TransactionRecord
        if (mysql_query(conn, "CREATE TABLE IF NOT EXISTS TransactionRecord ("
                               "transaction_id VARCHAR(50) PRIMARY KEY,"
                               "date DATE,"
                               "customer_id VARCHAR(50),"
                               "amount DOUBLE,"
                               "payment_method VARCHAR(50),"
                               "status VARCHAR(50),"
                               "FOREIGN KEY (customer_id) REFERENCES Customer(customer_id))")) {
            cerr << "CREATE TABLE TransactionRecord failed: " << mysql_error(conn) << endl;
            return; // חזור במקרה של שגיאה
        }

        // יצירת טבלה Sale - **תיקון טיפוסי נתונים עבור מפתחות זרים**
        if (mysql_query(conn, "CREATE TABLE IF NOT EXISTS Sale ("
                               "sale_id INT AUTO_INCREMENT PRIMARY KEY,"
                               "date DATE,"
                               "product_id VARCHAR(50)," // תואם ל-Product.product_id
                               "customer_id VARCHAR(50)," // תואם ל-Customer.customer_id
                               "quantity INT,"
                               "price_per_unit DOUBLE,"
                               "total_revenue DOUBLE,"
                               "payment_method VARCHAR(50),"
                               "FOREIGN KEY (product_id) REFERENCES Product(product_id),"
                               "FOREIGN KEY (customer_id) REFERENCES Customer(customer_id))")) {
            cerr << "CREATE TABLE Sale failed: " << mysql_error(conn) << endl;
            return; // חזור במקרה של שגיאה
        }

        // יצירת טבלה Expense
        if (mysql_query(conn, "CREATE TABLE IF NOT EXISTS Expense ("
                               "expense_id INT AUTO_INCREMENT PRIMARY KEY,"
                               "date DATE,"
                               "category VARCHAR(100),"
                               "description TEXT,"
                               "amount DOUBLE,"
                               "payment_method VARCHAR(50))")) {
            cerr << "CREATE TABLE Expense failed: " << mysql_error(conn) << endl;
            return; // חזור במקרה של שגיאה
        }

        cerr << "Database and tables created successfully (C API)." << endl;

    } catch (const exception& e) {
        cerr << "General error in initializeDatabase: " << e.what() << endl;
        // אין צורך ב-mysql_close(conn) או return; כאן. main יטפל בזה.
    }
}