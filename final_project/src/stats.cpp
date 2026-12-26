#include "stats.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// ---------------------------------------------------------------------------
// Local data structure used by category / account / pay method statistics
// ---------------------------------------------------------------------------

struct CategoryTotal {
    string name;
    int count;
    double total;
};

// ---------------------------------------------------------------------------
// Internal validation and small helper functions
// ---------------------------------------------------------------------------

// Check whether the text is a valid month string in the form YYYY-MM.
static bool isValidMonthText(const string& month_text) {
    if (month_text.size() != 7) {
        return false;
    }
    if (month_text[4] != '-') {
        return false;
    }
    for (size_t i = 0; i < month_text.size(); ++i) {
        if (i == 4) {
            continue;
        }
        if (month_text[i] < '0' || month_text[i] > '9') {
            return false;
        }
    }
    int month = (month_text[5] - '0') * 10 + (month_text[6] - '0');
    if (month < 1 || month > 12) {
        return false;
    }
    return true;
}

// Check whether the text is a valid year string in the form YYYY.
static bool isValidYearText(const string& year_text) {
    if (year_text.size() != 4) {
        return false;
    }
    for (size_t i = 0; i < year_text.size(); ++i) {
        if (year_text[i] < '0' || year_text[i] > '9') {
            return false;
        }
    }
    int year = (year_text[0] - '0') * 1000 + (year_text[1] - '0') * 100
             + (year_text[2] - '0') * 10 + (year_text[3] - '0');
    if (year < 1900 || year > 9999) {
        return false;
    }
    return true;
}

// Ask the user for a month (YYYY-MM) until a valid one is entered.
// Returns an empty string if the input stream is closed.
static string readMonthText(const string& prompt) {
    while (true) {
        string text = readNonEmptyLine(prompt);
        if (text.empty()) {
            return "";
        }
        text = trim(text);
        if (isValidMonthText(text)) {
            return text;
        }
        cout << "月份格式不正确，请输入 YYYY-MM，例如 2026-12。\n";
    }
}

// Ask the user for a year (YYYY) until a valid one is entered.
// Returns an empty string if the input stream is closed.
static string readYearText(const string& prompt) {
    while (true) {
        string text = readNonEmptyLine(prompt);
        if (text.empty()) {
            return "";
        }
        text = trim(text);
        if (isValidYearText(text)) {
            return text;
        }
        cout << "年份格式不正确，请输入四位年份，例如 2026。\n";
    }
}

// Return the first seven characters of a date (YYYY-MM).
static string monthOfDate(const string& date) {
    if (date.size() < 7) {
        return "";
    }
    return date.substr(0, 7);
}

// Return the first four characters of a date (YYYY).
static string yearOfDate(const string& date) {
    if (date.size() < 4) {
        return "";
    }
    return date.substr(0, 4);
}

// Return the month number (1 - 12) from a date string, or 0 on error.
static int monthNumberOfDate(const string& date) {
    if (date.size() < 7) {
        return 0;
    }
    int month = (date[5] - '0') * 10 + (date[6] - '0');
    if (month < 1 || month > 12) {
        return 0;
    }
    return month;
}

// Format a percentage value with two decimal places and a percent sign.
static string formatPercent(double value) {
    ostringstream out;
    out << fixed << setprecision(2) << value << "%";
    return out.str();
}

