// server.js
const express = require('express');
const multer = require('multer');
const { exec } = require('child_process');
const path = require('path');
const cors = require('cors');
const fs = require('fs');

const app = express();
const PORT = process.env.PORT || 3001;

// הגדרות CORS
app.use(cors({
    origin: 'http://localhost:3000', // אפשר גישה רק מהכתובת של ה-React App
    methods: 'GET,HEAD,PUT,PATCH,POST,DELETE',
    credentials: true,
    optionsSuccessStatus: 204
}));

// חשוב: מקם את ה-middleware האלה כאן, לפני כל ה-routes שמשתמשים ב-req.body
app.use(express.json()); // לטיפול בבקשות עם גוף בפורמט JSON
app.use(express.urlencoded({ extended: true })); // לטיפול בנתוני form URL-encoded


const PYTHON_SCRIPTS_DIR = path.resolve(__dirname, '../ml');

// *** התחלה: הגדרת Multer מתוקנת (הועבר לכאן והופעל) ***
const uploadDir = path.join(__dirname, 'uploads'); // נתיב לספריית העלאות
// וודא שספריית ה-uploads קיימת
if (!fs.existsSync(uploadDir)) {
    fs.mkdirSync(uploadDir);
}

const storage = multer.diskStorage({
    destination: function (req, file, cb) {
        cb(null, uploadDir); // ספריית היעד לשמירת הקבצים
    },
    filename: function (req, file, cb) {
        // יצירת שם קובץ ייחודי כדי למנוע התנגשויות
        cb(null, file.fieldname + '-' + Date.now() + path.extname(file.originalname));
    }
});

const upload = multer({ storage: storage }); // *** שינוי: Multer מוגדר כעת עם storage ופעיל ***
// *** סיום: הגדרת Multer מתוקנת ***


// פונקציה כללית להפעלת סקריפט פייתון וטיפול בתשובה
async function runPythonScript(scriptName, args = []) {
    const pythonScriptPath = path.join(PYTHON_SCRIPTS_DIR, scriptName);

    const command = `python \"${pythonScriptPath}\" ${args.map(arg => `\"${arg}\"`).join(' ')}`;
    console.log(`Attempting to run Python command: ${command}`);

    return new Promise((resolve, reject) => {
        exec(command, (error, stdout, stderr) => {
            if (error) {
                console.error(`ERROR: Python script "${scriptName}" execution failed: ${error.message}`);
                console.error(`Python stdout: \n${stdout}`);
                console.error(`Python stderr: \n${stderr}`);
                return reject({
                    message: `Python script error: ${stderr || error.message}`,
                    details: { stdout, stderr, exitCode: error.code }
                });
            }

            console.log(`SUCCESS: Python script "${scriptName}" completed.`);
            console.log(`Python stdout: \n${stdout}`);
            if (stderr) console.log(`Python stderr (might contain warnings): \n`, stderr);

            try {
                // נסה לנתח את הפלט כ-JSON
                const jsonResult = JSON.parse(stdout);
                resolve(jsonResult);
            } catch (parseError) {
                console.warn(`WARNING: Failed to parse JSON from Python output for "${scriptName}". Returning raw output.`, parseError);
                // במקרה של שגיאת ניתוח JSON, החזר את הפלט הגולמי עם הודעה
                resolve({ message: 'Python script executed, but output was not JSON.', rawOutput: stdout, stderrOutput: stderr });
            }
        });
    });
}

// נתיב לקובץ ה-C++ הניתן להרצה - מוגדר כעת גלובלית ונגיש לכל ה-routes
const exePath = process.env.NODE_ENV === 'production'
    ? path.resolve(__dirname, '../build/Release/FinancialAnalysisProject.exe') // נתיב עבור Production
    : path.resolve(__dirname, '../build/Debug/FinancialAnalysisProject.exe');   // נתיב עבור Development

