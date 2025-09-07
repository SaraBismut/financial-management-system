#ifndef DATABASE1_H
#define DATABASE1_H

#include <mysql.h> // חובה! כדי שהסוג MYSQL* יהיה מוכר

extern void initializeDatabase(MYSQL* con);

#endif // DATABASE1_H