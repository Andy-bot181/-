#include "expense.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

const double EXPENSE_MIN_AMOUNT = 0.01;
const double EXPENSE_MAX_AMOUNT = 1000000000.0;

const char* const EXPENSE_CATEGORY_NAMES[] = {
    "餐饮", "交通", "购物", "居住", "娱乐", "医疗", "教育", "通讯", "其他"
};
const int EXPENSE_CATEGORY_COUNT = 9;

const char* const PAY_METHOD_NAMES[] = {
    "现金", "银行卡", "微信", "支付宝", "其他"
};
const int PAY_METHOD_COUNT = 5;

// Remove characters that would break the '|'-separated line format.
std::string sanitizeField(const std::string& text) {
    std::string cleaned = text;
    for (size_t i = 0; i < cleaned.size(); ++i) {
        if (cleaned[i] == '|' || cleaned[i] == '\r' || cleaned[i] == '\n' || cleaned[i] == '\t') {
            cleaned[i] = ' ';
        }
    }
    return trim(cleaned);
}

// Remove a UTF-8 BOM from the start of a line, if present.
void stripUtf8Bom(std::string& text) {
    if (text.size() >= 3
        && static_cast<unsigned char>(text[0]) == 0xEF
        && static_cast<unsigned char>(text[1]) == 0xBB
        && static_cast<unsigned char>(text[2]) == 0xBF) {
        text.erase(0, 3);
    }
}

// Approximate console width: ASCII characters count as 1, others as 2.
int displayWidth(const std::string& text) {
    int width = 0;
    size_t i = 0;
    while (i < text.size()) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c < 0x80) {
            width += 1;
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < text.size()) {
            width += 2;
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < text.size()) {
            width += 2;
            i += 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < text.size()) {
            width += 2;
            i += 4;
        } else {
            width += 1;
            i += 1;
        }
    }
    return width;
}

std::string padRight(const std::string& text, int width) {
    int padding = width - displayWidth(text);
    if (padding <= 0) {
        return text;
    }
    return text + std::string(static_cast<size_t>(padding), ' ');
}

std::string padLeft(const std::string& text, int width) {
    int padding = width - displayWidth(text);
    if (padding <= 0) {
        return text;
    }
    return std::string(static_cast<size_t>(padding), ' ') + text;
}

bool parseExpenseLine(const std::string& line, ExpenseRecord& record) {
    std::vector<std::string> fields = splitString(line, '|');
    if (fields.size() != 6) {
        return false;
    }

    std::string id_text = trim(fields[0]);
    if (id_text.empty()) {
        return false;
    }
    std::istringstream id_stream(id_text);
    int id = 0;
    char extra = 0;
    if (!(id_stream >> id) || (id_stream >> extra)) {
        return false;
    }
    if (id <= 0) {
        return false;
    }

    std::string date = trim(fields[1]);
    if (!isValidDate(date)) {
        return false;
    }

    std::string category = trim(fields[2]);
    if (category.empty()) {
        return false;
    }

    double amount = 0.0;
    if (!parseMoney(fields[3], amount)) {
        return false;
    }
    if (amount <= 0.0 || amount > EXPENSE_MAX_AMOUNT) {
        return false;
    }

    std::string pay_method = trim(fields[4]);
    if (pay_method.empty()) {
        return false;
    }

    record.id = id;
    record.date = date;
    record.category = category;
    record.amount = amount;
    record.pay_method = pay_method;
    record.note = trim(fields[5]);
    return true;
}

// Check whether the existing expense data file has any line that cannot be
// parsed. Writing is refused in that case so the skipped lines are not lost.
bool hasMalformedExpenseLines() {
    if (!fileExists(EXPENSE_FILE_PATH)) {
        return false;
    }
    std::ifstream fin(EXPENSE_FILE_PATH.c_str());
    if (!fin.is_open()) {
        return false;
    }
    std::string line;
    bool first_line = true;
    while (std::getline(fin, line)) {
        if (first_line) {
            stripUtf8Bom(line);
            first_line = false;
        }
        std::string cleaned = trim(line);
        if (cleaned.empty()) {
            continue;
        }
        ExpenseRecord record;
        if (!parseExpenseLine(cleaned, record)) {
            return true;
        }
    }
    return false;
}

bool compareExpenseById(const ExpenseRecord& a, const ExpenseRecord& b) {
    return a.id < b.id;
}

bool compareExpenseByDate(const ExpenseRecord& a, const ExpenseRecord& b) {
    if (a.date != b.date) {
        return a.date < b.date;
    }
    return a.id < b.id;
}

bool compareExpenseByAmountDesc(const ExpenseRecord& a, const ExpenseRecord& b) {
    if (a.amount != b.amount) {
        return a.amount > b.amount;
    }
    return a.id < b.id;
}

bool compareExpenseByCategory(const ExpenseRecord& a, const ExpenseRecord& b) {
    if (a.category != b.category) {
        return a.category < b.category;
    }
    if (a.date != b.date) {
        return a.date < b.date;
    }
    return a.id < b.id;
}

std::string readExpenseDate() {
    std::string today = todayString();
    while (true) {
        std::string input = readLine("请输入支出日期 (YYYY-MM-DD，直接回车使用今天 " + today + "): ");
        input = trim(input);
        if (input.empty()) {
            return today;
        }
        if (isValidDate(input)) {
            return input;
        }
        std::cout << "日期不合法，请输入 YYYY-MM-DD 格式的有效日期。\n";
    }
}

void printExpenseCategoryOptions() {
    std::cout << "支出类别：\n";
    for (int i = 0; i < EXPENSE_CATEGORY_COUNT; ++i) {
        std::cout << (i + 1) << ". " << EXPENSE_CATEGORY_NAMES[i] << "\n";
    }
}

void printPayMethodOptions() {
    std::cout << "支付方式：\n";
    for (int i = 0; i < PAY_METHOD_COUNT; ++i) {
        std::cout << (i + 1) << ". " << PAY_METHOD_NAMES[i] << "\n";
    }
}

std::string readExpenseCategory() {
    printExpenseCategoryOptions();
    int choice = readIntInRange("请选择支出类别 (1-9): ", 1, EXPENSE_CATEGORY_COUNT);
    return EXPENSE_CATEGORY_NAMES[choice - 1];
}

std::string readPayMethod() {
    printPayMethodOptions();
    int choice = readIntInRange("请选择支付方式 (1-5): ", 1, PAY_METHOD_COUNT);
    return PAY_METHOD_NAMES[choice - 1];
}

std::string readExpenseNote() {
    std::string note = readLine("请输入备注 (可为空，不能包含竖线字符): ");
    return sanitizeField(note);
}

