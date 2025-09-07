import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from sklearn.model_selection import train_test_split, GridSearchCV
from sklearn.metrics import mean_squared_error
from sklearn.ensemble import GradientBoostingRegressor
from sklearn.svm import SVR
import xgboost as xgb
from datetime import timedelta
import mysql.connector
from mysql.connector import Error
import warnings
warnings.filterwarnings("ignore") 

# --- הגדרות חיבור למסד הנתונים ---
connection = None 
try:
    connection = mysql.connector.connect(
        host='localhost',
        user='root',
        password='ssab328!', # ודא שזו הסיסמה הנכונה שלך
        database='BusinessDB'
    )
    if connection.is_connected():
        db_info = connection.get_server_info()
        print(f"Connected to MySQL database server version {db_info}")
    else:
        print("Failed to connect to MySQL database.")
        exit() 

except Error as e: 
    print(f"Error connecting to MySQL database: {e}")
    exit() 


# --- פונקציית עזר להצגת תובנות עסקיות ---
def print_business_insights(monthly_avg, weekday_avg, weekend_avg, weekday_avg_nonweekend, rmse_scores):
    """
    מציג תובנות עסקיות על בסיס נתוני המכירות.
    """
    print("\nSummary and Recommendations for Your Business:")
    print(f"1. Average revenue is highest in month {monthly_avg.idxmax()} and lowest in month {monthly_avg.idxmin()}. Consider planning marketing campaigns or special offers during the slower months.")
    print(f"2. On average, weekends generate higher revenue (${weekend_avg:.2f}) compared to weekdays (${weekday_avg_nonweekend:.2f}). Increasing marketing efforts or promotions during weekends could boost sales.")
    print(f"3. During the weekdays, the day with the highest revenue is day {weekday_avg.idxmax()} and the lowest is day {weekday_avg.idxmin()}. Adjusting staffing and resources accordingly may improve efficiency.")
    print("4. It's recommended to continuously monitor these trends and adjust your business strategy as seasonal or market changes occur.")
    print("\nModel Accuracy Summary (RMSE):")
    for model_name, rmse in rmse_scores.items():
        print(f" - {model_name}: RMSE = {rmse:.2f}")


# --- שליפת נתונים ממסד הנתונים והכנה ---
try:
    query = """
    SELECT date, total_revenue
    FROM Sale
    ORDER BY date;
    """
    df = pd.read_sql(query, connection)
    print("Data loaded successfully from database.")

except Error as e:
    print(f"Error reading data from MySQL: {e}")
    connection.close()
    exit()

finally:
    if connection.is_connected():
        connection.close()
        print("MySQL connection closed.")

# המרת 'date' לפורמט תאריך וקביעתה כאינדקס
df['date'] = pd.to_datetime(df['date'])
df.set_index('date', inplace=True)

# יצירת תכונות נוספות
df['month'] = df.index.month
df['day_of_week'] = df.index.dayofweek # 0=Monday, 6=Sunday
df['day_of_month'] = df.index.day
df['is_weekend'] = ((df.index.dayofweek == 5) | (df.index.dayofweek == 6)).astype(int)

# הגדרת X (תכונות) ו-y (מטרת חיזוי)
X = df[['month', 'day_of_week', 'day_of_month', 'is_weekend']]
y = df['total_revenue']

# פיצול נתונים לאימון ובדיקה
X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, random_state=42)


# --- אימון מודל Gradient Boosting ---
gbr = GradientBoostingRegressor(random_state=42)
gbr_param_grid = {
    'n_estimators': [100, 200],
    'learning_rate': [0.05, 0.1],
    'max_depth': [3, 5]
}
grid_gbr = GridSearchCV(gbr, gbr_param_grid, cv=3, scoring='neg_mean_squared_error', n_jobs=-1)
grid_gbr.fit(X_train, y_train)
best_gbr = grid_gbr.best_estimator_
y_pred_gbr = best_gbr.predict(X_test)
rmse_gbr = np.sqrt(mean_squared_error(y_test, y_pred_gbr))
print(f"Gradient Boosting Regressor RMSE: {rmse_gbr:.2f}")


