import React, { useState } from 'react';

const Forecasting = () => {
  const [selectedForecast, setSelectedForecast] = useState('');

  const handleForecast = () => {
    switch (selectedForecast) {
      case 'sales':
        alert('חיזוי מכירות עתידיות...');
        break;
      case 'expenses':
        alert('חיזוי הוצאות עתידיות...');
        break;
      case 'cashflow':
        alert('תחזית תזרים מזומנים...');
        break;
      case 'customerGroup':
        alert('תחזית לפי קבוצות לקוחות...');
        break;
      default:
        alert('יש לבחור סוג תחזית');
    }
  };

  return (
    <div>
      <h2>חיזוי (למידת מכונה)</h2>
      <select onChange={e => setSelectedForecast(e.target.value)}>
        <option value="">בחר תחזית</option>
        <option value="sales">תחזית מכירות</option>
        <option value="expenses">תחזית הוצאות</option>
        <option value="cashflow">תחזית תזרים מזומנים</option>
        <option value="customerGroup">תחזית לפי לקוחות / מוצרים</option>
      </select>
      <button onClick={handleForecast}>הפעל תחזית</button>
    </div>
  );
};

export default Forecasting;
