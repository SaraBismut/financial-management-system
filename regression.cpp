#define NOMINMAX
#include <iostream>
#include <vector>
#include <numeric>     // עבור std::accumulate
#include <cmath>       // עבור pow, exp, sqrt
#include <algorithm>   // עבור std::sort, std::random_shuffle
#include <iomanip>     // עבור std::fixed, std::setprecision
#include <sstream>     // עבור stringstream
#include <random>      // עבור std::default_random_engine, std::shuffle
#include <limits>

#include <mysql.h>             // עבור C API
#include "db_config.h"         // עבור getCAPIConnection()
#include "Sale.h"              // עבור Sale struct
#include <nlohmann/json.hpp>   // עבור JSON


#include <Eigen/Dense>         // עבור מטריצות ופעולות אלגברה לינארית

using namespace std;
using json = nlohmann::json;

// --- פונקציית עזר להדפסת שגיאות MySQL ---
void print_mysql_error_reg(MYSQL* conn, const std::string& message) {
    std::cerr << message << ": " << mysql_error(conn) << std::endl;
}

// --- פונקציה להבאת נתוני מכירות מה-DB ---
// טיפול בנתונים חסרים: פשוט מתעלם משורות עם נתונים לא תקינים (באמצעות try-catch)
vector<Sale> fetchSalesForRegression(MYSQL* conn) {
    vector<Sale> sales;
    MYSQL_RES* res = NULL;
    MYSQL_ROW row;

    if (mysql_select_db(conn, "BusinessDB")) {
        print_mysql_error_reg(conn, "Failed to select BusinessDB schema for regression");
        return sales;
    }

    const char* query = "SELECT date, product_id, customer_id, quantity, price_per_unit, total_revenue FROM Sale ORDER BY date";

    if (mysql_query(conn, query)) {
        print_mysql_error_reg(conn, "Failed to execute query for sales in regression");
        return sales;
    }

    res = mysql_store_result(conn);
    if (res == NULL) {
        print_mysql_error_reg(conn, "Failed to store result for sales in regression");
        return sales;
    }

    while ((row = mysql_fetch_row(res)) != NULL) {
        if (mysql_num_fields(res) >= 6) { 
            try {
                // בדיקה אם השדות אינם NULL
                if (!row[0] || !row[1] || !row[2] || !row[3] || !row[4] || !row[5]) {
                    // ניתן לדלג על שורות עם NULL או לטפל בהן אחרת
                    continue; 
                }
                sales.emplace_back(
                    row[0], // date
                    row[1], // product_id
                    row[2], // customer_id
                    stoi(row[3]), // quantity
                    stod(row[4]), // price_per_unit
                    stod(row[5])  // total_revenue
                );
            } catch (const std::exception& e) {
                cerr << "Error parsing sale data, skipping row: " << e.what() << endl;
            }
        }
    }
    mysql_free_result(res);
    return sales;
}

// --- פונקציות עזר לאימות מודל ---

// חלוקת נתונים לסט אימון וסט בדיקה
template<typename T>
void trainTestSplit(const std::vector<T>& data, double test_size,
                    std::vector<T>& train_set, std::vector<T>& test_set) {
    std::vector<T> shuffled_data = data;
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(shuffled_data.begin(), shuffled_data.end(), g);

    int num_test_samples = static_cast<int>(shuffled_data.size() * test_size);
    
    test_set.assign(shuffled_data.begin(), shuffled_data.begin() + num_test_samples);
    train_set.assign(shuffled_data.begin() + num_test_samples, shuffled_data.end());
}

// מדד ביצועים: RMSE (Root Mean Squared Error)
double calculateRMSE(const Eigen::VectorXd& predictions, const Eigen::VectorXd& actuals) {
    if (predictions.rows() != actuals.rows() || predictions.rows() == 0) {
        return -1.0; // שגיאה או אין נתונים
    }
    Eigen::VectorXd errors = predictions - actuals;
    double rmse = sqrt(errors.array().square().sum() / predictions.rows());
    return rmse;
}

// מדד ביצועים: R-squared (מקדם ההתאמה)
double calculateR2(const Eigen::VectorXd& predictions, const Eigen::VectorXd& actuals) {
    if (predictions.rows() != actuals.rows() || predictions.rows() == 0) {
        return -1.0;
    }
    double mean_actual = actuals.mean();
    double ss_total = (actuals.array() - mean_actual).square().sum(); // סכום ריבועי סטיות מהממוצע
    Eigen::VectorXd residuals = actuals - predictions;
    double ss_residual = residuals.array().square().sum(); // סכום ריבועי השאריות

    if (ss_total == 0) { // למנוע חלוקה באפס אם כל ערכי ה-actual זהים
        return (ss_residual == 0) ? 1.0 : 0.0;
    }
    return 1.0 - (ss_residual / ss_total);
}