# --- אימון מודל SVR ---
svr = SVR()
svr_param_grid = {
    'C': [0.1, 1, 10],
    'kernel': ['rbf', 'linear']
}
grid_svr = GridSearchCV(svr, svr_param_grid, cv=3, scoring='neg_mean_squared_error', n_jobs=-1)
grid_svr.fit(X_train, y_train)
best_svr = grid_svr.best_estimator_
y_pred_svr = best_svr.predict(X_test)
rmse_svr = np.sqrt(mean_squared_error(y_test, y_pred_svr))
print(f"SVR RMSE: {rmse_svr:.2f}")


# --- אימון מודל XGBoost ---
xgb_model = xgb.XGBRegressor(objective='reg:squarederror', random_state=42)
xgb_param_grid = {
    'n_estimators': [100, 200],
    'learning_rate': [0.05, 0.1],
    'max_depth': [3, 5]
}
grid_xgb = GridSearchCV(xgb_model, xgb_param_grid, cv=3, scoring='neg_mean_squared_error', n_jobs=-1)
grid_xgb.fit(X_train, y_train)
best_xgb = grid_xgb.best_estimator_
y_pred_xgb = best_xgb.predict(X_test)
rmse_xgb = np.sqrt(mean_squared_error(y_test, y_pred_xgb))
print(f"XGBoost Regressor RMSE: {rmse_xgb:.2f}")


# --- חיזוי לשבוע הקרוב ---
last_date = df.index.max()
future_dates = [last_date + timedelta(days=i) for i in range(1, 8)] # 7 ימים קדימה
future_df = pd.DataFrame(index=future_dates)
future_df['month'] = future_df.index.month
future_df['day_of_week'] = future_df.index.dayofweek
future_df['day_of_month'] = future_df.index.day
future_df['is_weekend'] = ((future_df.index.dayofweek == 5) | (future_df.index.dayofweek == 6)).astype(int)

# חיזוי באמצעות המודל הטוב ביותר (נניח XGBoost שהוא לרוב מודל חזק)
future_predictions = best_xgb.predict(future_df)
future_predictions_series = pd.Series(future_predictions, index=future_dates)


# --- הצגת גרפים ותובנות ---

# גרף הכנסות בפועל וחיזויים (עבור נתוני הבדיקה - הצגת 60 ימים אחרונים בלבד)
# נמיין את ה-y_test וה-y_pred_xgb לפי האינדקס (תאריך) כדי להבטיח שהגרף יהיה בסדר כרונולוגי
y_test_sorted = y_test.sort_index()
y_pred_xgb_sorted = pd.Series(y_pred_xgb, index=X_test.index).sort_index()

# נבחר את 60 הנקודות האחרונות
num_points_to_show = 60
y_test_plot = y_test_sorted.tail(num_points_to_show)
y_pred_xgb_plot = y_pred_xgb_sorted.tail(num_points_to_show)


plt.figure(figsize=(12, 6))
plt.plot(y_test_plot.index, y_test_plot, label='Actual Revenue', marker='o', linestyle='-')
plt.plot(y_pred_xgb_plot.index, y_pred_xgb_plot, label='XGBoost Predicted Revenue', marker='x', linestyle='--')
plt.title(f'Actual vs Predicted Revenue (XGBoost) - Last {num_points_to_show} Days')
plt.xlabel('Date')
plt.ylabel('Revenue')
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.show()

# גרף חיזוי לשבוע הקרוב
plt.figure(figsize=(10, 6))
plt.plot(df.index[-30:], df['total_revenue'][-30:], label='Recent Actual Revenue', color='blue', marker='o') # 30 ימים אחרונים
plt.plot(future_predictions_series.index, future_predictions_series, label='Next 7 Days Forecast', color='red', linestyle='--', marker='x')
plt.title('Sales Forecast of Revenue for the Next 7 Days')
plt.xlabel('Date')
plt.ylabel('Revenue')
plt.legend()
plt.grid(True)
plt.tight_layout()
plt.show()


