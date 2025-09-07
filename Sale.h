#ifndef SALE_H
#define SALE_H

#include <string>
#include <stdexcept> // עבור std::stoi, std::stod
#include <iostream>  // עבור cerr

// --- Sale struct ---
// מבנה לייצוג נתוני מכירה
struct Sale {
    std::string date;
    std::string productID;
    std::string customerID;
    int quantity;
    double pricePerUnit;
    double totalRevenue;

    Sale() : quantity(0), pricePerUnit(0.0), totalRevenue(0.0) {}

    Sale(const std::string& d, const std::string& pid, const std::string& cid,
         int q, double ppu, double tr)
        : date(d), productID(pid), customerID(cid), quantity(q),
          pricePerUnit(ppu), totalRevenue(tr) {}

    // פונקציית עזר להוצאת מספר חודש מתוך תאריך (לצורך רגרסיה לינארית)
    // נניח פורמט 'YYYY-MM-DD'
    // ממירה את התאריך למספר סריאלי של חודשים יחסית לינואר 2000 (חודש 0)
    int getMonthNumber() const {
        if (date.length() < 7) { // ודא שיש מספיק תווים לשנה וחודש
            // std::cerr << "Warning: Invalid date format for getMonthNumber: " << date << std::endl;
            return 0; // או לזרוק חריגה
        }
        try {
            int year = std::stoi(date.substr(0, 4));
            int month = std::stoi(date.substr(5, 2));
            
            return (year - 2000) * 12 + (month - 1); // חודש 0 = ינואר 2000
        } catch (const std::exception& e) {
            std::cerr << "Error parsing date string in getMonthNumber: " << date << " - " << e.what() << std::endl;
            return 0;
        }
    }
};

#endif // SALE_H