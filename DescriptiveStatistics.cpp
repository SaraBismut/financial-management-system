#define NOMINMAX // מונע הגדרת המאקרו min ו-max מ-windows.h, חייב להיות בראש הקובץ

// בדיקה אם my_bool כבר הוגדר על ידי קובצי ה-header של MySQL
// אם לא, נגדיר אותו כ-char, זהו פתרון עוקף לבעיית 'my_bool' undeclared
#ifndef MY_BOOL_DEFINED
#define MY_BOOL_DEFINED
typedef char my_bool;
#endif

#include <iostream>
#include <vector>
#include <numeric>   // עבור std::accumulate
#include <algorithm> // עבור std::sort
#include <map>       // עבור mode
#include <cmath>     // עבור sqrt, pow
#include <iomanip>   // עבור std::fixed, std::setprecision
#include <sstream> // עבור std::stringstream

#include <mysql.h> // עבור C API
#include "db_config.h" // עבור getCAPIConnection()
#include <nlohmann/json.hpp> // עבור JSON

using namespace std;
using json = nlohmann::json;

// פונקציית עזר להדפסת שגיאות MySQL
// **שינוי: כל הודעות השגיאה עוברות ל-std::cerr**
void print_mysql_error_desc(MYSQL* conn, const std::string& message) {
    std::cerr << "MySQL Error: " << message << ": " << mysql_error(conn) << std::endl;
}

// פונקציות עזר לסטטיסטיקה תיאורית
double calculateMean(const vector<double>& data) {
    if (data.empty()) return 0;
    return accumulate(data.begin(), data.end(), 0.0) / data.size();
}

double calculateMedian(vector<double> data) { // מקבל עותק שניתן למיין
    if (data.empty()) return 0;
    sort(data.begin(), data.end());
    size_t n = data.size();
    if (n % 2 == 0) {
        return (data[n / 2 - 1] + data[n / 2]) / 2.0;
    } else {
        return data[n / 2];
    }
}

double calculateMode(const vector<double>& data) {
    if (data.empty()) return 0; // או לזרוק שגיאה/להחזיר אופציונלי
    map<double, int> counts;
    for (double val : data) {
        counts[val]++;
    }

    double mode_val = data[0]; // ברירת מחדל לאיבר הראשון
    int max_count = 0;
    bool has_mode = false;
    for (auto const& [val, count] : counts) {
        if (count > max_count) {
            max_count = count;
            mode_val = val;
            has_mode = true;
        }
    }
    // אם כל הערכים מופיעים פעם אחת, אין שכיח אמיתי (למעט הראשון)
    if (max_count == 1 && data.size() > 1) {
        return std::numeric_limits<double>::quiet_NaN(); // או ערך מיוחד אחר
    }
    return mode_val;
}

double calculateMin(const vector<double>& data) {
    if (data.empty()) return std::numeric_limits<double>::quiet_NaN();
    return *min_element(data.begin(), data.end());
}

double calculateMax(const vector<double>& data) {
    if (data.empty()) return std::numeric_limits<double>::quiet_NaN();
    return *max_element(data.begin(), data.end());
}

double calculateRange(const vector<double>& data) {
    if (data.empty()) return 0;
    return calculateMax(data) - calculateMin(data);
}

double calculateVariance(const vector<double>& data, double mean_val) {
    if (data.empty() || data.size() == 1) return 0; // וריאנס לא מוגדר עבור מערך עם איבר אחד
    double sum_sq_diff = 0;
    for (double val : data) {
        sum_sq_diff += pow(val - mean_val, 2);
    }
    return sum_sq_diff / (data.size() - 1); // מדגם וריאנס (N-1)
}

double calculateStandardDeviation(const vector<double>& data, double mean_val) {
    return sqrt(calculateVariance(data, mean_val));
}

