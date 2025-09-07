#include "db_config.h"
#include <iostream>
#include <memory>    // עבור std::unique_ptr אם נשתמש בו בעתיד או עבור סגירת חיבור
#include <algorithm>
#include <cctype>

// פונקציה שמנקה רווחים ודמויות לבנות מתחילת וסוף מחרוזת
std::string cleanString1(const std::string& input) {
    size_t start = input.find_first_not_of(" \t\r\n");
    size_t end = input.find_last_not_of(" \t\r\n");
    if (start == std::string::npos) return ""; // המחרוזת ריקה או מכילה רק רווחים
    return input.substr(start, end - start + 1);
}

// פונקציה להדפסת מחרוזת בפורמט הקסדצימלי לצורך דיבוג
void debugPrintHex(const std::string& str) {
    std::cerr << "Hex dump of string: "; // שינוי ל-cerr
    for (char c : str) {
        std::cerr << std::hex << std::uppercase << (int)(unsigned char)c << ' '; // שינוי ל-cerr
    }
    std::cerr << std::dec << std::endl; // חזרה למצב עשרוני, שינוי ל-cerr
}

// מימוש של פונקציית החיבור באמצעות ה-C API
MYSQL* getCAPIConnection() {
    std::string host_str = "localhost"; // שם המארח
    std::string user = "root";          // שם המשתמש
    std::string password = "ssab328!";  // סיסמה

    // *** שינוי: מדפיס ל-std::cerr במקום ל-std::cout ***
    std::cerr << "Attempting to connect to DB at host: '" << host_str << "' with user '" << user << "'" << std::endl;

    MYSQL* conn = mysql_init(NULL); // אתחול אובייקט החיבור של C API

    if (conn == NULL) {
        std::cerr << "mysql_init failed (C API)." << std::endl;
        return NULL;
    }

    // ניסיון חיבור לשרת ה-MySQL
    if (mysql_real_connect(conn, host_str.c_str(), user.c_str(), password.c_str(),
                             NULL, // אין מסד נתונים ספציפי בשלב זה (נבחר מאוחר יותר)
                             0, NULL, 0) == NULL) {
        std::cerr << "C API Connection error: " << mysql_error(conn) << std::endl;
        mysql_close(conn); // סגור את החיבור שנוצר לפני החזרה
        return NULL;
    }

    // *** שינוי: מדפיס ל-std::cerr במקום ל-std::cout ***
    std::cerr << "Connected successfully to MySQL server (C API)." << std::endl;
    return conn; // החזר מצביע לחיבור
}