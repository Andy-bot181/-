#include "income.h"

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace std;

// 收入管理。对外函数在 income.h 声明，辅助函数只在本文件使用。
// 文件格式与团队约定一致：编号|日期|类别|金额|账户|备注。
// 目录：输入与校验、文件读写、表格、增改删、查询、排序、统计、菜单。

// ---------- 1. 日期、编号和金额 ----------

static bool onlyDigits(const string& text)
{
    if (text.empty())
    {
        return false;
    }

    for (size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] < '0' || text[i] > '9')
        {
            return false;
        }
    }
    return true;
}

// 用乘法前的检查防止整数溢出，也能拒绝 12abc 之类的编号。
static bool parseIncomeId(const string& text, int& value)
{
    if (!onlyDigits(text))
    {
        return false;
    }

    int result = 0;
    for (size_t i = 0; i < text.size(); ++i)
    {
        int digit = text[i] - '0';
        if (result > (INT_MAX - digit) / 10)
        {
            return false;
        }
        result = result * 10 + digit;
    }
    if (result == 0)
    {
        return false;
    }
    value = result;
    return true;
}

static string twoDigits(const string& text)
{
    if (text.size() == 1)
    {
        return "0" + text;
    }
    return text;
}

static string normalizeIncomeDate(const string& date)
{
    char separator = '-';
    if (date.find('.') != string::npos)
    {
        separator = '.';
    }

    vector<string> parts = splitString(date, separator);
    if (parts.size() != 3)
    {
        return date;
    }
    string month = twoDigits(parts[1]);
    string day = twoDigits(parts[2]);
    return parts[0] + "-" + month + "-" + day;
}

static string normalizeIncomeMonth(const string& month)
{
    string date = month;
    if (month.find('.') != string::npos)
    {
        date += ".01";
    }
    else
    {
        date += "-01";
    }
    date = normalizeIncomeDate(date);
    if (!isValidDate(date))
    {
        return "";
    }
    return date.substr(0, 7);
}

// 公共结构体中金额为 double。单笔限制在 12 位整数以内，
// 统计和区间比较按分计算，避免浮点加法影响显示。
static const double MONEY_LIMIT = 999999999999.99;

static long long toCents(double amount)
{
    return llround(amount * 100.0);
}

static string showCents(long long cents)
{
    ostringstream out;
    if (cents < 0)
    {
        out << "-";
        cents = -cents;
    }
    out << cents / 100 << "." << setw(2) << setfill('0') << cents % 100;
    return out.str();
}

static bool parseIncomeMoney(const string& text, double& value, bool allowZero)
{
    string s = trim(text);
    vector<string> parts = splitString(s, '.');
    if (parts.empty() || parts.size() > 2 || !onlyDigits(parts[0]))
    {
        return false;
    }
    if (parts.size() == 2)
    {
        if (!onlyDigits(parts[1]) || parts[1].size() > 2)
        {
            return false;
        }
    }

    double number = 0;
    if (!parseMoney(s, number) || !isfinite(number) || number > MONEY_LIMIT)
    {
        return false;
    }
    if (number < 0 || (!allowZero && number == 0))
    {
        return false;
    }
    value = number;
    return true;
}

static bool validField(const string& text)
{
    for (size_t i = 0; i < text.size(); ++i)
    {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == '|' || c < 32 || c == 127)
        {
            return false;
        }
    }
    return true;
}

static string checkRecord(const IncomeRecord& record)
{
    if (record.id <= 0)
    {
        return "编号必须为正整数";
    }
    if (!isValidDate(record.date))
    {
        return "日期无效";
    }
    if (trim(record.category).empty())
    {
        return "类别不能为空";
    }
    if (trim(record.account).empty())
    {
        return "账户不能为空";
    }
    if (!isfinite(record.amount) || record.amount <= 0 || record.amount > MONEY_LIMIT)
    {
        return "金额超出有效范围";
    }
    if (toCents(record.amount) / 100.0 != record.amount)
    {
        return "金额只能精确到分";
    }
    if (!validField(record.category) || !validField(record.account) || !validField(record.note))
    {
        return "文字包含竖线、制表符或其他控制字符";
    }
    return "";
}

// ---------- 2. 文件读取与保存 ----------

static const string ID_PATH = "data/income_id.txt";
static const string EXPORT_PATH = "data/income_export.txt";

static string decodeRecord(const string& line, IncomeRecord& record)
{
    vector<string> parts = splitString(line, '|');
    if (parts.size() != 6)
    {
        return "每行必须有六个字段";
    }
    if (!parseIncomeId(trim(parts[0]), record.id))
    {
        return "编号格式错误或超出范围";
    }
    record.date = trim(parts[1]);
    record.category = parts[2];
    if (!parseIncomeMoney(parts[3], record.amount, false))
    {
        return "金额应为正数且最多两位小数";
    }
    record.account = parts[4];
    record.note = parts[5];
    return checkRecord(record);
}

static void writeRecord(ostream& out, const IncomeRecord& record)
{
    out << record.id << "|"
        << record.date << "|"
        << record.category << "|"
        << formatMoney(record.amount) << "|"
        << record.account << "|"
        << record.note << "\n";
}

// 三种读取结果：完整、仅部分行有效、文件无法读取。
enum LoadState
{
    LOADED,
    PARTIAL,
    UNREADABLE
};

