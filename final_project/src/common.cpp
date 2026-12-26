#include "common.h"

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace std;

// ---------------------------------------------------------------------------
// Internal helper functions
// ---------------------------------------------------------------------------

// Check whether a character is an ASCII digit ('0' - '9').
static bool isDigitChar(char c) {
    if (c >= '0' && c <= '9') {
        return true;
    }
    return false;
}

// Convert one ASCII letter to lower case; other characters stay unchanged.
static char toLowerChar(char c) {
    if (c >= 'A' && c <= 'Z') {
        return static_cast<char>(c - 'A' + 'a');
    }
    return c;
}

// Convert a whole string to lower case (used by yes/no confirmation).
static string toLowerCase(const string& text) {
    string result = text;
    for (size_t i = 0; i < result.size(); ++i) {
        result[i] = toLowerChar(result[i]);
    }
    return result;
}

// Strictly parse an integer from text. The whole trimmed text must be a valid
// int value; extra characters such as "12abc" are rejected.
static bool parseIntegerText(const string& text, int& value) {
    string s = trim(text);
    if (s.empty()) {
        return false;
    }

    size_t index = 0;
    bool negative = false;
    if (s[index] == '+' || s[index] == '-') {
        if (s[index] == '-') {
            negative = true;
        }
        ++index;
    }
    if (index >= s.size()) {
        return false;
    }

    long long number = 0;
    for (; index < s.size(); ++index) {
        if (!isDigitChar(s[index])) {
            return false;
        }
        number = number * 10 + static_cast<long long>(s[index] - '0');
        if (negative) {
            if (number > 2147483648LL) {
                return false;
            }
        } else {
            if (number > 2147483647LL) {
                return false;
            }
        }
    }

    if (negative) {
        value = static_cast<int>(-number);
    } else {
        value = static_cast<int>(number);
    }
    return true;
}

// Return true when the given year is a leap year.
static bool isLeapYear(int year) {
    if (year % 400 == 0) {
        return true;
    }
    if (year % 100 == 0) {
        return false;
    }
    if (year % 4 == 0) {
        return true;
    }
    return false;
}

// Return how many days the given month has.
static int daysInMonth(int year, int month) {
    if (month == 1) {
        return 31;
    }
    if (month == 2) {
        if (isLeapYear(year)) {
            return 29;
        }
        return 28;
    }
    if (month == 3) {
        return 31;
    }
    if (month == 4) {
        return 30;
    }
    if (month == 5) {
        return 31;
    }
    if (month == 6) {
        return 30;
    }
    if (month == 7) {
        return 31;
    }
    if (month == 8) {
        return 31;
    }
    if (month == 9) {
        return 30;
    }
    if (month == 10) {
        return 31;
    }
    if (month == 11) {
        return 30;
    }
    if (month == 12) {
        return 31;
    }
    return 0;
}

// Convert four characters of text into an integer. Caller guarantees digits.
static int parseFourDigits(const string& text, size_t start) {
    int value = 0;
    value += (text[start] - '0') * 1000;
    value += (text[start + 1] - '0') * 100;
    value += (text[start + 2] - '0') * 10;
    value += (text[start + 3] - '0');
    return value;
}

// Convert two characters of text into an integer. Caller guarantees digits.
static int parseTwoDigits(const string& text, size_t start) {
    int value = 0;
    value += (text[start] - '0') * 10;
    value += (text[start + 1] - '0');
    return value;
}

// ---------------------------------------------------------------------------
// String helpers
// ---------------------------------------------------------------------------

string trim(const string& text) {
    size_t begin = 0;
    while (begin < text.size()) {
        char c = text[begin];
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') {
            break;
        }
        ++begin;
    }

    size_t end = text.size();
    while (end > begin) {
        char c = text[end - 1];
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') {
            break;
        }
        --end;
    }

    if (begin >= end) {
        return "";
    }
    return text.substr(begin, end - begin);
}

vector<string> splitString(const string& text, char delimiter) {
    vector<string> parts;
    string current;

    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == delimiter) {
            parts.push_back(current);
            current.clear();
        } else {
            current += text[i];
        }
    }

    // Always push the last piece (even if it is empty).
    parts.push_back(current);
    return parts;
}

bool containsText(const string& text, const string& keyword) {
    if (keyword.empty()) {
        return true;
    }
    size_t found = text.find(keyword);
    if (found == string::npos) {
        return false;
    }
    return true;
}

