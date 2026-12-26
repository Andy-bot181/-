#ifndef INCOME_H
#define INCOME_H

#include "common.h"

void incomeMenu();
bool loadIncomeRecords(std::vector<IncomeRecord>& records);
bool saveIncomeRecords(const std::vector<IncomeRecord>& records);
std::vector<IncomeRecord> getAllIncomeRecords();
int getNextIncomeId(const std::vector<IncomeRecord>& records);
int findIncomeIndexById(const std::vector<IncomeRecord>& records, int id);

void addIncome();
void queryIncome();
void modifyIncome();
void deleteIncome();
void printIncome();
void incomeQuickStats();

void printIncomeTable(const std::vector<IncomeRecord>& records);

#endif