// מדד ביצועים: Accuracy עבור רגרסיה לוגיסטית (עבור סיווג בינארי)
double calculateAccuracy(const Eigen::VectorXd& predictions_prob, const Eigen::VectorXd& actuals, double threshold = 0.5) {
    if (predictions_prob.rows() != actuals.rows() || predictions_prob.rows() == 0) {
        return -1.0;
    }
    int correct_predictions = 0;
    for (int i = 0; i < predictions_prob.rows(); ++i) {
        int predicted_class = (predictions_prob(i) >= threshold) ? 1 : 0;
        if (predicted_class == actuals(i)) {
            correct_predictions++;
        }
    }
    return static_cast<double>(correct_predictions) / predictions_prob.rows();
}


// --- רגרסיה לינארית פשוטה (משתנה אחד) ---
json linearRegression(MYSQL* conn) {
    json result_json;
    vector<Sale> all_sales = fetchSalesForRegression(conn);

    if (all_sales.empty()) {
        result_json["error"] = "No sales data found for linear regression.";
        return result_json;
    }

    vector<Sale> train_sales, test_sales;
    trainTestSplit(all_sales, 0.2, train_sales, test_sales); // 80% אימון, 20% בדיקה

    if (train_sales.size() < 2) {
        result_json["error"] = "Not enough training data points for linear regression.";
        return result_json;
    }

    vector<int> train_months;
    vector<double> train_revenues;
    for (const auto& sale : train_sales) {
        train_months.push_back(sale.getMonthNumber());
        train_revenues.push_back(sale.totalRevenue);
    }

    double sumX = accumulate(train_months.begin(), train_months.end(), 0.0);
    double sumY = accumulate(train_revenues.begin(), train_revenues.end(), 0.0);
    double meanX = sumX / train_months.size();
    double meanY = sumY / train_revenues.size();

    double numerator = 0.0;
    double denominator = 0.0;

    for (size_t i = 0; i < train_months.size(); ++i) {
        numerator += (train_months[i] - meanX) * (train_revenues[i] - meanY);
        denominator += pow(train_months[i] - meanX, 2);
    }

    double beta1 = (denominator == 0) ? 0 : numerator / denominator;
    double intercept = meanY - beta1 * meanX;

    result_json["type"] = "linear_regression";
    result_json["equation"] = "Y = " + to_string(intercept) + " + " + to_string(beta1) + "X (X = month number from 2000-01)";
    result_json["intercept"] = intercept;
    result_json["slope"] = beta1;

    // --- הערכת מודל על סט הבדיקה ---
    if (!test_sales.empty()) {
        Eigen::VectorXd actuals_test(test_sales.size());
        Eigen::VectorXd predictions_test(test_sales.size());

        for (size_t i = 0; i < test_sales.size(); ++i) {
            actuals_test(i) = test_sales[i].totalRevenue;
            predictions_test(i) = intercept + beta1 * test_sales[i].getMonthNumber();
        }

        result_json["evaluation"]["RMSE"] = calculateRMSE(predictions_test, actuals_test);
        result_json["evaluation"]["R_squared"] = calculateR2(predictions_test, actuals_test);
    } else {
        result_json["evaluation"]["message"] = "No test data available for evaluation.";
    }

    // חיזוי עבור חודש עתידי לדוגמה (יוני 2025)
    int futureMonth = (2025 - 2000) * 12 + (6 - 1); 
    double predicted_revenue = intercept + beta1 * futureMonth;
    result_json["prediction_june_2025"] = predicted_revenue;

    return result_json;
}

// --- רגרסיה לוגיסטית ---
// פונקציית סיגמואיד
double sigmoid(double z) {
    return 1.0 / (1.0 + exp(-z));
}