bool fileExists(const string& path) {
    ifstream fin(path.c_str());
    if (!fin.good()) {
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Date and money helpers
// ---------------------------------------------------------------------------

bool isValidDate(const string& date) {
    // A valid date must look like YYYY-MM-DD and have exactly 10 characters.
    if (date.size() != 10) {
        return false;
    }

    if (date[4] != '-') {
        return false;
    }
    if (date[7] != '-') {
        return false;
    }

    for (size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!isDigitChar(date[i])) {
            return false;
        }
    }

    int year = parseFourDigits(date, 0);
    int month = parseTwoDigits(date, 5);
    int day = parseTwoDigits(date, 8);

    if (year < 1900 || year > 9999) {
        return false;
    }
    if (month < 1 || month > 12) {
        return false;
    }
    if (day < 1) {
        return false;
    }

    int limit = daysInMonth(year, month);
    if (day > limit) {
        return false;
    }
    return true;
}

string todayString() {
    time_t now = time(0);
    tm* local = localtime(&now);
    if (local == 0) {
        return "2000-01-01";
    }

    int year = local->tm_year + 1900;
    int month = local->tm_mon + 1;
    int day = local->tm_mday;

    ostringstream out;
    out << setw(4) << setfill('0') << year;
    out << "-";
    out << setw(2) << setfill('0') << month;
    out << "-";
    out << setw(2) << setfill('0') << day;
    return out.str();
}

string formatMoney(double value) {
    ostringstream out;
    out << fixed << setprecision(2) << value;
    return out.str();
}

bool parseMoney(const string& text, double& value) {
    string s = trim(text);
    if (s.empty()) {
        return false;
    }
    if (s.size() > 20) {
        return false;
    }

    bool has_digit = false;
    bool has_dot = false;

    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (isDigitChar(c)) {
            has_digit = true;
            continue;
        }
        if (c == '.') {
            if (has_dot) {
                return false;
            }
            has_dot = true;
            continue;
        }
        return false;
    }

    if (!has_digit) {
        return false;
    }

    istringstream in(s);
    double parsed = 0.0;
    if (!(in >> parsed)) {
        return false;
    }
    value = parsed;
    return true;
}

// ---------------------------------------------------------------------------
// Console input helpers
// ---------------------------------------------------------------------------

// Read one line from standard input. Every interactive input helper goes
// through here, so closed input is handled in a single place: InputClosed is
// thrown, main() catches it and the program exits cleanly. Without this, a
// while (true) loop that keeps asking for input would never end.
static string readInputLine() {
    string line;
    if (!getline(cin, line)) {
        throw InputClosed();
    }
    return line;
}

string readLine(const string& prompt) {
    cout << prompt;
    return readInputLine();
}

string readNonEmptyLine(const string& prompt) {
    while (true) {
        cout << prompt;
        string line = readInputLine();
        string cleaned = trim(line);
        if (!cleaned.empty()) {
            return cleaned;
        }
        cout << "输入不能为空，请重新输入。\n";
    }
}

int readIntInRange(const string& prompt, int min_value, int max_value) {
    while (true) {
        cout << prompt;
        string line = readInputLine();

        string cleaned = trim(line);
        if (cleaned.empty()) {
            cout << "输入不能为空，请输入 " << min_value
                      << " 到 " << max_value << " 之间的整数。\n";
            continue;
        }

        int value = 0;
        if (!parseIntegerText(cleaned, value)) {
            cout << "输入格式错误，请输入 " << min_value
                      << " 到 " << max_value << " 之间的整数。\n";
            continue;
        }

        if (value < min_value || value > max_value) {
            cout << "输入超出范围，请输入 " << min_value
                      << " 到 " << max_value << " 之间的整数。\n";
            continue;
        }

        return value;
    }
}

double readDoubleInRange(const string& prompt, double min_value, double max_value) {
    while (true) {
        cout << prompt;
        string line = readInputLine();

        double value = 0.0;
        if (!parseMoney(line, value)) {
            cout << "输入格式错误，请输入数字。\n";
            continue;
        }

        if (value < min_value || value > max_value) {
            cout << "输入超出范围，请输入 " << formatMoney(min_value)
                      << " 到 " << formatMoney(max_value) << " 之间的数字。\n";
            continue;
        }

        return value;
    }
}

bool readConfirm(const string& prompt) {
    while (true) {
        cout << prompt;
        string line = readInputLine();

        string cleaned = trim(line);
        cleaned = toLowerCase(cleaned);

        if (cleaned == "y") {
            return true;
        }
        if (cleaned == "yes") {
            return true;
        }
        if (cleaned == "n") {
            return false;
        }
        if (cleaned == "no") {
            return false;
        }

        cout << "请输入 y 或 n。\n";
    }
}

// ---------------------------------------------------------------------------
// Display helpers
// ---------------------------------------------------------------------------

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen() {
    cout << "\n按回车键继续...";
    string dummy;
    getline(cin, dummy);
}

void printLine(char symbol, int length) {
    if (length <= 0) {
        cout << "\n";
        return;
    }
    for (int i = 0; i < length; ++i) {
        cout << symbol;
    }
    cout << "\n";
}

void printTitle(const string& title) {
    printLine('=', 60);
    cout << title << "\n";
    printLine('=', 60);
}

void printPrompt(const string& prompt) {
    cout << prompt;
}
