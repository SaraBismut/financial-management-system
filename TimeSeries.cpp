#define NOMINMAX // מונע הגדרת המאקרו min ו-max מ-windows.h, חייב להיות בראש הקובץ

// בדיקה אם my_bool כבר הוגדר על ידי קובצי ה-header של MySQL
// אם לא, נגדיר אותו כ-char, זהו פתרון עוקף לבעיית 'my_bool' undeclared
#ifndef MY_BOOL_DEFINED
#define MY_BOOL_DEFINED
typedef char my_bool;
#endif

#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <cmath> // עבור std::sqrt
#include <limits> // עבור std::numeric_limits
#include <algorithm> // עבור std::max/min/transform
#include <numeric> // עבור std::accumulate
#include <iomanip> // עבור std::fixed, std::setprecision
#include <sstream> // עבור std::stringstream
#include <set> // עבור std::set

// סדר ההכללות של MySQL: נשמור רק את mysql.h
#include <mysql.h>
#include <nlohmann/json.hpp>
#include "db_config.h"
#include "Sale.h" // כלול את מבנה Sale, למרות שאנחנו עוברים לגישה גנרית יותר, ייתכן שתצטרך אותו למטרות אחרות

using json = nlohmann::json;

// פונקציות עזר קיימות
double calculateRMSE(const std::vector<double>& actual, const std::vector<double>& forecast) {
    if (actual.empty() || forecast.empty() || actual.size() != forecast.size()) {
        return std::numeric_limits<double>::max();
    }
    double sum_sq_err = 0.0;
    for (size_t i = 0; i < actual.size(); ++i) {
        sum_sq_err += std::pow(actual[i] - forecast[i], 2);
    }
    return std::sqrt(sum_sq_err / actual.size());
}

std::vector<double> calculateMovingAverage(const std::vector<double>& data, int windowSize) {
    if (data.empty() || windowSize <= 0 || windowSize > data.size()) {
        return {}; // החזר וקטור ריק במקרה של קלט לא תקין
    }

    std::vector<double> movingAverages;
    for (int i = 0; i <= static_cast<int>(data.size()) - windowSize; ++i) {
        double sum = 0.0;
        for (int j = 0; j < windowSize; ++j) {
            sum += data[i + j];
        }
        movingAverages.push_back(sum / windowSize);
    }
    return movingAverages;
}

// פונקציית Holt-Winters קיימת (נשארת ללא שינוי)
std::vector<double> calculateHoltWinters(const std::vector<double>& series,
    double alpha, double beta, double gamma, int season_length, int forecast_horizon) {
    if (series.empty()) {
        return {};
    }

    std::vector<double> level(series.size() + forecast_horizon);
    std::vector<double> trend(series.size() + forecast_horizon);
    std::vector<double> seasonal(series.size() + forecast_horizon);
    std::vector<double> forecast(forecast_horizon);

    // Initial values (simplified for this example)
    // You might need more sophisticated initialization, especially for seasonal
    level[0] = series[0];
    trend[0] = 0; // Or (series[1]-series[0]) / 2 if series.size() > 1
    for (int i = 0; i < season_length; ++i) {
        seasonal[i] = 0; // Initialize seasonal components to 0 or average of first season
    }

    // Actual Holt-Winters calculation
    for (size_t i = 0; i < series.size(); ++i) {
        double last_level = (i == 0) ? level[0] : level[i - 1];
        double last_trend = (i == 0) ? trend[0] : trend[i - 1];
        double last_seasonal = (i < season_length) ? seasonal[i] : seasonal[i - season_length];

        if (i == 0) {
            // Special handling for the first observation
            level[i] = alpha * series[i] + (1 - alpha) * (last_level + last_trend);
            trend[i] = beta * (level[i] - last_level) + (1 - beta) * last_trend;
            seasonal[i] = gamma * (series[i] - level[i]) + (1 - gamma) * last_seasonal;
        } else {
            // Multiplicative seasonal component
            // If data is additive, use: level[i] = alpha * (series[i] - last_seasonal) + (1 - alpha) * (last_level + last_trend);
            // And: seasonal[i] = gamma * (series[i] - level[i]) + (1 - gamma) * last_seasonal;
            // The provided Holt-Winters in the previous context implies multiplicative for seasonal adjustments
            double seasonal_factor = (i >= season_length) ? seasonal[i - season_length] : 1.0; // Default to 1 for non-seasonal
            if (seasonal_factor == 0) seasonal_factor = 1.0; // Avoid division by zero

            level[i] = alpha * (series[i] / seasonal_factor) + (1 - alpha) * (last_level + last_trend);
            trend[i] = beta * (level[i] - last_level) + (1 - beta) * last_trend;
            seasonal[i] = gamma * (series[i] / (last_level + last_trend)) + (1 - gamma) * seasonal_factor;
        }
    }

    // Forecast
    for (int i = 0; i < forecast_horizon; ++i) {
        int last_seasonal_idx = (series.size() + i) % season_length;
        if (last_seasonal_idx < 0) last_seasonal_idx += season_length; // Handle negative modulo

        forecast[i] = (level[series.size() - 1] + (i + 1) * trend[series.size() - 1]) * seasonal[last_seasonal_idx];
        // If data is additive, use: forecast[i] = level[series.size() - 1] + (i + 1) * trend[series.size() - 1] + seasonal[last_seasonal_idx];
    }

    return forecast;
}


