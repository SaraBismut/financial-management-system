import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import seaborn as sns
from sklearn.svm import SVC
from sklearn.naive_bayes import GaussianNB
from sklearn.model_selection import train_test_split
from sklearn.metrics import classification_report
from statsmodels.tsa.holtwinters import ExponentialSmoothing
from statsmodels.tsa.arima.model import ARIMA
from statsmodels.tsa.seasonal import seasonal_decompose
import mysql.connector
from mysql.connector import Error
import json
import warnings

# Suppress specific warnings from statsmodels
warnings.filterwarnings("ignore", category=UserWarning, module="statsmodels")
warnings.filterwarnings("ignore", category=FutureWarning, module="statsmodels")
warnings.filterwarnings("ignore", category=DeprecationWarning, module="statsmodels")


# --- פונקציה לטעינת נתונים מהמסד ---

def load_data_from_db():
    conn = None
    try:
        conn = mysql.connector.connect(
            host="localhost",
            user="root",
            password="ssab328!",
            database="BusinessDB"
        )
        if conn.is_connected():
            print("Connected to MySQL database")

        sales_query = """
        SELECT date, SUM(total_revenue) AS total_revenue
        FROM Sale
        GROUP BY date
        ORDER BY date
        """
        expenses_query = """
        SELECT date, SUM(amount) AS total_amount
        FROM Expense
        GROUP BY date
        ORDER BY date
        """

        df_sales = pd.read_sql(sales_query, conn)
        df_expenses = pd.read_sql(expenses_query, conn)

        df_sales['date'] = pd.to_datetime(df_sales['date'])
        df_expenses['date'] = pd.to_datetime(df_expenses['date'])

        df_sales.set_index('date', inplace=True)
        df_expenses.set_index('date', inplace=True)

        df_combined = pd.merge(
            df_sales,
            df_expenses,
            left_index=True,
            right_index=True,
            how='outer'
        ).fillna(0)

        df_combined.rename(columns={
            'total_revenue': 'revenue',
            'total_amount': 'expenses'
        }, inplace=True)

        df_combined['profit'] = df_combined['revenue'] - df_combined['expenses']

        df_combined.reset_index(inplace=True)
        df_combined.rename(columns={'index': 'date'}, inplace=True)

        return df_combined

    except Error as e:
        print(f"Error connecting to MySQL or executing query: {e}")
        return pd.DataFrame()
    finally:
        if conn and conn.is_connected():
            conn.close()
            print("MySQL connection closed")

# --- פונקציה לטעינת נתונים מקובץ CSV (אם רוצים להשתמש בקבצים) ---
def load_data_from_csv(file_path):
    try:
        df = pd.read_csv(file_path)
        df['date'] = pd.to_datetime(df['date'])
        return df
    except FileNotFoundError:
        print(f"Error: File not found at {file_path}")
        return pd.DataFrame()
    except Exception as e:
        print(f"Error loading data from CSV: {e}")
        return pd.DataFrame()

# --- פונקציה כללית לטעינת נתונים (יכולה לבחור בין DB ל-CSV) ---
def load_data():
    df_db = load_data_from_db()
    if not df_db.empty:
        return df_db
    else:
        print("Could not load data from database. Returning empty DataFrame.")
        return pd.DataFrame()

# --- פונקציות חיזוי ואנליזה ---

# 1. Holt-Winters Forecasting
def forecast_holt_winters(df, forecast_type, periods=12):
    if df.empty or forecast_type not in df.columns:
        return {"error": f"DataFrame is empty or '{forecast_type}' column not found."}

    df_ts = df.set_index('date')
    series_to_forecast = df_ts[forecast_type]

    series_to_forecast = series_to_forecast.asfreq('D').fillna(method='ffill')

    try:
        model = ExponentialSmoothing(
            series_to_forecast,
            seasonal_periods=7,
            trend='add',
            seasonal='add'
        )
        hw_fit = model.fit()
        forecast = hw_fit.forecast(periods)

        # המרת התאריכים למחרוזות לפני המרה ל-dict
        actual_data_list = series_to_forecast.reset_index()
        actual_data_list['date'] = actual_data_list['date'].dt.strftime('%Y-%m-%d')
        actual_data_list = actual_data_list.to_dict(orient='records')

        forecast_data_list = forecast.reset_index()
        forecast_data_list['index'] = forecast_data_list['index'].dt.strftime('%Y-%m-%d')
        forecast_data_list.rename(columns={'index': 'date'}, inplace=True)
        forecast_data_list = forecast_data_list.to_dict(orient='records')

        return {
            "forecast_type": forecast_type,
            "actual_data": actual_data_list,
            "forecast_data": forecast_data_list,
            "series_to_forecast": series_to_forecast, # For plotting
            "forecast_series": forecast # For plotting
        }
    except Exception as e:
        return {"error": f"Holt-Winters forecasting failed: {str(e)}"}

