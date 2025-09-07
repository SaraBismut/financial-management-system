import React from 'react';
import { BrowserRouter as Router, Routes, Route } from 'react-router-dom';
import LoginForm from '../components/LoginForm';
import HomePage from '../components/HomePage';
import DataUpload from '../components/DataUpload';
import Statistics from '../components/Statistics';
import Forecasting from '../components/Forecasting';
import RecordEditor from '../components/RecordEditor';

const AppRouter = () => (
  <Router>
    <Routes>
      <Route path="/" element={<LoginForm />} />
      <Route path="/home" element={<HomePage />} />
      <Route path="/upload" element={<DataUpload />} />
      <Route path="/statistics" element={<Statistics />} />
      <Route path="/forecasting" element={<Forecasting />} />
      <Route path="/manage" element={<RecordEditor />} />
    </Routes>
  </Router>
);

export default AppRouter;