bool isValidMonthText(const std::string& month) {
    if (month.size() != 7 || month[4] != '-') {
        return false;
    }
    for (size_t i = 0; i < month.size(); ++i) {
        if (i == 4) {
            continue;
        }
        if (month[i] < '0' || month[i] > '9') {
            return false;
        }
    }
    int year = (month[0] - '0') * 1000 + (month[1] - '0') * 100
             + (month[2] - '0') * 10 + (month[3] - '0');
    int month_number = (month[5] - '0') * 10 + (month[6] - '0');
    if (year < 1900 || year > 9999) {
        return false;
    }
    if (month_number < 1 || month_number > 12) {
        return false;
    }
    return true;
}

std::string readRequiredDate(const std::string& prompt) {
    while (true) {
        std::string input = trim(readLine(prompt));
        if (isValidDate(input)) {
            return input;
        }
        std::cout << "日期不合法，请输入 YYYY-MM-DD 格式的有效日期。\n";
    }
}

std::string readRequiredMonth(const std::string& prompt) {
    while (true) {
        std::string input = trim(readLine(prompt));
        if (isValidMonthText(input)) {
            return input;
        }
        std::cout << "月份不合法，请输入 YYYY-MM 格式的有效月份。\n";
    }
}

std::string readOptionalDate(const std::string& prompt) {
    while (true) {
        std::string input = trim(readLine(prompt));
        if (input.empty()) {
            return "";
        }
        if (isValidDate(input)) {
            return input;
        }
        std::cout << "日期不合法，请输入 YYYY-MM-DD 格式的有效日期，或直接回车跳过。\n";
    }
}

std::string readOptionalCategory() {
    std::cout << "支出类别：\n0. 不限\n";
    for (int i = 0; i < EXPENSE_CATEGORY_COUNT; ++i) {
        std::cout << (i + 1) << ". " << EXPENSE_CATEGORY_NAMES[i] << "\n";
    }
    int choice = readIntInRange("请选择支出类别 (0-9，0 表示不限): ", 0, EXPENSE_CATEGORY_COUNT);
    if (choice == 0) {
        return "";
    }
    return EXPENSE_CATEGORY_NAMES[choice - 1];
}

std::string readOptionalPayMethod() {
    std::cout << "支付方式：\n0. 不限\n";
    for (int i = 0; i < PAY_METHOD_COUNT; ++i) {
        std::cout << (i + 1) << ". " << PAY_METHOD_NAMES[i] << "\n";
    }
    int choice = readIntInRange("请选择支付方式 (0-5，0 表示不限): ", 0, PAY_METHOD_COUNT);
    if (choice == 0) {
        return "";
    }
    return PAY_METHOD_NAMES[choice - 1];
}

std::string readOptionalKeyword() {
    return trim(readLine("请输入备注关键字 (直接回车不限): "));
}

std::string readExpenseDateOrDefault(const std::string& current) {
    while (true) {
        std::string input = trim(readLine("请输入新的日期 (YYYY-MM-DD，直接回车保留原值 " + current + "): "));
        if (input.empty()) {
            return current;
        }
        if (isValidDate(input)) {
            return input;
        }
        std::cout << "日期不合法，请输入 YYYY-MM-DD 格式的有效日期。\n";
    }
}

double readExpenseAmountOrDefault(double current) {
    while (true) {
        std::string input = trim(readLine("请输入新的金额 (直接回车保留原值 " + formatMoney(current) + "): "));
        if (input.empty()) {
            return current;
        }
        double value = 0.0;
        if (!parseMoney(input, value)) {
            std::cout << "输入格式错误，请输入数字。\n";
            continue;
        }
        if (value < EXPENSE_MIN_AMOUNT || value > EXPENSE_MAX_AMOUNT) {
            std::cout << "金额超出范围，请输入 " << formatMoney(EXPENSE_MIN_AMOUNT)
                      << " 到 " << formatMoney(EXPENSE_MAX_AMOUNT) << " 之间的数字。\n";
            continue;
        }
        return value;
    }
}

std::vector<ExpenseRecord> filterExpenseById(const std::vector<ExpenseRecord>& records, int id) {
    std::vector<ExpenseRecord> result;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].id == id) {
            result.push_back(records[i]);
        }
    }
    return result;
}

std::vector<ExpenseRecord> filterExpenseByDate(const std::vector<ExpenseRecord>& records, const std::string& date) {
    std::vector<ExpenseRecord> result;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].date == date) {
            result.push_back(records[i]);
        }
    }
    return result;
}

std::vector<ExpenseRecord> filterExpenseByMonth(const std::vector<ExpenseRecord>& records, const std::string& month) {
    std::vector<ExpenseRecord> result;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].date.size() >= 7 && records[i].date.substr(0, 7) == month) {
            result.push_back(records[i]);
        }
    }
    return result;
}

std::vector<ExpenseRecord> filterExpenseByCategory(const std::vector<ExpenseRecord>& records, const std::string& category) {
    std::vector<ExpenseRecord> result;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].category == category) {
            result.push_back(records[i]);
        }
    }
    return result;
}

std::vector<ExpenseRecord> filterExpenseByAmountRange(const std::vector<ExpenseRecord>& records, double min_amount, double max_amount) {
    std::vector<ExpenseRecord> result;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].amount < min_amount) {
            continue;
        }
        if (max_amount > 0.0 && records[i].amount > max_amount) {
            continue;
        }
        result.push_back(records[i]);
    }
    return result;
}

std::vector<ExpenseRecord> filterExpenseByPayMethod(const std::vector<ExpenseRecord>& records, const std::string& pay_method) {
    std::vector<ExpenseRecord> result;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].pay_method == pay_method) {
            result.push_back(records[i]);
        }
    }
    return result;
}

std::vector<ExpenseRecord> filterExpenseByKeyword(const std::vector<ExpenseRecord>& records, const std::string& keyword) {
    std::vector<ExpenseRecord> result;
    for (size_t i = 0; i < records.size(); ++i) {
        if (containsText(records[i].note, keyword)) {
            result.push_back(records[i]);
        }
    }
    return result;
}

std::vector<ExpenseRecord> filterExpenseCombined(const std::vector<ExpenseRecord>& records,
                                                  const std::string& start_date,
                                                  const std::string& end_date,
                                                  const std::string& category,
                                                  const std::string& pay_method,
                                                  const std::string& keyword) {
    std::vector<ExpenseRecord> result;
    for (size_t i = 0; i < records.size(); ++i) {
        const ExpenseRecord& record = records[i];
        if (!start_date.empty() && record.date < start_date) {
            continue;
        }
        if (!end_date.empty() && record.date > end_date) {
            continue;
        }
        if (!category.empty() && record.category != category) {
            continue;
        }
        if (!pay_method.empty() && record.pay_method != pay_method) {
            continue;
        }
        if (!keyword.empty() && !containsText(record.note, keyword)) {
            continue;
        }
        result.push_back(record);
    }
    return result;
}

void showExpenseQueryResult(const std::vector<ExpenseRecord>& records) {
    if (records.empty()) {
        std::cout << "未找到符合条件的支出记录。\n";
        return;
    }
    std::cout << "共找到 " << records.size() << " 条符合条件的支出记录：\n";
    printExpenseTable(records);
}