# Helper function for ARIMA order optimization
def optimize_arima_order(series, p_max, d_max, q_max):
    best_aic = float('inf')
    best_order = None
    for p in range(p_max + 1):
        for d in range(d_max + 1):
            for q in range(q_max + 1):
                try:
                    model = ARIMA(series, order=(p, d, q))
                    results = model.fit()
                    if results.aic < best_aic:
                        best_aic = results.aic
                        best_order = (p, d, q)
                except:
                    continue
    return best_order

# 2. ARIMA Forecasting
def forecast_arima(df, forecast_type, periods=12):
    if df.empty or forecast_type not in df.columns:
        return {"error": f"DataFrame is empty or '{forecast_type}' column not found."}

    df_ts = df.set_index('date')
    series_to_forecast = df_ts[forecast_type]

    series_to_forecast = series_to_forecast.asfreq('D').fillna(method='ffill')

    try:
        # Optimize ARIMA order
        optimal_order = optimize_arima_order(series_to_forecast, p_max=5, d_max=2, q_max=5)
        if optimal_order is None:
            return {"error": "Could not find an optimal ARIMA order."}

        model = ARIMA(series_to_forecast, order=optimal_order)
        arima_fit = model.fit()
        forecast = arima_fit.forecast(steps=periods)

        # המרת התאריכים למחרוזות לפני המרה ל-dict
        actual_data_list = series_to_forecast.reset_index()
        actual_data_list['date'] = actual_data_list['date'].dt.strftime('%Y-%m-%d')
        actual_data_list = actual_data_list.to_dict(orient='records')

        forecast_data_list = forecast.reset_index()
        forecast_data_list['index'] = forecast_data_list['index'].dt.strftime('%Y-%m-%d')
        forecast_data_list.rename(columns={'index': 'date'}, inplace=True)
        forecast_data_list = forecast_data_list.to_dict(orient='records')

        return {
            "forecast_type": forecast_type,
            "actual_data": actual_data_list,
            "forecast_data": forecast_data_list,
            "optimal_arima_order": optimal_order,
            "series_to_forecast": series_to_forecast, # For plotting
            "forecast_series": forecast # For plotting
        }
    except Exception as e:
        return {"error": f"ARIMA forecasting failed: {str(e)}"}

# 3. Time Series Decomposition (מציאת מגמה, עונתיות ורעש)
def perform_seasonal_decompose(df, series_name='profit'):
    if df.empty or series_name not in df.columns:
        return {"error": f"DataFrame is empty or '{series_name}' column not found for decomposition."}

    df_ts = df.set_index('date')
    series_to_decompose = df_ts[series_name]

    series_to_decompose = series_to_decompose.asfreq('D').fillna(method='ffill')

    try:
        decomposition = seasonal_decompose(series_to_decompose, model='additive', period=7)

        # המרת התאריכים למחרוזות לפני המרה ל-dict
        observed_list = decomposition.observed.reset_index()
        observed_list['date'] = observed_list['date'].dt.strftime('%Y-%m-%d')
        observed_list = observed_list.to_dict(orient='records')

        trend_list = decomposition.trend.reset_index()
        trend_list['date'] = trend_list['date'].dt.strftime('%Y-%m-%d')
        trend_list = trend_list.to_dict(orient='records')

        seasonal_list = decomposition.seasonal.reset_index()
        seasonal_list['date'] = seasonal_list['date'].dt.strftime('%Y-%m-%d')
        seasonal_list = seasonal_list.to_dict(orient='records')

        residual_list = decomposition.resid.reset_index()
        residual_list['date'] = residual_list['date'].dt.strftime('%Y-%m-%d')
        residual_list = residual_list.to_dict(orient='records')

        return {
            "series_name": series_name,
            "observed": observed_list,
            "trend": trend_list,
            "seasonal": seasonal_list,
            "residual": residual_list,
            "decomposition_object": decomposition # For plotting
        }
    except Exception as e:
        return {"error": f"Seasonal decomposition failed: {str(e)}"}