// פונקציה לאחזור נתוני מכירות
// תוקן לאחזר נתונים מסוכמים לפי חודש ושנה מתוך שדה 'date'
std::vector<double> getSalesDataFromDatabase(MYSQL* conn, const std::string& analysisType, const std::map<std::string, std::string>& params) {
    std::vector<double> sales_data;
    MYSQL_RES* res;
    MYSQL_ROW row;

    std::string query;
    if (analysisType == "monthly_sales") {
        // שאילתה לאחזור סך מכירות לפי חודש ושנה
        // DATE_FORMAT(date, '%Y-%m') יקבץ לפי שנה וחודש
        query = "SELECT DATE_FORMAT(date, '%Y-%m') AS month, SUM(total_revenue) AS monthly_revenue "
                "FROM Sale "
                "GROUP BY month "
                "ORDER BY month ASC"; // חשוב לסדר לפי חודש עולה כדי שהסדרה תהיה כרונולוגית
    } else {
        // שאילתת ברירת מחדל או ספציפית לניתוחים אחרים (כמו ממוצע נע או הולט-ווינטרס)
        // כאן אנו מניחים ש-total_revenue הוא השדה הרלוונטי עבור ניתוחים אלו.
        // ייתכן שתצטרך להתאים זאת אם הנתונים צריכים להיות מסוכמים באופן שונה (לדוגמה, יומיים, שבועיים).
        query = "SELECT total_revenue FROM Sale ORDER BY date ASC";
    }

    if (mysql_query(conn, query.c_str())) {
        std::cerr << "MySQL Query Error (getSalesDataFromDatabase for " << analysisType << "): " << mysql_error(conn) << std::endl;
        return {};
    }

    res = mysql_store_result(conn);
    if (res == nullptr) {
        std::cerr << "MySQL Store Result Error (getSalesDataFromDatabase for " << analysisType << "): " << mysql_error(conn) << std::endl;
        return {};
    }

    int num_fields = mysql_num_fields(res);
    // עבור "monthly_sales", אנו מצפים לשתי עמודות: month (מחרוזת) ו-monthly_revenue (double)
    // עבור סוגים אחרים, אנו מצפים לעמודה אחת: total_revenue (double)

    while ((row = mysql_fetch_row(res))) {
        if (analysisType == "monthly_sales") {
            if (num_fields >= 2 && row[1]) { // לוודא שיש מספיק עמודות והערך לא NULL
                try {
                    sales_data.push_back(std::stod(row[1])); // העמודה השנייה (אינדקס 1) היא monthly_revenue
                } catch (const std::invalid_argument& ia) {
                    std::cerr << "Invalid argument for stod in monthly_sales: " << row[1] << " : " << ia.what() << std::endl;
                } catch (const std::out_of_range& oor) {
                    std::cerr << "Out of range for stod in monthly_sales: " << row[1] << " : " << oor.what() << std::endl;
                }
            }
        } else { // עבור moving_average, holt_winters
            if (num_fields >= 1 && row[0]) { // לוודא שיש מספיק עמודות והערך לא NULL
                try {
                    sales_data.push_back(std::stod(row[0])); // העמודה הראשונה (אינדקס 0) היא total_revenue
                } catch (const std::invalid_argument& ia) {
                    std::cerr << "Invalid argument for stod: " << row[0] << " : " << ia.what() << std::endl;
                } catch (const std::out_of_range& oor) {
                    std::cerr << "Out of range for stod: " << row[0] << " : " << oor.what() << std::endl;
                }
            }
        }
    }

    mysql_free_result(res);
    return sales_data;
}


