#ifndef DB_CONFIG_H
#define DB_CONFIG_H

#include <iostream>
#include <string>
// נתיב לקובץ הכותרת של ה-C API - ייתכן שתצטרך להתאים זאת לסביבתך
#include <mysql.h> // ב-Linux/macOS זה בדרך כלל מספיק. ב-Windows, הנתיב המלא כפי שצוין מקודם: "C:/Program Files/MySQL/MySQL Server 8.0/include/mysql.h"

// הצהרה על פונקציית החיבור באמצעות ה-C API
MYSQL* getCAPIConnection(); // פונקציה שתחזיר מצביע לחיבור C API

// פונקציות העזר שלך
std::string cleanString1(const std::string& input);
void debugPrintHex(const std::string& str);

#endif // DB_CONFIG_H