# 4. Correlation Matrix
def generate_correlation_matrix(df):
    if df.empty:
        return {"error": "DataFrame is empty for correlation matrix."}

    numeric_df = df.select_dtypes(include=np.number)
    if numeric_df.empty:
        return {"error": "No numeric columns found for correlation matrix."}

    corr_matrix = numeric_df.corr()
    return {"correlation_matrix_dict": corr_matrix.to_dict(orient='records'), "correlation_matrix_df": corr_matrix}

# 5. Financial Classification
def classify_financial_data(df):
    if df.empty or 'profit' not in df.columns:
        return {"error": "DataFrame is empty or 'profit' column not found for classification."}

    df_class = df.copy()

    # Dynamic thresholds for classification
    mean_profit = df_class['profit'].mean()
    std_profit = df_class['profit'].std()

    def classify_profit(profit_val):
        if profit_val < mean_profit - std_profit:
            return 'At Risk'
        elif profit_val > mean_profit + std_profit:
            return 'Growing'
        else:
            return 'Stable'

    df_class['profit_category'] = df_class['profit'].apply(classify_profit)

    features = df_class[['revenue', 'expenses']].fillna(0)
    target = df_class['profit_category']

    if features.empty or target.empty or target.nunique() < 2:
        return {"error": "Insufficient data for classification or not enough unique categories."}

    X_train, X_test, y_train, y_test = train_test_split(features, target, test_size=0.3, random_state=42, stratify=target)

    svm_model = SVC()
    svm_model.fit(X_train, y_train)
    svm_predictions = svm_model.predict(X_test)
    svm_report = classification_report(y_test, svm_predictions, output_dict=True, zero_division=0)

    nb_model = GaussianNB()
    nb_model.fit(X_train, y_train)
    nb_predictions = nb_model.predict(X_test)
    nb_report = classification_report(y_test, nb_predictions, output_dict=True, zero_division=0)

    classification_counts = df_class['profit_category'].value_counts().to_dict()

    return {
        "classification_report_svm": svm_report,
        "classification_report_naive_bayes": nb_report,
        "profit_category_distribution": classification_counts,
        "classified_df": df_class, # For plotting
        "mean_profit": mean_profit, # For plotting
        "std_profit": std_profit # For plotting
    }

# --- פונקציות לויזואליזציה ---

def plot_financial_metrics_over_time(df):
    if df.empty:
        print("DataFrame is empty, cannot plot financial metrics over time.")
        return
    df_plot = df.set_index('date')
    plt.figure(figsize=(12, 7))
    df_plot[['revenue', 'expenses', 'profit']].plot(ax=plt.gca())
    plt.title('Financial Metrics Over Time')
    plt.xlabel('Date')
    plt.ylabel('Amount')
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    plt.show()


def plot_financial_status_classification(classified_df, mean_profit, std_profit):
    if classified_df.empty:
        print("Classified DataFrame is empty, cannot plot financial status classification.")
        return

    plt.figure(figsize=(10, 6))
    sns.histplot(
        data=classified_df,
        x='profit',
        hue='profit_category',
        palette={'At Risk': 'red', 'Stable': 'orange', 'Growing': 'green'},
        bins=30,
        kde=True
    )
    plt.axvline(mean_profit - std_profit, color='red', linestyle='--', label='Mean - Std Dev (At Risk Threshold)')
    plt.axvline(mean_profit + std_profit, color='green', linestyle='--', label='Mean + Std Dev (Growing Threshold)')
    plt.title("Financial Status Classification Based on Profit")
    plt.xlabel("Profit")
    plt.ylabel("Frequency")
    plt.legend()
    plt.tight_layout()
    plt.show()

