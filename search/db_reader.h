// db_reader.h
#ifndef DB_READER_H
#define DB_READER_H

#include <vector>
#include <string>
#include <memory>
#include <cppconn/connection.h>
#include "products_loader.h" // Assuming Product struct is here
#include "customers_loader.h" // Assuming Customer struct is here
#include "sales_loader.h" // Assuming SaleRecord struct is here
#include "transactions_loader.h" // Assuming Transaction struct is here
#include "expenses_loader.h" // Assuming Expense struct is here


std::vector<Product> getAllProducts(sql::Connection* con);
std::vector<Customer> getAllCustomers(sql::Connection* con);
std::vector<SaleRecord> getAllSales(sql::Connection* con);
std::vector<Transaction> getAllTransactions(sql::Connection* con);
std::vector<Expense> getAllExpenses(sql::Connection* con);

#endif // DB_READER_H