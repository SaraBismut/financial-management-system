#include <iostream>
#include <memory>
#include <exception>
#include <string>
#include <fstream>
#include <map>
#include <vector>
#include <nlohmann/json.hpp> // ספריית JSON
#include <sstream> // עבור stringstream לטיפול ברשימת טבלאות

using json = nlohmann::json;

// **שינויים כאן:**
#include "db_config.h" // מספק את getCAPIConnection() ו-mysql.h

// כלול את קבצי ה-header עבור פונקציות הניתוח הסטטיסטי
json performDescriptiveStatistics(MYSQL* conn, const std::string& tableName, const std::string& columnName);
json performHypothesisTesting(MYSQL* conn, const std::string& testType, const std::map<std::string, std::string>& params);
json performRegression(MYSQL* conn, const std::string& regressionType);
json performTimeSeriesAnalysis(MYSQL* conn, const std::string& analysisType, const std::map<std::string, std::string>& params);
json performClustering(MYSQL* conn, int k_clusters);

void loadProductData(const std::string& filename);
void loadCustomerData(const std::string& filename);
void loadExpenseData(const std::string& filename);
void loadSalesData(const std::string& filename);
void loadTransactionData(const std::string& filename);

// פונקציות CRUD
#include "database1.h"

// הצהרות EXTERn מתוקנות להתאמה מלאה לחתימות ב-database2.cpp
extern void insertProduct(MYSQL* con, const std::string& productId, const std::string& productName,
                   double costPrice, double sellingPrice, int stock, const std::string& category); //
extern void insertCustomer(MYSQL* con, const std::string& customerId, const std::string& name,
                    const std::string& email, const std::string& location, const std::string& preferredPayment); //
extern void insertTransaction(MYSQL* con, const std::string& transactionId, const std::string& date,
                       const std::string& customerId, double amount, const std::string& paymentMethod,
                       const std::string& status); //
extern void insertSale(MYSQL* con, const std::string& date, const std::string& productId,
                const std::string& customerId, int quantity, double pricePerUnit,
                double totalRevenue, const std::string& paymentMethod); //
extern void insertExpense(MYSQL* con, const std::string& date, const std::string& category,
                   const std::string& description, double amount, const std::string& paymentMethod); //

// הצהרת updateTableField מתוקנת להתאמה למימוש ב-database2.cpp
extern void updateTableField(MYSQL* con, const std::string& tableName, const std::string& fieldName,
                      const std::string& newValue, const std::string& idField,
                      const std::string& idValue, const std::string& fieldType); //

extern void deleteItemById(MYSQL* con, const std::string& tableName, const std::string& idColumnName, const std::string& idValue);


void handleUploadCommand(MYSQL* conn, const std::string& dataType, const std::string& filePath) {
    // אלה שונו ל-std::cerr כדי לא לזהם את stdout
    std::cerr << "DEBUG: Handling upload for " << dataType << " from " << filePath << std::endl;
    // שורה זו הוסרה מכאן, כי הפלט הסופי של הצלחה צריך להגיע מ-main לאחר שהעלאה הסתיימה
    // std::cerr << "SUCCESS: Upload command processed (placeholder logic)." << std::endl;
}

