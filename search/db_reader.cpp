// db_reader.cpp
#include "db_reader.h"
#include "db_config.h"
#include <cppconn/statement.h>
#include <cppconn/resultset.h>
#include <iostream>

using namespace std;

vector<Product> getAllProducts(sql::Connection* con) {
    vector<Product> products;
    try {
        unique_ptr<sql::Statement> stmt(con->createStatement());
        unique_ptr<sql::ResultSet> res(stmt->executeQuery("SELECT product_id, name, category, cost_price, selling_price, stock_quantity FROM Product"));
        while (res->next()) {
            Product p;
            p.product_id = res->getString("product_id");
            p.name = res->getString("name");
            p.category = res->getString("category");
            p.cost_price = res->getDouble("cost_price");
            p.selling_price = res->getDouble("selling_price");
            p.stock_quantity = res->getInt("stock_quantity");
            products.push_back(p);
        }
    } catch (sql::SQLException& e) {
        cerr << "SQL Error (getAllProducts): " << e.what() << endl;
    }
    return products;
}

vector<Customer> getAllCustomers(sql::Connection* con) {
    vector<Customer> customers;
    try {
        unique_ptr<sql::Statement> stmt(con->createStatement());
        unique_ptr<sql::ResultSet> res(stmt->executeQuery("SELECT customer_id, name, email, location, preferred_payment FROM Customer"));
        while (res->next()) {
            Customer c;
            c.customer_id = res->getString("customer_id");
            c.name = res->getString("name");
            c.email = res->getString("email");
            c.location = res->getString("location");
            c.preferred_payment = res->getString("preferred_payment");
            customers.push_back(c);
        }
    } catch (sql::SQLException& e) {
        cerr << "SQL Error (getAllCustomers): " << e.what() << endl;
    }
    return customers;
}

vector<SaleRecord> getAllSales(sql::Connection* con) {
    vector<SaleRecord> sales;
    try {
        unique_ptr<sql::Statement> stmt(con->createStatement());
        unique_ptr<sql::ResultSet> res(stmt->executeQuery("SELECT date, product_id, customer_id, quantity, price_per_unit, payment_method FROM Sale"));
        while (res->next()) {
            SaleRecord s;
            s.date = res->getString("date");
            s.product_id = res->getString("product_id");
            s.customer_id = res->getString("customer_id");
            s.quantity = res->getInt("quantity");
            s.price_per_unit = res->getDouble("price_per_unit");
            s.payment_method = res->getString("payment_method");
            sales.push_back(s);
        }
    } catch (sql::SQLException& e) {
        cerr << "SQL Error (getAllSales): " << e.what() << endl;
    }
    return sales;
}

vector<Transaction> getAllTransactions(sql::Connection* con) {
    vector<Transaction> transactions;
    try {
        unique_ptr<sql::Statement> stmt(con->createStatement());
        unique_ptr<sql::ResultSet> res(stmt->executeQuery("SELECT transaction_id, date, customer_id, amount, payment_method, status FROM TransactionRecord"));
        while (res->next()) {
            Transaction t;
            t.transaction_id = res->getString("transaction_id");
            t.date = res->getString("date");
            t.customer_id = res->getString("customer_id");
            t.amount = res->getDouble("amount");
            t.payment_method = res->getString("payment_method");
            t.status = res->getString("status");
            transactions.push_back(t);
        }
    } catch (sql::SQLException& e) {
        cerr << "SQL Error (getAllTransactions): " << e.what() << endl;
    }
    return transactions;
}

// In db_reader.cpp, modify getAllExpenses:
vector<Expense> getAllExpenses(sql::Connection* con) {
    vector<Expense> expenses;
    try {
        unique_ptr<sql::Statement> stmt(con->createStatement());
        // Retrieve expense_id as well
        unique_ptr<sql::ResultSet> res(stmt->executeQuery("SELECT expense_id, date, category, description, amount, payment_method FROM Expense"));
        while (res->next()) {
            Expense e;
            e.expenseID = res->getString("expense_id"); // Retrieve expense_id
            e.date = res->getString("date");
            e.category = res->getString("category");
            e.description = res->getString("description");
            e.amount = res->getDouble("amount");
            e.payment_method = res->getString("payment_method");
            expenses.push_back(e);
        }
    } catch (sql::SQLException& e) {
        cerr << "SQL Error (getAllExpenses): " << e.what() << endl;
    }
    return expenses;
}