def plot_holt_winters_forecast(actual_series, forecast_series, forecast_type):
    if actual_series.empty or forecast_series.empty:
        print("Actual or forecast series is empty, cannot plot Holt-Winters forecast.")
        return
    plt.figure(figsize=(12, 7))
    actual_series.plot(label='Actual', ax=plt.gca())
    forecast_series.plot(label='Forecast', ax=plt.gca())
    plt.title(f'Holt-Winters Forecast of {forecast_type}')
    plt.xlabel('Date')
    plt.ylabel(forecast_type.capitalize())
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    plt.show()

def plot_arima_forecast(actual_series, forecast_series, forecast_type, optimal_order):
    if actual_series.empty or forecast_series.empty:
        print("Actual or forecast series is empty, cannot plot ARIMA forecast.")
        return
    plt.figure(figsize=(12, 7))
    actual_series.plot(label='Actual', ax=plt.gca())
    forecast_series.plot(label='Forecast', ax=plt.gca())
    plt.title(f'ARIMA Forecast of {forecast_type} (Order: {optimal_order})')
    plt.xlabel('Date')
    plt.ylabel(forecast_type.capitalize())
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    plt.show()


# --- פונקציה ראשית להרצה ---
def main():
    df = load_data()

    if df.empty:
        print(json.dumps({"error": "Failed to load data from database or CSV."}))
        return

    import sys
    forecast_type = "profit"
    if len(sys.argv) > 1:
        forecast_type = sys.argv[1]

    results = {}

    # --- Perform forecasting and analysis ---
    if forecast_type in df.columns:
        holt_winters_res = forecast_holt_winters(df, forecast_type)
        results['holt_winters_forecast'] = {k: v for k, v in holt_winters_res.items() if k not in ["series_to_forecast", "forecast_series"]}
        if "error" not in holt_winters_res:
            plot_holt_winters_forecast(holt_winters_res["series_to_forecast"], holt_winters_res["forecast_series"], forecast_type)

        arima_res = forecast_arima(df, forecast_type)
        results['arima_forecast'] = {k: v for k, v in arima_res.items() if k not in ["series_to_forecast", "forecast_series"]}
        if "error" not in arima_res:
            plot_arima_forecast(arima_res["series_to_forecast"], arima_res["forecast_series"], forecast_type, arima_res["optimal_arima_order"])


    classification_res = classify_financial_data(df)
    results['financial_classification'] = {k: v for k, v in classification_res.items() if k not in ["classified_df", "mean_profit", "std_profit"]}
    if "error" not in classification_res:
        plot_financial_status_classification(classification_res["classified_df"], classification_res["mean_profit"], classification_res["std_profit"])


    # --- Plot general financial metrics ---
    plot_financial_metrics_over_time(df)


    print(json.dumps(results, indent=4))

if __name__ == '__main__':
    main()