static LoadState readIncomeFile(vector<IncomeRecord>& records)
{
    records.clear();
    errno = 0;
    ifstream fin(INCOME_FILE_PATH.c_str());
    if (!fin.is_open())
    {
        if (errno == ENOENT)
        {
            return LOADED;
        }
        cerr << "无法打开 " << INCOME_FILE_PATH << "，请检查文件权限。\n";
        return UNREADABLE;
    }

    set<int> usedIds;
    int lineNumber = 0;
    int errors = 0;
    long long total = 0;
    string line;

    while (getline(fin, line))
    {
        ++lineNumber;
        // 兼容 Windows 换行和带 UTF-8 BOM 的文本。
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
        {
            line.erase(0, 3);
        }
        if (trim(line).empty())
        {
            continue;
        }

        IncomeRecord record = {};
        string error = decodeRecord(line, record);
        if (error.empty() && usedIds.count(record.id) != 0)
        {
            error = "编号重复";
        }
        if (error.empty() && toCents(record.amount) > LLONG_MAX - total)
        {
            error = "累计金额超出统计范围";
        }
        if (!error.empty())
        {
            ++errors;
            cerr << "收入文件第 " << lineNumber << " 行：" << error << "，已跳过。\n";
            continue;
        }

        usedIds.insert(record.id);
        total += toCents(record.amount);
        records.push_back(record);
    }

    if (fin.bad() || !fin.eof())
    {
        cerr << "文件读取中断，未修改原文件。\n";
        records.clear();
        return UNREADABLE;
    }
    if (errors > 0)
    {
        cerr << "共 " << errors << " 行异常。仅显示有效记录，请先修复原文件再写入。\n";
        return PARTIAL;
    }
    return LOADED;
}

bool loadIncomeRecords(vector<IncomeRecord>& records)
{
    // 供调用者判断能否安全地改写整个文件。
    return readIncomeFile(records) == LOADED;
}

vector<IncomeRecord> getAllIncomeRecords()
{
    vector<IncomeRecord> records;
    loadIncomeRecords(records);
    return records;
}