// Return true when "later" is the calendar month right after "earlier"
// (both in YYYY-MM form, for example 2026-12 -> 2027-01).
static bool isNextCalendarMonth(const string& earlier, const string& later) {
    if (earlier.size() != 7 || later.size() != 7) {
        return false;
    }
    int earlier_year = (earlier[0] - '0') * 1000 + (earlier[1] - '0') * 100
                     + (earlier[2] - '0') * 10 + (earlier[3] - '0');
    int earlier_month = (earlier[5] - '0') * 10 + (earlier[6] - '0');
    int later_year = (later[0] - '0') * 1000 + (later[1] - '0') * 100
                   + (later[2] - '0') * 10 + (later[3] - '0');
    int later_month = (later[5] - '0') * 10 + (later[6] - '0');

    if (later_year == earlier_year && later_month == earlier_month + 1) {
        return true;
    }
    if (later_year == earlier_year + 1 && earlier_month == 12 && later_month == 1) {
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Sum and average helpers
// ---------------------------------------------------------------------------

static double calculateTotalIncome(const vector<IncomeRecord>& records) {
    double total = 0.0;
    for (size_t i = 0; i < records.size(); ++i) {
        total = total + records[i].amount;
    }
    return total;
}

static double calculateTotalExpense(const vector<ExpenseRecord>& records) {
    double total = 0.0;
    for (size_t i = 0; i < records.size(); ++i) {
        total = total + records[i].amount;
    }
    return total;
}

static double sumIncomeInMonth(const vector<IncomeRecord>& records, const string& month) {
    double total = 0.0;
    for (size_t i = 0; i < records.size(); ++i) {
        if (monthOfDate(records[i].date) == month) {
            total = total + records[i].amount;
        }
    }
    return total;
}

static double sumExpenseInMonth(const vector<ExpenseRecord>& records, const string& month) {
    double total = 0.0;
    for (size_t i = 0; i < records.size(); ++i) {
        if (monthOfDate(records[i].date) == month) {
            total = total + records[i].amount;
        }
    }
    return total;
}

// Collect all months (YYYY-MM) that appear in income or expense records.
// The result is sorted in ascending order.
static vector<string> collectAllMonths(const vector<IncomeRecord>& income_records,
                                       const vector<ExpenseRecord>& expense_records) {
    vector<string> months;

    for (size_t i = 0; i < income_records.size(); ++i) {
        string month = monthOfDate(income_records[i].date);
        if (month.empty()) {
            continue;
        }
        bool found = false;
        for (size_t j = 0; j < months.size(); ++j) {
            if (months[j] == month) {
                found = true;
                break;
            }
        }
        if (!found) {
            months.push_back(month);
        }
    }

    for (size_t i = 0; i < expense_records.size(); ++i) {
        string month = monthOfDate(expense_records[i].date);
        if (month.empty()) {
            continue;
        }
        bool found = false;
        for (size_t j = 0; j < months.size(); ++j) {
            if (months[j] == month) {
                found = true;
                break;
            }
        }
        if (!found) {
            months.push_back(month);
        }
    }

    // Simple bubble sort: YYYY-MM strings sort correctly as text.
    for (size_t i = 0; i + 1 < months.size(); ++i) {
        for (size_t j = 0; j + 1 < months.size() - i; ++j) {
            if (months[j] > months[j + 1]) {
                string temp = months[j];
                months[j] = months[j + 1];
                months[j + 1] = temp;
            }
        }
    }

    return months;
}

// ---------------------------------------------------------------------------
// Category / account / pay method aggregation helpers
// ---------------------------------------------------------------------------

static vector<CategoryTotal> buildIncomeCategoryTotals(const vector<IncomeRecord>& records) {
    vector<CategoryTotal> result;
    for (size_t i = 0; i < records.size(); ++i) {
        string name = records[i].category;
        if (name.empty()) {
            name = "未分类";
        }
        int found_index = -1;
        for (size_t j = 0; j < result.size(); ++j) {
            if (result[j].name == name) {
                found_index = static_cast<int>(j);
                break;
            }
        }
        if (found_index == -1) {
            CategoryTotal item;
            item.name = name;
            item.count = 1;
            item.total = records[i].amount;
            result.push_back(item);
        } else {
            result[found_index].count = result[found_index].count + 1;
            result[found_index].total = result[found_index].total + records[i].amount;
        }
    }
    return result;
}

static vector<CategoryTotal> buildExpenseCategoryTotals(const vector<ExpenseRecord>& records) {
    vector<CategoryTotal> result;
    for (size_t i = 0; i < records.size(); ++i) {
        string name = records[i].category;
        if (name.empty()) {
            name = "未分类";
        }
        int found_index = -1;
        for (size_t j = 0; j < result.size(); ++j) {
            if (result[j].name == name) {
                found_index = static_cast<int>(j);
                break;
            }
        }
        if (found_index == -1) {
            CategoryTotal item;
            item.name = name;
            item.count = 1;
            item.total = records[i].amount;
            result.push_back(item);
        } else {
            result[found_index].count = result[found_index].count + 1;
            result[found_index].total = result[found_index].total + records[i].amount;
        }
    }
    return result;
}

static vector<CategoryTotal> buildIncomeAccountTotals(const vector<IncomeRecord>& records) {
    vector<CategoryTotal> result;
    for (size_t i = 0; i < records.size(); ++i) {
        string name = records[i].account;
        if (name.empty()) {
            name = "未知账户";
        }
        int found_index = -1;
        for (size_t j = 0; j < result.size(); ++j) {
            if (result[j].name == name) {
                found_index = static_cast<int>(j);
                break;
            }
        }
        if (found_index == -1) {
            CategoryTotal item;
            item.name = name;
            item.count = 1;
            item.total = records[i].amount;
            result.push_back(item);
        } else {
            result[found_index].count = result[found_index].count + 1;
            result[found_index].total = result[found_index].total + records[i].amount;
        }
    }
    return result;
}

static vector<CategoryTotal> buildExpensePayMethodTotals(const vector<ExpenseRecord>& records) {
    vector<CategoryTotal> result;
    for (size_t i = 0; i < records.size(); ++i) {
        string name = records[i].pay_method;
        if (name.empty()) {
            name = "未知方式";
        }
        int found_index = -1;
        for (size_t j = 0; j < result.size(); ++j) {
            if (result[j].name == name) {
                found_index = static_cast<int>(j);
                break;
            }
        }
        if (found_index == -1) {
            CategoryTotal item;
            item.name = name;
            item.count = 1;
            item.total = records[i].amount;
            result.push_back(item);
        } else {
            result[found_index].count = result[found_index].count + 1;
            result[found_index].total = result[found_index].total + records[i].amount;
        }
    }
    return result;
}

// Sort category totals from large to small by total amount.
static void sortCategoryTotalsDescending(vector<CategoryTotal>& items) {
    for (size_t i = 0; i + 1 < items.size(); ++i) {
        for (size_t j = 0; j + 1 < items.size() - i; ++j) {
            bool need_swap = false;
            if (items[j + 1].total > items[j].total) {
                need_swap = true;
            } else if (items[j + 1].total == items[j].total &&
                       items[j + 1].count > items[j].count) {
                need_swap = true;
            }
            if (need_swap) {
                CategoryTotal temp = items[j];
                items[j] = items[j + 1];
                items[j + 1] = temp;
            }
        }
    }
}

// Print one category total table on the screen.
static void printCategoryTotalList(const string& title,
                                   const vector<CategoryTotal>& input_items,
                                   double grand_total) {
    printLine('-', 60);
    cout << title << "\n";
    if (input_items.empty()) {
        cout << "暂无数据。\n";
        return;
    }

    vector<CategoryTotal> items = input_items;
    sortCategoryTotalsDescending(items);

    for (size_t i = 0; i < items.size(); ++i) {
        double percent = 0.0;
        if (grand_total > 0.0) {
            percent = items[i].total / grand_total * 100.0;
        }
        cout << "  " << (i + 1) << ". " << items[i].name
             << " | 笔数: " << items[i].count
             << " | 金额: " << formatMoney(items[i].total)
             << " | 占比: " << formatPercent(percent) << "\n";
    }
}

// Print the details of one income record.
static void printIncomeRecordDetail(const IncomeRecord& record) {
    cout << "  编号: " << record.id
         << " | 日期: " << record.date
         << " | 类别: " << record.category
         << " | 金额: " << formatMoney(record.amount)
         << " | 账户: " << record.account
         << " | 备注: " << record.note << "\n";
}

// Print the details of one expense record.
static void printExpenseRecordDetail(const ExpenseRecord& record) {
    cout << "  编号: " << record.id
         << " | 日期: " << record.date
         << " | 类别: " << record.category
         << " | 金额: " << formatMoney(record.amount)
         << " | 支付方式: " << record.pay_method
         << " | 备注: " << record.note << "\n";
}

// Fill the income arrays for each month of a given year.
static void calculateYearMonthlyIncome(const vector<IncomeRecord>& records,
                                       const string& year,
                                       double month_totals[12],
                                       int month_counts[12]) {
    for (int i = 0; i < 12; ++i) {
        month_totals[i] = 0.0;
        month_counts[i] = 0;
    }
    for (size_t i = 0; i < records.size(); ++i) {
        if (yearOfDate(records[i].date) != year) {
            continue;
        }
        int month = monthNumberOfDate(records[i].date);
        if (month >= 1 && month <= 12) {
            month_totals[month - 1] = month_totals[month - 1] + records[i].amount;
            month_counts[month - 1] = month_counts[month - 1] + 1;
        }
    }
}

// Fill the expense arrays for each month of a given year.
static void calculateYearMonthlyExpense(const vector<ExpenseRecord>& records,
                                        const string& year,
                                        double month_totals[12],
                                        int month_counts[12]) {
    for (int i = 0; i < 12; ++i) {
        month_totals[i] = 0.0;
        month_counts[i] = 0;
    }
    for (size_t i = 0; i < records.size(); ++i) {
        if (yearOfDate(records[i].date) != year) {
            continue;
        }
        int month = monthNumberOfDate(records[i].date);
        if (month >= 1 && month <= 12) {
            month_totals[month - 1] = month_totals[month - 1] + records[i].amount;
            month_counts[month - 1] = month_counts[month - 1] + 1;
        }
    }
}

// ---------------------------------------------------------------------------
// Menu
// ---------------------------------------------------------------------------

void statsMenu() {
    while (true) {
        clearScreen();
        printTitle("统计报表");
        cout << "1. 收支总览\n";
        cout << "2. 按月份统计\n";
        cout << "3. 按年份统计\n";
        cout << "4. 按类别统计\n";
        cout << "5. 月度趋势\n";
        cout << "6. 单笔金额排行\n";
        cout << "7. 导出报表到 data/report.txt\n";
        cout << "0. 返回主菜单\n";
        printLine('-', 60);

        int choice = readIntInRange("请选择功能 (0-7): ", 0, 7);
        if (choice == 0) {
            break;
        } else if (choice == 1) {
            clearScreen();
            showSummary();
        } else if (choice == 2) {
            clearScreen();
            showMonthStats();
        } else if (choice == 3) {
            clearScreen();
            showYearStats();
        } else if (choice == 4) {
            clearScreen();
            showCategoryStats();
        } else if (choice == 5) {
            clearScreen();
            showTrendStats();
        } else if (choice == 6) {
            clearScreen();
            showTopStats();
        } else if (choice == 7) {
            clearScreen();
            exportReport();
        }
    }
}

// ---------------------------------------------------------------------------
// 1. Overview
// ---------------------------------------------------------------------------

void showSummary() {
    vector<IncomeRecord> income_records = getAllIncomeRecords();
    vector<ExpenseRecord> expense_records = getAllExpenseRecords();

    double total_income = calculateTotalIncome(income_records);
    double total_expense = calculateTotalExpense(expense_records);
    double balance = total_income - total_expense;

    double average_income = 0.0;
    if (!income_records.empty()) {
        average_income = total_income / static_cast<double>(income_records.size());
    }
    double average_expense = 0.0;
    if (!expense_records.empty()) {
        average_expense = total_expense / static_cast<double>(expense_records.size());
    }

    int max_income_index = -1;
    int min_income_index = -1;
    for (size_t i = 0; i < income_records.size(); ++i) {
        if (max_income_index == -1 ||
            income_records[i].amount > income_records[max_income_index].amount) {
            max_income_index = static_cast<int>(i);
        }
        if (min_income_index == -1 ||
            income_records[i].amount < income_records[min_income_index].amount) {
            min_income_index = static_cast<int>(i);
        }
    }

    int max_expense_index = -1;
    int min_expense_index = -1;
    for (size_t i = 0; i < expense_records.size(); ++i) {
        if (max_expense_index == -1 ||
            expense_records[i].amount > expense_records[max_expense_index].amount) {
            max_expense_index = static_cast<int>(i);
        }
        if (min_expense_index == -1 ||
            expense_records[i].amount < expense_records[min_expense_index].amount) {
            min_expense_index = static_cast<int>(i);
        }
    }

    printTitle("收支总览");
    cout << "收入记录笔数: " << income_records.size() << "\n";
    cout << "支出记录笔数: " << expense_records.size() << "\n";
    printLine('-', 60);
    cout << "总收入: " << formatMoney(total_income) << " 元\n";
    cout << "总支出: " << formatMoney(total_expense) << " 元\n";
    cout << "总结余: " << formatMoney(balance) << " 元";
    if (balance < 0.0) {
        cout << " (支出大于收入，注意控制开支)";
    } else if (balance == 0.0) {
        cout << " (收支相抵)";
    } else {
        cout << " (有结余)";
    }
    cout << "\n";
    printLine('-', 60);
    cout << "平均每笔收入: " << formatMoney(average_income) << " 元\n";
    cout << "平均每笔支出: " << formatMoney(average_expense) << " 元\n";
    printLine('-', 60);

    cout << "最大单笔收入:\n";
    if (max_income_index == -1) {
        cout << "  暂无收入记录。\n";
    } else {
        printIncomeRecordDetail(income_records[max_income_index]);
    }
    cout << "最小单笔收入:\n";
    if (min_income_index == -1) {
        cout << "  暂无收入记录。\n";
    } else {
        printIncomeRecordDetail(income_records[min_income_index]);
    }
    cout << "最大单笔支出:\n";
    if (max_expense_index == -1) {
        cout << "  暂无支出记录。\n";
    } else {
        printExpenseRecordDetail(expense_records[max_expense_index]);
    }
    cout << "最小单笔支出:\n";
    if (min_expense_index == -1) {
        cout << "  暂无支出记录。\n";
    } else {
        printExpenseRecordDetail(expense_records[min_expense_index]);
    }

    pauseScreen();
}

// ---------------------------------------------------------------------------
// 2. Statistics for one month
// ---------------------------------------------------------------------------

void showMonthStats() {
    printTitle("按月份统计");
    string month = readMonthText("请输入月份 (YYYY-MM，例如 2026-12): ");
    if (month.empty()) {
        pauseScreen();
        return;
    }

    vector<IncomeRecord> income_records = getAllIncomeRecords();
    vector<ExpenseRecord> expense_records = getAllExpenseRecords();

    vector<IncomeRecord> month_income;
    vector<ExpenseRecord> month_expense;

    for (size_t i = 0; i < income_records.size(); ++i) {
        if (monthOfDate(income_records[i].date) == month) {
            month_income.push_back(income_records[i]);
        }
    }
    for (size_t i = 0; i < expense_records.size(); ++i) {
        if (monthOfDate(expense_records[i].date) == month) {
            month_expense.push_back(expense_records[i]);
        }
    }

    double total_income = calculateTotalIncome(month_income);
    double total_expense = calculateTotalExpense(month_expense);
    double balance = total_income - total_expense;

    double average_income = 0.0;
    if (!month_income.empty()) {
        average_income = total_income / static_cast<double>(month_income.size());
    }
    double average_expense = 0.0;
    if (!month_expense.empty()) {
        average_expense = total_expense / static_cast<double>(month_expense.size());
    }

    cout << "\n月份: " << month << "\n";
    printLine('-', 60);
    cout << "收入笔数: " << month_income.size() << "\n";
    cout << "支出笔数: " << month_expense.size() << "\n";
    cout << "收入合计: " << formatMoney(total_income) << " 元\n";
    cout << "支出合计: " << formatMoney(total_expense) << " 元\n";
    cout << "本月结余: " << formatMoney(balance) << " 元\n";
    cout << "平均每笔收入: " << formatMoney(average_income) << " 元\n";
    cout << "平均每笔支出: " << formatMoney(average_expense) << " 元\n";

    cout << "\n";
    printCategoryTotalList("本月收入类别分布", buildIncomeCategoryTotals(month_income), total_income);
    cout << "\n";
    printCategoryTotalList("本月支出类别分布", buildExpenseCategoryTotals(month_expense), total_expense);

    cout << "\n本月收入明细:\n";
    if (month_income.empty()) {
        cout << "  本月暂无收入记录。\n";
    } else {
        for (size_t i = 0; i < month_income.size(); ++i) {
            printIncomeRecordDetail(month_income[i]);
        }
    }

    cout << "\n本月支出明细:\n";
    if (month_expense.empty()) {
        cout << "  本月暂无支出记录。\n";
    } else {
        for (size_t i = 0; i < month_expense.size(); ++i) {
            printExpenseRecordDetail(month_expense[i]);
        }
    }

    pauseScreen();
}

// ---------------------------------------------------------------------------
// 3. Statistics for one year (12 months)
// ---------------------------------------------------------------------------

void showYearStats() {
    printTitle("按年份统计");
    string year = readYearText("请输入年份 (YYYY，例如 2026): ");
    if (year.empty()) {
        pauseScreen();
        return;
    }

    vector<IncomeRecord> income_records = getAllIncomeRecords();
    vector<ExpenseRecord> expense_records = getAllExpenseRecords();

    double income_totals[12];
    int income_counts[12];
    double expense_totals[12];
    int expense_counts[12];

    calculateYearMonthlyIncome(income_records, year, income_totals, income_counts);
    calculateYearMonthlyExpense(expense_records, year, expense_totals, expense_counts);

    double annual_income = 0.0;
    double annual_expense = 0.0;
    int annual_income_count = 0;
    int annual_expense_count = 0;

    cout << "\n年份: " << year << "\n";
    printLine('-', 60);
    for (int month = 0; month < 12; ++month) {
        double month_balance = income_totals[month] - expense_totals[month];
        annual_income = annual_income + income_totals[month];
        annual_expense = annual_expense + expense_totals[month];
        annual_income_count = annual_income_count + income_counts[month];
        annual_expense_count = annual_expense_count + expense_counts[month];

        cout << "  " << (month + 1) << " 月"
             << " | 收入: " << formatMoney(income_totals[month])
             << " | 支出: " << formatMoney(expense_totals[month])
             << " | 结余: " << formatMoney(month_balance)
             << " | 收入笔数: " << income_counts[month]
             << " | 支出笔数: " << expense_counts[month] << "\n";
    }

    printLine('-', 60);
    cout << "全年收入合计: " << formatMoney(annual_income) << " 元\n";
    cout << "全年支出合计: " << formatMoney(annual_expense) << " 元\n";
    cout << "全年结余: " << formatMoney(annual_income - annual_expense) << " 元\n";
    cout << "全年收入笔数: " << annual_income_count << "\n";
    cout << "全年支出笔数: " << annual_expense_count << "\n";

    vector<IncomeRecord> year_income;
    vector<ExpenseRecord> year_expense;
    for (size_t i = 0; i < income_records.size(); ++i) {
        if (yearOfDate(income_records[i].date) == year) {
            year_income.push_back(income_records[i]);
        }
    }
    for (size_t i = 0; i < expense_records.size(); ++i) {
        if (yearOfDate(expense_records[i].date) == year) {
            year_expense.push_back(expense_records[i]);
        }
    }

    cout << "\n";
    printCategoryTotalList("全年收入类别分布",
                           buildIncomeCategoryTotals(year_income),
                           annual_income);
    cout << "\n";
    printCategoryTotalList("全年支出类别分布",
                           buildExpenseCategoryTotals(year_expense),
                           annual_expense);

    pauseScreen();
}

// ---------------------------------------------------------------------------
// 4. Category / account / pay method statistics
// ---------------------------------------------------------------------------

void showCategoryStats() {
    printTitle("按类别统计");

    vector<IncomeRecord> income_records = getAllIncomeRecords();
    vector<ExpenseRecord> expense_records = getAllExpenseRecords();

    double total_income = calculateTotalIncome(income_records);
    double total_expense = calculateTotalExpense(expense_records);

    cout << "\n";
    printCategoryTotalList("收入类别统计",
                           buildIncomeCategoryTotals(income_records),
                           total_income);
    cout << "\n";
    printCategoryTotalList("支出类别统计",
                           buildExpenseCategoryTotals(expense_records),
                           total_expense);
    cout << "\n";
    printCategoryTotalList("收入账户统计",
                           buildIncomeAccountTotals(income_records),
                           total_income);
    cout << "\n";
    printCategoryTotalList("支出支付方式统计",
                           buildExpensePayMethodTotals(expense_records),
                           total_expense);

    pauseScreen();
}

// ---------------------------------------------------------------------------
// 5. Monthly trend
// ---------------------------------------------------------------------------

void showTrendStats() {
    printTitle("月度趋势");

    vector<IncomeRecord> income_records = getAllIncomeRecords();
    vector<ExpenseRecord> expense_records = getAllExpenseRecords();
    vector<string> months = collectAllMonths(income_records, expense_records);

    if (months.empty()) {
        cout << "暂无收支数据，无法生成月度趋势。\n";
        pauseScreen();
        return;
    }

    cout << "\n";
    // Only months that actually have records are listed, so a month is
    // compared with the one before it only when that is the previous calendar
    // month. After a gap there is nothing meaningful to compare with.
    string previous_month = "";
    double previous_balance = 0.0;
    double sum_income = 0.0;
    double sum_expense = 0.0;

    for (size_t i = 0; i < months.size(); ++i) {
        string month = months[i];
        double month_income = sumIncomeInMonth(income_records, month);
        double month_expense = sumExpenseInMonth(expense_records, month);
        double month_balance = month_income - month_expense;

        sum_income = sum_income + month_income;
        sum_expense = sum_expense + month_expense;

        cout << month
             << " | 收入: " << formatMoney(month_income)
             << " | 支出: " << formatMoney(month_expense)
             << " | 结余: " << formatMoney(month_balance);

        if (isNextCalendarMonth(previous_month, month)) {
            double change = month_balance - previous_balance;
            cout << " | 结余较上月: ";
            if (change > 0.0) {
                cout << "+" << formatMoney(change);
            } else {
                cout << formatMoney(change);
            }
        } else {
            cout << " | 结余较上月: --";
        }
        cout << "\n";

        previous_month = month;
        previous_balance = month_balance;
    }

    printLine('-', 60);
    cout << "有数据月份数: " << months.size() << "\n";
    cout << "期间收入合计: " << formatMoney(sum_income) << " 元\n";
    cout << "期间支出合计: " << formatMoney(sum_expense) << " 元\n";
    cout << "期间结余合计: " << formatMoney(sum_income - sum_expense) << " 元\n";

    pauseScreen();
}

// ---------------------------------------------------------------------------
// 6. Top N single records
// ---------------------------------------------------------------------------

void showTopStats() {
    printTitle("单笔金额排行");
    int top_n = readIntInRange("请输入要显示的笔数 N (1-100): ", 1, 100);

    vector<IncomeRecord> income_records = getAllIncomeRecords();
    vector<ExpenseRecord> expense_records = getAllExpenseRecords();

    // Sort income records by amount from large to small (selection sort).
    for (size_t i = 0; i + 1 < income_records.size(); ++i) {
        size_t best_index = i;
        for (size_t j = i + 1; j < income_records.size(); ++j) {
            if (income_records[j].amount > income_records[best_index].amount) {
                best_index = j;
            }
        }
        if (best_index != i) {
            IncomeRecord temp = income_records[i];
            income_records[i] = income_records[best_index];
            income_records[best_index] = temp;
        }
    }

    // Sort expense records by amount from large to small (selection sort).
    for (size_t i = 0; i + 1 < expense_records.size(); ++i) {
        size_t best_index = i;
        for (size_t j = i + 1; j < expense_records.size(); ++j) {
            if (expense_records[j].amount > expense_records[best_index].amount) {
                best_index = j;
            }
        }
        if (best_index != i) {
            ExpenseRecord temp = expense_records[i];
            expense_records[i] = expense_records[best_index];
            expense_records[best_index] = temp;
        }
    }

    size_t income_limit = income_records.size();
    if (income_limit > static_cast<size_t>(top_n)) {
        income_limit = static_cast<size_t>(top_n);
    }
    size_t expense_limit = expense_records.size();
    if (expense_limit > static_cast<size_t>(top_n)) {
        expense_limit = static_cast<size_t>(top_n);
    }

    cout << "\n收入金额排行 (前 " << top_n << " 笔):\n";
    if (income_records.empty()) {
        cout << "  暂无收入记录。\n";
    } else {
        for (size_t i = 0; i < income_limit; ++i) {
            cout << "第 " << (i + 1) << " 名\n";
            printIncomeRecordDetail(income_records[i]);
        }
    }

    cout << "\n支出金额排行 (前 " << top_n << " 笔):\n";
    if (expense_records.empty()) {
        cout << "  暂无支出记录。\n";
    } else {
        for (size_t i = 0; i < expense_limit; ++i) {
            cout << "第 " << (i + 1) << " 名\n";
            printExpenseRecordDetail(expense_records[i]);
        }
    }

    pauseScreen();
}

// ---------------------------------------------------------------------------
// 7. Export report file
// ---------------------------------------------------------------------------

void exportReport() {
    printTitle("导出报表");

    vector<IncomeRecord> income_records = getAllIncomeRecords();
    vector<ExpenseRecord> expense_records = getAllExpenseRecords();

    double total_income = calculateTotalIncome(income_records);
    double total_expense = calculateTotalExpense(expense_records);
    double balance = total_income - total_expense;

    ofstream fout(REPORT_FILE_PATH.c_str());
    if (!fout.is_open()) {
        cout << "导出失败，无法写入文件: " << REPORT_FILE_PATH << "\n";
        pauseScreen();
        return;
    }

    fout << "个人小管家 统计报表\n";
    fout << "生成日期: " << todayString() << "\n";
    fout << "============================================================\n";

    fout << "[一、收支总览]\n";
    fout << "收入记录笔数: " << income_records.size() << "\n";
    fout << "支出记录笔数: " << expense_records.size() << "\n";
    fout << "总收入: " << formatMoney(total_income) << "\n";
    fout << "总支出: " << formatMoney(total_expense) << "\n";
    fout << "总结余: " << formatMoney(balance) << "\n";

    fout << "\n[二、按月汇总]\n";
    vector<string> months = collectAllMonths(income_records, expense_records);
    if (months.empty()) {
        fout << "暂无数据\n";
    } else {
        for (size_t i = 0; i < months.size(); ++i) {
            string month = months[i];
            double month_income = sumIncomeInMonth(income_records, month);
            double month_expense = sumExpenseInMonth(expense_records, month);
            fout << month
                 << " | 收入: " << formatMoney(month_income)
                 << " | 支出: " << formatMoney(month_expense)
                 << " | 结余: " << formatMoney(month_income - month_expense)
                 << "\n";
        }
    }

    fout << "\n[三、收入类别统计]\n";
    vector<CategoryTotal> income_categories = buildIncomeCategoryTotals(income_records);
    sortCategoryTotalsDescending(income_categories);
    if (income_categories.empty()) {
        fout << "暂无数据\n";
    } else {
        for (size_t i = 0; i < income_categories.size(); ++i) {
            double percent = 0.0;
            if (total_income > 0.0) {
                percent = income_categories[i].total / total_income * 100.0;
            }
            fout << income_categories[i].name
                 << " | 笔数: " << income_categories[i].count
                 << " | 金额: " << formatMoney(income_categories[i].total)
                 << " | 占比: " << formatPercent(percent) << "\n";
        }
    }

    fout << "\n[四、支出类别统计]\n";
    vector<CategoryTotal> expense_categories = buildExpenseCategoryTotals(expense_records);
    sortCategoryTotalsDescending(expense_categories);
    if (expense_categories.empty()) {
        fout << "暂无数据\n";
    } else {
        for (size_t i = 0; i < expense_categories.size(); ++i) {
            double percent = 0.0;
            if (total_expense > 0.0) {
                percent = expense_categories[i].total / total_expense * 100.0;
            }
            fout << expense_categories[i].name
                 << " | 笔数: " << expense_categories[i].count
                 << " | 金额: " << formatMoney(expense_categories[i].total)
                 << " | 占比: " << formatPercent(percent) << "\n";
        }
    }

    fout << "\n[五、收入账户统计]\n";
    vector<CategoryTotal> income_accounts = buildIncomeAccountTotals(income_records);
    sortCategoryTotalsDescending(income_accounts);
    if (income_accounts.empty()) {
        fout << "暂无数据\n";
    } else {
        for (size_t i = 0; i < income_accounts.size(); ++i) {
            fout << income_accounts[i].name
                 << " | 笔数: " << income_accounts[i].count
                 << " | 金额: " << formatMoney(income_accounts[i].total) << "\n";
        }
    }

    fout << "\n[六、支出支付方式统计]\n";
    vector<CategoryTotal> expense_methods = buildExpensePayMethodTotals(expense_records);
    sortCategoryTotalsDescending(expense_methods);
    if (expense_methods.empty()) {
        fout << "暂无数据\n";
    } else {
        for (size_t i = 0; i < expense_methods.size(); ++i) {
            fout << expense_methods[i].name
                 << " | 笔数: " << expense_methods[i].count
                 << " | 金额: " << formatMoney(expense_methods[i].total) << "\n";
        }
    }

    fout << "\n============================================================\n";
    fout << "报表结束\n";
    fout.close();

    cout << "报表已成功导出到: " << REPORT_FILE_PATH << "\n";
    cout << "总收入: " << formatMoney(total_income)
         << " 元 | 总支出: " << formatMoney(total_expense)
         << " 元 | 总结余: " << formatMoney(balance) << " 元\n";

    pauseScreen();
}
