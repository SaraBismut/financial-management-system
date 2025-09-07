import React, { useState } from 'react';
import axios from 'axios';
import './Statistics.css';

function Statistics() {
    const [selectedAnalysis, setSelectedAnalysis] = useState('');
    const [result, setResult] = useState(null);
    const [error, setError] = useState('');

    // State for Hypothesis Testing
    const [hypothesisTestType, setHypothesisTestType] = useState('');
    const [loyalThreshold, setLoyalThreshold] = useState('');
    const [category1, setCategory1] = useState('');
    const [category2, setCategory2] = useState('');
    const [categoriesInput, setCategoriesInput] = useState('');
    const [alpha, setAlpha] = useState('0.05');

    // State for Descriptive Statistics
    const [descriptiveTableName, setDescriptiveTableName] = useState('');
    const [descriptiveColumnName, setDescriptiveColumnName] = useState('');

    // State for Regression
    const [regressionType, setRegressionType] = useState(''); // This will hold the specific regression type (e.g., "linear")
    

    // State for Time Series - Using subType to match backend expectation for clarity
    const [timeSeriesSubType, setTimeSeriesSubType] = useState('');
    const [forecastHorizon, setForecastHorizon] = useState('');
    const [seasonLength, setSeasonLength] = useState('');
    const [movingAverageWindow, setMovingAverageWindow] = useState('');

    // State for Clustering
    const [kClusters, setKClusters] = useState('');

    const handleAnalysis = async (e) => {
        e.preventDefault();
        setError('');
        setResult(null);

        if (!selectedAnalysis) {
            setError('אנא בחר סוג ניתוח.');
            return;
        }

        let requestBody = {};
        let analysisTypeToSend = '';

        if (selectedAnalysis === 'descriptive') {
            if (!descriptiveTableName || !descriptiveColumnName) {
                setError('אנא מלא את שם הטבלה ושם העמודה עבור סטטיסטיקה תיאורית.');
                return;
            }
            analysisTypeToSend = 'descriptive_statistics';
            requestBody = {
                command: 'analyze',
                analysisType: analysisTypeToSend,
                params: {
                    table_name: descriptiveTableName,
                    column_name: descriptiveColumnName
                }
            };
        } else if (selectedAnalysis === 'hypothesis') {
            analysisTypeToSend = hypothesisTestType;
            let params = {};

            if (!analysisTypeToSend) {
                setError('אנא בחר סוג מבחן היפותזה.');
                return;
            }

            if (analysisTypeToSend === 't-test-sales-categories') {
                if (!category1 || !category2 || !alpha) {
                    setError('אנא מלא את כל השדות הנדרשים עבור מבחן T.');
                    return;
                }
                params = {
                    table_name: 'Products',
                    value_column: 'Revenue',
                    category_column: 'ProductCategory',
                    category1: category1,
                    category2: category2,
                    alpha: alpha
                };
            } else if (analysisTypeToSend === 'z-test-customer-loyalty') {
                if (!loyalThreshold || !alpha) {
                    setError('אנא מלא את כל השדות הנדרשים עבור מבחן Z.');
                    return;
                }
                params = {
                    table_name: 'Customers',
                    loyal_column: 'LoyaltyScore',
                    loyal_threshold: loyalThreshold,
                    alpha: alpha
                };
            } else if (analysisTypeToSend === 'anova-product-category-revenue') {
                if (!categoriesInput) {
                    setError('אנא הזן קטגוריות עבור מבחן ANOVA.');
                    return;
                }
                const categoriesArray = categoriesInput.split(',').map(cat => cat.trim()).filter(cat => cat !== '');
                if (categoriesArray.length < 2) {
                    setError('מבחן ANOVA דורש לפחות שתי קטגוריות.');
                    return;
                }
                params = {
                    table_name: 'Product',
                    group_column: 'Category',
                    value_column: 'TotalAmount',
                    categories: categoriesInput,
                };
            } else if (analysisTypeToSend === 'f-test-payment-method-variances') {
                if (!category1 || !category2 || !alpha) {
                    setError('אנא מלא את כל השדות הנדרשים עבור מבחן F.');
                    return;
                }
                params = {
                    table_name: 'Transactions',
                    group_column: 'PaymentMethod',
                    value_column: 'Amount',
                    group1_name: category1,
                    group2_name: category2,
                    alpha: alpha
                };
            } else {
                setError('סוג מבחן היפותזה לא נתמך.');
                return;
            }

            requestBody = {
                command: 'analyze',
                analysisType: analysisTypeToSend,
                params: params
            };

        } else if (selectedAnalysis === 'regression') {
            if (!regressionType) {
                setError('אנא בחר סוג רגרסיה.');
                return;
            }
            analysisTypeToSend = 'regression';
            requestBody = {
                command: 'analyze',
                analysisType: analysisTypeToSend,
                params: {
                    regressionType: regressionType
                    // Add more params as needed for specific regression types (e.g., dependent/independent variables)
                }
            };
        } else if (selectedAnalysis === 'time-series') {
            if (!timeSeriesSubType) {
                setError('אנא בחר סוג ניתוח סדרות עיתיות.');
                return;
            }
            analysisTypeToSend = 'timeseries';
            let params = {
                timeSeriesType: timeSeriesSubType
            };

            if (timeSeriesSubType === 'monthly_sales') {
                // monthly_sales does not currently require additional parameters
            } else if (timeSeriesSubType === 'holt_winters_forecast') { // *** תיקון שורה זו ***
                if (!forecastHorizon || !seasonLength) {
                    setError('אנא מלא את כל השדות הנדרשים עבור תחזית הולט-ווינטרס.');
                    return;
                }
                params.forecast_horizon = forecastHorizon;
                params.season_length = seasonLength;
            } else if (timeSeriesSubType === 'moving_average') {
                if (!movingAverageWindow) {
                    setError('אנא הזן אורך חלון לממוצע נע.');
                    return;
                }
                params.moving_average_window = movingAverageWindow;
            } else {
                setError('סוג ניתוח סדרות עיתיות לא נתמך: ' + timeSeriesSubType);
                return;
            }

            requestBody = {
                command: 'analyze',
                analysisType: analysisTypeToSend,
                params: params
            };
        } else if (selectedAnalysis === 'clustering') {
            if (!kClusters) {
                setError('אנא הזן מספר אשכולות (K).');
                return;
            }
            analysisTypeToSend = 'clustering';
            requestBody = {
                command: 'analyze',
                analysisType: analysisTypeToSend,
                params: {
                    k_clusters: parseInt(kClusters, 10)
                }
            };
        } else {
            setError('סוג ניתוח לא נתמך.');
            return;
        }

        try {
            console.log('Sending requestBody:', requestBody);
            const response = await axios.post('http://localhost:3001/api/analyze', requestBody, {
                headers: {
                    'Content-Type': 'application/json'
                },
                withCredentials: true
            });
            setResult(response.data);
            console.log('Analysis Result:', response.data);
        } catch (err) {
            console.error('Error during analysis:', err);
            setError(err.response?.data?.error || err.message || 'שגיאה בביצוע הניתוח.');
        }
    };

    const renderResult = () => {
        if (!result) return null;

        if (result.error) {
            return (
                <div className="analysis-result error-message">
                    <h3>שגיאה בניתוח</h3>
                    <p>{result.error}</p>
                </div>
            );
        }

        // הצגה אחידה של כל התוצאות בפורמט JSON קריא
        return (
            <div className="analysis-result">
                <h3>תוצאות הניתוח (JSON)</h3>
                <pre style={{ whiteSpace: 'pre-wrap', wordWrap: 'break-word' }}>
                    {JSON.stringify(result, null, 2)}
                </pre>
            </div>
        );
    };

    return (
        <div className="statistics-container">
            <h1>ביצוע ניתוחים סטטיסטיים</h1>

            <form onSubmit={handleAnalysis}>
                <div className="form-group">
                    <label htmlFor="selectedAnalysis">בחר סוג ניתוח:</label>
                    <select
                        id="selectedAnalysis"
                        value={selectedAnalysis}
                        onChange={e => setSelectedAnalysis(e.target.value)}
                        required
                    >
                        <option value="">בחר...</option>
                        <option value="descriptive">סטטיסטיקה תיאורית</option>
                        <option value="hypothesis">בדיקת השערות</option>
                        <option value="regression">ניתוח רגרסיה</option>
                        <option value="time-series">ניתוח סדרות עיתיות</option>
                        <option value="clustering">ניתוח אשכולות (Clustering)</option>
                    </select>
                </div>

                {/* אפשרויות ניתוח תיאורי */}
                {selectedAnalysis === 'descriptive' && (
                    <>
                        <p className="description-text">ניתוח זה מספק סטטיסטיקות סיכום עבור טבלה ועמודה ספציפית.</p>
                        <div className="form-group centered-input">
                            <label htmlFor="descriptiveTableName">שם טבלה:</label>
                            <input
                                type="text"
                                id="descriptiveTableName"
                                value={descriptiveTableName}
                                onChange={e => setDescriptiveTableName(e.target.value)}
                                required
                            />
                        </div>
                        <div className="form-group centered-input">
                            <label htmlFor="descriptiveColumnName">שם עמודה:</label>
                            <input
                                type="text"
                                id="descriptiveColumnName"
                                value={descriptiveColumnName}
                                onChange={e => setDescriptiveColumnName(e.target.value)}
                                required
                            />
                        </div>
                    </>
                )}


                {/* אפשרויות בדיקת היפותזות */}
                {selectedAnalysis === 'hypothesis' && (
                    <>
                        <div className="form-group centered-input">
                            <label htmlFor="hypothesisTestType">בחר מבחן היפותזה:</label>
                            <select
                                id="hypothesisTestType"
                                value={hypothesisTestType}
                                onChange={e => setHypothesisTestType(e.target.value)}
                                required
                            >
                                <option value="">בחר...</option>
                                <option value="t-test-sales-categories">מבחן T להשוואת מכירות לפי קטגוריות</option>
                                <option value="z-test-customer-loyalty">מבחן Z לשיעור נאמנות לקוחות</option>
                                <option value="anova-product-category-revenue">מבחן ANOVA להכנסה לפי קטגוריה</option>
                                <option value="f-test-payment-method-variances">מבחן F להשוואת שונויות (שיטות תשלום)</option>
                            </select>
                        </div>

                        {/* תלות בבחירת מבחן היפותזה */}
                        {hypothesisTestType === 't-test-sales-categories' && (
                            <>
                                <div className="form-group centered-input">
                                    <label htmlFor="category1">שם קטגוריה 1:</label>
                                    <input
                                        type="text"
                                        id="category1"
                                        value={category1}
                                        onChange={e => setCategory1(e.target.value)}
                                        required
                                    />
                                </div>
                                <div className="form-group centered-input">
                                    <label htmlFor="category2">שם קטגוריה 2:</label>
                                    <input
                                        type="text"
                                        id="category2"
                                        value={category2}
                                        onChange={e => setCategory2(e.target.value)}
                                        required
                                    />
                                </div>
                                <div className="form-group centered-input">
                                    <label htmlFor="alpha">רמת מובהקות (Alpha):</label>
                                    <input
                                        type="number"
                                        id="alpha"
                                        step="0.01"
                                        min="0.01"
                                        max="0.1"
                                        value={alpha}
                                        onChange={e => setAlpha(e.target.value)}
                                    />
                                </div>
                            </>
                        )}

                        {hypothesisTestType === 'z-test-customer-loyalty' && (
                            <>
                                <div className="form-group centered-input">
                                    <label htmlFor="loyalThreshold">סף נאמנות :</label>
                                    <input
                                        type="number"
                                        id="loyalThreshold"
                                        value={loyalThreshold}
                                        onChange={e => setLoyalThreshold(e.target.value)}
                                        required
                                    />
                                </div>
                                <div className="form-group centered-input">
                                    <label htmlFor="alpha">רמת מובהקות (Alpha):</label>
                                    <input
                                        type="number"
                                        id="alpha"
                                        step="0.01"
                                        min="0.01"
                                        max="0.1"
                                        value={alpha}
                                        onChange={e => setAlpha(e.target.value)}
                                    />
                                </div>
                            </>
                        )}

                        {hypothesisTestType === 'anova-product-category-revenue' && (
                            <>
                                <div className="form-group centered-input">
                                    <label htmlFor="categoriesInput">קטגוריות (מופרדות בפסיקים):</label>
                                    <input
                                        type="text"
                                        id="categoriesInput"
                                        value={categoriesInput}
                                        onChange={e => setCategoriesInput(e.target.value)}
                                        placeholder="לדוגמה: Electronics,Books,Clothing"
                                        required
                                    />
                                </div>
                            </>
                        )}

                        {hypothesisTestType === 'f-test-payment-method-variances' && (
                            <>
                                <div className="form-group centered-input">
                                    <label htmlFor="category1">שם קבוצה 1 (לדוגמה: CreditCard):</label>
                                    <input
                                        type="text"
                                        id="category1"
                                        value={category1}
                                        onChange={e => setCategory1(e.target.value)}
                                        required
                                    />
                                </div>
                                <div className="form-group centered-input">
                                    <label htmlFor="category2">שם קבוצה 2 (לדוגמה: PayPal):</label>
                                    <input
                                        type="text"
                                        id="category2"
                                        value={category2}
                                        onChange={e => setCategory2(e.target.value)}
                                        required
                                    />
                                </div>
                                <div className="form-group centered-input">
                                    <label htmlFor="alpha">רמת מובהקות (Alpha):</label>
                                    <input
                                        type="number"
                                        id="alpha"
                                        step="0.01"
                                        min="0.01"
                                        max="0.1"
                                        value={alpha}
                                        onChange={e => setAlpha(e.target.value)}
                                    />
                                </div>
                            </>
                        )}
                    </>
                )}

                {/* אפשרויות רגרסיה */}
                {selectedAnalysis === 'regression' && (
                    <div className="form-group centered-input">
                        <h3>הגדרות רגרסיה</h3>
                        <label htmlFor="regressionType">בחר סוג רגרסיה:</label>
                        <select
                            id="regressionType"
                            value={regressionType}
                            onChange={e => setRegressionType(e.target.value)}
                            required
                        >
                            <option value="">בחר...</option>
                            <option value="linear">רגרסיה לינארית פשוטה</option>
                            <option value="logistic">רגרסיה לוגיסטית</option>
                            <option value="multiple_linear">רגרסיה לינארית מרובה</option>
                        </select>
                        {/* כאן תוכל להוסיף שדות קלט נוספים ספציפיים לסוגי הרגרסיה, כמו עמודות X ו-Y */}
                    </div>
                )}

                {/* אפשרויות סדרות עיתיות */}
                {selectedAnalysis === 'time-series' && (
                    <>
                        <div className="form-group centered-input">
                            <h3>הגדרות ניתוח סדרות עיתיות</h3>
                            <label htmlFor="timeSeriesSubType">בחר סוג ניתוח:</label>
                            <select
                                id="timeSeriesSubType"
                                value={timeSeriesSubType}
                                onChange={e => setTimeSeriesSubType(e.target.value)}
                                required
                            >
                                <option value="">בחר...</option>
                                <option value="monthly_sales">נתוני מכירות חודשיים (תיאורי)</option>
                                <option value="holt_winters_forecast">תחזית הולט-ווינטרס (כולל עונתיות)</option>
                                <option value="moving_average">החלקת ממוצע נע</option>
                            </select>
                        </div>

                        {/* תנאים להצגת שדות קלט בהתאם ל-timeSeriesSubType */}
                        {timeSeriesSubType === 'holt_winters_forecast' && (
                            <>
                                <div className="form-group centered-input">
                                    <label htmlFor="forecastHorizon">אופק חיזוי (חודשים):</label>
                                    <input
                                        type="number"
                                        id="forecastHorizon"
                                        value={forecastHorizon}
                                        onChange={e => setForecastHorizon(e.target.value)}
                                        required
                                        min="1"
                                    />
                                </div>
                                <div className="form-group centered-input">
                                    <label htmlFor="seasonLength">אורך עונה (לדוגמה, 12 לחודשים):</label>
                                    <input
                                        type="number"
                                        id="seasonLength"
                                        value={seasonLength}
                                        onChange={e => setSeasonLength(e.target.value)}
                                        required
                                        min="2"
                                    />
                                </div>
                            </>
                        )}

                        {timeSeriesSubType === 'moving_average' && (
                            <div className="form-group centered-input">
                                <label htmlFor="movingAverageWindow">אורך חלון לממוצע נע:</label>
                                <input
                                    type="number"
                                    id="movingAverageWindow"
                                    value={movingAverageWindow}
                                    onChange={e => setMovingAverageWindow(e.target.value)}
                                    required
                                    min="1"
                                />
                            </div>
                        )}
                    </>
                )}

                {/* אפשרויות אשכולות */}
                {selectedAnalysis === 'clustering' && (
                    <div className="form-group centered-input">
                        <h3>הגדרות אשכולות</h3>
                        <label htmlFor="kClusters">מספר אשכולות (K):</label>
                        <input
                            type="number"
                            id="kClusters"
                            min="1"
                            value={kClusters}
                            onChange={e => setKClusters(e.target.value)}
                            required
                        />
                    </div>
                )}

                <button type="submit" className="submit-button">בצע ניתוח</button>
            </form>

            {error && <p className="error-message">{error}</p>}

            {renderResult()}
        </div>
    );
}

export default Statistics;