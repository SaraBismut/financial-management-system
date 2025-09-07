#include <iostream>
#include <vector>
#include <cmath>
#include <unordered_map>
#include <algorithm>
#include <numeric> // עבור std::accumulate

#include <mysql.h> // עבור C API
#include "db_config.h" // עבור getCAPIConnection()
#include <nlohmann/json.hpp> // עבור JSON
#include <iomanip> // עבור std::fixed, std::setprecision
#include <random>   // הוסף שורה זו
#include <chrono>   // הוסף שורה זו

using namespace std;
using json = nlohmann::json;

// פונקציית עזר להדפסת שגיאות MySQL
void print_mysql_error_cluster(MYSQL* conn, const std::string& message) {
    std::cerr << message << ": " << mysql_error(conn) << std::endl;
}

// מבנה פרופיל לקוח מעודכן ללא totalExpense
struct CustomerProfile {
    string customerID;
    double totalAmount = 0;
    int purchaseCount = 0;
    double averageProductPrice = 0;

    void updateProfile(double amount, double price_per_unit) {
        totalAmount += amount; // total_revenue עבור המכירה
        purchaseCount++;
        // averageProductPrice יחושב מחדש על בסיס סך הכנסות ומספר רכישות
        // כדי לשקף את מחיר העסקה הממוצע של הלקוח
        averageProductPrice = totalAmount / purchaseCount;
    }
};

// חישוב מרחק אוקלידי (מעודכן ללא totalExpense)
double euclideanDistance(const CustomerProfile& p1, const CustomerProfile& p2) {
    return sqrt(pow(p1.totalAmount - p2.totalAmount, 2) +
                pow(p1.purchaseCount - p2.purchaseCount, 2) +
                pow(p1.averageProductPrice - p2.averageProductPrice, 2));
}

// חישוב מרכז אשכול (מעודכן ללא totalExpense)
CustomerProfile calculateCentroid(const vector<CustomerProfile>& cluster) {
    CustomerProfile centroid;
    if (cluster.empty()) {
        return centroid;
    }

    double sumTotalAmount = 0;
    int sumPurchaseCount = 0;
    double sumAverageProductPrice = 0;

    for (const auto& p : cluster) {
        sumTotalAmount += p.totalAmount;
        sumPurchaseCount += p.purchaseCount;
        sumAverageProductPrice += p.averageProductPrice;
    }

    centroid.totalAmount = sumTotalAmount / cluster.size();
    centroid.purchaseCount = sumPurchaseCount / cluster.size();
    centroid.averageProductPrice = sumAverageProductPrice / cluster.size();

    return centroid;
}

// פונקציה לבחירת K מרכזים התחלתיים אקראיים
vector<CustomerProfile> initializeCentroids(const vector<CustomerProfile>& customerProfiles, int k) {
    vector<CustomerProfile> centroids;

    // ודא שיש מספיק פרופילים לבחירה
    if (customerProfiles.empty() || k <= 0 || k > customerProfiles.size()) {
        cerr << "Error: Not enough customer profiles or invalid k for centroid initialization." << endl;
        return {};
    }

    // יצירת רשימת אינדקסים ואקראיות
    vector<int> indices(customerProfiles.size());
    iota(indices.begin(), indices.end(), 0); // ממלא 0, 1, 2, ..., n-1

    // ערבוב אקראי בעזרת std::shuffle
    unsigned seed = std::chrono::system_clock::now().time_since_epoch().count();
    std::shuffle(indices.begin(), indices.end(), std::default_random_engine(seed));

    // בחירת K פרופילים לפי האינדקסים המעורבבים
    for (int i = 0; i < k; ++i) {
        centroids.push_back(customerProfiles[indices[i]]);
    }

    return centroids;
}

