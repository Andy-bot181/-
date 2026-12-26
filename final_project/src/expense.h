#ifndef EXPENSE_H
#define EXPENSE_H

#include "common.h"

void expenseMenu();
bool loadExpenseRecords(std::vector<ExpenseRecord>& records);
bool saveExpenseRecords(const std::vector<ExpenseRecord>& records);
std::vector<ExpenseRecord> getAllExpenseRecords();
int getNextExpenseId(const std::vector<ExpenseRecord>& records);
int findExpenseIndexById(const std::vector<ExpenseRecord>& records, int id);

void addExpense();
void queryExpense();
void modifyExpense();
void deleteExpense();
void printExpense();
void expenseBudgetMenu();
void expenseQuickStats();

void printExpenseTable(const std::vector<ExpenseRecord>& records);

#endif
