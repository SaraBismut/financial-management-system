import pandas as pd
import numpy as np
import mysql.connector
from sklearn.preprocessing import LabelEncoder, MinMaxScaler
from sklearn.model_selection import train_test_split
from sklearn.ensemble import RandomForestRegressor
from sklearn.metrics import mean_absolute_error, mean_squared_error
import matplotlib.pyplot as plt
import seaborn as sns
import warnings
warnings.filterwarnings("ignore")

def connect_db():
    return mysql.connector.connect(
        host="localhost",
        user="root",
        password="ssab328!",
        database="BusinessDB"
    )

def load_data():
    con = connect_db()
    
    sales_df = pd.read_sql("""
        SELECT date, payment_method, total_revenue
        FROM Sale
    """, con)
    
    expense_df = pd.read_sql("""
        SELECT date, category, payment_method, amount
        FROM Expense
    """, con)
    
    con.close()
    return sales_df, expense_df

def preprocess_data(sales_df, expense_df):
    sales_df['date'] = pd.to_datetime(sales_df['date'])
    expense_df['date'] = pd.to_datetime(expense_df['date'])

    sales_daily = sales_df.groupby('date').agg({
        'total_revenue': 'sum',
        'payment_method': lambda x: x.mode()[0] if not x.mode().empty else 'Unknown'
    }).reset_index()
    
    expense_daily = expense_df.groupby('date').agg({
        'amount': 'sum',
        'category': lambda x: x.mode()[0] if not x.mode().empty else 'Unknown',
        'payment_method': lambda x: x.mode()[0] if not x.mode().empty else 'Unknown'
    }).reset_index()

    data = pd.merge(sales_daily, expense_daily, on='date', how='outer')
    data['total_revenue'] = data['total_revenue'].fillna(0)
    data['amount'] = data['amount'].fillna(0)
    data['category'] = data['category'].fillna('Unknown')
    data['payment_method_x'] = data['payment_method_x'].fillna('Unknown')
    data['payment_method_y'] = data['payment_method_y'].fillna('Unknown')

    data['payment_method'] = data.apply(lambda row: row['payment_method_x'] if row['payment_method_x'] != 'Unknown' else row['payment_method_y'], axis=1)
    data.drop(columns=['payment_method_x', 'payment_method_y'], inplace=True)
    
    data['profit'] = data['total_revenue'] - data['amount']
    data['year'] = data['date'].dt.year
    data['month'] = data['date'].dt.month
    data['day'] = data['date'].dt.day
    
    return data

def prepare_features(data):
    label_encoder = LabelEncoder()
    data['category_enc'] = label_encoder.fit_transform(data['category'])
    data['payment_method_enc'] = label_encoder.fit_transform(data['payment_method'])
    
    features = ['total_revenue', 'amount', 'year', 'month', 'day', 'category_enc', 'payment_method_enc']
    X = data[features]
    y = data['profit']
    
    scaler = MinMaxScaler()
    X[['total_revenue', 'amount']] = scaler.fit_transform(X[['total_revenue', 'amount']])
    
    return X, y, data

def train_and_evaluate(X, y, data):
    X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, random_state=42)

    model = RandomForestRegressor(random_state=42)
    model.fit(X_train, y_train)

    y_pred = model.predict(X_test)
    mae = mean_absolute_error(y_test, y_pred)
    mse = mean_squared_error(y_test, y_pred)
    rmse = np.sqrt(mse)

    print(f"\nModel Performance:")
    print(f"MAE (Mean Absolute Error): {mae:.2f}")
    print(f"MSE (Mean Squared Error): {mse:.2f}")
    print(f"RMSE (Root Mean Squared Error): {rmse:.2f}")

    # 1. Historical Profit Line Chart
    plt.figure(figsize=(12, 4))
    sns.lineplot(data=data, x='date', y='profit')
    plt.title("Daily Profit Over Time")
    plt.xlabel("Date")
    plt.ylabel("Profit")
    plt.xticks(rotation=45)
    plt.tight_layout()
    plt.show()

    # 2. Predicted vs Actual Profit
    plt.figure(figsize=(8, 4))
    sns.scatterplot(x=y_test, y=y_pred, alpha=0.6)
    plt.plot([y_test.min(), y_test.max()], [y_test.min(), y_test.max()], 'r--')
    plt.xlabel("Actual Profit")
    plt.ylabel("Predicted Profit")
    plt.title("Predicted vs Actual Profit")
    plt.tight_layout()
    plt.show()

    # 3. Feature Importance
    feature_importances = model.feature_importances_
    feature_names = X.columns

    # Create a DataFrame for easier plotting
    importance_df = pd.DataFrame({'Feature': feature_names, 'Importance': feature_importances})
    importance_df = importance_df.sort_values(by='Importance', ascending=False)

    plt.figure(figsize=(10, 5))
    sns.barplot(x='Importance', y='Feature', data=importance_df) # תיקון כאן
    plt.title("Feature Importance")
    plt.xlabel("Importance")
    plt.ylabel("Feature")
    plt.tight_layout()
    plt.show()