// פונקציית עזר לחישוב אחוזון (Q1, Q3)
double calculatePercentile(vector<double> data, double p) {
    if (data.empty()) return std::numeric_limits<double>::quiet_NaN();
    sort(data.begin(), data.end());
    int n = data.size();
    double index = (n - 1) * (p / 100.0);
    int lower = floor(index);
    int upper = ceil(index);

    if (lower == upper) {
        return data[lower];
    } else {
        return data[lower] + (data[upper] - data[lower]) * (index - lower);
    }
}

double calculateInterquartileRange(const vector<double>& data) {
    if (data.empty()) return 0;
    vector<double> sorted_data = data;
    sort(sorted_data.begin(), sorted_data.end());
    double q1 = calculatePercentile(sorted_data, 25);
    double q3 = calculatePercentile(sorted_data, 75);
    return q3 - q1;
}

// פונקציה ראשית לביצוע סטטיסטיקה תיאורית
// **שינוי: הוספת columnName כפרמטר**
json performDescriptiveStatistics(MYSQL* conn, const std::string& tableName, const std::string& columnName) {
    json result_json;
    result_json["analysis_type"] = "descriptive_statistics";
    result_json["table_name"] = tableName;
    result_json["column_name"] = columnName;

    if (!conn) {
        result_json["error"] = "Database connection is null.";
        std::cerr << "Error: Database connection is null." << std::endl;
        return result_json;
    }

    // בניית שאילתת SQL לטעינת נתונים מספריים מהעמודה הספציפית
    // **שינוי: שימוש ב-columnName בשאילתה**
    std::string query_string = "SELECT " + columnName + " FROM " + tableName + " WHERE " + columnName + " IS NOT NULL AND " + columnName + " REGEXP '^[0-9]+(\\\\.[0-9]+)?$';";
    
    MYSQL_RES* res = NULL;
    MYSQL_ROW row;
    std::vector<double> data;

    if (mysql_query(conn, query_string.c_str())) {
        print_mysql_error_desc(conn, "Failed to query for descriptive statistics on " + tableName + "." + columnName);
        result_json["error"] = "Failed to query data: " + std::string(mysql_error(conn));
        return result_json;
    }

    res = mysql_store_result(conn);
    if (!res) {
        print_mysql_error_desc(conn, "Failed to store result for " + tableName + "." + columnName);
        result_json["error"] = "Failed to retrieve data: " + std::string(mysql_error(conn));
        return result_json;
    }

    // טעינת הנתונים ל-vector
    while ((row = mysql_fetch_row(res))) {
        if (row[0]) { // וודא שהתא אינו NULL
            try {
                data.push_back(std::stod(row[0]));
            } catch (const std::exception& e) {
                // לוג שגיאות המרה, אך אל תעצור את התהליך
                std::cerr << "Warning: Could not convert value '" << row[0] << "' from " << tableName << "." << columnName << " to double. Skipping. Error: " << e.what() << std::endl;
            }
        }
    }
    mysql_free_result(res);

    if (data.empty()) {
        result_json["error"] = "No numeric data available for " + tableName + "." + columnName + " after filtering.";
        std::cerr << "Error: " << result_json["error"] << std::endl;
        return result_json;
    }

    // חישוב והוספת מדדים סטטיסטיים ל-JSON
    result_json["count"] = static_cast<int>(data.size()); // Cast size_t to int for JSON output
    double mean_val = calculateMean(data);
    result_json["mean"] = mean_val;
    result_json["median"] = calculateMedian(data);
    result_json["mode"] = calculateMode(data);
    result_json["min"] = calculateMin(data);
    result_json["max"] = calculateMax(data);
    result_json["range"] = calculateRange(data);
    result_json["q1"] = calculatePercentile(data, 25);
    result_json["q2"] = calculatePercentile(data, 50); // Median
    result_json["q3"] = calculatePercentile(data, 75);
    result_json["iqr"] = calculateInterquartileRange(data);
    result_json["variance"] = calculateVariance(data, mean_val);
    result_json["std_dev"] = calculateStandardDeviation(data, mean_val);

    return result_json;
}