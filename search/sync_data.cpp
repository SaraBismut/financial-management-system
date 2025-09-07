// sync_data.cpp
#include "sync_data.h"
#include "db_reader.h"
#include "db_config.h" // For getConnection()
#include <iostream>

void syncDataFromDBToMemory(
    ProductHashMap& productMap,
    CustomerHashMap& customerMap,
    SaleAVLTree& saleTree,
    TransactionHashMap& transactionMap,
    ExpenseHashMap& expenseMap) {

    try {
        std::unique_ptr<sql::Connection> con = getConnection();
        con->setSchema("BusinessDB"); // Ensure correct schema is set

        // Sync Products
        std::vector<Product> products = getAllProducts(con.get());
        for (const auto& p : products) {
            productMap.addProduct(p);
        }
        std::cout << "Synced " << products.size() << " products." << std::endl;

        // Sync Customers
        std::vector<Customer> customers = getAllCustomers(con.get());
        for (const auto& c : customers) {
            customerMap.addCustomer(c);
        }
        std::cout << "Synced " << customers.size() << " customers." << std::endl;

        // Sync Sales
        std::vector<SaleRecord> sales = getAllSales(con.get());
        for (const auto& s : sales) {
            Sale sale_obj;
            sale_obj.productID = s.product_id;
            sale_obj.customerID = s.customer_id;
            sale_obj.saleDate = s.date;
            sale_obj.amount = s.quantity * s.price_per_unit; // Calculate total amount
            saleTree.addSale(sale_obj);
        }
        std::cout << "Synced " << sales.size() << " sales." << std::endl;

        // Sync Transactions
        std::vector<Transaction> transactions = getAllTransactions(con.get());
        for (const auto& t : transactions) {

            Transaction transaction_obj;
            transaction_obj.transactionID = t.transaction_id;
            transaction_obj.transactionDate = t.date;
            transaction_obj.amount = t.amount;
            transactionMap.addTransaction(transaction_obj);
        }
        std::cout << "Synced " << transactions.size() << " transactions." << std::endl;

        // Sync Expenses
        std::vector<Expense> expenses = getAllExpenses(con.get());
        for (const auto& e : expenses) {
            Expense expense_obj;
            expense_obj.expenseID = "EX" + e.date + "_" + e.category; 
            expense_obj.date = e.date;
            expense_obj.amount = e.amount;
            expenseMap.addExpense(expense_obj);
        }
        std::cout << "Synced " << expenses.size() << " expenses." << std::endl;

    } catch (sql::SQLException& e) {
        std::cerr << "SQL Error during data synchronization: " << e.what() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Standard exception during data synchronization: " << e.what() << std::endl;
    }
}