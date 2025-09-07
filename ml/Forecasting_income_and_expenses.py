import pandas as pd
from sklearn.svm import SVR
from sklearn.model_selection import train_test_split, GridSearchCV
from sklearn.preprocessing import MinMaxScaler, LabelEncoder
from sklearn.metrics import mean_squared_error
import numpy as np
import matplotlib.pyplot as plt
from sqlalchemy import create_engine
import logging

# הגדרת לוגינג
logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(levelname)s - %(message)s')

# --- הגדרות חיבור למסד הנתונים ---
user = 'root'
password = 'ssab328!'
host = 'localhost'
port = 3306
database = 'BusinessDB'

connection_string = f'mysql+mysqlconnector://{user}:{password}@{host}:{port}/{database}'
engine = create_engine(connection_string)

# --- טעינת נתונים ממסד הנתונים ---
# קריאת נתוני מכירות מטבלת 'Sale' בצירוף טבלת 'Product' כדי לקבל את הקטגוריה ואת selling_price
sales_query = """
SELECT
    S.date AS Date,
    P.category AS Category,  -- קבלת הקטגוריה מטבלת Product
    P.selling_price AS SellingPrice, -- תיקון: קבלת selling_price מטבלת Product
    S.total_revenue AS Revenue,
    S.customer_id AS CustomerID,
    S.payment_method AS PaymentMethod
FROM Sale AS S
JOIN Product AS P ON S.product_id = P.product_id
"""
try:
    sales_df = pd.read_sql(sales_query, engine)
    logging.info("Sales data loaded successfully.")
except Exception as e:
    logging.error(f"Error loading sales data: {e}")
    sales_df = pd.DataFrame() # החזר DataFrame ריק במקרה של שגיאה

# קריאת נתוני הוצאות מטבלת 'Expense'
expense_query = """
SELECT
    date AS Date,
    category AS Category,
    amount AS ExpenseAmount,
    payment_method AS PaymentMethod
FROM Expense
"""
try:
    expense_df = pd.read_sql(expense_query, engine)
    logging.info("Expense data loaded successfully.")
except Exception as e:
    logging.error(f"Error loading expense data: {e}")
    expense_df = pd.DataFrame() # החזר DataFrame ריק במקרה של שגיאה

# וודא שהנתונים אינם ריקים לפני המשך העיבוד
if sales_df.empty and expense_df.empty:
    logging.error("No data loaded from both sales and expenses. Exiting.")
    exit()

# --- עיבוד מקדים של הנתונים (Data Preprocessing) ---

# מיזוג נתוני המכירות וההוצאות לפי עמודת 'Date'
data = pd.merge(sales_df, expense_df, on='Date', how='outer', suffixes=('_sale', '_expense'))

# אם יש עמודות 'Category' משני המקורות, נטפל בהן.
# לדוגמה, נאחד אותן לעמודה אחת או נבחר באחת מהן.
# כרגע, בגלל suffix, יהיו Category_sale ו-Category_expense.
# עבור המודלים שלנו, נצטרך עמודת Category אחת.
# נשלב את הקטגוריות ונמלא חסרים.
# ראשית, נשלב את עמודות ה-PaymentMethod גם כן אם הן קיימות משני הצדדים
# (אנו מניחים כרגע ש PaymentMethod_sale ו- PaymentMethod_expense מקבילים).
# אם לא, יש לטפל בהן בנפרד או למזג באופן חכם יותר.
data['PaymentMethod'] = data['PaymentMethod_sale'].fillna(data['PaymentMethod_expense'])
data['Category'] = data['Category_sale'].fillna(data['Category_expense'])

# נמחק את העמודות המקוריות כדי להימנע מכפילויות ולמנוע בלבול במודלים
data.drop(columns=['Category_sale', 'Category_expense', 'PaymentMethod_sale', 'PaymentMethod_expense'], errors='ignore', inplace=True)


data['Date'] = pd.to_datetime(data['Date'])
data.fillna(0, inplace=True) # מילוי כל שאר ערכי ה-NaN באפס