const std::string EXPENSE_BUDGET_FILE_PATH = "data/expense_budget.txt";
const std::string EXPENSE_EXPORT_FILE_PATH = "data/expense_export.txt";

struct BudgetEntry {
    std::string month;
    double amount;
};

struct ExpenseGroupSummary {
    std::string name;
    int count;
    double total;
};

bool parseBudgetLine(const std::string& line, BudgetEntry& entry) {
    std::vector<std::string> fields = splitString(line, '|');
    if (fields.size() != 2) {
        return false;
    }
    std::string month = trim(fields[0]);
    if (!isValidMonthText(month)) {
        return false;
    }
    double amount = 0.0;
    if (!parseMoney(fields[1], amount)) {
        return false;
    }
    if (amount < EXPENSE_MIN_AMOUNT || amount > EXPENSE_MAX_AMOUNT) {
        return false;
    }
    entry.month = month;
    entry.amount = amount;
    return true;
}

// Check whether the existing budget file has unparsable or duplicate lines.
bool hasMalformedBudgetLines() {
    if (!fileExists(EXPENSE_BUDGET_FILE_PATH)) {
        return false;
    }
    std::ifstream fin(EXPENSE_BUDGET_FILE_PATH.c_str());
    if (!fin.is_open()) {
        return false;
    }
    std::string line;
    bool first_line = true;
    std::vector<std::string> seen_months;
    while (std::getline(fin, line)) {
        if (first_line) {
            stripUtf8Bom(line);
            first_line = false;
        }
        std::string cleaned = trim(line);
        if (cleaned.empty()) {
            continue;
        }
        BudgetEntry entry;
        if (!parseBudgetLine(cleaned, entry)) {
            return true;
        }
        for (size_t i = 0; i < seen_months.size(); ++i) {
            if (seen_months[i] == entry.month) {
                return true;
            }
        }
        seen_months.push_back(entry.month);
    }
    return false;
}

int findBudgetIndexByMonth(const std::vector<BudgetEntry>& budgets, const std::string& month) {
    for (size_t i = 0; i < budgets.size(); ++i) {
        if (budgets[i].month == month) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool compareBudgetByMonth(const BudgetEntry& a, const BudgetEntry& b) {
    return a.month < b.month;
}

bool loadBudgetEntries(std::vector<BudgetEntry>& budgets) {
    budgets.clear();
    if (!fileExists(EXPENSE_BUDGET_FILE_PATH)) {
        return true;
    }
    std::ifstream fin(EXPENSE_BUDGET_FILE_PATH.c_str());
    if (!fin.is_open()) {
        std::cout << "错误：无法打开预算数据文件 " << EXPENSE_BUDGET_FILE_PATH << "。\n";
        return false;
    }
    std::string line;
    int line_number = 0;
    int skipped_count = 0;
    while (std::getline(fin, line)) {
        ++line_number;
        if (line_number == 1) {
            stripUtf8Bom(line);
        }
        std::string cleaned = trim(line);
        if (cleaned.empty()) {
            continue;
        }
        BudgetEntry entry;
        if (!parseBudgetLine(cleaned, entry)) {
            ++skipped_count;
            std::cout << "警告：" << EXPENSE_BUDGET_FILE_PATH << " 第 " << line_number
                      << " 行格式错误，已跳过。\n";
            continue;
        }
        if (findBudgetIndexByMonth(budgets, entry.month) != -1) {
            ++skipped_count;
            std::cout << "警告：" << EXPENSE_BUDGET_FILE_PATH << " 第 " << line_number
                      << " 行月份重复，已跳过。\n";
            continue;
        }
        budgets.push_back(entry);
    }
    if (skipped_count > 0) {
        std::cout << "提示：共有 " << skipped_count << " 行预算数据无法使用，已跳过。\n";
    }
    return true;
}

bool saveBudgetEntries(const std::vector<BudgetEntry>& budgets) {
    if (hasMalformedBudgetLines()) {
        std::cout << "错误：预算数据文件 " << EXPENSE_BUDGET_FILE_PATH
                  << " 含有无法解析或重复的行，已取消写入以避免丢失这些数据。\n";
        std::cout << "请先修复原文件后再操作。\n";
        return false;
    }
    std::ofstream fout(EXPENSE_BUDGET_FILE_PATH.c_str(), std::ios::out | std::ios::trunc);
    if (!fout.is_open()) {
        std::cout << "错误：无法写入预算数据文件 " << EXPENSE_BUDGET_FILE_PATH << "。\n";
        return false;
    }
    for (size_t i = 0; i < budgets.size(); ++i) {
        fout << budgets[i].month << '|' << formatMoney(budgets[i].amount) << '\n';
    }
    if (!fout.good()) {
        std::cout << "错误：写入预算数据文件时发生错误。\n";
        return false;
    }
    fout.close();
    return true;
}

double calculateExpenseTotalForMonth(const std::vector<ExpenseRecord>& records, const std::string& month) {
    double total = 0.0;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].date.size() >= 7 && records[i].date.substr(0, 7) == month) {
            total += records[i].amount;
        }
    }
    return total;
}

void printBudgetOverrunWarningIfNeeded(const std::string& month, const std::vector<ExpenseRecord>& records) {
    std::vector<BudgetEntry> budgets;
    if (!loadBudgetEntries(budgets)) {
        return;
    }
    int index = findBudgetIndexByMonth(budgets, month);
    if (index == -1) {
        return;
    }
    double spent = calculateExpenseTotalForMonth(records, month);
    if (spent > budgets[index].amount) {
        std::cout << "超支提醒：" << month << " 已超出预算 "
                  << formatMoney(spent - budgets[index].amount) << " 元 (预算 "
                  << formatMoney(budgets[index].amount) << "，已支出 "
                  << formatMoney(spent) << ")。\n";
    }
}

void setMonthBudget() {
    printTitle("设置月份预算");
    std::vector<BudgetEntry> budgets;
    if (!loadBudgetEntries(budgets)) {
        pauseScreen();
        return;
    }
    std::string month = readRequiredMonth("请输入要设置预算的月份 (YYYY-MM): ");
    int index = findBudgetIndexByMonth(budgets, month);
    if (index != -1) {
        std::cout << month << " 已设置预算：" << formatMoney(budgets[index].amount) << "\n";
        if (!readConfirm("是否覆盖原有预算？(y/n): ")) {
            std::cout << "已取消设置预算。\n";
            pauseScreen();
            return;
        }
    }
    double amount = readDoubleInRange("请输入该月预算金额: ", EXPENSE_MIN_AMOUNT, EXPENSE_MAX_AMOUNT);
    if (index != -1) {
        budgets[index].amount = amount;
    } else {
        BudgetEntry entry;
        entry.month = month;
        entry.amount = amount;
        budgets.push_back(entry);
    }
    if (saveBudgetEntries(budgets)) {
        std::cout << "预算设置成功：" << month << " 的预算为 " << formatMoney(amount) << " 元。\n";
    } else {
        std::cout << "预算保存失败。\n";
    }
    pauseScreen();
}