void handleRecordCommand(MYSQL* conn, const std::string& jsonFilePath) {
    std::ifstream file(jsonFilePath);
    if (!file.is_open()) {
        std::cerr << "ERROR: Could not open record JSON file: " << jsonFilePath << std::endl;
        json error_json;
        error_json["error"] = "Could not open record JSON file.";
        std::cout << error_json.dump(4) << std::endl;
        return;
    }

    json data_json;
    try {
        file >> data_json;
        file.close();

        std::string action = data_json["action"].get<std::string>();
        std::string table = data_json["table"].get<std::string>();
        json record_data = data_json["data"];

        if (action == "insert") {
            if (table == "products") {
                double cost_price = record_data["cost_price"].get<double>();
                double selling_price = record_data["selling_price"].get<double>();
                int stock_quantity = record_data["stock_quantity"].get<int>();
                insertProduct(conn,
                              record_data["product_id"].get<std::string>(),
                              record_data["product_name"].get<std::string>(),
                              cost_price,
                              selling_price,
                              stock_quantity,
                              record_data["category"].get<std::string>());
            } else if (table == "customers") {
                // שימו לב: השדה 'phone' מה-JSON צריך להתאים לפרמטר 'preferredPayment' במימוש
                // אם ב-database2.cpp, insertCustomer מקבל 'preferredPayment' וב-JSON יש 'phone',
                // ייתכן שתרצו לשנות את שם הפרמטר ב-database2.cpp או להתאים כאן.
                // נכון לעכשיו, אני מתאים ל-database2.cpp.
                insertCustomer(conn,
                               record_data["customer_id"].get<std::string>(),
                               record_data["name"].get<std::string>(),
                               record_data["email"].get<std::string>(),
                               record_data["location"].get<std::string>(),
                               record_data["phone"].get<std::string>()); // מתאים ל-preferredPayment ב-database2.cpp
            } else if (table == "transactions") {
                double amount = record_data["amount"].get<double>();
                insertTransaction(conn,
                                  record_data["transaction_id"].get<std::string>(),
                                  record_data["date"].get<std::string>(),
                                  record_data["customer_id"].get<std::string>(),
                                  amount,
                                  record_data["payment_method"].get<std::string>(),
                                  record_data["status"].get<std::string>());
            } else if (table == "sales") {
                int quantity = record_data["quantity"].get<int>();
                double price_per_unit = record_data["price_per_unit"].get<double>();
                double total_revenue = record_data["total_revenue"].get<double>();
                insertSale(conn,
                           record_data["date"].get<std::string>(),
                           record_data["product_id"].get<std::string>(),
                           record_data["customer_id"].get<std::string>(),
                           quantity,
                           price_per_unit,
                           total_revenue,
                           record_data["payment_method"].get<std::string>());
            } else if (table == "expenses") {
                double amount = record_data["amount"].get<double>();
                insertExpense(conn,
                              record_data["date"].get<std::string>(),
                              record_data["category"].get<std::string>(),
                              record_data["description"].get<std::string>(),
                              amount,
                              record_data["payment_method"].get<std::string>());
            } else {
                std::cerr << "ERROR: Invalid table for insert: " << table << std::endl;
                json error_json;
                error_json["error"] = "Invalid table for insert.";
                std::cout << error_json.dump(4) << std::endl;
                return;
            }
            json success_json;
            success_json["status"] = "success";
            success_json["message"] = "Record inserted successfully.";
            std::cout << success_json.dump(4) << std::endl;
        } else if (action == "update") {
            if (record_data.count("id_field") && record_data.count("id_value") &&
                record_data.count("field") && record_data.count("new_value")) {

                std::string id_column_name = record_data["id_field"].get<std::string>();
                std::string id_value = record_data["id_value"].get<std::string>();
                std::string field_to_update = record_data["field"].get<std::string>();
                std::string new_value = record_data["new_value"].get<std::string>();

                // **הערה חשובה: fieldType**
                // אם JSON הקלט לא מספק "field_type", עליך להוסיף לוגיקה לקבוע אותו כאן
                // בהתבסס על `field_to_update`. לדוגמה:
                std::string field_type;
                if (field_to_update == "cost_price" || field_to_update == "selling_price" ||
                    field_to_update == "amount" || field_to_update == "price_per_unit" ||
                    field_to_update == "total_revenue") {
                    field_type = "double";
                } else if (field_to_update == "stock_quantity" || field_to_update == "quantity") {
                    field_type = "int";
                } else {
                    field_type = "string"; // ברירת מחדל או אם זה שדות טקסט
                }
                // אם "field_type" מגיע ב-JSON, עדיף להשתמש בו:
                if (record_data.count("field_type")) {
                    field_type = record_data["field_type"].get<std::string>();
                }


                // קריאה לפונקציה updateTableField עם הפרמטרים הנכונים ובסדר הנכון
                updateTableField(
                    conn,
                    table,                  // tableName
                    field_to_update,        // fieldName
                    new_value,              // newValue
                    id_column_name,         // idField
                    id_value,               // idValue
                    field_type              // fieldType
                );

                json success_json;
                success_json["status"] = "success";
                success_json["message"] = "Record updated successfully (generic).";
                std::cout << success_json.dump(4) << std::endl;
            } else {
                std::cerr << "ERROR: Missing required fields for update operation in JSON." << std::endl;
                json error_json;
                error_json["error"] = "Missing required fields for update operation.";
                std::cout << error_json.dump(4) << std::endl;
            }
        } else if (action == "delete") {
            if (record_data.count("id_field") && record_data.count("id_value")) {
                std::string id_column_name = record_data["id_field"].get<std::string>();
                std::string id_value = record_data["id_value"].get<std::string>();

                deleteItemById(conn, table, id_column_name, id_value);

                json success_json;
                success_json["status"] = "success";
                success_json["message"] = "Record deleted successfully (generic).";
                std::cout << success_json.dump(4) << std::endl;
            } else {
                std::cerr << "ERROR: Missing required fields for delete operation in JSON." << std::endl;
                json error_json;
                error_json["error"] = "Missing required fields for delete operation.";
                std::cout << error_json.dump(4) << std::endl;
            }
        } else {
            std::cerr << "ERROR: Unknown action: " << action << std::endl;
            json error_json;
            error_json["error"] = "Unknown action.";
            std::cout << error_json.dump(4) << std::endl;
        }

    } catch (const json::exception& e) {
        std::cerr << "ERROR: JSON parsing error for record operation: " << e.what() << std::endl;
        json error_json;
        error_json["error"] = std::string("JSON parsing error for record operation: ") + e.what();
        std::cout << error_json.dump(4) << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "ERROR: General error during record operation: " << e.what() << std::endl;
        json error_json;
        error_json["error"] = std::string("General error during record operation: ") + e.what();
        std::cout << error_json.dump(4) << std::endl;
    }
}