// פונקציה ראשית לביצוע Clustering
json performClustering(MYSQL* conn, int k) {
    unordered_map<string, CustomerProfile> customerProfilesMap;

    // Fetch sales data
    MYSQL_RES* res_sales = NULL;
    MYSQL_ROW row_sales;
    // עכשיו אנחנו שולפים את total_revenue ו-price_per_unit כדי לחשב את averageProductPrice
    // ו-customer_id כדי לקשר ללקוח.
    if (mysql_query(conn, "SELECT customer_id, total_revenue, price_per_unit FROM Sale")) {
        print_mysql_error_cluster(conn, "Failed to execute query for sales in clustering");
        return {{"error", "Failed to fetch sales data."}};
    }
    res_sales = mysql_store_result(conn);
    if (res_sales == NULL) {
        print_mysql_error_cluster(conn, "Failed to store result for sales in clustering");
        return {{"error", "Failed to fetch sales data."}};
    }
    while ((row_sales = mysql_fetch_row(res_sales)) != NULL) {
        string customerID = row_sales[0] ? row_sales[0] : "";
        double totalRevenue = row_sales[1] ? stod(row_sales[1]) : 0.0;
        double pricePerUnit = row_sales[2] ? stod(row_sales[2]) : 0.0;

        if (customerID.empty()) { // דלג על שורות ללא Customer ID
            continue;
        }
        
        // אם הלקוח לא קיים במפה, צור פרופיל חדש עבורו
        if (customerProfilesMap.find(customerID) == customerProfilesMap.end()) {
            customerProfilesMap[customerID].customerID = customerID;
        }
        // עדכן את פרופיל הלקוח עם נתוני המכירה הנוכחית
        customerProfilesMap[customerID].updateProfile(totalRevenue, pricePerUnit);
    }
    mysql_free_result(res_sales);

    // אין צורך לאחזר נתוני הוצאות שאינם קשורים ללקוח באופן ישיר עבור פילוח זה
    // MYSQL_RES* res_expenses = NULL;
    // MYSQL_ROW row_expenses;
    // ... קוד שהוסר ...
    // mysql_free_result(res_expenses);


    // המר מפה לווקטור עבור Clustering
    vector<CustomerProfile> customerProfiles;
    for (const auto& pair : customerProfilesMap) {
        customerProfiles.push_back(pair.second);
    }

    if (customerProfiles.empty()) {
        return {{"error", "No customer profiles found for clustering."}};
    }
    if (k <= 0 || k > customerProfiles.size()) {
        return {{"error", "Invalid number of clusters (k). k must be between 1 and the number of customer profiles."}};
    }

    // אתחול מרכזים
    vector<CustomerProfile> centroids = initializeCentroids(customerProfiles, k);
    if (centroids.empty() && k > 0) { // לוודא שאתחול המרכזים הצליח
        return {{"error", "Failed to initialize centroids. Check customer data and k value."}};
    }

    vector<int> clusterAssignments(customerProfiles.size());
    bool changed;
    int iterations = 0;
    const int maxIterations = 100; // הגבלת איטרציות למניעת לולאה אינסופית

    // אלגוריתם K-means
    do {
        changed = false;
        iterations++;
        if (iterations > maxIterations) {
            cerr << "Max iterations reached for K-means clustering." << endl;
            break;
        }

        // הקצאת נקודות לאשכול הקרוב ביותר
        for (int i = 0; i < customerProfiles.size(); ++i) {
            double minDistance = -1;
            int closest = -1;
            for (int j = 0; j < k; ++j) {
                double dist = euclideanDistance(customerProfiles[i], centroids[j]);
                if (closest == -1 || dist < minDistance) {
                    minDistance = dist;
                    closest = j;
                }
            }
            if (clusterAssignments[i] != closest) {
                clusterAssignments[i] = closest;
                changed = true;
            }
        }

        // עדכון מרכזי אשכול
        vector<vector<CustomerProfile>> clusters(k);
        for (int i = 0; i < customerProfiles.size(); ++i) {
            clusters[clusterAssignments[i]].push_back(customerProfiles[i]);
        }

        for (int j = 0; j < k; ++j) {
            if (!clusters[j].empty()) { // ודא שהאשכול אינו ריק לפני חישוב מרכז
                centroids[j] = calculateCentroid(clusters[j]);
            } else {
                // מקרה קצה: אשכול ריק. ניתן לטפל בזה על ידי:
                // 1. בחירה מחדש של מרכז באופן אקראי מתוך הלקוחות שטרם הוקצו
                // 2. השארת המרכז כפי שהוא (מה שיכול להוביל לבעיות אם הוא נשאר ריק)
                // 3. אזהרה וקבלת העובדה שאשכול אחד או יותר ריקים
                cerr << "Warning: Cluster " << j << " is empty. Centroid will not be updated." << endl;
            }
        }

    } while (changed);

    json result_json;
    result_json["k_value"] = k;
    result_json["iterations"] = iterations;
    
    // הדפסת תוצאות JSON עבור מרכזים
    for (int i = 0; i < k; ++i) {
        json centroid_data;
        centroid_data["cluster_id"] = i + 1; // אשכולות מתחילים מ-1 לצורך תצוגה
        centroid_data["total_amount_avg"] = centroids[i].totalAmount;
        centroid_data["purchase_count_avg"] = centroids[i].purchaseCount;
        centroid_data["avg_product_price_avg"] = centroids[i].averageProductPrice;
        result_json["centroids"].push_back(centroid_data);
    }

    // הדפסת תוצאות JSON עבור הקצאות לקוחות
    for (int i = 0; i < customerProfiles.size(); ++i) {
        json customer_data;
        customer_data["customer_id"] = customerProfiles[i].customerID;
        customer_data["cluster_assignment"] = clusterAssignments[i] + 1; // אשכולות מתחילים מ-1 לצורך תצוגה
        result_json["customer_assignments"].push_back(customer_data);
    }
    
    return result_json;
}

// הערה: קוד ה-main שבתגובה הקודמת עדיין תקף לבדיקה מקומית אם יש לך את db_config.h
// int main() {
//     MYSQL* conn = getCAPIConnection();
//     if (!conn) {
//         cerr << "Failed to connect to DB for clustering." << endl;
//         return 1;
//     }
//     if (mysql_select_db(conn, "BusinessDB") != 0) {
//         cerr << "mysql_select_db failed: " << mysql_error(conn) << endl;
//         mysql_close(conn);
//         return 1;
//     }
//
//     json result = performClustering(conn, 3); // דוגמה ל-k=3
//     cout << result.dump(4) << endl;
//
//     mysql_close(conn);
//     return 0;
// }