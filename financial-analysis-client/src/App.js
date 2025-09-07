//import React from 'react';
//import UploadCSV from './components/UploadCSV';
//
//function App() {
//  return (
//    <div>
//      <h1>Financial Analysis Dashboard</h1>
//      <UploadCSV />
//      {/* פה תוכל להוסיף קומפוננטות נוספות בעתיד */}
//    </div>
//  );
//}
//
//export default App;

import React from 'react';
import AppRouter from './routes/AppRouter';

function App() {
  return (
    <div className="App">
      <AppRouter />
    </div>
  );
}

export default App;
