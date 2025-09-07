import React, { useState } from 'react';
import styles from './DataUpload.css';

const DataUpload = () => {
  const [selectedCategory, setSelectedCategory] = useState('');
  const [file, setFile] = useState(null);
  const [previewData, setPreviewData] = useState([]);

  const handleFileChange = async (event) => {
    const uploadedFile = event.target.files[0];
    if (!uploadedFile || uploadedFile.type !== 'text/csv') {
      alert('אנא העלה קובץ CSV בלבד');
      setFile(null);
      setPreviewData([]);
      return;
    }

    setFile(uploadedFile);
    const text = await uploadedFile.text();
    parseCSV(text);
  };

  const parseCSV = (text) => {
    const lines = text.trim().split('\n');
    const rows = lines.map(line => line.split(','));
    setPreviewData(rows.slice(0, 10));
  };

  const handleUpload = async () => {
    if (!selectedCategory || !file) {
      alert('יש לבחור קטגוריה ולהעלות קובץ');
      return;
    }

    const formData = new FormData();
    formData.append('file', file);
    //formData.append('category', selectedCategory);
    formData.append('type', selectedCategory);
    

    try {
      const response = await fetch('http://localhost:3001/api/upload', {
        method: 'POST',
        body: formData,
      });

      const result = await response.json();
      alert(result.message);
    } catch (error) {
      alert(`שגיאה בשליחת הקובץ לשרת: ${error.message}`);
      console.error(error);
    }

    setFile(null);
    setSelectedCategory('');
    setPreviewData([]);
  };

  return (
    <div className={styles.container}>
      <img src="/images/logo.png" alt="לוגו מערכת פיננסית" className={styles.logo} />

      <h2>טעינת נתונים</h2>

      <label>בחר קטגוריה:</label>
      <select value={selectedCategory} onChange={e => setSelectedCategory(e.target.value)}>
        <option value="">--בחר--</option>
        <option value="customers">לקוחות</option>
        <option value="sales">מכירות</option>
        <option value="transactions">פעולות פיננסיות</option>
        <option value="expenses">הוצאות</option>
        <option value="products">מוצרים</option>
      </select>

      <label>בחר קובץ CSV:</label>
      <input type="file" accept=".csv" onChange={handleFileChange} />

      <button onClick={handleUpload}>העלה קובץ</button>

      {file && (
        <p className={styles.fileName}>נבחר: {file.name}</p>
      )}

      {previewData.length > 0 && (
        <div>
          <h3>תצוגה מקדימה:</h3>
          <table className={styles.previewTable}>
            <thead>
              <tr>
                {previewData[0].map((header, idx) => (
                  <th key={idx}>{header}</th>
                ))}
              </tr>
            </thead>
            <tbody>
              {previewData.slice(1).map((row, idx) => (
                <tr key={idx}>
                  {row.map((cell, cIdx) => (
                    <td key={cIdx}>{cell}</td>
                  ))}
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </div>
  );
};

export default DataUpload;
