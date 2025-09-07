import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import logging
from sklearn.svm import SVC
from sklearn.preprocessing import StandardScaler
from statsmodels.tsa.holtwinters import ExponentialSmoothing # type: ignore

# הגדרת לוגינג
logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(levelname)s - %(message)s')

class FinancialClassifier:
    def __init__(self, model=None, scaler=None):
        self.model = model
        self.scaler = scaler

    def train(self, X_train, y_train):
        self.scaler = StandardScaler()
        X_scaled = self.scaler.fit_transform(X_train)
        self.model = SVC(kernel='rbf', C=1.0, gamma='scale')
        self.model.fit(X_scaled, y_train)
        logging.info("SVM model trained successfully.")

    def predict(self, X):
        X_scaled = self.scaler.transform(X)
        pred = self.model.predict(X_scaled)
        return pred

class FinancialForecaster:
    def __init__(self, data_series, seasonal_periods=12):
        self.data_series = data_series
        self.seasonal_periods = seasonal_periods
        self.model = None
        self.fitted_model = None

    def fit(self):
        self.model = ExponentialSmoothing(self.data_series,
                                          trend='add',
                                          seasonal='add',
                                          seasonal_periods=self.seasonal_periods)
        self.fitted_model = self.model.fit()
        logging.info("Holt-Winters model fitted successfully.")

    def forecast(self, periods=6):
        return self.fitted_model.forecast(periods)

class FinancialReport:
    def __init__(self, classifier: FinancialClassifier, forecaster: FinancialForecaster, company_name: str):
        self.classifier = classifier
        self.forecaster = forecaster
        self.company_name = company_name

    def generate(self, X_current):
        pred = self.classifier.predict(X_current)
        pred_label = "✅ Healthy" if pred[0] == 1 else "⚠️ At Risk"

        forecast = self.forecaster.forecast(6)

        logging.info("Generating financial report...")

        # Plot
        plt.figure(figsize=(12, 6))
        plt.plot(self.forecaster.data_series.index, self.forecaster.data_series.values, label='Actual')
        plt.plot(forecast.index, forecast.values, label='Forecast', linestyle='--', color='orange')
        plt.fill_between(forecast.index, forecast * 0.95, forecast * 1.05, alpha=0.2, color='gray', label='±5%')
        plt.title(f"Profit Forecast for {self.company_name}")
        plt.xlabel('Date')
        plt.ylabel('Profit')
        plt.legend()
        plt.grid(True)
        plt.tight_layout()
        plt.savefig(f"{self.company_name}_forecast.png")
        plt.show()

        # Summary text
        summary = f"Financial Report for {self.company_name}\n"
        summary += f"Classification: {pred_label}\n"
        if forecast.min() < 0:
            summary += "⚠️ Forecast indicates negative profit in upcoming months.\n"
        else:
            summary += "✅ Forecast indicates positive profit trend.\n"
        summary += f"Forecast Values:\n{forecast.to_string()}\n"

        # Save summary to file
        with open(f"{self.company_name}_report.txt", 'w') as f:
            f.write(summary)

        logging.info("Report saved successfully.")

        return summary

def main():
    # Load balance sheet
    balance = pd.read_csv('balance.csv')
    income = pd.read_csv('income.csv', parse_dates=['Date'])
    income = income.groupby('Date').sum().asfreq('M', fill_value=0)

    # Create financial ratios
    balance['current_ratio'] = balance['Current Assets'] / balance['Current Liabilities']
    balance['debt_equity'] = balance['Total Liabilities'] / balance['Shareholders Equity']
    X_train = balance[['current_ratio', 'debt_equity']].values
    y_train = balance['Label'].values

    # Current data for prediction
    X_current = np.array([[1.4, 0.75]])  # Example: current_ratio=1.4, debt_equity=0.75

    # Initialize and train classifier
    classifier = FinancialClassifier()
    classifier.train(X_train, y_train)

    # Initialize and fit forecaster
    forecaster = FinancialForecaster(income['Profit'])
    forecaster.fit()

    # Generate report
    report = FinancialReport(classifier, forecaster, company_name="MyBusiness")
    summary = report.generate(X_current)

    print(summary)

if __name__ == "__main__":
    main()