#import pandas as pd
#import numpy as np
#import matplotlib.pyplot as plt
#import seaborn as sns
#from sklearn.svm import SVC
#from sklearn.naive_bayes import GaussianNB
#from sklearn.model_selection import train_test_split
#from sklearn.metrics import classification_report
#from statsmodels.tsa.holtwinters import ExponentialSmoothing # type: ignore
#from statsmodels.tsa.arima.model import ARIMA # type: ignore
#from statsmodels.tsa.seasonal import seasonal_decompose # type: ignore
#
## טעינת הנתונים משני קבצי CSV ומיזוגם
#def load_data():
#    df_db = pd.read_csv("financial_db_data.csv", parse_dates=["date"])
#    df_balance = pd.read_csv("balance_cashflow_data.csv", parse_dates=["date"])
#    df = pd.merge(df_db, df_balance, on="date", how="inner")
#    return df
#
## סיווג מצב פיננסי
#from sklearn.model_selection import train_test_split
#from sklearn.svm import SVC
#from sklearn.naive_bayes import GaussianNB
#from sklearn.metrics import classification_report
#from statsmodels.tsa.holtwinters import ExponentialSmoothing
#import matplotlib.pyplot as plt
#import seaborn as sns
#
#def classify_financial_status(df):
#    df = df.copy()
#
#    # Calculate mean and standard deviation of profit
#    mean_profit = df['profit'].mean()
#    std_profit = df['profit'].std()
#
#    # Classification based on dynamic thresholds
#    def classify(profit):
#        if profit < mean_profit - std_profit:
#            return 'At Risk'
#        elif profit > mean_profit + std_profit:
#            return 'Growing'
#        else:
#            return 'Stable'
#
#    df['status'] = df['profit'].apply(classify)
#
#    # Machine Learning
#    features = ['revenue', 'expenses', 'profit', 'cashflow', 'liabilities', 'equity']
#    X = df[features]
#    y = df['status']
#    X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, random_state=42)
#
#    # Support Vector Machine
#    svm_model = SVC()
#    svm_model.fit(X_train, y_train)
#    svm_predictions = svm_model.predict(X_test)
#    print("SVM Classification Report:")
#    print(classification_report(y_test, svm_predictions))
#
#    # Naive Bayes
#    nb_model = GaussianNB()
#    nb_model.fit(X_train, y_train)
#    nb_predictions = nb_model.predict(X_test)
#    print("Naive Bayes Classification Report:")
#    print(classification_report(y_test, nb_predictions))
#
#    #  Profit distribution and classification visualization
#    plt.figure(figsize=(10, 6))
#    sns.histplot(
#        data=df,
#        x='profit',
#        hue='status',
#        palette={'At Risk': 'red', 'Stable': 'orange', 'Growing': 'green'},
#        bins=30
#    )
#
#    # Threshold lines
#    plt.axvline(mean_profit - std_profit, color='red', linestyle='--', label='Mean - Std Dev')
#    plt.axvline(mean_profit + std_profit, color='green', linestyle='--', label='Mean + Std Dev')
#
#    plt.title("Financial Status Classification Based on Profit")
#    plt.xlabel("Profit")
#    plt.ylabel("Number of Records")
#    plt.legend()
#    plt.tight_layout()
#    plt.show()
#
#
#def forecast_holt_winters(df):
#    df = df.copy()
#    df.set_index('date', inplace=True)
#
#    model = ExponentialSmoothing(df['profit'], trend='add', seasonal='add', seasonal_periods=12)
#    hw_fit = model.fit()
#    forecast = hw_fit.forecast(12)
#
#    df['profit'].plot(label='Actual', figsize=(10, 6))
#    forecast.plot(label='Forecast', legend=True)
#    plt.title('Holt-Winters Forecast of Profit')
#    plt.xlabel("Date")
#    plt.ylabel("Profit")
#    plt.legend()
#    plt.tight_layout()
#    plt.show()
#
## חיזוי ARIMA
#def forecast_arima(df):
#    df = df.copy()
#    df.set_index('date', inplace=True)
#    model = ARIMA(df['profit'], order=(1, 1, 1))
#    arima_fit = model.fit()
#    forecast = arima_fit.forecast(steps=12)
#    df['profit'].plot(label='Actual', figsize=(10, 6))
#    forecast.plot(label='Forecast', legend=True)
#    plt.title('ARIMA Forecast')
#    plt.show()
#
## ויזואליזציה
#def visualize_data(df):
#    df = df.copy()
#    df.set_index('date', inplace=True)
#    df[['revenue', 'expenses', 'profit']].plot(figsize=(10, 6))
#    plt.title('Financial Metrics Over Time')
#    plt.show()
#
#    # מפת חום של מתאמים
#    corr = df.corr()
#    sns.heatmap(corr, annot=True, cmap='coolwarm')
#    plt.title('Correlation Matrix')
#    plt.show()
#
#    # ניתוח עונתיות
#    decomposition = seasonal_decompose(df['profit'], model='additive', period=12)
#    decomposition.plot()
#    plt.show()
#
## הרצת כל הפונקציות
#def main():
#    df = load_data()
#    classify_financial_status(df)
#    forecast_holt_winters(df)
#    forecast_arima(df)
#    visualize_data(df)
#
#if __name__ == "__main__":
#    main()
