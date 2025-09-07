import React from 'react';
import { useNavigate } from 'react-router-dom';

const HomePage = () => {
  const navigate = useNavigate();

  const logoStyle = {
    width: '100px',
    height: 'auto',
    margin: '20px auto',
    display: 'block',
    filter: 'drop-shadow(0 2px 4px rgba(0, 0, 0, 0.2))',
  };

  const containerStyle = {
    textAlign: 'center',
    padding: '30px',
    fontFamily: 'Segoe UI, sans-serif',
  };

  return (
    <div style={containerStyle}>
      <img src="/images/logo2.png" alt="לוגו מערכת" style={logoStyle} />
      <h2>מסך הבית</h2>
      <button onClick={() => navigate('/upload')}>טעינת נתונים</button>
      <button onClick={() => navigate('/statistics')}>ניתוח סטטיסטי</button>
      <button onClick={() => navigate('/forecasting')}>חיזוי</button>
      <button onClick={() => navigate('/manage')}>ניהול רשומות</button>
    </div>
  );
};

export default HomePage;

