#include "DatabaseUtils.h"
#include "db_config.h" // עבור getCAPIConnection
#include <iostream>
#include <vector>
#include <stdexcept> // עבור std::runtime_error

// פונקציית עזר לטיפול בשגיאות של C API
void print_mysql_error(MYSQL* conn, const std::string& message) {
    std::cerr << message << ": " << mysql_error(conn) << std::endl;
}

std::vector<Sale> fetchSalesFromDatabase(MYSQL* conn) {
    std::vector<Sale> sales;

    if (conn == NULL) {
        std::cerr << "Database connection is NULL." << std::endl;
        return sales;
    }

    // ודא שהסכמה BusinessDB נבחרה
    if (mysql_select_db(conn, "BusinessDB")) {
        print_mysql_error(conn, "Failed to select BusinessDB schema");
        return sales;
    }

    MYSQL_RES* res = NULL; // אובייקט תוצאות
    MYSQL_ROW row;         // שורה בתוצאות

    const char* query = "SELECT date, product_id, customer_id, quantity, price_per_unit, total_revenue FROM Sale";

    if (mysql_query(conn, query)) {
        print_mysql_error(conn, "Failed to execute query for sales");
        return sales;
    }

    res = mysql_store_result(conn); // אחסון התוצאות בזיכרון הלקוח
    if (res == NULL) {
        print_mysql_error(conn, "Failed to store result for sales");
        return sales;
    }

    // קריאת הנתונים מהתוצאות
    while ((row = mysql_fetch_row(res)) != NULL) {
        // ודא שמספר העמודות תואם לציפיות שלך
        if (mysql_num_fields(res) >= 6) {
            std::string date = row[0] ? row[0] : "";
            std::string productID = row[1] ? row[1] : "";
            std::string customerID = row[2] ? row[2] : "";
            int quantity = row[3] ? std::stoi(row[3]) : 0;
            double pricePerUnit = row[4] ? std::stod(row[4]) : 0.0;
            double totalRevenue = row[5] ? std::stod(row[5]) : 0.0;

            sales.push_back(Sale(date, productID, customerID, quantity, pricePerUnit, totalRevenue));
        }
    }

    mysql_free_result(res); // שחרור הזיכרון שהוקצה לתוצאות

    return sales;
}