int main(int argc, char* argv[]) {
    json result_json;

    try {
        MYSQL* conn = getCAPIConnection();
        if (!conn) {
            result_json["error"] = "Failed to connect to MySQL";
            // השתמש ב-cerr לשגיאה זו
            std::cerr << result_json.dump(4) << std::endl;
            return 1;
        }

        initializeDatabase(conn); // וודא שפונקציה זו קיימת ומגדירה את DB וטבלאות

        if (argc < 2) {
            result_json["error"] = "No command provided. Usage: program <command> [args...]";
            // השתמש ב-cerr לשגיאה זו
            std::cerr << result_json.dump(4) << std::endl;
            mysql_close(conn);
            return 1;
        }

        std::string command = argv[1];

        if (command == "upload") {
            if (argc < 4) {
                result_json["error"] = "Missing data type or file path for upload";
                // השתמש ב-cerr לשגיאה זו
                std::cerr << result_json.dump(4) << std::endl;
                mysql_close(conn);
                return 1;
            }
            std::string dataType = argv[2];
            std::string filePath = argv[3];

            // הודעות DEBUG תמיד ל-stderr
            std::cerr << "DEBUG: Attempting to upload " << dataType << " data from " << filePath << std::endl;

            // זימון הפונקציה המתאימה מכל Loader, ללא העברת ה-conn של main
            // כי כל פונקציה פותחת ומנהלת חיבור משלה.
            if (dataType == "products") {
                loadProductData(filePath);
                result_json["message"] = "Products data upload initiated. Check console for details.";
            } else if (dataType == "customers") {
                loadCustomerData(filePath);
                result_json["message"] = "Customers data upload initiated. Check console for details.";
            } else if (dataType == "expenses") {
                loadExpenseData(filePath);
                result_json["message"] = "Expenses data upload initiated. Check console for details.";
            } else if (dataType == "sales") {
                loadSalesData(filePath);
                result_json["message"] = "Sales data upload initiated. Check console for details.";
            } else if (dataType == "transactions") {
                loadTransactionData(filePath);
                result_json["message"] = "Transactions data upload initiated. Check console for details.";
            } else {
                result_json["error"] = "Unknown data type for upload: " + dataType;
            }

            // הפלט עבור Node.js (JSON) צריך ללכת ל-std::cout רק אם אין שגיאה
            if (!result_json.count("error")) {
                std::cout << result_json.dump(4) << std::endl;
            } else {
                // הודעות שגיאה תמיד ל-std::cerr
                std::cerr << result_json.dump(4) << std::endl;
            }

        } else if (command == "analyze") {
            if (argc < 4) {
                result_json["error"] = "Missing analysis type or params file path";
                std::cerr << result_json.dump(4) << std::endl;
                mysql_close(conn);
                return 1;
            }
            std::string analysisType = argv[2];
            std::string paramsFilePath = argv[3];

            // קרא פרמטרים מקובץ JSON
            std::ifstream paramsFile(paramsFilePath);
            json params_json;
            if (paramsFile.is_open()) {
                paramsFile >> params_json;
                paramsFile.close();
            } else {
                result_json["error"] = "Could not open params file: " + paramsFilePath;
                std::cerr << result_json.dump(4) << std::endl;
                mysql_close(conn);
                return 1;
            }

            // המר את אובייקט ה-JSON למפה
            std::map<std::string, std::string> params_map;
            for (json::iterator it = params_json.begin(); it != params_json.end(); ++it) {
                params_map[it.key()] = it.value().is_string() ? it.value().get<std::string>() : it.value().dump();
            }

            try {
                // **UPDATED: Handle descriptive_statistics for multiple hardcoded tables (Sales and Expense)**
                if (analysisType == "descriptive_statistics") {
                    std::string tableName = params_map.count("table_name") ? params_map.at("table_name") : "";
                    std::string columnName = params_map.count("column_name") ? params_map.at("column_name") : "";

                    if (tableName.empty() || columnName.empty()) {
                        result_json["error"] = "Missing table_name or column_name for descriptive statistics.";
                    } else {
                        result_json = performDescriptiveStatistics(conn, tableName, columnName); // <-- שינוי כאן
                    }
                }
                // Handle specific hypothesis tests directly (as top-level analysisType)
                else if (analysisType == "z-test-customer-loyalty") {
                    result_json = performHypothesisTesting(conn, "z-test-customer-loyalty", params_map);
                } else if (analysisType == "t-test-sales-categories") {
                    result_json = performHypothesisTesting(conn, "t-test-sales-categories", params_map);
                } else if (analysisType == "anova-product-category-revenue") {
                    result_json = performHypothesisTesting(conn, "anova-product-category-revenue", params_map);
                } else if (analysisType == "f-test-payment-method-variances") {
                    result_json = performHypothesisTesting(conn, "f-test-payment-method-variances", params_map);
                }
                // Handle specific regression types directly (as top-level analysisType)
                else if (analysisType == "linear") {
                    result_json = performRegression(conn, "linear");
                } else if (analysisType == "logistic") {
                    result_json = performRegression(conn, "logistic");
                } else if (analysisType == "multiple_linear") {
                    result_json = performRegression(conn, "multiple_linear");
                }
                // Keep the general "regression" type for cases where frontend might send it with 'regressionType' in params
                else if (analysisType == "regression") {
                    std::string regType = params_map.count("regressionType") ? params_map["regressionType"] : ""; // Default to empty if not found, let performRegression handle invalid type
                    result_json = performRegression(conn, regType);
                } else if (analysisType == "timeseries" || analysisType == "time_series") { // טיפול בשני הכינויים
                    std::string tsType = params_map.count("timeSeriesType") ? params_map.at("timeSeriesType") : "monthly_sales";
                    result_json = performTimeSeriesAnalysis(conn, tsType, params_map);
                } else if (analysisType == "clustering") {
                    int k = params_map.count("k_clusters") ? std::stoi(params_map["k_clusters"]) : 3;
                    result_json = performClustering(conn, k);
                } else {
                    result_json["error"] = "Unknown analysis type: " + analysisType;
                }
            } catch (const std::exception& e) {
                result_json["error"] = std::string("Analysis error: ") + e.what();
            }

            std::cout << result_json.dump(4) << std::endl; // Output JSON to stdout

        } else if (command == "record") {
            if (argc < 3) {
                result_json["error"] = "Missing record file path";
                std::cerr << result_json.dump(4) << std::endl;
                mysql_close(conn);
                return 1;
            }
            handleRecordCommand(conn, argv[2]);

        } else {
            result_json["error"] = "Unknown command: " + command;
            std::cerr << result_json.dump(4) << std::endl;
        }

        mysql_close(conn);

    } catch (const std::exception& e) {
        result_json["error"] = std::string("General error: ") + e.what();
        std::cerr << result_json.dump(4) << std::endl;
        return 1;
    }

    return 0;
}