// ודא שקובץ ה-exe קיים עם הפעלת השרת
if (!fs.existsSync(exePath)) {
    console.error(`ERROR: C++ executable not found at: ${exePath}`);
    console.error('Please ensure the C++ project is built and the path is correct.');
    process.exit(1); // צא מהתהליך אם הקובץ לא נמצא
} else {
    console.log(`C++ executable found at: ${exePath}`);
}


// 1. נקודת קצה לחיזוי מכירות (`sales_forecasting.py`)
app.post('/forecast/sales', async (req, res) => {
    try {
        const result = await runPythonScript('sales_forecasting.py');
        res.json(result);
    } catch (error) {
        res.status(500).json({ error: error.message, details: error.details });
    }
});

// 2. נקודת קצה לחיזוי פיננסי (`financial_forecasting2.py`)
app.post('/forecast/financial', async (req, res) => {
    const { forecastType } = req.body; // לדוגמה: { forecastType: 'expenses' }
    if (!forecastType) {
        return res.status(400).json({ error: "Missing 'forecastType' in request body for financial forecast." });
    }

    try {
        // העברת forecastType כארגומנט לסקריפט הפייתון
        const result = await runPythonScript('financial_forecasting2.py', [forecastType]);
        res.json(result);
    } catch (error) {
        res.status(500).json({ error: error.message, details: error.details });
    }
});

// 3. נקודת קצה לחיזוי הכנסות והוצאות (`Forecasting_income_and_expenses.py`)
app.post('/forecast/income-expenses', async (req, res) => {
    try {
        const result = await runPythonScript('Forecasting_income_and_expenses.py');
        res.json(result);
    } catch (error) {
        res.status(500).json({ error: error.message, details: error.details });
    }
});

// 4. נקודת קצה למודל יער אקראי (`random_forest.py`)
app.post('/model/random-forest', async (req, res) => {
    try {
        const result = await runPythonScript('random_forest.py');
        res.json(result);
    } catch (error) {
        res.status(500).json({ error: error.message, details: error.details });
    }
});

// 5. נקודת קצה למודל רגרסיה (`regression_model.py`)
app.post('/model/regression', async (req, res) => {
    try {
        const result = await runPythonScript('regression_model.py');
        res.json(result);
    } catch (error) {
        res.status(500).json({ error: error.message, details: error.details });
    }
});


