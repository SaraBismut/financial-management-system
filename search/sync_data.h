// sync_data.h
#ifndef SYNC_DATA_H
#define SYNC_DATA_H

#include "search1.h" // Contains ProductHashMap, CustomerHashMap, SaleAVLTree, TransactionHashMap, ExpenseHashMap
#include <memory>
#include <cppconn/connection.h>

void syncDataFromDBToMemory(
    ProductHashMap& productMap,
    CustomerHashMap& customerMap,
    SaleAVLTree& saleTree,
    TransactionHashMap& transactionMap,
    ExpenseHashMap& expenseMap);

#endif // SYNC_DATA_H