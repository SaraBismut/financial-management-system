#define NOMINMAX
#include <iostream>
#include <vector>
#include <cmath>
#include <numeric>     // עבור std::accumulate
#include <algorithm>   // עבור std::sort (if needed)
#include <map>         // עבור category-based tests
#include <iomanip>     // עבור std::fixed, std::setprecision
#include <sstream>     // עבור stringstream לפירוק קטגוריות
#include <limits>      // עבור numeric_limits

#include <mysql.h>     // עבור C API
#include "db_config.h" // עבור getCAPIConnection()
#include <nlohmann/json.hpp> // עבור JSON

// --- הוספות עבור Boost.Math ---
#include <boost/math/distributions/students_t.hpp>
#include <boost/math/distributions/normal.hpp>
#include <boost/math/distributions/fisher_f.hpp>
// #include <boost/math/special_functions/complement.hpp> // שורה זו כבר לא נחוצה

using namespace std;
using json = nlohmann::json;

double calculateMean(const std::vector<double>& data);
double calculateVariance(const std::vector<double>& data, double mean);

// --- פונקציית עזר להדפסת שגיאות MySQL ---
void print_mysql_error_ht(MYSQL* conn, const std::string& message) {
    std::cerr << message << ": " << mysql_error(conn) << std::endl;
}


//סטיית תקן
double calculateStdDev(const vector<double>& data, double mean) {
    double sum = 0.0;
    if (data.empty()) return 0.0;
    // אם מחושבת סטיית תקן לאוכלוסייה, החלוקה היא ב-data.size()
    // אם למדגם, אז ב-data.size() - 1. כאן נניח לאוכלוסייה, לפי הקוד שהבאת.
    for (double value : data) sum += pow(value - mean, 2);
    return sqrt(sum / data.size());
}


// --- פונקציות מבחנים סטטיסטיים (ללא חישוב P-value ישיר) ---

// T-Test בין שתי קבוצות (Welch's t-test, לא מניח שונויות שוות)
double performTTest(const vector<double>& group1, const vector<double>& group2, double& df_out) {
    if (group1.empty() || group2.empty()) {
        df_out = 0.0;
        return 0.0;
    }

    double mean1 = calculateMean(group1);
    double mean2 = calculateMean(group2);
    double var1 = calculateVariance(group1, mean1);
    double var2 = calculateVariance(group2, mean2);

    double n1 = group1.size();
    double n2 = group2.size();

    double numerator = mean1 - mean2;
    double denominator_sq = (var1 / n1) + (var2 / n2);
    if (denominator_sq == 0) {
        df_out = 0.0;
        return 0.0;
    }
    double denominator = sqrt(denominator_sq);

    // חישוב דרגות חופש עבור Welch's t-test
    df_out = std::pow((var1 / n1) + (var2 / n2), 2) /
             ((std::pow(var1 / n1, 2) / (n1 - 1)) + (std::pow(var2 / n2, 2) / (n2 - 1)));

    return numerator / denominator;
}

// Z-Test (השוואת מדגם לממוצע אוכלוסייה ידוע)
double performZTest(const vector<double>& sample, double populationMean, double populationStdDev) {
    if (sample.empty() || populationStdDev == 0) return 0.0;
    double sampleMean = calculateMean(sample);
    return (sampleMean - populationMean) / (populationStdDev / sqrt(sample.size()));
}

// F-Test (לבדיקת שוויון שונויות בין שתי קבוצות)
// מחזירה F-statistic ואת דרגות החופש ב-df1_out, df2_out
double performFTest(const vector<double>& group1, const vector<double>& group2, double& df1_out, double& df2_out) {
    if (group1.size() < 2 || group2.size() < 2) {
        df1_out = 0.0;
        df2_out = 0.0;
        return 0.0;
    }
    double var1 = calculateVariance(group1, calculateMean(group1));
    double var2 = calculateVariance(group2, calculateMean(group2));

    if (var1 == 0 && var2 == 0) {
        df1_out = group1.size() - 1;
        df2_out = group2.size() - 1;
        return 1.0;
    }
    if (var2 == 0) { // אם שונות 2 היא 0, אך שונות 1 לא, ה-F יהיה אינסוף.
        df1_out = group1.size() - 1;
        df2_out = group2.size() - 1;
        return var1 > 0 ? numeric_limits<double>::infinity() : 0.0;
    }
    if (var1 == 0) { // אם שונות 1 היא 0, אך שונות 2 לא, ה-F יהיה אפס.
        df1_out = group1.size() - 1;
        df2_out = group2.size() - 1;
        return 0.0;
    }

    // convention: F = larger_variance / smaller_variance
    if (var1 >= var2) {
        df1_out = group1.size() - 1;
        df2_out = group2.size() - 1;
        return var1 / var2;
    } else {
        df1_out = group2.size() - 1;
        df2_out = group1.size() - 1;
        return var2 / var1;
    }
}