if __name__ == '__main__':
    sales_df, expense_df = load_data()
    processed_data = preprocess_data(sales_df, expense_df)
    
    # וודא שיש מספיק נתונים לאחר העיבוד המקדים
    if not processed_data.empty and len(processed_data) > 1:
        X, y, data_for_plot = prepare_features(processed_data)
        
        # וודא שיש מספיק נתונים לאחר הכנת המאפיינים
        if not X.empty and len(X) > 1:
            train_and_evaluate(X, y, data_for_plot)
        else:
            print("Not enough features or samples after preparing features for training.")
    else:
        print("Not enough data after preprocessing. Please check your database tables.")




#import pandas as pd
#import numpy as np
#from sklearn.preprocessing import LabelEncoder, MinMaxScaler
#from sklearn.model_selection import train_test_split
#from sklearn.ensemble import RandomForestRegressor
#from sklearn.metrics import mean_absolute_error, mean_squared_error
#import matplotlib.pyplot as plt
#import seaborn as sns
#import warnings
#warnings.filterwarnings("ignore")
#
#def load_data_from_csv(file_path="business_data.csv"):
#    df = pd.read_csv(file_path)
#    return df
#
#def preprocess_data(data):
#    data['date'] = pd.to_datetime(data['date'])
#
#    sales_daily = data.groupby('date').agg({
#        'total_revenue': 'sum',
#        'payment_method': lambda x: x.mode()[0] if not x.mode().empty else 'Unknown'
#    }).reset_index()
#    
#    expense_daily = data.groupby('date').agg({
#        'amount': 'sum',
#        'category': lambda x: x.mode()[0] if not x.mode().empty else 'Unknown',
#        'payment_method': lambda x: x.mode()[0] if not x.mode().empty else 'Unknown'
#    }).reset_index()
#
#    merged = pd.merge(sales_daily, expense_daily, on='date', how='outer', suffixes=('_sales', '_expense'))
#    merged['total_revenue'] = merged['total_revenue'].fillna(0)
#    merged['amount'] = merged['amount'].fillna(0)
#    merged['category'] = merged['category'].fillna('Unknown')
#    merged['payment_method_sales'] = merged['payment_method_sales'].fillna('Unknown')
#    merged['payment_method_expense'] = merged['payment_method_expense'].fillna('Unknown')
#
#    merged['payment_method'] = merged.apply(
#        lambda row: row['payment_method_sales'] if row['payment_method_sales'] != 'Unknown' else row['payment_method_expense'], axis=1
#    )
#    merged.drop(columns=['payment_method_sales', 'payment_method_expense'], inplace=True)
#
#    merged['profit'] = merged['total_revenue'] - merged['amount']
#    merged['year'] = merged['date'].dt.year
#    merged['month'] = merged['date'].dt.month
#    merged['day'] = merged['date'].dt.day
#
#    return merged
#
#def prepare_features(data):
#    label_encoder = LabelEncoder()
#    data['category_enc'] = label_encoder.fit_transform(data['category'])
#    data['payment_method_enc'] = label_encoder.fit_transform(data['payment_method'])
#    
#    features = ['total_revenue', 'amount', 'year', 'month', 'day', 'category_enc', 'payment_method_enc']
#    X = data[features]
#    y = data['profit']
#    
#    scaler = MinMaxScaler()
#    X[['total_revenue', 'amount']] = scaler.fit_transform(X[['total_revenue', 'amount']])
#    
#    return X, y, data
#
#def train_and_evaluate(X, y, data):
#    X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, random_state=42)
#
#    model = RandomForestRegressor(random_state=42)
#    model.fit(X_train, y_train)
#
#    y_pred = model.predict(X_test)
#    mae = mean_absolute_error(y_test, y_pred)
#    mse = mean_squared_error(y_test, y_pred)
#    rmse = np.sqrt(mse)
#
#    print(f"\nModel Performance:")
#    print(f"MAE: {mae:.2f}")
#    print(f"MSE: {mse:.2f}")
#    print(f"RMSE: {rmse:.2f}")
#
#    plt.figure(figsize=(12, 4))
#    sns.lineplot(data=data, x='date', y='profit')
#    plt.title("Daily Profit Over Time")
#    plt.xlabel("Date")
#    plt.ylabel("Profit")
#    plt.xticks(rotation=45)
#    plt.tight_layout()
#    plt.show()
#
#    plt.figure(figsize=(8, 4))
#    sns.scatterplot(x=y_test, y=y_pred, alpha=0.6)
#    plt.plot([y_test.min(), y_test.max()], [y_test.min(), y_test.max()], 'r--')
#    plt.xlabel("Actual Profit")
#    plt.ylabel("Predicted Profit")
#    plt.title("Predicted vs Actual Profit")
#    plt.tight_layout()
#    plt.show()
#
#    feature_importances = model.feature_importances_
#    feature_names = X.columns
#
#    plt.figure(figsize=(10, 5))
#    sns.barplot(x=feature_importances, y=feature_names)
#    plt.title("Feature Importances")
#    plt.tight_layout()
#    plt.show()
#
## שימוש בקוד
#data_df = load_data_from_csv("business_data.csv")
#processed = preprocess_data(data_df)
#X, y, final_data = prepare_features(processed)
#train_and_evaluate(X, y, final_data)
#