// נקודת קצה להעלאת קבצים
app.post('/api/upload', upload.single('file'), async (req, res) => {
    console.log('--- Upload Request Received ---');
    console.log('Request Body:', req.body); // Add this to see what's in the body
    console.log('Request File:', req.file); // Add this to see file details

    if (!req.file) {
        console.error('ERROR: No file uploaded by Multer.');
        return res.status(400).json({ message: 'No file uploaded.' });
    }

    const { type } = req.body; // 'type' מכיל את הקטגוריה (למשל 'products')
    const filePath = req.file.path; // נתיב הקובץ שהועלה על ידי multer

    // בדיקה אם dataType תקין
    const allowedTypes = ["products", "customers", "transactions", "sales", "expenses"];
    if (!allowedTypes.includes(type)) { // *** שינוי: משתמשים ב- 'type' במקום 'dataType' ***
        fs.unlink(filePath, (err) => { // מחיקת הקובץ הזמני אם ה-type לא תקין
            if (err) console.error(`ERROR: Failed to delete invalid upload file: ${err}`);
        });
        console.error(`ERROR: Invalid data type received: ${type}`);
        return res.status(400).json({ message: `Invalid data type: ${type}` });
    }

    console.log(`File uploaded: ${req.file.originalname}`);
    console.log(`File path: ${filePath}`);
    console.log(`Category (type): ${type}`);

    try {
        console.log(`--- Attempting C++ execution for Upload Command ---`);
        // הפעלת קובץ ההרצה של C++
        // הפקודה: <exePath> upload <type> <filePath>
        const command = `"${exePath}" upload "${type}" "${filePath}"`; // *** שינוי: הפקודה היא 'upload' והשתמש ב-'exePath' ***
        console.log(`C++ command: ${command}`);

        exec(command, (error, stdout, stderr) => {
            console.log(`--- Finished Upload Operation ---`);
            // *** התחלה: ניקוי קובץ זמני בבלוק finally ***
            if (fs.existsSync(filePath)) {
                fs.unlink(filePath, (err) => {
                    if (err) console.error(`Error deleting uploaded file ${filePath}:`, err);
                    else console.log(`Uploaded file ${filePath} deleted.`);
                });
            }
            // *** סיום: ניקוי קובץ זמני ***

            if (error) {
                console.error(`ERROR: C++ execution failed for Upload: ${error.message}`);
                console.error(`C++ stdout (Upload): \n${stdout}`);
                console.error(`C++ stderr (Upload): \n${stderr}`);
                return res.status(500).json({ error: `C++ Error: ${stderr || error.message}`, stdout: stdout, stderr: stderr }); // *** שינוי: פרטים נוספים בשגיאה ***
            }

            console.log(`SUCCESS: C++ execution for Upload completed.`);
            console.log(`C++ stdout (Upload): \n${stdout}`);
            if (stderr) console.log(`C++ stderr (Upload) (expected to be empty on success): \n`, stderr);

            try {
                const jsonResult = JSON.parse(stdout);
                res.json(jsonResult); // Return JSON directly
            } catch (parseError) {
                console.error('ERROR: Failed to parse JSON from C++ output (Upload):', parseError);
                res.status(500).json({ error: 'Failed to parse C++ output for upload operation', rawOutput: stdout, stderrOutput: stderr }); // *** שינוי: פרטים נוספים בשגיאה ***
            }
        });
    } catch (execPrepError) { // לתפוס שגיאות סינכרוניות בהכנת הפקודה
        console.error(`ERROR: Synchronous error during C++ execution preparation for upload: ${execPrepError.message}`);
        res.status(500).json({ error: `Server error during exec command preparation: ${execPrepError.message}` });
    }
});


// נקודת קצה לביצוע ניתוחים סטטיסטיים
app.post('/api/analyze', async (req, res) => {
    console.log('--- Analyze Request Received ---');
    const { analysisType, params } = req.body; // קבל analysisType ו-params מגוף הבקשה

    if (!analysisType) {
        return res.status(400).json({ error: 'Missing analysisType in request body.' });
    }

    let paramsFilePath = ''; // נתיב לקובץ JSON זמני עבור פרמטרים

    try {
        // *** שינוי כאן: תמיד יוצרים קובץ פרמטרים זמני, גם אם הוא ריק ***
        paramsFilePath = path.join(__dirname, `params_${Date.now()}.json`);
        fs.writeFileSync(paramsFilePath, JSON.stringify(params || {})); // כתוב אובייקט ריק אם params הוא null/undefined
        console.log(`Parameters written to temporary file: ${paramsFilePath}`);

        // בנה את הפקודה לביצוע תוכנית ה-C++
        // הארגומנטים: <exePath> analyze <analysisType> <paramsFilePath>
        // paramsFilePath יהיה תמיד קיים עכשיו
        const command = `"${exePath}" analyze "${analysisType}" "${paramsFilePath}"`;
        
        console.log(`Executing C++ command for analysis: ${command}`);

        exec(command, (error, stdout, stderr) => {
            // מחיקת הקובץ הזמני לאחר השימוש (תמיד)
            if (paramsFilePath && fs.existsSync(paramsFilePath)) {
                fs.unlink(paramsFilePath, (err) => {
                    if (err) console.error(`ERROR: Failed to delete temporary JSON file: ${err}`);
                });
            }

            console.log(`--- Finished Analysis Operation ---`);
            if (error) {
                console.error(`ERROR: C++ execution failed for Analysis: ${error.message}`);
                console.error(`C++ stdout (Analysis): \n${stdout}`);
                console.error(`C++ stderr (Analysis): \n${stderr}`);
                return res.status(500).json({ error: `C++ Error: ${stderr || error.message}` });
            }

            console.log(`SUCCESS: C++ execution for Analysis completed.`);
            console.log(`C++ stdout (Analysis): \n${stdout}`);
            if (stderr) console.log(`C++ stderr (Analysis) (expected to be empty on success): \n`, stderr);

            try {
                const jsonResult = JSON.parse(stdout);
                res.json(jsonResult); // החזר JSON ישירות
            } catch (parseError) {
                console.error('ERROR: Failed to parse JSON from C++ output (Analysis):', parseError);
                res.status(500).json({ error: 'Failed to parse C++ output for analysis operation', rawOutput: stdout });
            }
        });
    } catch (fsError) {
        console.error(`ERROR: File system error during analyze request: ${fsError.message}`);
        res.status(500).json({ error: `Server error: ${fsError.message}` });
    }
});