// ANOVA (ניתוח שונות - השוואת ממוצעים של שלוש קבוצות או יותר)
// מחזירה F-statistic ואת דרגות החופש ב-df1_out, df2_out.
double performANOVA(const vector<vector<double>>& groups, double& df1_out, double& df2_out) {
    df1_out = 0.0;
    df2_out = 0.0;

    if (groups.empty()) return 0.0;
    int k = groups.size(); // מספר קבוצות
    int N = 0;             // סך כל התצפיות
    double grandMean = 0.0;

    // חישוב ממוצע כולל וסך כל התצפיות
    for (const auto& group : groups) {
        if (group.empty()) {
            // אם קבוצה ריקה, אי אפשר לבצע ANOVA כראוי.
            return 0.0; // או לזרוק שגיאה
        }
        grandMean += calculateMean(group) * group.size();
        N += group.size();
    }
    if (N == 0 || k <= 1) return 0.0; // ANOVA דורש לפחות 2 קבוצות ולא 0 תצפיות

    grandMean /= N;

    // חישוב Sum of Squares Between (SSB) - שונות בין קבוצות
    double ssBetween = 0.0;
    for (const auto& group : groups) {
        ssBetween += group.size() * pow(calculateMean(group) - grandMean, 2);
    }

    // חישוב Sum of Squares Within (SSW) - שונות בתוך קבוצות
    double ssWithin = 0.0;
    for (const auto& group : groups) {
        double group_mean = calculateMean(group);
        for (double value : group) {
            ssWithin += pow(value - group_mean, 2);
        }
    }

    // חישוב Mean Square Between (MSB)
    double msBetween = (k > 1) ? ssBetween / (k - 1) : 0.0;

    // חישוב Mean Square Within (MSW)
    double msWithin = (N - k > 0) ? ssWithin / (N - k) : 0.0;

    df1_out = k - 1;
    df2_out = N - k;

    if (msWithin == 0) return (msBetween == 0) ? 1.0 : numeric_limits<double>::infinity();

    return msBetween / msWithin;
}

// --- פונקציות חישוב P-Value באמצעות Boost.Math ---
double calculatePValueT(double t_stat, double df) {
    if (df <= 0) return 1.0; // דרגות חופש לא חוקיות
    boost::math::students_t dist(df);
    // עבור מבחן דו-צדדי: 2 * (1 - CDF(abs(t_stat)))
    return 2.0 * (1.0 - boost::math::cdf(dist, std::abs(t_stat)));
}

double calculatePValueZ(double z_stat) {
    boost::math::normal dist(0.0, 1.0); // התפלגות נורמלית סטנדרטית
    // עבור מבחן דו-צדדי: 2 * (1 - CDF(abs(z_stat)))
    return 2.0 * (1.0 - boost::math::cdf(dist, std::abs(z_stat)));
}

double calculatePValueF(double f_stat, double df1, double df2) {
    if (df1 <= 0 || df2 <= 0) return 1.0; // דרגות חופש לא חוקיות
    boost::math::fisher_f dist(df1, df2);
    // מכיוון ש-performFTest תמיד מחזיר F>=1, נשתמש ב-1-cdf.
    // אם זו בדיקה דו-צדדית כללית, יש צורך בזהירות (אבל כאן זה נשאר 1-cdf)
    return 1.0 - boost::math::cdf(dist, f_stat);
}

// --- פונקציה כללית להבאת נתונים מ-MySQL באמצעות C API ---
vector<double> getDataFromDB_HT(MYSQL* conn, const string& query) {
    vector<double> data;
    MYSQL_RES* res = NULL;
    MYSQL_ROW row;

    if (mysql_query(conn, query.c_str())) {
        print_mysql_error_ht(conn, "Failed to execute query: " + query);
        return data;
    }

    res = mysql_store_result(conn);
    if (res == NULL) {
        print_mysql_error_ht(conn, "Failed to store result for query: " + query);
        return data;
    }

    while ((row = mysql_fetch_row(res)) != NULL) {
        if (row[0]) {
            try {
                data.push_back(stod(row[0]));
            } catch (const std::exception& e) {
                cerr << "Error converting string to double: " << row[0] << " - " << e.what() << endl;
            }
        }
    }
    mysql_free_result(res);
    return data;
}