void checkMonthBudget() {
    printTitle("查看月份预算执行情况");
    std::vector<BudgetEntry> budgets;
    if (!loadBudgetEntries(budgets)) {
        pauseScreen();
        return;
    }
    std::vector<ExpenseRecord> records;
    if (!loadExpenseRecords(records)) {
        pauseScreen();
        return;
    }
    std::string month = readRequiredMonth("请输入要查看的月份 (YYYY-MM): ");
    int index = findBudgetIndexByMonth(budgets, month);
    double spent = calculateExpenseTotalForMonth(records, month);

    if (index == -1) {
        std::cout << "提示：" << month << " 尚未设置预算。\n";
        std::cout << "该月已支出：" << formatMoney(spent) << " 元。\n";
        pauseScreen();
        return;
    }

    double budget = budgets[index].amount;
    std::cout << "\n========== 预算执行情况 ==========\n";
    std::cout << "月份：" << month << "\n";
    std::cout << "预算金额：" << formatMoney(budget) << " 元\n";
    std::cout << "已支出：" << formatMoney(spent) << " 元\n";
    if (spent > budget) {
        std::cout << "超出预算：" << formatMoney(spent - budget) << " 元\n";
        std::cout << "警告：本月支出已超出预算！\n";
    } else {
        std::cout << "剩余预算：" << formatMoney(budget - spent) << " 元\n";
        std::cout << "预算执行正常。\n";
    }
    std::ostringstream usage;
    usage << std::fixed << std::setprecision(1) << (spent / budget * 100.0);
    std::cout << "预算使用率：" << usage.str() << "%\n";
    pauseScreen();
}

void listAllBudgets() {
    printTitle("所有已设置的月份预算");
    std::vector<BudgetEntry> budgets;
    if (!loadBudgetEntries(budgets)) {
        pauseScreen();
        return;
    }
    if (budgets.empty()) {
        std::cout << "暂无预算设置。\n";
        pauseScreen();
        return;
    }
    std::vector<ExpenseRecord> records;
    if (!loadExpenseRecords(records)) {
        pauseScreen();
        return;
    }
    std::sort(budgets.begin(), budgets.end(), compareBudgetByMonth);
    std::cout << padRight("月份", 10)
              << padLeft("预算金额", 14)
              << padLeft("已支出", 14)
              << padLeft("剩余", 14)
              << "  状态\n";
    printLine('-', 72);
    for (size_t i = 0; i < budgets.size(); ++i) {
        double spent = calculateExpenseTotalForMonth(records, budgets[i].month);
        double remaining = budgets[i].amount - spent;
        std::cout << padRight(budgets[i].month, 10)
                  << padLeft(formatMoney(budgets[i].amount), 14)
                  << padLeft(formatMoney(spent), 14)
                  << padLeft(formatMoney(remaining), 14)
                  << "  " << (spent > budgets[i].amount ? "超支" : "正常") << "\n";
    }
    pauseScreen();
}

void deleteMonthBudget() {
    printTitle("删除月份预算");
    std::vector<BudgetEntry> budgets;
    if (!loadBudgetEntries(budgets)) {
        pauseScreen();
        return;
    }
    if (budgets.empty()) {
        std::cout << "暂无预算设置，无法删除。\n";
        pauseScreen();
        return;
    }
    std::string month = readRequiredMonth("请输入要删除预算的月份 (YYYY-MM): ");
    int index = findBudgetIndexByMonth(budgets, month);
    if (index == -1) {
        std::cout << "未找到 " << month << " 的预算设置。\n";
        pauseScreen();
        return;
    }
    std::cout << "将删除 " << month << " 的预算设置，当前预算金额："
              << formatMoney(budgets[index].amount) << " 元。\n";
    if (!readConfirm("确定要删除该预算设置吗？(y/n): ")) {
        std::cout << "已取消删除。\n";
        pauseScreen();
        return;
    }
    budgets.erase(budgets.begin() + index);
    if (saveBudgetEntries(budgets)) {
        std::cout << "已删除 " << month << " 的预算设置。\n";
    } else {
        std::cout << "保存失败，删除没有写入文件。\n";
    }
    pauseScreen();
}

void deleteExpensesByMonth() {
    printTitle("按月份批量删除支出");
    std::vector<ExpenseRecord> records;
    if (!loadExpenseRecords(records)) {
        pauseScreen();
        return;
    }
    if (records.empty()) {
        std::cout << "暂无支出记录，无法删除。\n";
        pauseScreen();
        return;
    }
    std::string month = readRequiredMonth("请输入要批量删除的月份 (YYYY-MM): ");
    std::vector<ExpenseRecord> matched;
    double total = 0.0;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].date.size() >= 7 && records[i].date.substr(0, 7) == month) {
            matched.push_back(records[i]);
            total += records[i].amount;
        }
    }
    if (matched.empty()) {
        std::cout << month << " 没有支出记录。\n";
        pauseScreen();
        return;
    }
    std::cout << "\n" << month << " 共有 " << matched.size() << " 条支出记录，合计 "
              << formatMoney(total) << " 元：\n";
    printExpenseTable(matched);
    if (!readConfirm("确定要删除以上全部支出记录吗？(y/n): ")) {
        std::cout << "已取消删除。\n";
        pauseScreen();
        return;
    }
    std::vector<ExpenseRecord> remaining;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].date.size() >= 7 && records[i].date.substr(0, 7) == month) {
            continue;
        }
        remaining.push_back(records[i]);
    }
    if (saveExpenseRecords(remaining)) {
        std::cout << "已删除 " << month << " 的 " << matched.size() << " 条支出记录。\n";
    } else {
        std::cout << "保存失败，删除没有写入文件。\n";
    }
    pauseScreen();
}