data['Year'] = data['Date'].dt.year
data['Month'] = data['Date'].dt.month
data['Day'] = data['Date'].dt.day

label_encoder = LabelEncoder()
# יש לוודא שכל העמודות שאנו מנסים לקודד קיימות
categorical_cols = ['Category', 'PaymentMethod']
for col in categorical_cols:
    if col in data.columns:
        # וודא שהעמודה היא מסוג string לפני הקידוד
        data[col] = label_encoder.fit_transform(data[col].astype(str))
    else:
        logging.warning(f"Categorical column '{col}' not found in merged DataFrame. Skipping encoding for it.")

scaler = MinMaxScaler()
# יש לוודא שהעמודות קיימות לפני הנורמליזציה
columns_to_scale = []
if 'Revenue' in data.columns:
    columns_to_scale.append('Revenue')
if 'ExpenseAmount' in data.columns:
    columns_to_scale.append('ExpenseAmount')

if columns_to_scale:
    data[columns_to_scale] = scaler.fit_transform(data[columns_to_scale])
else:
    logging.warning("No 'Revenue' or 'ExpenseAmount' columns found for scaling.")


# --- מודל 1: חיזוי הוצאות (Expense Prediction) באמצעות SVR ---
if 'ExpenseAmount' in data.columns:
    X_expense_cols = ['Revenue', 'SellingPrice', 'Year', 'Month', 'Day']
    if 'Category' in data.columns:
        X_expense_cols.append('Category')
    if 'PaymentMethod' in data.columns:
        X_expense_cols.append('PaymentMethod')

    # וודא שכל העמודות ב-X_expense_cols קיימות ב-data
    X_expense = data[X_expense_cols].dropna() # נפיל שורות עם NaN רק עבור הפיצ'רים הללו
    y_expense = data.loc[X_expense.index, 'ExpenseAmount'] # יעד מתאים לשורות שנבחרו

    if not X_expense.empty and len(X_expense) > 1: # וודא שיש מספיק נתונים לאימון
        X_train_e, X_test_e, y_train_e, y_test_e = train_test_split(X_expense, y_expense, test_size=0.2, random_state=42)

        grid_e = GridSearchCV(
            SVR(),
            {
                'C': [0.1, 1, 10],
                'gamma': ['scale', 'auto'],
                'kernel': ['rbf', 'linear']
            },
            cv=5,
            scoring='neg_mean_squared_error',
            n_jobs=-1
        )
        grid_e.fit(X_train_e, y_train_e)
        best_model_expense = grid_e.best_estimator_
        y_pred_expense = best_model_expense.predict(X_test_e)
        mse_expense = mean_squared_error(y_test_e, y_pred_expense)
        logging.info(f"MSE for Expense Prediction: {mse_expense:.4f}")

        plt.figure(figsize=(10,5))
        plt.plot(y_test_e.values, label='Real Expense')
        plt.plot(y_pred_expense, label='Predicted Expense')
        plt.title('Real vs Predicted Expenses')
        plt.legend()
        plt.show()
    else:
        logging.warning("Not enough data for Expense Prediction model training. Skipping.")
else:
    logging.warning("No 'ExpenseAmount' column found. Skipping Expense Prediction model.")