// --- פונקציה ראשית לביצוע בדיקות השערות ---
json performHypothesisTesting(MYSQL* conn, const std::string& testType, const map<string, string>& params) {
    json result_json;
    result_json["test_type"] = testType;
    result_json["status"] = "failed"; // ברירת מחדל

    // בדיקת תקינות חיבור למסד הנתונים
    if (!conn || mysql_ping(conn)) {
        result_json["error"] = "Database connection is not valid or lost.";
        return result_json;
    }

    // בחירת סכמת BusinessDB
    if (mysql_select_db(conn, "BusinessDB") != 0) {
        print_mysql_error_ht(conn, "Failed to select BusinessDB schema");
        result_json["error"] = "Failed to select BusinessDB schema.";
        return result_json;
    }

    // קבלת רמת מובהקות alpha (ברירת מחדל 0.05)
    double alpha = 0.05;
    auto it_alpha = params.find("alpha");
    if (it_alpha != params.end()) {
        try {
            alpha = std::stod(it_alpha->second);
        } catch (...) {
            // אם יש שגיאה בקלט, נשאר בברירת מחדל 0.05
        }
    }
    result_json["alpha"] = alpha; // הוספת אלפא לתוצאה

    if (testType == "t-test-sales-categories") {
        // השערה: האם יש הבדל מובהק בסך ההכנסות בין שתי קטגוריות מוצרים?
        string category1 = params.at("category1");
        string category2 = params.at("category2");

        result_json["description"] = "Comparing average total revenue between product categories '" + category1 + "' and '" + category2 + "'";
        result_json["null_hypothesis"] = "The average total revenue for products in category '" + category1 + "' is equal to that of category '" + category2 + "'.";
        result_json["alternative_hypothesis"] = "The average total revenue for products in category '" + category1 + "' is NOT equal to that of category '" + category2 + "'.";

        vector<double> group1_sales = getDataFromDB_HT(conn,
            "SELECT S.total_revenue FROM Sale S JOIN Product P ON S.product_id = P.product_id WHERE P.category = '" + category1 + "'");
        vector<double> group2_sales = getDataFromDB_HT(conn,
            "SELECT S.total_revenue FROM Sale S JOIN Product P ON S.product_id = P.product_id WHERE P.category = '" + category2 + "'");

        if (group1_sales.size() < 2 || group2_sales.size() < 2) {
            result_json["error"] = "Not enough data for t-test. Each category must have at least 2 sales records.";
            return result_json;
        }

        double df_t; // דרגות חופש עבור מבחן T
        double t_stat = performTTest(group1_sales, group2_sales, df_t);
        double p_value = calculatePValueT(t_stat, df_t);
        bool reject_null = (p_value < alpha);

        result_json["t_statistic"] = t_stat;
        result_json["degrees_of_freedom"] = df_t;
        result_json["p_value"] = p_value;
        result_json["reject_null"] = reject_null;
        result_json["mean_category1"] = calculateMean(group1_sales);
        result_json["mean_category2"] = calculateMean(group2_sales);
        result_json["status"] = "success";

    } else if (testType == "z-test-customer-loyalty") {
        int loyalCustomerThreshold = stoi(params.at("loyal_threshold"));

        // קבלת ממוצע וסטיית תקן של כל הלקוחות (האוכלוסייה הכללית) מתוך DB
        // תחילה, נאסוף את כל כמויות הרכישות עבור כל הלקוחות.
        vector<double> all_customer_purchase_counts_raw = getDataFromDB_HT(conn,
            "SELECT COUNT(S.sale_id) FROM Sale S GROUP BY S.customer_id");

        if (all_customer_purchase_counts_raw.empty()) {
            result_json["error"] = "No customer purchase data found to establish population parameters.";
            return result_json;
        }

        double populationMeanPurchaseCount = calculateMean(all_customer_purchase_counts_raw);
        double populationStdDevPurchaseCount = calculateStdDev(all_customer_purchase_counts_raw, populationMeanPurchaseCount);

        result_json["description"] = "Comparing average purchase count of loyal customers (>= " + to_string(loyalCustomerThreshold) + ") against overall customer population mean.";
        result_json["null_hypothesis"] = "The average purchase count of loyal customers is equal to the population average (" + to_string(populationMeanPurchaseCount) + ").";
        result_json["alternative_hypothesis"] = "The average purchase count of loyal customers is NOT equal to the population average (" + to_string(populationMeanPurchaseCount) + ").";

        vector<double> loyal_customer_purchase_counts = getDataFromDB_HT(conn,
            "SELECT COUNT(S.sale_id) FROM Sale S GROUP BY S.customer_id HAVING COUNT(S.sale_id) >= " + to_string(loyalCustomerThreshold));

        if (loyal_customer_purchase_counts.empty()) {
            result_json["error"] = "No loyal customer data found based on the threshold.";
            return result_json;
        }

        // וודא שסטיית תקן האוכלוסייה אינה אפס כדי למנוע חלוקה באפס
        if (populationStdDevPurchaseCount == 0) {
            result_json["error"] = "Population standard deviation is zero, cannot perform Z-test.";
            return result_json;
        }

        double z_stat = performZTest(loyal_customer_purchase_counts, populationMeanPurchaseCount, populationStdDevPurchaseCount);
        double p_value = calculatePValueZ(z_stat);
        bool reject_null = (p_value < alpha);

        result_json["z_statistic"] = z_stat;
        result_json["p_value"] = p_value;
        result_json["reject_null"] = reject_null;
        result_json["sample_mean"] = calculateMean(loyal_customer_purchase_counts);
        result_json["population_mean"] = populationMeanPurchaseCount;
        result_json["population_stddev"] = populationStdDevPurchaseCount;
        result_json["status"] = "success";

    } else if (testType == "anova-product-category-revenue") {
        // השערה: האם יש הבדל מובהק בסך ההכנסות בין שלוש קטגוריות מוצרים או יותר?
        string categories_str = params.at("categories");
        vector<string> categories;
        string current_cat;
        stringstream ss(categories_str);
        while(getline(ss, current_cat, ',')) {
            categories.push_back(current_cat);
        }

        if (categories.size() < 2) {
            result_json["error"] = "ANOVA requires at least two categories.";
            return result_json;
        }

        result_json["description"] = "Comparing average total revenue across multiple product categories.";
        result_json["null_hypothesis"] = "The average total revenue is the same across all specified product categories.";
        result_json["alternative_hypothesis"] = "At least one product category has a different average total revenue.";

        vector<vector<double>> groups_data;
        json category_means;

        for (const string& category : categories) {
            vector<double> category_sales = getDataFromDB_HT(conn,
                "SELECT S.total_revenue FROM Sale S JOIN Product P ON S.product_id = P.product_id WHERE P.category = '" + category + "'");

            if (category_sales.empty()) {
                cerr << "Warning: No sales data for category '" << category << "'. Skipping this category for ANOVA." << endl;
                continue;
            }
            groups_data.push_back(category_sales);
            category_means[category] = calculateMean(category_sales);
        }

        if (groups_data.size() < 2) {
            result_json["error"] = "Not enough valid categories with data for ANOVA. Need at least 2 categories with data.";
            return result_json;
        }

        double df1_anova, df2_anova; // דרגות חופש עבור ANOVA
        double f_stat = performANOVA(groups_data, df1_anova, df2_anova);
        double p_value = calculatePValueF(f_stat, df1_anova, df2_anova);
        bool reject_null = (p_value < alpha);

        result_json["f_statistic"] = f_stat;
        result_json["df1"] = df1_anova;
        result_json["df2"] = df2_anova;
        result_json["p_value"] = p_value;
        result_json["reject_null"] = reject_null;
        result_json["category_means"] = category_means;
        result_json["status"] = "success";

    } else if (testType == "f-test-payment-method-variances") {
        // השערה: האם השונות של סכומי ההוצאות שווה בין שיטות תשלום שונות?
        // כאן הפרמטרים הם group1_name ו-group2_name שמגיעים מה-frontend
        string group1_name = params.at("group1_name");
        string group2_name = params.at("group2_name");

        result_json["description"] = "Comparing variance of expense amounts between payment methods '" + group1_name + "' and '" + group2_name + "'.";
        result_json["null_hypothesis"] = "The variance of expense amounts for '" + group1_name + "' is equal to that of '" + group2_name + "'.";
        result_json["alternative_hypothesis"] = "The variance of expense amounts for '" + group1_name + "' is NOT equal to that of '" + group2_name + "'.";


        vector<double> group1_exp = getDataFromDB_HT(conn, "SELECT amount FROM Expense WHERE payment_method = '" + group1_name + "'");
        vector<double> group2_exp = getDataFromDB_HT(conn, "SELECT amount FROM Expense WHERE payment_method = '" + group2_name + "'");

        if (group1_exp.size() < 2 || group2_exp.size() < 2) {
            result_json["error"] = "Not enough data for F-test. Each group must have at least 2 expense records.";
            return result_json;
        }

        double df1_f, df2_f; // דרגות חופש עבור מבחן F
        double f_stat = performFTest(group1_exp, group2_exp, df1_f, df2_f);
        double p_value = calculatePValueF(f_stat, df1_f, df2_f);
        bool reject_null = (p_value < alpha);

        result_json["f_statistic"] = f_stat;
        result_json["df1"] = df1_f;
        result_json["df2"] = df2_f;
        result_json["p_value"] = p_value;
        result_json["reject_null"] = reject_null;
        result_json["variance_group1"] = calculateVariance(group1_exp, calculateMean(group1_exp));
        result_json["variance_group2"] = calculateVariance(group2_exp, calculateMean(group2_exp));
        result_json["status"] = "success";

    } else {
        result_json["error"] = "Invalid or unsupported hypothesis test type: " + testType;
    }

    return result_json;
}