// נקודת קצה לביצוע פקודת 'record' (טיפול ב-SQL ישיר או פעולות קלט ידניות)
// שימו לב: ה-upload route למעלה כבר שולח את נתוני הקובץ לפקודת 'record' ב-C++.
// אם נקודת קצה זו אמורה לטפל בקלט SQL ישיר, ייתכן שתרצה לשנות את הטיפול בה.
app.post('/api/record', async (req, res) => {
    console.log('--- Record Request Received ---');
    const { data } = req.body; // נניח שה-data הוא תוכן ה-SQL או נתיב קובץ
    const tempFile = path.join(__dirname, `record_data_${Date.now()}.json`); // או .sql, תלוי איך מוגדר ב-C++

    try {
        // שמור את הנתונים לקובץ זמני
        fs.writeFileSync(tempFile, JSON.stringify(data)); // אם הנתונים הם JSON
        //fs.writeFileSync(tempFile, data); // אם הנתונים הם טקסט (SQL)
        console.log(`Record data written to temporary file: ${tempFile}`);

        // הפעל את קובץ ה-C++ עם הפקודה 'record' ונתיב הקובץ הזמני
        const command = `"${exePath}" record "${tempFile}"`; // *** שינוי: השתמש ב-'exePath' ***
        console.log(`Executing C++ command for Record: ${command}`);

        exec(command, (error, stdout, stderr) => {
            console.log(`C++ execution for Record completed. Checking for errors...`);
            // מחיקת הקובץ הזמני לאחר השימוש
            fs.unlink(tempFile, (err) => {
                if (err) console.error(`ERROR: Failed to delete temporary JSON file after Record: ${err}`);
            });

            console.log(`--- Finished Record Operation ---`);
            if (error) {
                console.error(`ERROR: C++ execution failed for Record: ${error.message}`);
                console.error(`C++ stdout (Record): \n${stdout}`);
                console.error(`C++ stderr (Record): \n${stderr}`);
                return res.status(500).json({ error: `C++ Error: ${stderr || error.message}` });
            }

            console.log(`SUCCESS: C++ execution for Record completed.`);
            console.log(`C++ stdout (Record): \n${stdout}`);
            if (stderr) console.log(`C++ stderr (Record) (expected to be empty on success): \n`, stderr);

            try {
                const jsonResult = JSON.parse(stdout);
                res.json(jsonResult); // Return JSON directly
            } catch (parseError) {
                console.error('ERROR: Failed to parse JSON from C++ output (Record):', parseError);
                res.status(500).json({ error: 'Failed to parse C++ output for record operation', rawOutput: stdout });
            }
        });
    } catch (fsError) {
        console.error(`ERROR: File system error during record request: ${fsError.message}`);
        res.status(500).json({ error: `Server error: ${fsError.message}` });
    }
});


// הפעלת השרת
app.listen(PORT, () => {
    console.log(`Server running on http://localhost:${PORT}`);
    console.log('Make sure your React app is running on http://localhost:3000');
});