void exportExpenseList() {
    printTitle("导出支出清单");
    std::vector<ExpenseRecord> records;
    if (!loadExpenseRecords(records)) {
        pauseScreen();
        return;
    }
    if (records.empty()) {
        std::cout << "暂无支出记录，无法导出。\n";
        pauseScreen();
        return;
    }
    std::cout << "请选择导出排序方式：\n";
    std::cout << "1. 按编号从小到大\n";
    std::cout << "2. 按日期从早到晚\n";
    std::cout << "3. 按金额从高到低\n";
    std::cout << "4. 按类别排序\n";
    int sort_choice = readIntInRange("请选择排序方式 (1-4): ", 1, 4);
    if (sort_choice == 1) {
        std::sort(records.begin(), records.end(), compareExpenseById);
    } else if (sort_choice == 2) {
        std::sort(records.begin(), records.end(), compareExpenseByDate);
    } else if (sort_choice == 3) {
        std::sort(records.begin(), records.end(), compareExpenseByAmountDesc);
    } else {
        std::sort(records.begin(), records.end(), compareExpenseByCategory);
    }

    double total = 0.0;
    for (size_t i = 0; i < records.size(); ++i) {
        total += records[i].amount;
    }

    std::ofstream fout(EXPENSE_EXPORT_FILE_PATH.c_str(), std::ios::out | std::ios::trunc);
    if (!fout.is_open()) {
        std::cout << "错误：无法写入导出文件 " << EXPENSE_EXPORT_FILE_PATH << "。\n";
        pauseScreen();
        return;
    }
    fout << "个人小管家支出清单\n";
    fout << "导出日期：" << todayString() << "\n";
    fout << "记录数量：" << records.size() << "\n";
    fout << "支出合计：" << formatMoney(total) << "\n";
    fout << "id|date|category|amount|pay_method|note\n";
    for (size_t i = 0; i < records.size(); ++i) {
        const ExpenseRecord& record = records[i];
        fout << record.id << '|'
             << sanitizeField(record.date) << '|'
             << sanitizeField(record.category) << '|'
             << formatMoney(record.amount) << '|'
             << sanitizeField(record.pay_method) << '|'
             << sanitizeField(record.note) << '\n';
    }
    if (!fout.good()) {
        std::cout << "错误：写入导出文件时发生错误。\n";
        pauseScreen();
        return;
    }
    fout.close();
    std::cout << "导出成功：" << EXPENSE_EXPORT_FILE_PATH << "\n";
    std::cout << "共导出 " << records.size() << " 条支出记录，合计 "
              << formatMoney(total) << " 元。\n";
    pauseScreen();
}

std::string formatPercent(double part, double total) {
    if (total <= 0.0) {
        return "0.0%";
    }
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << (part / total * 100.0);
    return out.str() + "%";
}

std::vector<ExpenseGroupSummary> summarizeExpenseByCategory(const std::vector<ExpenseRecord>& records) {
    std::vector<ExpenseGroupSummary> summaries;
    for (size_t i = 0; i < records.size(); ++i) {
        bool found = false;
        for (size_t j = 0; j < summaries.size(); ++j) {
            if (summaries[j].name == records[i].category) {
                summaries[j].count += 1;
                summaries[j].total += records[i].amount;
                found = true;
                break;
            }
        }
        if (!found) {
            ExpenseGroupSummary summary;
            summary.name = records[i].category;
            summary.count = 1;
            summary.total = records[i].amount;
            summaries.push_back(summary);
        }
    }
    return summaries;
}

std::vector<ExpenseGroupSummary> summarizeExpenseByMonth(const std::vector<ExpenseRecord>& records) {
    std::vector<ExpenseGroupSummary> summaries;
    for (size_t i = 0; i < records.size(); ++i) {
        std::string month = records[i].date.substr(0, 7);
        bool found = false;
        for (size_t j = 0; j < summaries.size(); ++j) {
            if (summaries[j].name == month) {
                summaries[j].count += 1;
                summaries[j].total += records[i].amount;
                found = true;
                break;
            }
        }
        if (!found) {
            ExpenseGroupSummary summary;
            summary.name = month;
            summary.count = 1;
            summary.total = records[i].amount;
            summaries.push_back(summary);
        }
    }
    return summaries;
}

std::vector<ExpenseGroupSummary> summarizeExpenseByPayMethod(const std::vector<ExpenseRecord>& records) {
    std::vector<ExpenseGroupSummary> summaries;
    for (size_t i = 0; i < records.size(); ++i) {
        bool found = false;
        for (size_t j = 0; j < summaries.size(); ++j) {
            if (summaries[j].name == records[i].pay_method) {
                summaries[j].count += 1;
                summaries[j].total += records[i].amount;
                found = true;
                break;
            }
        }
        if (!found) {
            ExpenseGroupSummary summary;
            summary.name = records[i].pay_method;
            summary.count = 1;
            summary.total = records[i].amount;
            summaries.push_back(summary);
        }
    }
    return summaries;
}

bool compareSummaryByTotalDesc(const ExpenseGroupSummary& a, const ExpenseGroupSummary& b) {
    if (a.total != b.total) {
        return a.total > b.total;
    }
    return a.name < b.name;
}

bool compareSummaryByMonth(const ExpenseGroupSummary& a, const ExpenseGroupSummary& b) {
    return a.name < b.name;
}

void printExpenseSummaryTable(const std::vector<ExpenseGroupSummary>& summaries, const std::string& name_header) {
    int total_count = 0;
    double total_amount = 0.0;
    for (size_t i = 0; i < summaries.size(); ++i) {
        total_count += summaries[i].count;
        total_amount += summaries[i].total;
    }
    std::cout << padRight(name_header, 12)
              << padLeft("笔数", 8)
              << padLeft("金额", 14)
              << padLeft("占比", 10) << "\n";
    printLine('-', 60);
    for (size_t i = 0; i < summaries.size(); ++i) {
        std::cout << padRight(summaries[i].name, 12)
                  << padLeft(std::to_string(summaries[i].count), 8)
                  << padLeft(formatMoney(summaries[i].total), 14)
                  << padLeft(formatPercent(summaries[i].total, total_amount), 10) << "\n";
    }
    printLine('-', 60);
    std::cout << padRight("合计", 12)
              << padLeft(std::to_string(total_count), 8)
              << padLeft(formatMoney(total_amount), 14)
              << padLeft(formatPercent(total_amount, total_amount), 10) << "\n";
}

void showExpenseOverview(const std::vector<ExpenseRecord>& records) {
    if (records.empty()) {
        std::cout << "暂无支出记录。\n";
        return;
    }
    double total = 0.0;
    int max_index = 0;
    int min_index = 0;
    for (size_t i = 0; i < records.size(); ++i) {
        total += records[i].amount;
        if (records[i].amount > records[max_index].amount) {
            max_index = static_cast<int>(i);
        }
        if (records[i].amount < records[min_index].amount) {
            min_index = static_cast<int>(i);
        }
    }
    double average = total / static_cast<double>(records.size());
    std::cout << "总支出：" << formatMoney(total) << " 元\n";
    std::cout << "支出笔数：" << records.size() << " 笔\n";
    std::cout << "平均每笔：" << formatMoney(average) << " 元\n";
    std::cout << "最大单笔：" << formatMoney(records[max_index].amount) << " 元 (编号 "
              << records[max_index].id << "，" << records[max_index].date << "，"
              << records[max_index].category << ")\n";
    std::cout << "最小单笔：" << formatMoney(records[min_index].amount) << " 元 (编号 "
              << records[min_index].id << "，" << records[min_index].date << "，"
              << records[min_index].category << ")\n";
}

void showExpenseStatsByCategory(const std::vector<ExpenseRecord>& records) {
    std::vector<ExpenseGroupSummary> summaries = summarizeExpenseByCategory(records);
    std::sort(summaries.begin(), summaries.end(), compareSummaryByTotalDesc);
    std::cout << "支出按类别汇总 (按金额从高到低)：\n";
    printExpenseSummaryTable(summaries, "类别");
}

