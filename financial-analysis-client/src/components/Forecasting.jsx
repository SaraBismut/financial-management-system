import React, { useState } from 'react';
import {
  LineChart, Line, XAxis, YAxis, CartesianGrid, Tooltip, Legend, ResponsiveContainer
} from 'recharts';

const Forecasting = () => {
  const [selectedForecast, setSelectedForecast] = useState('');
  const [forecastResult, setForecastResult] = useState(null); // לשמור את כל התוצאה מהשרת
  const [chartData, setChartData] = useState([]); // לשמור נתונים ספציפיים עבור הגרף
  const [loading, setLoading] = useState(false); // מצב טעינה
  const [error, setError] = useState(null); // מצב שגיאה

  // וודא שזה מתאים לפורט של השרת שלך
  const API_BASE_URL = 'http://localhost:3001'; 

  const handleForecast = async () => {
    if (!selectedForecast) {
      alert('יש לבחור סוג תחזית/מודל');
      return;
    }

    setLoading(true); // התחל טעינה
    setError(null);   // אפס שגיאות קודמות
    setForecastResult(null); // אפס תוצאות קודמות
    setChartData([]); // אפס נתוני גרף קודמים

    let endpoint = '';
    let requestBody = {};

    // קבע את נקודת הקצה וה-body של הבקשה לפי סוג התחזית
    switch (selectedForecast) {
      case 'sales':
        endpoint = '/forecast/sales'; //
        // אם sales_forecasting.py לא מקבל פרמטרים, requestBody יישאר ריק
        break;
      case 'expenses':
        endpoint = '/forecast/financial'; //
        requestBody = { forecastType: 'expenses' }; //
        break;
      case 'cashflow':
        endpoint = '/forecast/financial'; //
        requestBody = { forecastType: 'cashflow' }; //
        break;
      case 'incomeExpenses': // נוסף עבור Forecasting_income_and_expenses.py
        endpoint = '/forecast/income-expenses'; //
        break;
      case 'randomForest': // עבור random_forest.py
        endpoint = '/model/random-forest'; //
        // random_forest.py יכול לקבל פרמטרים אם תרצה לנתח לפי קבוצת לקוחות ספציפית
        // requestBody = { customerId: 'C123' }; 
        break;
      case 'regression': // עבור regression_model.py
        endpoint = '/model/regression'; //
        // regression_model.py יכול לקבל פרמטרים אם יש לך צורך להעביר לו קלט
        // לדוגמה: requestBody = { features: [1, 2, 3, 4] };
        break;
      default:
        setError('סוג תחזית/מודל לא נתמך.');
        setLoading(false);
        return;
    }

    try {
      const response = await fetch(`${API_BASE_URL}${endpoint}`, {
        method: 'POST', // לרוב בקשות למידת מכונה יהיו POST
        headers: {
          'Content-Type': 'application/json', // חשוב לומר לשרת שאתה שולח JSON
        },
        body: JSON.stringify(requestBody), // המר את אובייקט ה-JS ל-JSON string
      });

      if (!response.ok) {
        // אם השרת החזיר שגיאת HTTP (לדוגמה, 404, 500)
        let errorMsg = `HTTP error! status: ${response.status}`;
        try {
            const errorData = await response.json(); // נסה לנתח את השגיאה כ-JSON
            errorMsg = errorData.error || errorData.message || errorMsg;
        } catch (parseError) {
            // אם לא ניתן לנתח את התשובה כ-JSON, השתמש בטקסט גולמי
            const rawErrorText = await response.text();
            errorMsg = `HTTP error! status: ${response.status}. Raw response: ${rawErrorText.substring(0, 200)}...`;
        }
        throw new Error(errorMsg);
      }

      const data = await response.json(); // נתח את התשובה מהשרת כ-JSON
      setForecastResult(data); // שמור את כל התוצאה

      // --- לוגיקה לעיבוד נתונים עבור הגרף ---
      let valuesToChart = [];
      let labelsForChart = [];
      // let primaryValueKey = 'value'; // שם ברירת מחדל לשדה הערך בגרף

      // טיפול בתוצאות עבור financial_forecasting2.py, sales_forecasting.py, random_forest.py, Forecasting_income_and_expenses.py
      // הנחה: קבצים אלה מחזירים מערך בשם 'data' או 'forecast_values' ואופציונלית 'dates'
      if (data.forecast_values && Array.isArray(data.forecast_values)) {
          valuesToChart = data.forecast_values;
          labelsForChart = data.dates && Array.isArray(data.dates) ? data.dates : valuesToChart.map((_, i) => `Point ${i + 1}`);
      } else if (data.data && Array.isArray(data.data)) {
          valuesToChart = data.data;
          labelsForChart = data.dates && Array.isArray(data.dates) ? data.dates : valuesToChart.map((_, i) => `Point ${i + 1}`);
      }
      
      // טיפול בתוצאות עבור regression_model.py
      // הנחה: מחזיר 'actual_values' ו-'predicted_values'
      else if (data.actual_values && Array.isArray(data.actual_values) &&
               data.predicted_values && Array.isArray(data.predicted_values)) {
          // עבור גרף השוואה של Actual vs Predicted, נחבר את הנתונים
          const actuals = data.actual_values.map((val, idx) => ({ name: `Point ${idx+1}`, Actual: val, Predicted: data.predicted_values[idx] }));
          setChartData(actuals);
          // primaryValueKey = 'Actual'; // כדי שהגרף יציג את ה-Actual כקו ראשי
          
          // אם יש יותר מ-0 נתונים לגרף, נחזיר כאן כדי לא לעבור על הלוגיקה הכללית למטה
          if (actuals.length > 0) {
              return; 
          }
      }
      
      else {
          console.warn("No suitable data array found for charting in the response.", data);
          setError("התחזית בוצעה, אך לא נמצאו נתונים לגרף. וודא שפלט הפייתון מכיל 'forecast_values' או 'data' או 'actual_values'/'predicted_values'.");
      }

      // עיצוב הנתונים עבור Recharts
      const formattedChartData = valuesToChart.map((value, index) => ({
          name: labelsForChart[index], // שם הנקודה (תאריך או אינדקס)
          value: value // הערך
      }));
      setChartData(formattedChartData);


    } catch (err) {
      console.error("Error during forecast:", err);
      // אם השגיאה היא אובייקט Response, תפוס את הטקסט שלה
      if (err instanceof Response) {
        err.text().then(text => {
            setError(`שגיאה בביצוע התחזית: ${text.substring(0, 200)}...`);
        }).catch(() => {
            setError(`שגיאה בביצוע התחזית: ${err.message}`);
        });
      } else {
        setError(`שגיאה בביצוע התחזית: ${err.message}`);
      }
    } finally {
      setLoading(false); // סיים טעינה
    }
  };

  return (
    <div>
      <h2>חיזוי וניתוח</h2>
      <select onChange={e => setSelectedForecast(e.target.value)} value={selectedForecast} disabled={loading}>
        <option value="">בחר קובץ להרצה</option>
        <option value="sales">sales_forecasting</option>
        <option value="expenses">financial_forecasting </option>
        <option value="cashflow">financial_forecasting2 </option>
        <option value="incomeExpenses">Forecasting_income_and_expenses</option>
        <option value="randomForest">random_forest (profit_forecasting)</option>
        <option value="regression">regression_model</option>
      </select>
      <button onClick={handleForecast} disabled={loading}>
        {loading ? 'טוען...' : 'הפעל תחזית'}
      </button>

      {error && <div style={{ color: 'red', marginTop: '10px', padding: '10px', border: '1px solid red', borderRadius: '5px', backgroundColor: '#ffe6e6' }}>שגיאה: {error}</div>}
      {loading && <div style={{ marginTop: '10px' }}>טוען נתונים... אנא המתן.</div>}

      {forecastResult && !loading && !error && (
        <div style={{ marginTop: '20px', border: '1px solid #eee', padding: '15px', borderRadius: '8px', backgroundColor: '#f9f9f9' }}>
          <h3>תוצאות החיזוי/מודל:</h3>
          {/* הצגת הודעות/סטטיסטיקות מהשרת */}
          {forecastResult.message && <p><strong>הודעה:</strong> {forecastResult.message}</p>}
          {forecastResult.mae !== undefined && <p><strong>MAE:</strong> {forecastResult.mae.toFixed(2)}</p>}
          {forecastResult.mse !== undefined && <p><strong>MSE:</strong> {forecastResult.mse.toFixed(2)}</p>}
          {forecastResult.rmse !== undefined && <p><strong>RMSE:</strong> {forecastResult.rmse.toFixed(2)}</p>}
          {forecastResult.r2_score !== undefined && <p><strong>R2 Score:</strong> {forecastResult.r2_score.toFixed(2)}</p>}
          {/* הוסף כאן שדות נוספים שתרצה להציג מה-JSON */}

          {/* רכיב הגרף */}
          {chartData.length > 0 ? (
            <div style={{ width: '100%', height: 400, marginTop: '20px' }}>
              <h4>גרף תחזית/מודל</h4>
              <ResponsiveContainer>
                <LineChart
                  data={chartData}
                  margin={{
                    top: 5, right: 30, left: 20, bottom: 5,
                  }}
                >
                  <CartesianGrid strokeDasharray="3 3" />
                  <XAxis dataKey="name" />
                  <YAxis />
                  <Tooltip />
                  <Legend />
                  {/* עבור גרף רגיל עם ערכים בודדים */}
                  {selectedForecast !== 'regression' && (
                    <Line type="monotone" dataKey="value" stroke="#8884d8" activeDot={{ r: 8 }} name="ערך" />
                  )}
                  {/* עבור גרף רגרסיה עם Actual vs Predicted */}
                  {selectedForecast === 'regression' && (
                    <>
                      <Line type="monotone" dataKey="Actual" stroke="#82ca9d" name="ערכים אמיתיים" activeDot={{ r: 8 }} />
                      <Line type="monotone" dataKey="Predicted" stroke="#ffc658" name="ערכים חזויים" activeDot={{ r: 8 }} />
                    </>
                  )}
                </LineChart>
              </ResponsiveContainer>
            </div>
          ) : (
            <p>לא נמצאו נתונים מתאימים להצגה בגרף.</p>
          )}


        </div>
      )}
    </div>
  );
};

export default Forecasting;