int findIncomeIndexById(const vector<IncomeRecord>& records, int id)
{
    for (size_t i = 0; i < records.size(); ++i)
    {
        if (records[i].id == id)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

static int largestId(const vector<IncomeRecord>& records)
{
    int largest = 0;
    for (size_t i = 0; i < records.size(); ++i)
    {
        if (records[i].id > largest)
        {
            largest = records[i].id;
        }
    }
    return largest;
}

// 老版本没有编号文件，首次使用时从已有记录推算。
static bool readLastId(int& last)
{
    last = 0;
    errno = 0;
    ifstream fin(ID_PATH.c_str());
    if (!fin.is_open())
    {
        if (errno == ENOENT)
        {
            return true;
        }
        cerr << "无法读取 " << ID_PATH << "。\n";
        return false;
    }

    string line;
    if (!getline(fin, line) || !parseIncomeId(trim(line), last))
    {
        cerr << "编号文件格式错误，已停止写入。\n";
        return false;
    }
    while (getline(fin, line))
    {
        if (!trim(line).empty())
        {
            cerr << "编号文件中存在多余内容。\n";
            return false;
        }
    }
    return fin.eof() && !fin.bad();
}

int getNextIncomeId(const vector<IncomeRecord>& records)
{
    int last = 0;
    if (!readLastId(last))
    {
        return -1;
    }
    int largest = max(last, largestId(records));
    if (largest == INT_MAX)
    {
        cerr << "编号已达到上限，无法继续添加。\n";
        return -1;
    }
    return largest + 1;
}

// 在同一目录中写完临时文件，再替换目标。Windows 的 rename
// 通常不能覆盖已有文件，因此用系统提供的替换操作。
static bool finishFile(ofstream& out, const string& path)
{
    string temp = path + ".tmp";
    out.close();
    if (out.fail())
    {
        remove(temp.c_str());
        cerr << "写入失败，请检查剩余空间和文件权限。\n";
        return false;
    }
#ifdef _WIN32
    bool done = MoveFileExA(temp.c_str(), path.c_str(),
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    bool done = rename(temp.c_str(), path.c_str()) == 0;
#endif
    if (!done)
    {
        remove(temp.c_str());
        cerr << "无法更新 " << path << "，请检查文件是否被占用。\n";
        return false;
    }
    return true;
}

static bool rememberLargestId(int largest)
{
    int last = 0;
    if (!readLastId(last))
    {
        return false;
    }
    if (largest <= last)
    {
        return true;
    }

    ofstream out((ID_PATH + ".tmp").c_str());
    if (!out)
    {
        cerr << "无法写入编号文件。\n";
        return false;
    }
    out << largest << "\n";
    return finishFile(out, ID_PATH);
}

static bool validateRecords(const vector<IncomeRecord>& records)
{
    set<int> ids;
    long long sum = 0;
    for (size_t i = 0; i < records.size(); ++i)
    {
        const IncomeRecord& r = records[i];
        string error = checkRecord(r);
        if (!error.empty())
        {
            cerr << "第 " << i + 1 << " 笔：" << error << "。\n";
            return false;
        }
        if (!ids.insert(r.id).second)
        {
            cerr << "收入编号 " << r.id << " 重复，未保存。\n";
            return false;
        }
        if (toCents(r.amount) > LLONG_MAX - sum)
        {
            cerr << "总金额过大，未保存。\n";
            return false;
        }
        sum += toCents(r.amount);
    }
    return true;
}

static bool sameIncome(const IncomeRecord& a, const IncomeRecord& b)
{
    return a.id == b.id && a.date == b.date && a.category == b.category
        && toCents(a.amount) == toCents(b.amount)
        && a.account == b.account && a.note == b.note;
}

static bool sameRecords(const vector<IncomeRecord>& a, const vector<IncomeRecord>& b)
{
    if (a.size() != b.size())
    {
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i)
    {
        if (!sameIncome(a[i], b[i]))
        {
            return false;
        }
    }
    return true;
}

static bool saveChecked(const vector<IncomeRecord>& records,
                        const vector<IncomeRecord>* expected)
{
    vector<IncomeRecord> old;
    if (!validateRecords(records) || !loadIncomeRecords(old))
    {
        return false;
    }

    // 用户录入期间文件可能被别的程序改过，先核对原记录。
    if (expected != nullptr && !sameRecords(*expected, old))
    {
        cout << "收入数据已发生变化，本次操作已停止，请重新查看。\n";
        return false;
    }

    // 删除最大编号前也要记住它。写入失败时允许跳号，不能重复用号。
    int largest = max(largestId(old), largestId(records));
    if (!rememberLargestId(largest))
    {
        return false;
    }

    ofstream fout((INCOME_FILE_PATH + ".tmp").c_str());
    if (!fout)
    {
        cerr << "无法创建收入临时文件，请检查 data 目录。\n";
        return false;
    }
    for (size_t i = 0; i < records.size(); ++i)
    {
        writeRecord(fout, records[i]);
    }
    return finishFile(fout, INCOME_FILE_PATH);
}

bool saveIncomeRecords(const vector<IncomeRecord>& records)
{
    return saveChecked(records, nullptr);
}

// ---------- 3. 表格与单笔预览 ----------

// UTF-8 的字节数与终端列宽不同。这里按普通中英文估算列宽。
static size_t displayWidth(const string& text)
{
    size_t width = 0;
    for (size_t i = 0; i < text.size(); ++i)
    {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c & 0xC0) == 0x80)
        {
            continue;
        }
        width += (c >= 0xE0 ? 2 : 1);
    }
    return width;
}

static string padCell(const string& text, size_t width, bool alignRight = false)
{
    size_t used = displayWidth(text);
    if (used >= width)
    {
        return text;
    }
    string spaces(width - used, ' ');
    if (alignRight)
    {
        return spaces + text;
    }
    return text + spaces;
}

static void writeIncomeTable(ostream& out, const vector<IncomeRecord>& records)
{
    if (records.empty())
    {
        out << "暂无收入记录。\n";
        return;
    }

    size_t idWidth = 5;
    size_t categoryWidth = 8;
    size_t amountWidth = 10;
    size_t accountWidth = 8;
    long long total = 0;
    for (size_t i = 0; i < records.size(); ++i)
    {
        const IncomeRecord& r = records[i];
        idWidth = max(idWidth, to_string(r.id).size());
        categoryWidth = max(categoryWidth, displayWidth(r.category));
        amountWidth = max(amountWidth, formatMoney(r.amount).size());
        accountWidth = max(accountWidth, displayWidth(r.account));
        total += toCents(r.amount);
    }

    size_t width = idWidth + categoryWidth + amountWidth + accountWidth + 26;
    out << string(width, '=') << "\n";
    out << padCell("编号", idWidth) << "  "
        << padCell("日期", 10) << "  "
        << padCell("收入类别", categoryWidth) << "  "
        << padCell("金额(元)", amountWidth, true) << "  "
        << padCell("入账账户", accountWidth) << "  备注\n";
    out << string(width, '-') << "\n";
    for (size_t i = 0; i < records.size(); ++i)
    {
        const IncomeRecord& r = records[i];
        out << padCell(to_string(r.id), idWidth) << "  "
            << r.date << "  "
            << padCell(r.category, categoryWidth) << "  "
            << padCell(formatMoney(r.amount), amountWidth, true) << "  "
            << padCell(r.account, accountWidth) << "  "
            << r.note << "\n";
    }
    out << string(width, '-') << "\n";
    out << "收入记录总数：" << records.size() << " 笔\n";
    out << "收入总金额：" << showCents(total) << " 元\n";
    out << string(width, '=') << "\n";
}

void printIncomeTable(const vector<IncomeRecord>& records)
{
    writeIncomeTable(cout, records);
}

static void previewIncome(const IncomeRecord& record)
{
    printLine('-', 48);
    cout << "收入编号：" << record.id << "\n";
    cout << "收入日期：" << record.date << "\n";
    cout << "收入类别：" << record.category << "\n";
    cout << "收入金额：" << formatMoney(record.amount) << " 元\n";
    cout << "入账账户：" << record.account << "\n";
    cout << "收入备注：" << (record.note.empty() ? "无" : record.note) << "\n";
    printLine('-', 48);
}

// ---------- 4. 新增和修改共用的输入逻辑 ----------

// defaultDate 为空串表示允许省略日期条件。
static bool inputDate(const string& prompt, const string& defaultDate, string& result)
{
    while (cin)
    {
        string text = trim(readLine(prompt));
        if (!cin)
        {
            return false;
        }
        if (text.empty())
        {
            result = defaultDate;
            return true;
        }

        string date = normalizeIncomeDate(text);
        if (isValidDate(date))
        {
            result = date;
            return true;
        }
        cout << "日期无效，请用 年-月-日 或 年.月.日，检查月份和天数。\n";
    }
    return false;
}

static bool inputMonth(string& result)
{
    while (cin)
    {
        string text = trim(readLine("请输入月份（年-月 或 年.月，回车默认本月）："));
        if (!cin)
        {
            return false;
        }
        if (text.empty())
        {
            result = todayString().substr(0, 7);
            return true;
        }
        result = normalizeIncomeMonth(text);
        if (!result.empty())
        {
            return true;
        }
        cout << "月份无效，请检查年份和月份。\n";
    }
    return false;
}

static bool inputField(const string& prompt, string& field, bool editing)
{
    while (cin)
    {
        string text = trim(readLine(prompt));
        if (!cin)
        {
            return false;
        }
        if (text.empty())
        {
            if (editing)
            {
                return true;
            }
            cout << "这一项不能为空，请重新输入。\n";
            continue;
        }
        if (!validField(text))
        {
            cout << "不能包含竖线或控制字符，请重新输入。\n";
            continue;
        }
        field = text;
        return true;
    }
    return false;
}

static bool inputAmount(double& amount, bool editing)
{
    while (cin)
    {
        string money = trim(readLine("收入金额（元）："));
        if (!cin)
        {
            return false;
        }
        if (editing && money.empty())
        {
            return true;
        }
        if (parseIncomeMoney(money, amount, false))
        {
            return true;
        }
        cout << "请输入正数，整数部分最多 12 位，小数部分最多两位。\n";
    }
    return false;
}

static bool inputNote(string& note, bool editing)
{
    string prompt = "备注（可留空）：";
    if (editing)
    {
        prompt = "备注（回车保留，输入 /clear 清空）：";
    }
    while (cin)
    {
        string text = trim(readLine(prompt));
        if (!cin)
        {
            return false;
        }
        if (editing && text.empty())
        {
            return true;
        }
        if (editing && text == "/clear")
        {
            note.clear();
            return true;
        }
        if (text.find('|') != string::npos)
        {
            replace(text.begin(), text.end(), '|', ' ');
            cout << "为保持文件格式，备注中的竖线已替换为空格。\n";
        }
        if (!validField(text))
        {
            cout << "备注不能包含控制字符，请重新输入。\n";
            continue;
        }
        note = text;
        return true;
    }
    return false;
}

static bool inputIncome(IncomeRecord& record, bool editing)
{
    string prompt = "日期（年-月-日 或 年.月.日，回车默认今天）：";
    string defaultDate = todayString();
    if (editing)
    {
        cout << "逐项输入新内容，直接按回车保留原值。\n";
        prompt = "日期（年-月-日 或 年.月.日）：";
        defaultDate = record.date;
    }
    else
    {
        cout << "收入编号：" << record.id << "\n";
    }

    if (!inputDate(prompt, defaultDate, record.date))
    {
        return false;
    }
    if (!inputField("收入类别：", record.category, editing))
    {
        return false;
    }
    if (!inputAmount(record.amount, editing))
    {
        return false;
    }
    if (!inputField("入账账户：", record.account, editing))
    {
        return false;
    }
    return inputNote(record.note, editing);
}

static int selectIncome(const vector<IncomeRecord>& records)
{
    int id = readIntInRange("请输入收入编号（0 取消）：", 0, INT_MAX);
    if (!cin || id == 0)
    {
        return -1;
    }
    int index = findIncomeIndexById(records, id);
    if (index < 0)
    {
        cout << "未找到编号为 " << id << " 的收入记录。\n";
    }
    return index;
}

// ---------- 5. 保存、添加、修改、删除和撤销 ----------

struct IncomeChange
{
    string operation;
    vector<IncomeRecord> before;
    vector<IncomeRecord> after;
};

// 仅保留本次运行中最后一次成功操作，失败或取消时不覆盖它。
static IncomeChange lastChange;

static void commitIncome(const vector<IncomeRecord>& before,
                         const vector<IncomeRecord>& after,
                         const string& operation)
{
    if (!saveChecked(after, &before))
    {
        cout << "收入保存失败。\n";
        return;
    }
    lastChange.operation = operation;
    lastChange.before = before;
    lastChange.after = after;
    cout << operation << "成功，已保存。\n";
}

static void undoIncome()
{
    printTitle("撤销上次收入操作");
    if (lastChange.operation.empty())
    {
        cout << "本次运行暂无可以撤销的操作。\n";
        return;
    }

    cout << "上次操作：" << lastChange.operation << "\n";
    cout << "撤销后记录数将从 " << lastChange.after.size()
         << " 笔恢复为 " << lastChange.before.size() << " 笔。\n";
    if (!readConfirm("确认撤销吗？(y/n)："))
    {
        cout << "已取消撤销。\n";
        return;
    }
    if (saveChecked(lastChange.before, &lastChange.after))
    {
        lastChange = IncomeChange();
        cout << "已撤销。已使用的编号仍会保留。\n";
    }
    else
    {
        cout << "撤销失败。\n";
    }
}

static void addIncomeGroup(int count)
{
    vector<IncomeRecord> records;
    if (!loadIncomeRecords(records))
    {
        return;
    }
    int firstId = getNextIncomeId(records);
    if (firstId <= 0 || firstId > INT_MAX - (count - 1))
    {
        cout << "没有足够的可用编号。\n";
        return;
    }

    vector<IncomeRecord> pending;
    for (int i = 0; i < count; ++i)
    {
        if (count > 1)
        {
            cout << "\n第 " << i + 1 << " 笔，共 " << count << " 笔\n";
        }
        IncomeRecord record = {};
        record.id = firstId + i;
        if (!inputIncome(record, false))
        {
            return;
        }
        pending.push_back(record);
    }

    cout << "\n请确认以下信息。\n";
    if (count == 1)
    {
        previewIncome(pending[0]);
    }
    else
    {
        printIncomeTable(pending);
    }

    if (!readConfirm("确认添加吗？(y/n)："))
    {
        cout << "已取消添加。\n";
        return;
    }
    vector<IncomeRecord> updated = records;
    updated.insert(updated.end(), pending.begin(), pending.end());
    commitIncome(records, updated, count == 1 ? "收入添加" : "批量添加收入");
}

void addIncome()
{
    printTitle("添加收入");
    addIncomeGroup(1);
}

static void batchAddIncome()
{
    printTitle("批量添加收入");
    cout << "全部录入后统一确认，取消时整批都不会写入。\n";
    int count = readIntInRange("要添加几笔（1-100，0 返回）：", 0, 100);
    if (count > 0)
    {
        addIncomeGroup(count);
    }
}

static bool loadForEdit(vector<IncomeRecord>& records)
{
    if (!loadIncomeRecords(records))
    {
        return false;
    }
    if (records.empty())
    {
        cout << "暂无收入记录。\n";
        return false;
    }
    return true;
}

void modifyIncome()
{
    printTitle("修改收入记录");
    vector<IncomeRecord> records;
    if (!loadForEdit(records))
    {
        return;
    }
    int index = selectIncome(records);
    if (index < 0)
    {
        return;
    }
    cout << "原记录\n";
    previewIncome(records[index]);
    IncomeRecord changed = records[index];
    if (!inputIncome(changed, true))
    {
        return;
    }
    if (sameIncome(changed, records[index]))
    {
        cout << "记录没有变化。\n";
        return;
    }
    cout << "修改后\n";
    previewIncome(changed);
    if (!readConfirm("确认修改吗？(y/n)："))
    {
        cout << "已取消修改。\n";
        return;
    }
    vector<IncomeRecord> updated = records;
    updated[index] = changed;
    commitIncome(records, updated, "收入修改");
}

void deleteIncome()
{
    printTitle("删除收入记录");
    vector<IncomeRecord> records;
    if (!loadForEdit(records))
    {
        return;
    }
    int index = selectIncome(records);
    if (index < 0)
    {
        return;
    }
    previewIncome(records[index]);
    if (!readConfirm("确认删除这笔收入吗？(y/n)："))
    {
        cout << "已取消删除。\n";
        return;
    }
    vector<IncomeRecord> updated = records;
    updated.erase(updated.begin() + index);
    commitIncome(records, updated, "收入删除");
}

// ---------- 6. 查询 ----------

struct IncomeFilter
{
    string startDate;
    string endDate;
    string month;
    string category;
    string account;
    string keyword;
    long long minimum;
    long long maximum;

    IncomeFilter() : minimum(0), maximum(LLONG_MAX)
    {
    }
};

static bool readDateRange(IncomeFilter& filter)
{
    while (cin)
    {
        if (!inputDate("起始日期（回车不限）：", "", filter.startDate))
        {
            return false;
        }
        if (!inputDate("截止日期（回车不限）：", "", filter.endDate))
        {
            return false;
        }
        if (filter.endDate.empty() || filter.startDate <= filter.endDate)
        {
            return true;
        }
        cout << "起始日期不能晚于截止日期，请重新输入。\n";
    }
    return false;
}

static bool readBound(const string& prompt, long long defaultValue, long long& bound)
{
    while (cin)
    {
        string text = trim(readLine(prompt));
        if (!cin)
        {
            return false;
        }
        if (text.empty())
        {
            bound = defaultValue;
            return true;
        }
        double amount = 0;
        if (parseIncomeMoney(text, amount, true))
        {
            bound = toCents(amount);
            return true;
        }
        cout << "请输入非负金额，最多两位小数。\n";
    }
    return false;
}

static bool readAmountRange(IncomeFilter& filter)
{
    while (cin)
    {
        if (!readBound("最低金额（回车不限）：", 0, filter.minimum))
        {
            return false;
        }
        if (!readBound("最高金额（回车不限）：", LLONG_MAX, filter.maximum))
        {
            return false;
        }
        if (filter.minimum <= filter.maximum)
        {
            return true;
        }
        cout << "最低金额不能大于最高金额，请重新输入。\n";
    }
    return false;
}

static bool readCombinedFilter(IncomeFilter& filter)
{
    cout << "回车跳过不需要的条件。日期和金额区间包含两端。\n";
    if (!readDateRange(filter))
    {
        return false;
    }
    filter.category = trim(readLine("收入类别："));
    if (!cin)
    {
        return false;
    }
    filter.account = trim(readLine("入账账户："));
    if (!cin || !readAmountRange(filter))
    {
        return false;
    }
    filter.keyword = trim(readLine("备注关键词："));
    return static_cast<bool>(cin);
}

static bool readFilter(int choice, IncomeFilter& filter)
{
    switch (choice)
    {
    case 2:
        return inputField("请输入完整类别：", filter.category, false);
    case 3:
        if (!inputDate("查询日期（回车默认今天）：", todayString(), filter.startDate))
        {
            return false;
        }
        filter.endDate = filter.startDate;
        return true;
    case 4:
        return inputMonth(filter.month);
    case 5:
        return readAmountRange(filter);
    case 6:
        return inputField("请输入备注关键词：", filter.keyword, false);
    case 7:
        return readCombinedFilter(filter);
    case 8:
        return inputField("请输入完整账户名：", filter.account, false);
    case 9:
        return readDateRange(filter);
    default:
        return false;
    }
}

// 文件中的日期均为固定宽度的 YYYY-MM-DD，可直接按字符串比较。
static bool matchesIncome(const IncomeRecord& record, const IncomeFilter& filter)
{
    if (!filter.startDate.empty() && record.date < filter.startDate)
    {
        return false;
    }
    if (!filter.endDate.empty() && record.date > filter.endDate)
    {
        return false;
    }
    if (!filter.month.empty() && record.date.substr(0, 7) != filter.month)
    {
        return false;
    }
    if (!filter.category.empty() && record.category != filter.category)
    {
        return false;
    }
    if (!filter.account.empty() && record.account != filter.account)
    {
        return false;
    }
    long long amount = toCents(record.amount);
    if (amount < filter.minimum || amount > filter.maximum)
    {
        return false;
    }
    return filter.keyword.empty() || containsText(record.note, filter.keyword);
}

static vector<IncomeRecord> filterIncome(const vector<IncomeRecord>& records,
                                         const IncomeFilter& filter)
{
    vector<IncomeRecord> result;
    for (size_t i = 0; i < records.size(); ++i)
    {
        if (matchesIncome(records[i], filter))
        {
            result.push_back(records[i]);
        }
    }
    return result;
}

static void queryOnce(int choice, const vector<IncomeRecord>& records)
{
    vector<IncomeRecord> result;
    if (choice == 1)
    {
        int id = readIntInRange("输入收入编号（0 返回）：", 0, INT_MAX);
        if (id == 0)
        {
            return;
        }
        int index = findIncomeIndexById(records, id);
        if (index >= 0)
        {
            result.push_back(records[index]);
        }
    }
    else
    {
        IncomeFilter filter;
        if (!readFilter(choice, filter))
        {
            return;
        }
        result = filterIncome(records, filter);
    }

    if (result.empty())
    {
        cout << "未找到符合条件的收入记录。\n";
        return;
    }
    printIncomeTable(result);
}

static bool loadForDisplay(vector<IncomeRecord>& records)
{
    if (readIncomeFile(records) == UNREADABLE)
    {
        return false;
    }
    if (records.empty())
    {
        cout << "暂无收入记录。\n";
        return false;
    }
    return true;
}

void queryIncome()
{
    while (cin)
    {
        clearScreen();
        printTitle("查询收入记录");
        vector<IncomeRecord> records;
        if (!loadForDisplay(records))
        {
            pauseScreen();
            return;
        }

        cout << "1. 按编号查询\n";
        cout << "2. 按收入类别查询\n";
        cout << "3. 按日期查询\n";
        cout << "4. 按月份查询\n";
        cout << "5. 按金额区间查询\n";
        cout << "6. 按备注关键词查询\n";
        cout << "7. 组合查询\n";
        cout << "8. 按入账账户查询\n";
        cout << "9. 按日期区间查询\n";
        cout << "0. 返回收入管理\n";
        int choice = readIntInRange("请选择查询方式（0-9）：", 0, 9);
        if (choice == 0)
        {
            return;
        }
        queryOnce(choice, records);
        if (cin)
        {
            pauseScreen();
        }
    }
}

// ---------- 7. 排序与打印 ----------

// 先按所选字段比较。两笔收入该字段相同时，按编号从小到大显示。
static bool incomeComesFirst(const IncomeRecord& a, const IncomeRecord& b, int choice)
{
    switch (choice)
    {
    case 1:
        return a.id < b.id;
    case 2:
        return a.id > b.id;
    case 3:
    case 4:
        if (a.date != b.date)
        {
            return choice == 3 ? a.date < b.date : a.date > b.date;
        }
        break;
    case 5:
    case 6:
        if (a.amount != b.amount)
        {
            return choice == 5 ? a.amount < b.amount : a.amount > b.amount;
        }
        break;
    case 7:
    case 8:
        if (a.category != b.category)
        {
            return choice == 7 ? a.category < b.category : a.category > b.category;
        }
        break;
    }
    return a.id < b.id;
}

static void sortIncome(vector<IncomeRecord>& records, int choice)
{
    sort(records.begin(), records.end(),
         [choice](const IncomeRecord& a, const IncomeRecord& b)
         {
             return incomeComesFirst(a, b, choice);
         });
}

void printIncome()
{
    clearScreen();
    printTitle("全部收入记录");
    vector<IncomeRecord> records;
    if (!loadForDisplay(records))
    {
        pauseScreen();
        return;
    }

    while (cin)
    {
        printIncomeTable(records);
        cout << "1. 编号升序    2. 编号降序\n";
        cout << "3. 日期从早到晚  4. 日期从晚到早\n";
        cout << "5. 金额从低到高  6. 金额从高到低\n";
        cout << "7. 类别升序    8. 类别降序\n";
        cout << "0. 返回收入管理\n";
        int choice = readIntInRange("请选择排序方式（0-8）：", 0, 8);
        if (choice == 0)
        {
            return;
        }
        sortIncome(records, choice);
        clearScreen();
        printTitle("全部收入记录（仅调整显示顺序）");
    }
}

// ---------- 8. 快捷统计和文本导出 ----------

struct IncomeSummary
{
    long long count;
    long long total;
    long long smallest;
    long long largest;
    int smallestId;
    int largestId;

    IncomeSummary()
        : count(0), total(0), smallest(0), largest(0), smallestId(0), largestId(0)
    {
    }
};

static void accumulateIncome(IncomeSummary& summary, const IncomeRecord& record)
{
    long long amount = toCents(record.amount);
    if (summary.count == 0 || amount < summary.smallest)
    {
        summary.smallest = amount;
        summary.smallestId = record.id;
    }
    if (summary.count == 0 || amount > summary.largest)
    {
        summary.largest = amount;
        summary.largestId = record.id;
    }
    ++summary.count;
    summary.total += amount;
}

static long long averageCents(const IncomeSummary& summary)
{
    if (summary.count == 0)
    {
        return 0;
    }
    long long result = summary.total / summary.count;
    long long remainder = summary.total % summary.count;
    if (remainder * 2 >= summary.count)
    {
        ++result;
    }
    return result;
}

static IncomeSummary summarizeIncome(const vector<IncomeRecord>& records)
{
    IncomeSummary summary;
    for (size_t i = 0; i < records.size(); ++i)
    {
        accumulateIncome(summary, records[i]);
    }
    return summary;
}

static void writeSummary(ostream& out, const IncomeSummary& summary)
{
    out << "收入笔数：" << summary.count << " 笔\n";
    out << "总收入：" << showCents(summary.total) << " 元\n";
    if (summary.count > 0)
    {
        out << "平均每笔：" << showCents(averageCents(summary)) << " 元\n";
        out << "最大单笔：" << showCents(summary.largest)
            << " 元（编号 " << summary.largestId << "）\n";
        out << "最小单笔：" << showCents(summary.smallest)
            << " 元（编号 " << summary.smallestId << "）\n";
    }
}

static string percentOf(long long amount, long long total)
{
    if (total == 0)
    {
        return "0.00%";
    }
    ostringstream out;
    out << fixed << setprecision(2) << 100.0 * amount / total << "%";
    return out.str();
}

enum GroupField
{
    BY_CATEGORY,
    BY_MONTH,
    BY_ACCOUNT,
    BY_YEAR
};

static string groupName(const IncomeRecord& record, GroupField field)
{
    switch (field)
    {
    case BY_CATEGORY:
        return record.category;
    case BY_MONTH:
        return record.date.substr(0, 7);
    case BY_ACCOUNT:
        return record.account;
    case BY_YEAR:
        return record.date.substr(0, 4);
    }
    return "";
}

// 每个组名对应一份统计数据。月份和年份会按时间顺序排列。
static void writeGroups(ostream& out, const vector<IncomeRecord>& records,
                        GroupField field, const string& title)
{
    map<string, IncomeSummary> groups;
    long long total = 0;
    size_t labelWidth = 10;
    for (size_t i = 0; i < records.size(); ++i)
    {
        string name = groupName(records[i], field);
        accumulateIncome(groups[name], records[i]);
        total += toCents(records[i].amount);
        labelWidth = max(labelWidth, displayWidth(name));
    }

    out << "\n按" << title << "汇总（单位：元）\n";
    out << padCell(title, labelWidth) << "  "
        << padCell("笔数", 6, true) << "  "
        << padCell("收入合计", 14, true) << "  "
        << padCell("平均每笔", 14, true) << "  "
        << padCell("占比", 8, true) << "\n";
    out << string(labelWidth + 50, '-') << "\n";

    for (const auto& group : groups)
    {
        const IncomeSummary& summary = group.second;
        out << padCell(group.first, labelWidth) << "  "
            << padCell(to_string(summary.count), 6, true) << "  "
            << padCell(showCents(summary.total), 14, true) << "  "
            << padCell(showCents(averageCents(summary)), 14, true) << "  "
            << padCell(percentOf(summary.total, total), 8, true) << "\n";
    }
}

static void showYearTrend(const vector<IncomeRecord>& records)
{
    string year;
    while (cin)
    {
        year = trim(readLine("请输入四位年份（回车默认今年）："));
        if (!cin)
        {
            return;
        }
        if (year.empty())
        {
            year = todayString().substr(0, 4);
        }
        if (isValidDate(year + "-01-01"))
        {
            break;
        }
        cout << "年份应在 1900 到 9999 之间。\n";
    }

    IncomeSummary months[12];
    IncomeSummary wholeYear;
    for (size_t i = 0; i < records.size(); ++i)
    {
        const IncomeRecord& record = records[i];
        if (record.date.substr(0, 4) == year)
        {
            int month = stoi(record.date.substr(5, 2));
            accumulateIncome(months[month - 1], record);
            accumulateIncome(wholeYear, record);
        }
    }
    if (wholeYear.count == 0)
    {
        cout << year << " 年暂无收入记录。\n";
        return;
    }

    long long peak = 0;
    for (int i = 0; i < 12; ++i)
    {
        peak = max(peak, months[i].total);
    }
    cout << year << " 年月度趋势（单位：元，条形长度按最高月份折算）\n";
    cout << "月份  " << padCell("收入", 14, true) << "  "
         << padCell("比上月增减", 16, true) << "\n";
    for (int i = 0; i < 12; ++i)
    {
        long long amount = months[i].total;
        string change = "--";
        if (i > 0)
        {
            long long delta = amount - months[i - 1].total;
            change = showCents(delta);
            if (delta > 0)
            {
                change = "+" + change;
            }
        }
        int bars = static_cast<int>(20.0 * amount / peak + 0.5);
        cout << twoDigits(to_string(i + 1)) << "月  "
             << padCell(showCents(amount), 14, true) << "  "
             << padCell(change, 16, true) << "  "
             << string(bars, '#') << "\n";
    }
    writeSummary(cout, wholeYear);
}

static void showTopIncome(const vector<IncomeRecord>& records)
{
    int limit = readIntInRange("显示金额最高的几笔（1-100，0 返回）：", 0, 100);
    if (limit == 0)
    {
        return;
    }
    vector<IncomeRecord> ranked = records;
    sortIncome(ranked, 6);
    if (ranked.size() > static_cast<size_t>(limit))
    {
        ranked.resize(limit);
    }
    printIncomeTable(ranked);
    IncomeSummary top = summarizeIncome(ranked);
    IncomeSummary all = summarizeIncome(records);
    cout << "以上记录占全部收入的 " << percentOf(top.total, all.total) << "。\n";
}

void incomeQuickStats()
{
    while (cin)
    {
        clearScreen();
        printTitle("收入快捷统计");
        vector<IncomeRecord> records;
        if (!loadForDisplay(records))
        {
            pauseScreen();
            return;
        }
        writeSummary(cout, summarizeIncome(records));
        printLine('-', 60);
        cout << "1. 按类别汇总\n";
        cout << "2. 按月份汇总\n";
        cout << "3. 按账户汇总\n";
        cout << "4. 按年份汇总\n";
        cout << "5. 查看某一年的月度趋势\n";
        cout << "6. 查看大额收入排行\n";
        cout << "0. 返回收入管理\n";
        int choice = readIntInRange("请选择统计方式（0-6）：", 0, 6);
        switch (choice)
        {
        case 1:
            writeGroups(cout, records, BY_CATEGORY, "类别");
            break;
        case 2:
            writeGroups(cout, records, BY_MONTH, "月份");
            break;
        case 3:
            writeGroups(cout, records, BY_ACCOUNT, "账户");
            break;
        case 4:
            writeGroups(cout, records, BY_YEAR, "年份");
            break;
        case 5:
            showYearTrend(records);
            break;
        case 6:
            showTopIncome(records);
            break;
        case 0:
            return;
        }
        if (cin)
        {
            pauseScreen();
        }
    }
}

static void exportIncome()
{
    printTitle("导出收入明细和汇总");
    vector<IncomeRecord> records;
    if (!loadIncomeRecords(records))
    {
        cout << "无法完整读取收入记录，已取消导出。\n";
        return;
    }
    if (records.empty())
    {
        cout << "暂无收入记录。\n";
        return;
    }

    int choice = readIntInRange("1. 全部记录  2. 组合筛选  0. 返回：", 0, 2);
    if (choice == 0)
    {
        return;
    }
    if (choice == 2)
    {
        IncomeFilter filter;
        if (!readCombinedFilter(filter))
        {
            return;
        }
        records = filterIncome(records, filter);
        if (records.empty())
        {
            cout << "未找到符合条件的收入记录。\n";
            return;
        }
    }
    cout << "将导出 " << records.size() << " 笔收入到 " << EXPORT_PATH << "。\n";
    if (fileExists(EXPORT_PATH))
    {
        cout << "此操作将覆盖上次导出的报表。\n";
    }
    if (!readConfirm("确认导出吗？(y/n)："))
    {
        cout << "已取消导出。\n";
        return;
    }

    ofstream out((EXPORT_PATH + ".tmp").c_str());
    if (!out)
    {
        cout << "无法创建导出文件，请检查 data 目录。\n";
        return;
    }
    out << "个人小管家 | 收入报表\n";
    out << "导出日期：" << todayString() << "\n";
    out << "范围：" << (choice == 1 ? "全部收入" : "组合筛选结果") << "\n\n";
    writeIncomeTable(out, records);
    writeSummary(out, summarizeIncome(records));
    writeGroups(out, records, BY_CATEGORY, "类别");
    writeGroups(out, records, BY_MONTH, "月份");
    writeGroups(out, records, BY_ACCOUNT, "账户");
    if (finishFile(out, EXPORT_PATH))
    {
        cout << "导出成功，文件位置为 " << EXPORT_PATH << "。\n";
    }
}

// ---------- 9. 收入管理入口 ----------

void incomeMenu()
{
    while (cin)
    {
        clearScreen();
        printTitle("收入管理");
        cout << "1. 添加收入记录\n";
        cout << "2. 查询收入记录\n";
        cout << "3. 修改收入记录\n";
        cout << "4. 删除收入记录\n";
        cout << "5. 打印全部收入记录\n";
        cout << "6. 收入快捷统计\n";
        cout << "7. 批量添加收入\n";
        cout << "8. 导出收入报表\n";
        cout << "9. 撤销上次收入操作\n";
        cout << "0. 返回主菜单\n";
        int choice = readIntInRange("请选择功能（0-9）：", 0, 9);
        clearScreen();
        switch (choice)
        {
        case 1:
            addIncome();
            break;
        case 2:
            queryIncome();
            continue;
        case 3:
            modifyIncome();
            break;
        case 4:
            deleteIncome();
            break;
        case 5:
            printIncome();
            continue;
        case 6:
            incomeQuickStats();
            continue;
        case 7:
            batchAddIncome();
            break;
        case 8:
            exportIncome();
            break;
        case 9:
            undoIncome();
            break;
        case 0:
            return;
        }
        // 有子菜单的功能自行处理停顿，其余功能在这里统一暂停。
        if (cin)
        {
            pauseScreen();
        }
    }
}