void showExpenseStatsByMonth(const std::vector<ExpenseRecord>& records) {
    std::vector<ExpenseGroupSummary> summaries = summarizeExpenseByMonth(records);
    std::sort(summaries.begin(), summaries.end(), compareSummaryByMonth);
    std::cout << "支出按月份汇总：\n";
    printExpenseSummaryTable(summaries, "月份");
}

void showExpenseStatsByPayMethod(const std::vector<ExpenseRecord>& records) {
    std::vector<ExpenseGroupSummary> summaries = summarizeExpenseByPayMethod(records);
    std::sort(summaries.begin(), summaries.end(), compareSummaryByTotalDesc);
    std::cout << "支出按支付方式汇总 (按金额从高到低)：\n";
    printExpenseSummaryTable(summaries, "支付方式");
}

void showExpenseCategoryRanking(const std::vector<ExpenseRecord>& records) {
    std::vector<ExpenseGroupSummary> summaries = summarizeExpenseByCategory(records);
    std::sort(summaries.begin(), summaries.end(), compareSummaryByTotalDesc);
    double total = 0.0;
    for (size_t i = 0; i < summaries.size(); ++i) {
        total += summaries[i].total;
    }
    std::cout << "支出类别排行：\n";
    std::cout << padRight("排名", 6)
              << padRight("类别", 12)
              << padLeft("金额", 14)
              << padLeft("笔数", 8)
              << padLeft("占比", 10) << "\n";
    printLine('-', 60);
    for (size_t i = 0; i < summaries.size(); ++i) {
        std::cout << padRight(std::to_string(i + 1), 6)
                  << padRight(summaries[i].name, 12)
                  << padLeft(formatMoney(summaries[i].total), 14)
                  << padLeft(std::to_string(summaries[i].count), 8)
                  << padLeft(formatPercent(summaries[i].total, total), 10) << "\n";
    }
}

void showExpensePayMethodShare(const std::vector<ExpenseRecord>& records) {
    std::vector<ExpenseGroupSummary> summaries = summarizeExpenseByPayMethod(records);
    std::sort(summaries.begin(), summaries.end(), compareSummaryByTotalDesc);
    double total = 0.0;
    for (size_t i = 0; i < summaries.size(); ++i) {
        total += summaries[i].total;
    }
    std::cout << "支付方式占比：\n";
    std::cout << padRight("支付方式", 12)
              << padLeft("金额", 14)
              << padLeft("笔数", 8)
              << padLeft("占比", 10) << "\n";
    printLine('-', 60);
    for (size_t i = 0; i < summaries.size(); ++i) {
        double percent = 0.0;
        if (total > 0.0) {
            percent = summaries[i].total / total * 100.0;
        }
        std::cout << padRight(summaries[i].name, 12)
                  << padLeft(formatMoney(summaries[i].total), 14)
                  << padLeft(std::to_string(summaries[i].count), 8)
                  << padLeft(formatPercent(summaries[i].total, total), 10) << "\n";
        int bar_length = static_cast<int>(percent / 5.0 + 0.5);
        if (bar_length > 20) {
            bar_length = 20;
        }
        std::cout << "  ";
        for (int k = 0; k < bar_length; ++k) {
            std::cout << '#';
        }
        std::cout << "\n";
    }
}

} // namespace

void expenseMenu() {
    while (true) {
        clearScreen();
        printTitle("支出管理");
        std::cout << "1. 添加支出记录\n";
        std::cout << "2. 查询支出记录\n";
        std::cout << "3. 修改支出记录\n";
        std::cout << "4. 删除支出记录\n";
        std::cout << "5. 打印全部支出记录\n";
        std::cout << "6. 支出预算设置与检查\n";
        std::cout << "7. 支出快捷统计\n";
        std::cout << "8. 导出支出清单\n";
        std::cout << "0. 返回主菜单\n";
        printLine('-', 60);
        int choice = readIntInRange("请选择功能 (0-8): ", 0, 8);
        if (choice == 0) {
            return;
        }
        clearScreen();
        if (choice == 1) {
            addExpense();
        } else if (choice == 2) {
            queryExpense();
        } else if (choice == 3) {
            modifyExpense();
        } else if (choice == 4) {
            deleteExpense();
        } else if (choice == 5) {
            printExpense();
        } else if (choice == 6) {
            expenseBudgetMenu();
        } else if (choice == 7) {
            expenseQuickStats();
        } else if (choice == 8) {
            exportExpenseList();
        }
    }
}

bool loadExpenseRecords(std::vector<ExpenseRecord>& records) {
    records.clear();
    if (!fileExists(EXPENSE_FILE_PATH)) {
        return true;
    }
    std::ifstream fin(EXPENSE_FILE_PATH.c_str());
    if (!fin.is_open()) {
        std::cout << "错误：无法打开支出数据文件 " << EXPENSE_FILE_PATH << "。\n";
        return false;
    }
    std::string line;
    int line_number = 0;
    int skipped_count = 0;
    while (std::getline(fin, line)) {
        ++line_number;
        if (line_number == 1) {
            stripUtf8Bom(line);
        }
        std::string cleaned = trim(line);
        if (cleaned.empty()) {
            continue;
        }
        ExpenseRecord record;
        if (!parseExpenseLine(cleaned, record)) {
            ++skipped_count;
            std::cout << "警告：" << EXPENSE_FILE_PATH << " 第 " << line_number
                      << " 行格式错误，已跳过。\n";
            continue;
        }
        records.push_back(record);
    }
    if (skipped_count > 0) {
        std::cout << "提示：共有 " << skipped_count << " 行无法解析，已跳过。\n";
    }
    return true;
}

bool saveExpenseRecords(const std::vector<ExpenseRecord>& records) {
    if (hasMalformedExpenseLines()) {
        std::cout << "错误：数据文件 " << EXPENSE_FILE_PATH
                  << " 含有无法解析的行，已取消写入以避免丢失这些数据。\n";
        std::cout << "请先修复原文件中的坏行后再操作。\n";
        return false;
    }
    std::ofstream fout(EXPENSE_FILE_PATH.c_str(), std::ios::out | std::ios::trunc);
    if (!fout.is_open()) {
        std::cout << "错误：无法写入支出数据文件 " << EXPENSE_FILE_PATH << "。\n";
        return false;
    }
    for (size_t i = 0; i < records.size(); ++i) {
        const ExpenseRecord& record = records[i];
        fout << record.id << '|'
             << sanitizeField(record.date) << '|'
             << sanitizeField(record.category) << '|'
             << formatMoney(record.amount) << '|'
             << sanitizeField(record.pay_method) << '|'
             << sanitizeField(record.note) << '\n';
    }
    if (!fout.good()) {
        std::cout << "错误：写入支出数据文件时发生错误。\n";
        return false;
    }
    fout.close();
    return true;
}