// ירידה בגרדיאנט (Gradient Descent) - עבור רגרסיה לוגיסטית
Eigen::VectorXd gradientDescentLogistic(const Eigen::MatrixXd& X, const Eigen::VectorXd& y, 
                                        Eigen::VectorXd theta, double learning_rate, int iterations, double tolerance = 1e-6) {
    int m = y.rows();
    //double prev_cost = numeric_limits<double>::max();
    double prev_cost = std::numeric_limits<double>::max();

    for (int i = 0; i < iterations; ++i) {
        Eigen::VectorXd h = (X * theta).array().unaryExpr([](double z){ return 1.0 / (1.0 + exp(-z)); }); // sigmoid
        Eigen::VectorXd error = h - y;
        Eigen::VectorXd gradient = (X.transpose() * error) / m;
        theta = theta - learning_rate * gradient;

        // חישוב עלות ובדיקת התכנסות
        Eigen::VectorXd cost_term1 = y.array() * h.array().log();
        Eigen::VectorXd cost_term2 = (1 - y.array()) * (1 - h.array()).log();
        double current_cost = (-1.0 / m) * (cost_term1.sum() + cost_term2.sum());

        if (abs(prev_cost - current_cost) < tolerance) {
            // cout << "Gradient Descent converged at iteration " << i << endl;
            break; 
        }
        prev_cost = current_cost;
    }
    return theta;
}

json logisticRegression(MYSQL* conn) {
    json result_json;
    vector<Sale> all_sales = fetchSalesForRegression(conn);

    if (all_sales.empty()) {
        result_json["error"] = "No sales data found for logistic regression.";
        return result_json;
    }


    // לצורך הדגמה: נשתמש ב-quantity כמשתנה בלתי תלוי ונחזה אם totalRevenue > 500
    // (Total Revenue יהיה כאן המשתנה הבלתי תלוי, וquantity המשתנה התלוי הבינארי)
    // נבנה מודל לחזות האם `totalRevenue` > `revenue_threshold` על בסיס `quantity`.
    double revenue_threshold = 500.0; 

    vector<Sale> train_sales, test_sales;
    trainTestSplit(all_sales, 0.2, train_sales, test_sales);

    if (train_sales.size() < 2) {
        result_json["error"] = "Not enough training data for logistic regression.";
        return result_json;
    }

    // בניית מטריצת X (עם עמודת קבוע - intercept) ווקטור y (התוצאה הבינארית)
    Eigen::MatrixXd X_train(train_sales.size(), 2);
    Eigen::VectorXd y_train(train_sales.size());

    for (size_t i = 0; i < train_sales.size(); ++i) {
        X_train(i, 0) = 1.0; // Intercept term
        X_train(i, 1) = train_sales[i].quantity; // משתנה בלתי תלוי: quantity
        y_train(i) = (train_sales[i].totalRevenue > revenue_threshold) ? 1 : 0; // משתנה תלוי: האם ההכנסה גדולה
    }

    Eigen::VectorXd theta = Eigen::VectorXd::Zero(2); // אתחול מקדמים לאפס
    double learning_rate = 0.001; // קצב למידה, ייתכן שצריך לכייל
    int iterations = 10000;       // מספר איטרציות, ייתכן שצריך לכייל

    theta = gradientDescentLogistic(X_train, y_train, theta, learning_rate, iterations);

    result_json["type"] = "logistic_regression";
    result_json["description"] = "Predict if totalRevenue > " + to_string(revenue_threshold) + " based on Quantity.";
    result_json["intercept"] = theta(0);
    result_json["coefficient_quantity"] = theta(1);
    
    // --- הערכת מודל על סט הבדיקה ---
    if (!test_sales.empty()) {
        Eigen::MatrixXd X_test(test_sales.size(), 2);
        Eigen::VectorXd y_test(test_sales.size());

        for (size_t i = 0; i < test_sales.size(); ++i) {
            X_test(i, 0) = 1.0;
            X_test(i, 1) = test_sales[i].quantity;
            y_test(i) = (test_sales[i].totalRevenue > revenue_threshold) ? 1 : 0;
        }
        
        Eigen::VectorXd predictions_prob_test = (X_test * theta).array().unaryExpr([](double z){ return 1.0 / (1.0 + exp(-z)); });
        result_json["evaluation"]["accuracy"] = calculateAccuracy(predictions_prob_test, y_test);
    } else {
        result_json["evaluation"]["message"] = "No test data available for evaluation.";
    }

    // לדוגמה: חיזוי הסתברות עבור quantity של 10
    int sample_quantity = 10;
    double log_odds_future = theta(0) + theta(1) * sample_quantity;
    double predicted_prob_future = sigmoid(log_odds_future);
    result_json["sample_prediction_prob_for_quantity_" + to_string(sample_quantity)] = predicted_prob_future;

    return result_json;
}