# חישוב ממוצעים עבור תובנות עסקיות
monthly_avg = df.groupby('month')['total_revenue'].mean()
weekday_avg = df[df['is_weekend'] == 0].groupby('day_of_week')['total_revenue'].mean()
weekend_avg = df[df['is_weekend'] == 1]['total_revenue'].mean()
weekday_avg_nonweekend = df[df['is_weekend'] == 0]['total_revenue'].mean()

rmse_scores = {
    'Gradient Boosting': rmse_gbr,
    'SVR': rmse_svr,
    'XGBoost': rmse_xgb
}

# הדפסת תובנות עסקיות
print_business_insights(monthly_avg, weekday_avg, weekend_avg, weekday_avg_nonweekend, rmse_scores)

# הדפסת תובנות עסקיות
print_business_insights(monthly_avg, weekday_avg, weekend_avg, weekday_avg_nonweekend, rmse_scores)

#import pandas as pd
#import numpy as np
#import matplotlib.pyplot as plt
#from sklearn.model_selection import train_test_split, GridSearchCV
#from sklearn.metrics import mean_squared_error
#from sklearn.ensemble import GradientBoostingRegressor
#from sklearn.svm import SVR
#import xgboost as xgb
#from datetime import timedelta
#
## שלב 1: קריאה מקובץ CSV
#sales_data = pd.read_csv('sales_data.csv')
#
## שלב 2: המרת עמודת תאריך לפורמט datetime
#sales_data['Date'] = pd.to_datetime(sales_data['Date'])
#sales_data = sales_data.sort_values(by='Date')
#
## שלב 3: יצירת תכונות מהתאריך
#sales_data['Month'] = sales_data['Date'].dt.month
#sales_data['Weekday'] = sales_data['Date'].dt.weekday
#sales_data['Is_Weekend'] = sales_data['Weekday'].apply(lambda x: 1 if x >= 5 else 0)
#sales_data['Quarter'] = sales_data['Date'].dt.quarter
#
## שלב 4: חישוב ממוצע נע וסטיית תקן נעה (למגמות)
#sales_data['Rolling_Mean'] = sales_data['Total_Revenue'].rolling(window=7).mean()
#sales_data['Rolling_Std'] = sales_data['Total_Revenue'].rolling(window=7).std()
#
## שלב 5: יצירת תכונות פיגור (lagged features) - ערכים קודמים של הכנסות
#def create_lagged_features(data, lag=7):
#    lagged_data = data.copy()
#    for i in range(1, lag + 1):
#        lagged_data[f'lag_{i}'] = lagged_data['Total_Revenue'].shift(i)
#    return lagged_data
#
#sales_with_lags = create_lagged_features(sales_data, lag=7)
#sales_with_lags = sales_with_lags.dropna()
#
## שלב 6: משתנים מסבירים ומטרה
#X = sales_with_lags[['Month', 'Weekday', 'Is_Weekend', 'Quarter', 'Rolling_Mean', 'Rolling_Std'] +
#                    [f'lag_{i}' for i in range(1, 8)]]
#y = sales_with_lags['Total_Revenue']
#
## שלב 7: פיצול נתונים לאימון ובדיקה (ללא shuffle)
#X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, shuffle=False)
#
## שלב 8: אימון מודל XGBoost עם GridSearchCV
#xgb_model = xgb.XGBRegressor(objective='reg:squarederror')
#xgb_param_grid = {
#    'n_estimators': [100],
#    'learning_rate': [0.1],
#    'max_depth': [5]
#}
#grid_search_xgb = GridSearchCV(xgb_model, param_grid=xgb_param_grid, cv=3)
#grid_search_xgb.fit(X_train, y_train)
#best_xgb_model = grid_search_xgb.best_estimator_
#
## שלב 9: תחזית ובדיקת איכות עבור XGBoost
#predictions_xgb = best_xgb_model.predict(X_test)
#rmse_xgb = np.sqrt(mean_squared_error(y_test, predictions_xgb))
#
## שלב 10: מודל Gradient Boosting
#gb_model = GradientBoostingRegressor(n_estimators=100, learning_rate=0.1, max_depth=5)
#gb_model.fit(X_train, y_train)
#predictions_gb = gb_model.predict(X_test)
#rmse_gb = np.sqrt(mean_squared_error(y_test, predictions_gb))
#
## שלב 11: מודל SVM לרגרסיה
#svr_model = SVR(C=1.0, epsilon=0.2)
#svr_model.fit(X_train, y_train)
#predictions_svr = svr_model.predict(X_test)
#rmse_svr = np.sqrt(mean_squared_error(y_test, predictions_svr))
#
## שלב 12: גרף השוואת תחזיות
#plt.figure(figsize=(14, 6))
#plt.plot(y_test.index, y_test.values, label='Actual', color='black')
#plt.plot(y_test.index, predictions_xgb, label='XGBoost', linestyle='--')
#plt.plot(y_test.index, predictions_gb, label='Gradient Boosting', linestyle='--')
#plt.plot(y_test.index, predictions_svr, label='SVR', linestyle='--')
#plt.title('השוואת תחזיות הכנסה')
#plt.xlabel('אינדקס בזמן')
#plt.ylabel('הכנסה כוללת')
#plt.legend()
#plt.grid(True)
#plt.tight_layout()
#plt.show()
#
## שלב 13: הדפסת שגיאת RMSE לכל מודל
#print(f"XGBoost RMSE: {rmse_xgb:.2f}")
#print(f"Gradient Boosting RMSE: {rmse_gb:.2f}")
#print(f"SVR RMSE: {rmse_svr:.2f}")
#
## Analyze main trends from the data
#monthly_avg = sales_data.groupby('Month')['Total_Revenue'].mean()
#weekday_avg = sales_data.groupby('Weekday')['Total_Revenue'].mean()
#weekend_avg = sales_data[sales_data['Is_Weekend'] == 1]['Total_Revenue'].mean()
#weekday_avg_nonweekend = sales_data[sales_data['Is_Weekend'] == 0]['Total_Revenue'].mean()
#
## Plot simple monthly trend graph
#plt.figure(figsize=(10,5))
#plt.plot(monthly_avg.index, monthly_avg.values, marker='o')
#plt.title('Average Monthly Revenue Trend')
#plt.xlabel('Month')
#plt.ylabel('Average Revenue')
#plt.grid(True)
#plt.xticks(range(1,13))
#plt.show()
#
## === גרף 1: תחזית עתידית (המשך התחזית עבור סט הבדיקה לצורך המחשה) ===
#plt.figure(figsize=(12, 5))
#plt.plot(y_test.index, y_test.values, label='Actual', color='black')
#plt.plot(y_test.index, predictions_xgb, label='XGBoost Forecast', color='green', linestyle='--')
#plt.title('Forecasting Future Revenue Using XGBoost')
#plt.xlabel('Time Index')
#plt.ylabel('Revenue')
#plt.legend()
#plt.grid(True)
#plt.tight_layout()
#plt.show()
#
## === גרף 2: שגיאות תחזית (residuals) ===
#residuals = y_test.values - predictions_xgb
#plt.figure(figsize=(10, 4))
#plt.plot(y_test.index, residuals, marker='o', linestyle='-', color='orange')
#plt.axhline(0, color='red', linestyle='--')
#plt.title('XGBoost Prediction Residuals (Errors)')
#plt.xlabel('Time Index')
#plt.ylabel('Prediction Error')
#plt.grid(True)
#plt.tight_layout()
#plt.show()
#
## === גרף 3: חשיבות תכונות במודל XGBoost ===
#importances = best_xgb_model.feature_importances_
#features = X.columns
#
#plt.figure(figsize=(10, 6))
#plt.barh(features, importances, color='skyblue')
#plt.title('XGBoost Feature Importances')
#plt.xlabel('Importance')
#plt.grid(True, axis='x')
#plt.tight_layout()
#plt.show()
#
#
## === שלב 1: תחזית ל-7 ימים קדימה ===
#future_predictions = []
#last_known_data = sales_with_lags.copy().iloc[-1:].copy()  # שורת הנתונים האחרונה עם כל הפיצ'רים
#last_date = last_known_data['Date'].values[0]
#
#for i in range(7):
#    next_date = pd.to_datetime(last_date) + timedelta(days=1)
#    next_month = next_date.month
#    next_weekday = next_date.weekday()
#    next_is_weekend = 1 if next_weekday >= 5 else 0
#    next_quarter = (next_date.month - 1) // 3 + 1
#
#    # עדכון ממוצע נע וסטיית תקן נעה עם הנתונים הידועים + תחזיות קודמות
#    recent_values = list(sales_with_lags['Total_Revenue'].values[-6:]) + future_predictions
#    next_rolling_mean = np.mean(recent_values)
#    next_rolling_std = np.std(recent_values)
#
#    # תכונות lag - משתמשים בערכים אחרונים + תחזיות קודמות
#    lag_values = list(sales_with_lags['Total_Revenue'].values[-7 + i:] + future_predictions)
#
#    input_features = pd.DataFrame([{
#        'Month': next_month,
#        'Weekday': next_weekday,
#        'Is_Weekend': next_is_weekend,
#        'Quarter': next_quarter,
#        'Rolling_Mean': next_rolling_mean,
#        'Rolling_Std': next_rolling_std,
#        **{f'lag_{j+1}': lag_values[-(j+1)] for j in range(7)}
#    }])
#
#    next_prediction = best_xgb_model.predict(input_features)[0]
#    future_predictions.append(next_prediction)
#    last_date = next_date
#
## === שלב 2: גרף תחזית עתידית על פני 7 ימים ===
#future_dates = pd.date_range(start=sales_with_lags['Date'].max() + timedelta(days=1), periods=7)
#
#plt.figure(figsize=(12, 5))
#plt.plot(sales_with_lags['Date'], sales_with_lags['Total_Revenue'], label='Actual', color='black')
#plt.plot(future_dates, future_predictions, label='7-Day Forecast (XGBoost)', linestyle='--', color='green')
#plt.title('Forecast of Revenue for the Next 7 Days')
#plt.xlabel('Date')
#plt.ylabel('Revenue')
#plt.legend()
#plt.grid(True)
#plt.tight_layout()
#plt.show()
#
#
#
#def print_business_insights(monthly_avg, weekday_avg, weekend_avg, weekday_avg_nonweekend, rmse_scores):
#    print("\nSummary and Recommendations for Your Business:")
#    print(f"1. Average revenue is highest in month {monthly_avg.idxmax()} and lowest in month {monthly_avg.idxmin()}. Consider planning marketing campaigns or special offers during the slower months.")
#    print(f"2. On average, weekends generate higher revenue (${weekend_avg:.2f}) compared to weekdays (${weekday_avg_nonweekend:.2f}). Increasing marketing efforts or promotions during weekends could boost sales.")
#    print(f"3. During the weekdays, the day with the highest revenue is day {weekday_avg.idxmax()} and the lowest is day {weekday_avg.idxmin()}. Adjusting staffing and resources accordingly may improve efficiency.")
#    print("4. It's recommended to continuously monitor these trends and adjust your business strategy as seasonal or market changes occur.")
#    print("\nModel Accuracy Summary (RMSE):")
#    for model_name, rmse in rmse_scores.items():
#        print(f" - {model_name}: RMSE = {rmse:.2f}")
#
## Example usage:
#rmse_scores = {
#    'XGBoost': rmse_xgb,
#    'Gradient Boosting': rmse_gb,
#    'SVR': rmse_svr
#}
#print_business_insights(monthly_avg, weekday_avg, weekend_avg, weekday_avg_nonweekend, rmse_scores)
