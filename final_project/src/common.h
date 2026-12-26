#ifndef COMMON_H
#define COMMON_H

#include <string>
#include <vector>

using namespace std;

// Thrown by the console input helpers when standard input is closed (for
// example Ctrl+Z + Enter, or a script that ran out of lines). Without it, any
// loop that keeps asking for input would spin forever. main() catches it and
// exits the program cleanly, so modules do not need to handle it themselves.
struct InputClosed {};

// Data file paths (relative paths, UTF-8 text files with '|' delimiter)
const string INCOME_FILE_PATH = "data/income.txt";
const string EXPENSE_FILE_PATH = "data/expense.txt";
const string REPORT_FILE_PATH = "data/report.txt";

struct IncomeRecord {
    int id;
    string date;       // YYYY-MM-DD
    string category;   // e.g. wage/bonus/investment/part-time/gift/other
    double amount;          // > 0, two decimal places
    string account;    // cash/bank card/wechat/alipay/other
    string note;
};

struct ExpenseRecord {
    int id;
    string date;       // YYYY-MM-DD
    string category;   // e.g. food/transport/shopping/housing/entertainment/medical/education/communication/other
    double amount;          // > 0, two decimal places
    string pay_method; // cash/bank card/wechat/alipay/other
    string note;
};

// String helpers
string trim(const string& text);
vector<string> splitString(const string& text, char delimiter);
bool containsText(const string& text, const string& keyword);
bool fileExists(const string& path);

// Date and money helpers
bool isValidDate(const string& date);
string todayString();
string formatMoney(double value);
bool parseMoney(const string& text, double& value);

// Console input helpers (all loop until the input is valid and throw
// InputClosed when standard input is closed; see the note above)
string readLine(const string& prompt);
string readNonEmptyLine(const string& prompt);
int readIntInRange(const string& prompt, int min_value, int max_value);
double readDoubleInRange(const string& prompt, double min_value, double max_value);
bool readConfirm(const string& prompt);

// Display helpers
void clearScreen();
void pauseScreen();
void printLine(char symbol, int length);
void printTitle(const string& title);
void printPrompt(const string& prompt);

#endif