# --- מודל 2: חיזוי הכנסות (Revenue Prediction) באמצעות SVR ---
if 'Revenue' in data.columns:
    X_revenue_cols = ['SellingPrice', 'Year', 'Month', 'Day']
    if 'Category' in data.columns:
        X_revenue_cols.append('Category')
    if 'PaymentMethod' in data.columns:
        X_revenue_cols.append('PaymentMethod')

    X_revenue = data[X_revenue_cols].dropna()
    y_revenue = data.loc[X_revenue.index, 'Revenue']

    if not X_revenue.empty and len(X_revenue) > 1: # וודא שיש מספיק נתונים לאימון
        X_train_r, X_test_r, y_train_r, y_test_r = train_test_split(X_revenue, y_revenue, test_size=0.2, random_state=42)

        grid_r = GridSearchCV(
            SVR(),
            {
                'C': [0.1, 1, 10],
                'gamma': ['scale', 'auto'],
                'kernel': ['rbf', 'linear']
            },
            cv=5,
            scoring='neg_mean_squared_error',
            n_jobs=-1
        )
        grid_r.fit(X_train_r, y_train_r)
        best_model_revenue = grid_r.best_estimator_
        y_pred_revenue = best_model_revenue.predict(X_test_r)
        mse_revenue = mean_squared_error(y_test_r, y_pred_revenue)
        logging.info(f"MSE for Revenue Prediction: {mse_revenue:.4f}")

        plt.figure(figsize=(10,5))
        plt.plot(y_test_r.values, label='Real Revenue')
        plt.plot(y_pred_revenue, label='Predicted Revenue')
        plt.title('Real vs Predicted Revenue')
        plt.legend()
        plt.show()
    else:
        logging.warning("Not enough data for Revenue Prediction model training. Skipping.")
else:
    logging.warning("No 'Revenue' column found. Skipping Revenue Prediction model.")


# --- תחזית עתידית באמצעות המודלים המאומנים ---
# שלב זה מדגים כיצד להשתמש במודלים המאומנים כדי לחזות ערכים עתידיים.

# נניח פרטי עסקה עתידית עבורה נרצה לחזות הכנסות והוצאות.
# יש לוודא שסדר המאפיינים וסקאלת הערכים תואמים את נתוני האימון.
# [SellingPrice, Year, Month, Day, Category (מקודד), PaymentMethod (מקודד)]

# דוגמה לקלט עתידי (יש להתאים לנתונים אמיתיים ולקודד קטגוריות ושיטות תשלום)
# יש להחליף 2 ו-1 בערכים מקודדים אמיתיים עבור הקטגוריה ושיטת התשלום
# בהתאם למה שה-LabelEncoder למד.
# לדוגמה, אם 'Electronics' מקודד ל-2 ו-'Credit Card' מקודד ל-1.
future_selling_price = 30.0
future_year = 2025
future_month = 6
future_day = 10
future_category_encoded = 2 # דוגמה: קוד עבור קטגוריה כלשהי
future_payment_method_encoded = 1 # דוגמה: קוד עבור שיטת תשלום כלשהי


# יש לוודא שהמודלים אכן אומנו לפני שמנסים להשתמש בהם
if 'best_model_revenue' in locals() and 'best_model_expense' in locals():
    future_input = np.array([[future_selling_price, future_year, future_month, future_day, future_category_encoded, future_payment_method_encoded]])

    scaled_revenue = best_model_revenue.predict(future_input)
    logging.info(f"\nRevenue forecast for {future_year}-{future_month}-{future_day}: {scaled_revenue[0]:.4f} (scaled)")

    future_input_expense = np.concatenate([[scaled_revenue[0], future_selling_price], future_input[0, 1:]])
    predicted_expense = best_model_expense.predict([future_input_expense])
    logging.info(f"Expense forecast based on the expected revenue: {predicted_expense[0]:.4f} (scaled)")

    # כדי לקבל את ערכי החיזוי ביחידות המקוריות (לא מנורמלות),
    # יש לבצע פעולה הפוכה לנרמול (inverse_transform) באמצעות אובייקט ה-scaler שאומן קודם לכן.
    # הערה: inverse_transform דורש קלט בצורת המאפיינים המקוריים שבהםScaler אומן.
    # אם ה-scaler אומן על ['Revenue', 'ExpenseAmount'], אז inverse_transform צריך לקבל 2 עמודות.
    # נניח שאנו רוצים רק את הערך של ההכנסה או ההוצאה, השאר יכול להיות 0.
    
    # יצירת מערך דו-ממדי עבור inverse_transform (צריך להיות בפורמט שבו הוא אומן)
    # אם scaler אומן על ['Revenue', 'ExpenseAmount'], אז
    # עבור Revenue: [[scaled_revenue_value, 0]]
    # עבור ExpenseAmount: [[0, scaled_expense_value]]
    
    # וודא ש-scaler לא ריק לפני השימוש בו
    if columns_to_scale:
        if 'Revenue' in columns_to_scale:
            temp_arr_rev = np.zeros((1, len(columns_to_scale)))
            rev_idx = columns_to_scale.index('Revenue')
            temp_arr_rev[0, rev_idx] = scaled_revenue[0]
            real_revenue_forecast = scaler.inverse_transform(temp_arr_rev)[0][rev_idx]
            logging.info(f"Revenue forecast (original scale): {real_revenue_forecast:.2f}")

        if 'ExpenseAmount' in columns_to_scale:
            temp_arr_exp = np.zeros((1, len(columns_to_scale)))
            exp_idx = columns_to_scale.index('ExpenseAmount')
            temp_arr_exp[0, exp_idx] = predicted_expense[0]
            real_expense_forecast = scaler.inverse_transform(temp_arr_exp)[0][exp_idx]
            logging.info(f"Expense forecast (original scale): {real_expense_forecast:.2f}")
    else:
        logging.warning("Scaler not initialized. Cannot inverse transform forecasts.")
