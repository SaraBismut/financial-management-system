import React, { useState } from 'react';
import { useNavigate } from 'react-router-dom';

const LoginForm = () => {
  const [username, setUsername] = useState('');
  const [password, setPassword] = useState('');
  const navigate = useNavigate();

  const handleLogin = (e) => {
    e.preventDefault();
    if (username === "admin" && password === "1234") {
      navigate('/home');
    } else {
      alert("Login failed");
    }
  };

  return (
    <div>
      <style>
        {`
          form {
            width: 300px;
            margin: 40px auto;
            text-align: right; /* מיישר את כל התוכן לימין */
          }

          input {
            display: block;
            width: 100%;
            margin: 10px 0;
            padding: 10px;
            border: 1px solid #ccc;
            border-radius: 6px;
          }

          button {
            display: block;
            width: 100%;
            padding: 10px;
            background-color: #1976d2;
            color: white;
            border: none;
            border-radius: 6px;
            font-size: 16px;
            cursor: pointer;
            margin-top: 20px;
          }

          button:hover {
            background-color: #1565c0;
          }
        `}
      </style>

      <form onSubmit={handleLogin}>
        <h2>התחברות</h2>
        <input 
          type="text" 
          placeholder="שם משתמש" 
          onChange={e => setUsername(e.target.value)} 
        />
        <input 
          type="password" 
          placeholder="סיסמה" 
          onChange={e => setPassword(e.target.value)} 
        />
        <button type="submit">התחבר</button>
      </form>
    </div>
  );
};

export default LoginForm;