// פונקציית ניתוח סדרות עיתיות ראשית
json performTimeSeriesAnalysis(MYSQL* conn, const std::string& analysisType, const std::map<std::string, std::string>& params) {
    json result_json;
    result_json["analysis_type"] = analysisType;

    // אחזור הנתונים ההיסטוריים מהבסיס הנתונים
    // הפונקציה getSalesDataFromDatabase עודכנה כדי להתאים לשאילתה של monthly_sales
    std::vector<double> historical_data = getSalesDataFromDatabase(conn, analysisType, params);

    if (historical_data.empty()) {
        result_json["error"] = "No historical data available for time series analysis (" + analysisType + ").";
        std::cerr << "Error: " << result_json["error"] << std::endl;
        return result_json;
    }

    if (analysisType == "moving_average") {
        try {
            if (params.find("moving_average_window") == params.end()) {
                result_json["error"] = "Missing 'moving_average_window' parameter for Moving Average analysis.";
                std::cerr << "Error: " << result_json["error"] << std::endl;
                return result_json;
            }
            int windowSize = std::stoi(params.at("moving_average_window"));

            if (windowSize <= 0 || windowSize > historical_data.size()) {
                result_json["error"] = "Invalid window size for Moving Average. Must be positive and less than or equal to data size.";
                std::cerr << "Error: " << result_json["error"] << std::endl;
                return result_json;
            }

            std::vector<double> ma_values = calculateMovingAverage(historical_data, windowSize);
            if (ma_values.empty()) {
                result_json["error"] = "Failed to calculate Moving Average. Check data or window size.";
                std::cerr << "Error: " << result_json["error"] << std::endl;
                return result_json;
            }

            json ma_json = json::array();
            for (double val : ma_values) {
                ma_json.push_back(val);
            }
            result_json["moving_average_values"] = ma_json;
            result_json["message"] = "Moving Average calculated successfully.";

        } catch (const std::exception& e) {
            result_json["error"] = std::string("Error during Moving Average analysis: ") + e.what();
            std::cerr << "Error: " << result_json["error"] << std::endl;
        } catch (...) {
            result_json["error"] = "An unknown error occurred during Moving Average analysis.";
            std::cerr << "Error: " << result_json["error"] << std::endl;
        }
    } else if (analysisType == "holt_winters_forecast") {
        try {
            if (params.find("forecast_horizon") == params.end() || params.find("season_length") == params.end()) {
                result_json["error"] = "Missing 'forecast_horizon' or 'season_length' parameters for Holt-Winters analysis.";
                std::cerr << "Error: " << result_json["error"] << std::endl;
                return result_json;
            }
            int forecastHorizon = std::stoi(params.at("forecast_horizon"));
            int seasonLength = std::stoi(params.at("season_length"));

            if (forecastHorizon <= 0 || seasonLength <= 0) {
                result_json["error"] = "Forecast horizon and season length must be positive.";
                std::cerr << "Error: " << result_json["error"] << std::endl;
                return result_json;
            }

            // קביעת טווח חיפוש לפרמטרים אופטימליים
            double min_rmse = std::numeric_limits<double>::max();
            double best_alpha = 0.1, best_beta = 0.1, best_gamma = 0.1;
            int validation_horizon = std::min((int)historical_data.size() / 3, 12); // שישית מהנתונים או 12 חודשים, מה שקטן יותר
            if (historical_data.size() < seasonLength + validation_horizon) {
                result_json["error"] = "Not enough data for Holt-Winters validation. Need at least season_length + validation_horizon data points.";
                std::cerr << "Error: " << result_json["error"] << std::endl;
                return result_json;
            }

            // חלוקת הנתונים לאימון ואימות
            std::vector<double> training_data(historical_data.begin(), historical_data.end() - validation_horizon);
            std::vector<double> validation_data(historical_data.end() - validation_horizon, historical_data.end());

            // חיפוש גס (Grid Search) אחר הפרמטרים האופטימליים (alpha, beta, gamma)
            // ניתן לשפר זאת עם אלגוריתמי אופטימיזציה מתקדמים יותר
            for (double alpha_val = 0.1; alpha_val <= 1.0; alpha_val += 0.1) {
                for (double beta_val = 0.1; beta_val <= 1.0; beta_val += 0.1) {
                    for (double gamma_val = 0.1; gamma_val <= 1.0; gamma_val += 0.1) {
                        std::vector<double> current_forecast = calculateHoltWinters(
                            training_data, alpha_val, beta_val, gamma_val, seasonLength, validation_horizon
                        );
                        if (current_forecast.empty() || current_forecast.size() != validation_horizon) {
                            continue; // Skip invalid forecasts
                        }
                        double current_rmse = calculateRMSE(validation_data, current_forecast);

                        if (current_rmse < min_rmse) {
                            min_rmse = current_rmse;
                            best_alpha = alpha_val;
                            best_beta = beta_val;
                            best_gamma = gamma_val;
                        }
                    }
                }
            }

            if (min_rmse == std::numeric_limits<double>::max()) {
                result_json["error"] = "Failed to find optimal parameters or generate forecast.";
                std::cerr << "Error: " << result_json["error"] << std::endl;
                return result_json;
            }

            // ביצוע התחזית הסופית עם הפרמטרים המותאמים על כל הנתונים ההיסטוריים
            std::vector<double> final_forecast = calculateHoltWinters(
                historical_data, best_alpha, best_beta, best_gamma,
                seasonLength, forecastHorizon
            );

            if (final_forecast.empty()) {
                result_json["error"] = "Failed to generate final forecast with optimized parameters.";
                return result_json;
            }

            // הוספת התוצאות לאובייקט JSON
            result_json["optimized_parameters"]["alpha"] = best_alpha;
            result_json["optimized_parameters"]["beta"] = best_beta;
            result_json["optimized_parameters"]["gamma"] = best_gamma;
            result_json["min_rmse_on_validation"] = min_rmse;

            json forecast_values_json = json::array(); // Changed to array for consistency with other results
            for (double val : final_forecast) {
                forecast_values_json.push_back(val);
            }
            result_json["forecast_values"] = forecast_values_json;
            result_json["message"] = "Holt-Winters forecast performed successfully with optimized parameters.";

        } catch (const std::exception& e) {
            result_json["error"] = std::string("Error during Holt-Winters analysis: ") + e.what();
            std::cerr << "Error: " << result_json["error"] << std::endl;
        } catch (...) {
            result_json["error"] = "An unknown error occurred during Holt-Winters analysis.";
            std::cerr << "Error: " << result_json["error"] << std::endl;
        }
    }
    // --- טיפול בסוג ניתוח "monthly_sales" ---
    else if (analysisType == "monthly_sales") {
        try {
            // הנתונים ב-historical_data הם כבר סכומים חודשיים מהפונקציה getSalesDataFromDatabase
            // אנו פשוט מציגים אותם או מבצעים עליהם ניתוח תיאורי נוסף אם נדרש.

            if (historical_data.empty()) {
                result_json["error"] = "No monthly sales data available from the database for analysis.";
                std::cerr << "Error: " << result_json["error"] << std::endl;
                return result_json;
            }

            // הוספת הנתונים החודשיים הגולמיים
            json monthly_sales_json = json::array();
            for (double val : historical_data) {
                monthly_sales_json.push_back(val);
            }
            result_json["monthly_sales_data"] = monthly_sales_json;
            result_json["message"] = "Monthly sales data retrieved and processed successfully.";

            // ניתן להוסיף כאן חישובים סטטיסטיים תיאוריים עבור הנתונים החודשיים
            // לדוגמה, ממוצע, סטיית תקן, מינימום, מקסימום:
            if (!historical_data.empty()) {
                double mean_sales = std::accumulate(historical_data.begin(), historical_data.end(), 0.0) / historical_data.size();
                result_json["mean_monthly_sales"] = mean_sales;

                double max_sales = *std::max_element(historical_data.begin(), historical_data.end());
                result_json["max_monthly_sales"] = max_sales;

                double min_sales = *std::min_element(historical_data.begin(), historical_data.end());
                result_json["min_monthly_sales"] = min_sales;

                double sum_sq_diff = 0.0;
                for (double val : historical_data) {
                    sum_sq_diff += std::pow(val - mean_sales, 2);
                }
                double std_dev_sales = std::sqrt(sum_sq_diff / historical_data.size());
                result_json["std_dev_monthly_sales"] = std_dev_sales;
            }

        } catch (const std::exception& e) {
            result_json["error"] = std::string("Error during monthly sales analysis: ") + e.what();
            std::cerr << "Error: " << result_json["error"] << std::endl;
        } catch (...) {
            result_json["error"] = "An unknown error occurred during monthly sales analysis.";
            std::cerr << "Error: " << result_json["error"] << std::endl;
        }
    }
    // --- טיפול בסוג ניתוח לא ידוע ---
    else {
        result_json["error"] = "Unsupported time series analysis type: " + analysisType;
        std::cerr << "Error: " << result_json["error"] << std::endl;
    }
    return result_json;
}