// --- רגרסיה לינארית מרובת משתנים (Multiple Linear Regression) ---
json multipleLinearRegression(MYSQL* conn) {
    json result_json;
    vector<Sale> all_sales = fetchSalesForRegression(conn);

    if (all_sales.empty()) {
        result_json["error"] = "No sales data found for multiple linear regression.";
        return result_json;
    }

    vector<Sale> train_sales, test_sales;
    trainTestSplit(all_sales, 0.2, train_sales, test_sales);

    if (train_sales.size() < 2) {
        result_json["error"] = "Not enough training data points for multiple linear regression.";
        return result_json;
    }

    // ננסה לחזות את totalRevenue (Y) לפי:
    // 1. monthNumber (X1)
    // 2. quantity (X2)
    // 3. pricePerUnit (X3)

    int num_train_samples = train_sales.size();
    int num_features = 3; 

    Eigen::MatrixXd X_train(num_train_samples, num_features + 1); // +1 עבור ה-intercept
    Eigen::VectorXd y_train(num_train_samples); 

    for (int i = 0; i < num_train_samples; ++i) {
        X_train(i, 0) = 1.0; // Intercept term
        X_train(i, 1) = train_sales[i].getMonthNumber();
        X_train(i, 2) = train_sales[i].quantity;
        X_train(i, 3) = train_sales[i].pricePerUnit;
        
        y_train(i) = train_sales[i].totalRevenue;
    }

    Eigen::VectorXd beta;
    try {
        beta = (X_train.transpose() * X_train).ldlt().solve(X_train.transpose() * y_train);
    } catch (const std::exception& e) {
        result_json["error"] = "Error in solving matrix for multiple linear regression: " + string(e.what());
        return result_json;
    }
    
    result_json["type"] = "multiple_linear_regression";
    result_json["equation"] = "Y = b0 + b1*Month + b2*Quantity + b3*PricePerUnit";
    result_json["intercept_b0"] = beta(0);
    result_json["coefficient_month_b1"] = beta(1);
    result_json["coefficient_quantity_b2"] = beta(2);
    result_json["coefficient_price_per_unit_b3"] = beta(3);

    // --- הערכת מודל על סט הבדיקה ---
    if (!test_sales.empty()) {
        int num_test_samples = test_sales.size();
        Eigen::MatrixXd X_test(num_test_samples, num_features + 1);
        Eigen::VectorXd actuals_test(num_test_samples);

        for (int i = 0; i < num_test_samples; ++i) {
            X_test(i, 0) = 1.0;
            X_test(i, 1) = test_sales[i].getMonthNumber();
            X_test(i, 2) = test_sales[i].quantity;
            X_test(i, 3) = test_sales[i].pricePerUnit;
            
            actuals_test(i) = test_sales[i].totalRevenue;
        }

        Eigen::VectorXd predictions_test = X_test * beta;
        result_json["evaluation"]["RMSE"] = calculateRMSE(predictions_test, actuals_test);
        result_json["evaluation"]["R_squared"] = calculateR2(predictions_test, actuals_test);
    } else {
        result_json["evaluation"]["message"] = "No test data available for evaluation.";
    }

    // חיזוי לדוגמה: עבור יוני 2025, כמות 100, מחיר ליחידה 50
    int future_month = (2025 - 2000) * 12 + (6 - 1); 
    int future_quantity = 100;
    double future_price_per_unit = 50.0;

    double predicted_revenue = beta(0) + beta(1) * future_month + 
                               beta(2) * future_quantity + beta(3) * future_price_per_unit;
    result_json["prediction_june_2025_example"] = predicted_revenue;

    return result_json;
}


// --- פונקציה ראשית המכילה את הלוגיקה של הפעלת הרגרסיה ---
json performRegression(MYSQL* conn, const std::string& regressionType) {
    if (!conn || mysql_ping(conn)) {
        return {{"error", "Database connection is not valid or lost."}};
    }
    
    if (mysql_select_db(conn, "BusinessDB") != 0) {
        print_mysql_error_reg(conn, "Failed to select BusinessDB schema");
        return {{"error", "Failed to select BusinessDB schema."}};
    }

    if (regressionType == "linear") {
        return linearRegression(conn);
    } else if (regressionType == "logistic") {
        return logisticRegression(conn);
    } else if (regressionType == "multiple_linear") { 
        return multipleLinearRegression(conn);
    } else {
        return {{"error", "Invalid regression type: " + regressionType}};
    }
}
