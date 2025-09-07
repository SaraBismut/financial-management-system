import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from sklearn.model_selection import train_test_split
from sklearn.linear_model import LinearRegression
from sklearn.metrics import mean_squared_error, r2_score
import json
import mysql.connector
from mysql.connector import Error

# פונקציה לטעינת נתונים ממסד הנתונים
def load_data_for_regression():
    conn = None
    try:
        conn = mysql.connector.connect(
            host="localhost",
            user="root",
            password="ssab328!",
            database="BusinessDB"
        )
        if conn.is_connected():
            print("Connected to MySQL database for regression model")

        # שאילתה מתוקנת:
        # 1. 's.date' כדי לפתור עמימות בעמודה 'date'.
        # 2. 'SUM(IFNULL(e.amount, 0))' כדי לפתור את שגיאת ONLY_FULL_GROUP_BY.
        query = """
        SELECT
            s.date,  -- תיקון: צוין מאיזו טבלה לקחת את ה-date כדי למנוע עמימות
            SUM(total_revenue) AS revenue,
            SUM(IFNULL(e.amount, 0)) AS expenses, -- תיקון: צבירת 'e.amount' כדי להתאים ל-ONLY_FULL_GROUP_BY
            (SUM(total_revenue) - SUM(IFNULL(e.amount, 0))) AS profit -- יש לצבור גם כאן
        FROM Sale s
        LEFT JOIN (
            SELECT date, SUM(amount) AS amount
            FROM Expense
            GROUP BY date
        ) e ON s.date = e.date
        GROUP BY s.date
        ORDER BY s.date  -- תיקון: צוין מאיזו טבלה לקחת את ה-date כדי למנוע עמימות
        """
        
        df = pd.read_sql(query, conn)
        df['date'] = pd.to_datetime(df['date'])
        
        return df

    except Error as e:
        print(f"Error connecting to MySQL or loading data for regression: {e}")
        return pd.DataFrame()
    finally:
        if conn and conn.is_connected():
            conn.close()
            print("MySQL connection closed for regression model")


def run_regression_model(df):
    if df.empty or 'profit' not in df.columns or 'revenue' not in df.columns or 'expenses' not in df.columns:
        return {"error": "No data or required columns ('profit', 'revenue', 'expenses') found for regression model."}

    # בחר פיצ'רים (X) ועמודת יעד (y)
    features = ['revenue', 'expenses'] 
    target = 'profit'

    # וודא שאין ערכים חסרים בפיצ'רים וביעד
    df_clean = df.dropna(subset=features + [target])

    if df_clean.empty:
        return {"error": "Insufficient clean data for regression."}

    X = df_clean[features]
    y = df_clean[target]

    X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, random_state=42)

    model = LinearRegression()
    model.fit(X_train, y_train)

    predictions = model.predict(X_test)
    mse = mean_squared_error(y_test, predictions)
    r2 = r2_score(y_test, predictions)

    # הכנת נתונים לגרף
    plot_data = {
        "actual_profit": y_test.reset_index(drop=True).tolist(),
        "predicted_profit": predictions.tolist()
    }

    return {
        "message": "Regression model executed.",
        "mean_squared_error": mse,
        "r2_score": r2,
        "coefficients": dict(zip(features, model.coef_)),
        "intercept": model.intercept_,
        "plot_data": plot_data
    }

# פונקציה ראשית
def main():
    df = load_data_for_regression()
    if df.empty:
        print(json.dumps({"error": "Failed to load data for Regression model."}))
        return

    results = run_regression_model(df)
    
    # הדפסת התוצאות כ-JSON
    print(json.dumps(results, indent=4))

    # יצירת הגרף
    if "plot_data" in results and results["plot_data"]:
        actual_profit = np.array(results["plot_data"]["actual_profit"])
        predicted_profit = np.array(results["plot_data"]["predicted_profit"])

        plt.figure(figsize=(10, 6))
        plt.scatter(actual_profit, predicted_profit, alpha=0.7)
        plt.plot([actual_profit.min(), actual_profit.max()], [actual_profit.min(), actual_profit.max()], 'r--', label='Ideal Prediction')
        plt.title('Actual vs. Predicted Profit')
        plt.xlabel('Actual Profit')
        plt.ylabel('Predicted Profit')
        plt.grid(True)
        plt.legend()
        plt.tight_layout()
        plt.show()
    else:
        print("No plot data available.")

if __name__ == '__main__':
    main()