std::vector<ExpenseRecord> getAllExpenseRecords() {
    std::vector<ExpenseRecord> records;
    loadExpenseRecords(records);
    return records;
}

int getNextExpenseId(const std::vector<ExpenseRecord>& records) {
    int max_id = 0;
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].id > max_id) {
            max_id = records[i].id;
        }
    }
    return max_id + 1;
}

int findExpenseIndexById(const std::vector<ExpenseRecord>& records, int id) {
    for (size_t i = 0; i < records.size(); ++i) {
        if (records[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void addExpense() {
    printTitle("添加支出记录");
    std::vector<ExpenseRecord> records;
    if (!loadExpenseRecords(records)) {
        std::cout << "读取支出数据失败，无法添加记录。\n";
        pauseScreen();
        return;
    }

    ExpenseRecord record;
    record.id = getNextExpenseId(records);
    record.date = readExpenseDate();
    record.category = readExpenseCategory();
    record.amount = readDoubleInRange("请输入支出金额: ", EXPENSE_MIN_AMOUNT, EXPENSE_MAX_AMOUNT);
    record.pay_method = readPayMethod();
    record.note = readExpenseNote();

    std::cout << "\n即将添加以下支出记录：\n";
    std::vector<ExpenseRecord> preview(1, record);
    printExpenseTable(preview);

    if (!readConfirm("确认添加这条支出记录吗？(y/n): ")) {
        std::cout << "已取消添加。\n";
        pauseScreen();
        return;
    }

    records.push_back(record);
    if (saveExpenseRecords(records)) {
        std::cout << "添加成功，支出记录编号为 " << record.id << "。\n";
        if (record.date.size() >= 7) {
            printBudgetOverrunWarningIfNeeded(record.date.substr(0, 7), records);
        }
    } else {
        std::cout << "保存失败，这条记录没有写入文件。\n";
    }
    pauseScreen();
}

void queryExpense() {
    std::vector<ExpenseRecord> records;
    if (!loadExpenseRecords(records)) {
        pauseScreen();
        return;
    }
    if (records.empty()) {
        std::cout << "暂无支出记录，无法查询。\n";
        pauseScreen();
        return;
    }

    while (true) {
        clearScreen();
        printTitle("查询支出记录");
        std::cout << "1. 按编号查询\n";
        std::cout << "2. 按日期查询\n";
        std::cout << "3. 按月份查询\n";
        std::cout << "4. 按类别查询\n";
        std::cout << "5. 按金额区间查询\n";
        std::cout << "6. 按支付方式查询\n";
        std::cout << "7. 按备注关键字查询\n";
        std::cout << "8. 组合条件查询\n";
        std::cout << "0. 返回\n";
        printLine('-', 60);
        int choice = readIntInRange("请选择查询方式 (0-8): ", 0, 8);
        if (choice == 0) {
            return;
        }

        clearScreen();
        printTitle("查询支出记录");
        std::vector<ExpenseRecord> results;
        if (choice == 1) {
            int id = readIntInRange("请输入要查询的支出编号: ", 1, 1000000000);
            results = filterExpenseById(records, id);
        } else if (choice == 2) {
            std::string date = readRequiredDate("请输入要查询的支出日期 (YYYY-MM-DD): ");
            results = filterExpenseByDate(records, date);
        } else if (choice == 3) {
            std::string month = readRequiredMonth("请输入要查询的月份 (YYYY-MM): ");
            results = filterExpenseByMonth(records, month);
        } else if (choice == 4) {
            std::string category = readExpenseCategory();
            results = filterExpenseByCategory(records, category);
        } else if (choice == 5) {
            double min_amount = readDoubleInRange("请输入最小金额 (0 表示不限): ", 0.0, EXPENSE_MAX_AMOUNT);
            double max_amount = 0.0;
            while (true) {
                max_amount = readDoubleInRange("请输入最大金额 (0 表示不限): ", 0.0, EXPENSE_MAX_AMOUNT);
                if (max_amount > 0.0 && max_amount < min_amount) {
                    std::cout << "最大金额不能小于最小金额，请重新输入。\n";
                    continue;
                }
                break;
            }
            results = filterExpenseByAmountRange(records, min_amount, max_amount);
        } else if (choice == 6) {
            std::string pay_method = readPayMethod();
            results = filterExpenseByPayMethod(records, pay_method);
        } else if (choice == 7) {
            std::string keyword = readNonEmptyLine("请输入备注关键字: ");
            results = filterExpenseByKeyword(records, keyword);
        } else {
            std::cout << "组合条件查询 (直接回车表示不限制该条件)：\n";
            std::string start_date = readOptionalDate("请输入开始日期 (YYYY-MM-DD，直接回车不限): ");
            std::string end_date;
            while (true) {
                end_date = readOptionalDate("请输入结束日期 (YYYY-MM-DD，直接回车不限): ");
                if (!start_date.empty() && !end_date.empty() && end_date < start_date) {
                    std::cout << "结束日期不能早于开始日期，请重新输入。\n";
                    continue;
                }
                break;
            }
            std::string category = readOptionalCategory();
            std::string pay_method = readOptionalPayMethod();
            std::string keyword = readOptionalKeyword();
            results = filterExpenseCombined(records, start_date, end_date, category, pay_method, keyword);
        }
        std::cout << "\n";
        showExpenseQueryResult(results);
        pauseScreen();
    }
}

void modifyExpense() {
    printTitle("修改支出记录");
    std::vector<ExpenseRecord> records;
    if (!loadExpenseRecords(records)) {
        pauseScreen();
        return;
    }
    if (records.empty()) {
        std::cout << "暂无支出记录，无法修改。\n";
        pauseScreen();
        return;
    }

    std::cout << "当前全部支出记录：\n";
    printExpenseTable(records);
    int id = readIntInRange("请输入要修改的支出编号: ", 1, 1000000000);
    int index = findExpenseIndexById(records, id);
    if (index == -1) {
        std::cout << "未找到编号为 " << id << " 的支出记录。\n";
        pauseScreen();
        return;
    }

    ExpenseRecord updated = records[index];
    std::cout << "\n正在修改编号为 " << id << " 的支出记录，每项直接回车可保留原值。\n";
    updated.date = readExpenseDateOrDefault(updated.date);

    std::cout << "当前类别：" << updated.category << "\n";
    printExpenseCategoryOptions();
    int category_choice = readIntInRange("请选择新的类别 (1-9，输入 0 保留原值): ", 0, EXPENSE_CATEGORY_COUNT);
    if (category_choice != 0) {
        updated.category = EXPENSE_CATEGORY_NAMES[category_choice - 1];
    }

    updated.amount = readExpenseAmountOrDefault(updated.amount);

    std::cout << "当前支付方式：" << updated.pay_method << "\n";
    printPayMethodOptions();
    int pay_choice = readIntInRange("请选择新的支付方式 (1-5，输入 0 保留原值): ", 0, PAY_METHOD_COUNT);
    if (pay_choice != 0) {
        updated.pay_method = PAY_METHOD_NAMES[pay_choice - 1];
    }

    std::cout << "当前备注：" << (updated.note.empty() ? "(空)" : updated.note) << "\n";
    std::string note_input = trim(readLine("请输入新的备注 (直接回车保留原值，输入 - 清空备注): "));
    if (note_input == "-") {
        updated.note.clear();
    } else if (!note_input.empty()) {
        updated.note = sanitizeField(note_input);
    }

    std::cout << "\n修改后的记录：\n";
    std::vector<ExpenseRecord> preview(1, updated);
    printExpenseTable(preview);
    if (!readConfirm("确认保存修改吗？(y/n): ")) {
        std::cout << "已取消修改。\n";
        pauseScreen();
        return;
    }

    records[index] = updated;
    if (saveExpenseRecords(records)) {
        std::cout << "修改成功。\n";
        if (updated.date.size() >= 7) {
            printBudgetOverrunWarningIfNeeded(updated.date.substr(0, 7), records);
        }
    } else {
        std::cout << "保存失败，修改没有写入文件。\n";
    }
    pauseScreen();
}

void deleteExpense() {
    printTitle("删除支出记录");
    std::cout << "1. 按编号删除单条记录\n";
    std::cout << "2. 按月份批量删除记录\n";
    std::cout << "0. 取消\n";
    int mode = readIntInRange("请选择删除方式 (0-2): ", 0, 2);
    if (mode == 0) {
        return;
    }
    if (mode == 2) {
        deleteExpensesByMonth();
        return;
    }

    std::vector<ExpenseRecord> records;
    if (!loadExpenseRecords(records)) {
        pauseScreen();
        return;
    }
    if (records.empty()) {
        std::cout << "暂无支出记录，无法删除。\n";
        pauseScreen();
        return;
    }

    std::cout << "当前全部支出记录：\n";
    printExpenseTable(records);
    int id = readIntInRange("请输入要删除的支出编号: ", 1, 1000000000);
    int index = findExpenseIndexById(records, id);
    if (index == -1) {
        std::cout << "未找到编号为 " << id << " 的支出记录。\n";
        pauseScreen();
        return;
    }

    std::cout << "\n将删除以下支出记录：\n";
    std::vector<ExpenseRecord> preview(1, records[index]);
    printExpenseTable(preview);
    if (!readConfirm("确定要删除这条支出记录吗？(y/n): ")) {
        std::cout << "已取消删除。\n";
        pauseScreen();
        return;
    }

    records.erase(records.begin() + index);
    if (saveExpenseRecords(records)) {
        std::cout << "删除成功。\n";
    } else {
        std::cout << "保存失败，删除没有写入文件。\n";
    }
    pauseScreen();
}

void printExpense() {
    printTitle("打印全部支出记录");
    std::vector<ExpenseRecord> records;
    if (!loadExpenseRecords(records)) {
        pauseScreen();
        return;
    }
    if (records.empty()) {
        std::cout << "暂无支出记录。\n";
        pauseScreen();
        return;
    }

    std::cout << "共有 " << records.size() << " 条支出记录。\n";
    std::cout << "请选择排序方式：\n";
    std::cout << "1. 按编号从小到大\n";
    std::cout << "2. 按日期从早到晚\n";
    std::cout << "3. 按金额从高到低\n";
    std::cout << "4. 按类别排序\n";
    int sort_choice = readIntInRange("请选择排序方式 (1-4): ", 1, 4);
    if (sort_choice == 1) {
        std::sort(records.begin(), records.end(), compareExpenseById);
    } else if (sort_choice == 2) {
        std::sort(records.begin(), records.end(), compareExpenseByDate);
    } else if (sort_choice == 3) {
        std::sort(records.begin(), records.end(), compareExpenseByAmountDesc);
    } else {
        std::sort(records.begin(), records.end(), compareExpenseByCategory);
    }
    std::cout << "\n";
    printExpenseTable(records);
    pauseScreen();
}

void expenseBudgetMenu() {
    while (true) {
        clearScreen();
        printTitle("支出预算设置与检查");
        std::cout << "1. 设置某月预算\n";
        std::cout << "2. 查看某月预算执行情况\n";
        std::cout << "3. 列出所有已设置预算的月份\n";
        std::cout << "4. 删除某月预算\n";
        std::cout << "0. 返回\n";
        printLine('-', 60);
        int choice = readIntInRange("请选择功能 (0-4): ", 0, 4);
        if (choice == 0) {
            return;
        }
        clearScreen();
        if (choice == 1) {
            setMonthBudget();
        } else if (choice == 2) {
            checkMonthBudget();
        } else if (choice == 3) {
            listAllBudgets();
        } else if (choice == 4) {
            deleteMonthBudget();
        }
    }
}

void expenseQuickStats() {
    std::vector<ExpenseRecord> records;
    if (!loadExpenseRecords(records)) {
        pauseScreen();
        return;
    }
    if (records.empty()) {
        std::cout << "暂无支出记录，无法统计。\n";
        pauseScreen();
        return;
    }

    while (true) {
        clearScreen();
        printTitle("支出快捷统计");
        std::cout << "1. 支出总览\n";
        std::cout << "2. 按类别汇总\n";
        std::cout << "3. 按月份汇总\n";
        std::cout << "4. 按支付方式汇总\n";
        std::cout << "5. 支出类别排行\n";
        std::cout << "6. 支付方式占比\n";
        std::cout << "0. 返回\n";
        printLine('-', 60);
        int choice = readIntInRange("请选择统计方式 (0-6): ", 0, 6);
        if (choice == 0) {
            return;
        }
        clearScreen();
        printTitle("支出快捷统计");
        if (choice == 1) {
            showExpenseOverview(records);
        } else if (choice == 2) {
            showExpenseStatsByCategory(records);
        } else if (choice == 3) {
            showExpenseStatsByMonth(records);
        } else if (choice == 4) {
            showExpenseStatsByPayMethod(records);
        } else if (choice == 5) {
            showExpenseCategoryRanking(records);
        } else {
            showExpensePayMethodShare(records);
        }
        pauseScreen();
    }
}

void printExpenseTable(const std::vector<ExpenseRecord>& records) {
    if (records.empty()) {
        std::cout << "暂无支出记录。\n";
        return;
    }
    std::cout << padRight("编号", 6)
              << padRight("日期", 12)
              << padRight("类别", 10)
              << padLeft("金额", 14) << "  "
              << padRight("支付方式", 10)
              << "备注\n";
    printLine('-', 72);
    for (size_t i = 0; i < records.size(); ++i) {
        const ExpenseRecord& record = records[i];
        std::cout << padRight(std::to_string(record.id), 6)
                  << padRight(record.date, 12)
                  << padRight(record.category, 10)
                  << padLeft(formatMoney(record.amount), 14) << "  "
                  << padRight(record.pay_method, 10)
                  << record.note << "\n";
    }
}
