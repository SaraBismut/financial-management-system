#ifndef DATABASE_UTILS_H
#define DATABASE_UTILS_H

#include <vector>
#include <string>
#include <mysql.h> // נכלול את זה כאן גם מכיוון שהפונקציות יקבלו MYSQL*

// נגדיר את מבנה Sale כאן או בקובץ נפרד אם הוא משמש ביותר מקובץ אחד.
// לצורך הדוגמה, נגדיר אותו כאן.
struct Sale {
    std::string date;
    std::string product_id;
    std::string customer_id;
    int quantity;
    double price_per_unit;
    double total_revenue;
    // אם יש פרמטרים נוספים בטבלת Sale, הוסף אותם כאן

    Sale(std::string d, std::string pid, std::string cid, int q, double ppu, double tr)
        : date(d), product_id(pid), customer_id(cid), quantity(q), price_per_unit(ppu), total_revenue(tr) {}
};

// הצהרה על פונקציית הבאת הנתונים
std::vector<Sale> fetchSalesFromDatabase(MYSQL* conn); // מקבלת חיבור C API

#endif // DATABASE_UTILS_H