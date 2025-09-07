#include "Utils.h" // אם קובץ הכותרת Utils.h קיים

#include <string>
#include <algorithm> // עבור std::find_first_not_of, std::find_last_not_of
#include <cctype>    // עבור isspace או דומים אם אתה משתמש בהם לניקוי רווחים

std::string cleanString(const std::string& input) {
    // הסר גרשיים כפולים בהתחלה ובסוף
    std::string cleaned = input;
    if (cleaned.length() >= 2 && cleaned.front() == '\"' && cleaned.back() == '\"') {
        cleaned = cleaned.substr(1, cleaned.length() - 2);
    }

    // הסר רווחים לבנים (white spaces) בתחילת ובסוף המחרוזת
    // זוהי גרסה נפוצה ל-trim
    size_t first = cleaned.find_first_not_of(" \t\n\r");
    if (std::string::npos == first) {
        return ""; // המחרוזת ריקה או מכילה רק רווחים
    }
    size_t last = cleaned.find_last_not_of(" \t\n\r");
    return cleaned.substr(first, (last - first + 1));
}