else:
    logging.warning("Revenue or Expense models were not trained successfully. Skipping future forecasting.")
# הערה חשובה: כדי לקבל את ערכי החיזוי ביחידות המקוריות (לא מנורמלות),
# יש לבצע פעולה הפוכה לנרמול (inverse_transform) באמצעות אובייקט ה-scaler שאומן קודם לכן.
# לדוגמה:
# real_revenue_forecast = scaler.inverse_transform([[scaled_revenue[0], 0]])[0][0] # 0 עבור ExpenseAmount כי לא בשימוש
# real_expense_forecast = scaler.inverse_transform([[0, predicted_expense[0]]])[0][1] # 0 עבור Revenue כי לא בשימוש
# print(f"Revenue forecast (original scale): {real_revenue_forecast:.2f}")
# print(f"Expense forecast (original scale): {real_expense_forecast:.2f}")



#import pandas as pd
#from sklearn.svm import SVR
#from sklearn.model_selection import train_test_split, GridSearchCV
#from sklearn.preprocessing import MinMaxScaler, LabelEncoder
#from sklearn.metrics import mean_squared_error
#import numpy as np
#import matplotlib.pyplot as plt
#
## טעינת הקבצים עם שינוי שמות עמודות
#sales_df = pd.read_csv('sales.csv')
#expense_df = pd.read_csv('expenses.csv')
#
## שינוי שמות העמודות בקובץ המכירות
#sales_df.rename(columns={
#    'date': 'Date',
#    'price_per_unit': 'SellingPrice',
#    'total_revenue': 'Revenue',
#    'payment_method': 'PaymentMethod'
#}, inplace=True)
#
## שינוי שמות העמודות בקובץ ההוצאות
#expense_df.rename(columns={
#    'date': 'Date',
#    'category': 'Category',
#    'amount': 'ExpenseAmount',
#    'payment_method': 'PaymentMethod'
#}, inplace=True)
#
## מיזוג לפי תאריך
#data = pd.merge(sales_df, expense_df, on='Date', how='outer')
#data['Date'] = pd.to_datetime(data['Date'])
#
## טיפול בחסרים
#data.fillna(0, inplace=True)
#
## פיצול תאריך לרכיבים
#data['Year'] = data['Date'].dt.year
#data['Month'] = data['Date'].dt.month
#data['Day'] = data['Date'].dt.day
#
#
## טיפול בעמודת PaymentMethod כפולה
## מאחדים את שתי העמודות ושומרים רק עמודה אחת
#if 'PaymentMethod_x' in data.columns and 'PaymentMethod_y' in data.columns:
#    data['PaymentMethod'] = data['PaymentMethod_x'].astype(str).fillna('') + '_' + data['PaymentMethod_y'].astype(str).fillna('')
#    data.drop(columns=['PaymentMethod_x', 'PaymentMethod_y'], inplace=True)
#elif 'PaymentMethod' not in data.columns:
#    data['PaymentMethod'] = 'Unknown'
#
## קידוד תכונות קטגוריות
#label_encoder = LabelEncoder()
#for col in ['Category', 'PaymentMethod']:
#    data[col] = label_encoder.fit_transform(data[col].astype(str))
#
## נורמליזציה להכנסות והוצאות
#scaler = MinMaxScaler()
#data[['Revenue', 'ExpenseAmount']] = scaler.fit_transform(data[['Revenue', 'ExpenseAmount']])
#
## ================================
##  מודל 1: חיזוי הוצאות (Expense)
## ================================
#X_expense = data[['Revenue', 'SellingPrice', 'Year', 'Month', 'Day', 'Category', 'PaymentMethod']]
#y_expense = data['ExpenseAmount']
#
#X_train_e, X_test_e, y_train_e, y_test_e = train_test_split(X_expense, y_expense, test_size=0.2, random_state=42)
#
#grid_e = GridSearchCV(SVR(), {
#    'C': [0.1, 1, 10],
#    'gamma': ['scale', 'auto'],
#    'kernel': ['rbf', 'linear']
#}, cv=5, scoring='neg_mean_squared_error', n_jobs=-1)
#
#grid_e.fit(X_train_e, y_train_e)
#best_model_expense = grid_e.best_estimator_
#y_pred_expense = best_model_expense.predict(X_test_e)
#
#mse_expense = mean_squared_error(y_test_e, y_pred_expense)
#print(f" MSE for Expense Prediction: {mse_expense:.4f}")
#
#plt.figure(figsize=(10,5))
#plt.plot(y_test_e.values, label='Real Expense')
#plt.plot(y_pred_expense, label='Predicted Expense')
#plt.title('Real vs Predicted Expenses')
#plt.legend()
#plt.show()
#
## ================================
##  מודל 2: חיזוי הכנסות (Revenue)
## ================================
#X_revenue = data[['SellingPrice', 'Year', 'Month', 'Day', 'Category', 'PaymentMethod']]
#y_revenue = data['Revenue']
#
#X_train_r, X_test_r, y_train_r, y_test_r = train_test_split(X_revenue, y_revenue, test_size=0.2, random_state=42)
#
#grid_r = GridSearchCV(SVR(), {
#    'C': [0.1, 1, 10],
#    'gamma': ['scale', 'auto'],
#    'kernel': ['rbf', 'linear']
#}, cv=5, scoring='neg_mean_squared_error', n_jobs=-1)
#
#grid_r.fit(X_train_r, y_train_r)
#best_model_revenue = grid_r.best_estimator_
#y_pred_revenue = best_model_revenue.predict(X_test_r)
#
#mse_revenue = mean_squared_error(y_test_r, y_pred_revenue)
#print(f" MSE for Revenue Prediction: {mse_revenue:.4f}")
#
#plt.figure(figsize=(10,5))
#plt.plot(y_test_r.values, label='Real Revenue')
#plt.plot(y_pred_revenue, label='Predicted Revenue')
#plt.title('Real vs Predicted Revenue')
#plt.legend()
#plt.show()
#
## ================================
## תחזית עתידית
## ================================
#future_input = np.array([[30.0, 2025, 6, 1, 2, 1]])  # מחיר, תאריך, קטגוריה, תשלום
#scaled_revenue = best_model_revenue.predict(future_input)
#print(f"\nRevenue forecast for 2025-06-01: {scaled_revenue[0]:.4f} (scaled)")
#
#future_input_expense = np.concatenate([[scaled_revenue[0], 30.0], future_input[0]])
#predicted_expense = best_model_expense.predict([future_input_expense])
#print(f"Expense forecast based on the expected revenue: {predicted_expense[0]:.4f} (scaled)")

