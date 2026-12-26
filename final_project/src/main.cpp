#include "common.h"
#include "income.h"
#include "expense.h"
#include "stats.h"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

using namespace std;

// ---------------------------------------------------------------------------
// Basic information about the application
// ---------------------------------------------------------------------------

static const string APP_NAME = "个人小管家";
static const string APP_VERSION = "1.0";
static const string APP_SUBTITLE = "家庭收支管理系统";

// ---------------------------------------------------------------------------
// Console encoding (Windows only)
// ---------------------------------------------------------------------------

// On Chinese Windows the console uses code page 936 (GBK) by default, while
// this program prints and stores UTF-8 text. Without switching the console to
// UTF-8, every menu would be shown as mojibake and typed Chinese would be
// saved as GBK. The original code pages are remembered so that they can be
// restored when the program exits. The calls simply fail (and are ignored)
// when the program has no console of its own, for example when its output is
// redirected to a file or pipe.
struct ConsoleEncoding {
    UINT input_code_page;
    UINT output_code_page;

    ConsoleEncoding() : input_code_page(0), output_code_page(0) {}
};

static void setupConsoleEncoding(ConsoleEncoding& saved) {
#ifdef _WIN32
    saved.input_code_page = GetConsoleCP();
    saved.output_code_page = GetConsoleOutputCP();
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#else
    (void)saved;
#endif
}

static void restoreConsoleEncoding(const ConsoleEncoding& saved) {
#ifdef _WIN32
    if (saved.input_code_page != 0 && saved.input_code_page != CP_UTF8) {
        SetConsoleCP(saved.input_code_page);
    }
    if (saved.output_code_page != 0 && saved.output_code_page != CP_UTF8) {
        SetConsoleOutputCP(saved.output_code_page);
    }
#else
    (void)saved;
#endif
}

// ---------------------------------------------------------------------------
// Startup helpers
// ---------------------------------------------------------------------------

// Make sure the data directory exists before the program starts working.
static void ensureDataDirectory() {
#ifdef _WIN32
    system("if not exist data mkdir data");
#else
    system("mkdir -p data");
#endif
}

// Print the welcome banner shown when the program starts.
static void showWelcomeBanner() {
    printLine('=', 60);
    cout << "              欢迎使用 " << APP_NAME << " v" << APP_VERSION << "\n";
    cout << "              " << APP_SUBTITLE << "\n";
    printLine('=', 60);
    cout << "\n";
    cout << "  本程序用于记录和管理家庭的收入与支出。\n";
    cout << "  支持收入管理、支出管理、统计报表和本地文件存储。\n";
    cout << "  所有数据保存在本地 data/ 目录下，不会上传到网络。\n";
    cout << "\n";
    cout << "  今天是: " << todayString() << "\n";
    cout << "\n";
    printLine('-', 60);
}

// Show whether the local data files already exist.
static void showStartupStatus() {
    cout << "数据文件状态:\n";

    cout << "  " << INCOME_FILE_PATH << " : ";
    if (fileExists(INCOME_FILE_PATH)) {
        cout << "已存在\n";
    } else {
        cout << "尚未创建 (添加第一条收入记录后自动创建)\n";
    }

    cout << "  " << EXPENSE_FILE_PATH << " : ";
    if (fileExists(EXPENSE_FILE_PATH)) {
        cout << "已存在\n";
    } else {
        cout << "尚未创建 (添加第一条支出记录后自动创建)\n";
    }

    cout << "  " << REPORT_FILE_PATH << " : ";
    if (fileExists(REPORT_FILE_PATH)) {
        cout << "已存在\n";
    } else {
        cout << "尚未创建 (在统计报表中导出后生成)\n";
    }
}

// Initialize the application before entering the main menu.
static void initApplication() {
    ensureDataDirectory();
    clearScreen();
    showWelcomeBanner();
    showStartupStatus();
    pauseScreen();
}

// ---------------------------------------------------------------------------
// Main menu
// ---------------------------------------------------------------------------

static void showMainMenu() {
    printTitle(APP_NAME + " - 主菜单");
    cout << "当前日期: " << todayString() << "\n";
    printLine('-', 60);
    cout << "1. 收入管理\n";
    cout << "2. 支出管理\n";
    cout << "3. 统计报表\n";
    cout << "4. 帮助 / 关于\n";
    cout << "0. 退出程序\n";
    printLine('-', 60);
}

// ---------------------------------------------------------------------------
// Help menu pages
// ---------------------------------------------------------------------------

// Page 1: how to use the program step by step.
static void showGuidePage() {
    printTitle("使用说明");

    cout << "\n[一、基本操作流程]\n";
    cout << "  1. 在主菜单选择功能编号并回车。\n";
    cout << "  2. 进入收入管理或支出管理后，可以添加、查询、修改、删除和打印记录。\n";
    cout << "  3. 在统计报表中查看汇总数据并可以导出报表文件。\n";
    cout << "  4. 选择 0 可以返回上一级菜单或退出程序。\n";

    cout << "\n[二、输入规则]\n";
    cout << "  日期格式: YYYY-MM-DD，例如 2026-12-15。\n";
    cout << "  月份格式: YYYY-MM，例如 2026-12。\n";
    cout << "  年份格式: YYYY，例如 2026。\n";
    cout << "  金额格式: 大于 0 的数字，例如 35.5 或 8000。\n";
    cout << "  确认操作: 输入 y 表示确认，输入 n 表示取消。\n";
    cout << "  修改记录时如果直接按回车，通常表示保留原来的内容。\n";

    cout << "\n[三、输入错误怎么办]\n";
    cout << "  如果输入了空内容、字母、超出范围的数字或格式不对的日期，\n";
    cout << "  程序会提示错误并让您重新输入，不会崩溃，也不会退出。\n";

    cout << "\n[四、数据保存]\n";
    cout << "  收入记录保存在 " << INCOME_FILE_PATH << "\n";
    cout << "  支出记录保存在 " << EXPENSE_FILE_PATH << "\n";
    cout << "  添加、修改或删除记录后会立即保存到对应的文件中。\n";

    cout << "\n";
    pauseScreen();
}

// Page 2: information about the local data files.
static void showDataFilePage() {
    printTitle("数据文件说明");

    cout << "\n[一、文件位置]\n";
    cout << "  收入数据: " << INCOME_FILE_PATH << "\n";
    cout << "  支出数据: " << EXPENSE_FILE_PATH << "\n";
    cout << "  统计报表: " << REPORT_FILE_PATH << "\n";
    // The four files below are created by the income and expense modules.
    cout << "  收入编号记录: data/income_id.txt\n";
    cout << "  收入报表导出: data/income_export.txt\n";
    cout << "  支出预算: data/expense_budget.txt\n";
    cout << "  支出清单导出: data/expense_export.txt\n";
    cout << "  以上路径都是相对路径，请从项目根目录运行程序。\n";

    cout << "\n[二、文件格式]\n";
    cout << "  每行保存一条记录，字段之间用竖线 '|' 分隔。\n";
    cout << "  收入字段顺序: 编号|日期|类别|金额|账户|备注\n";
    cout << "  支出字段顺序: 编号|日期|类别|金额|支付方式|备注\n";
    cout << "  支出预算字段顺序: 月份|预算金额\n";
    cout << "  金额统一保留两位小数，文件编码为 UTF-8。\n";

    cout << "\n[三、注意事项]\n";
    cout << "  1. 不要随意手动修改数据文件，格式错误可能导致读取失败。\n";
    cout << "  2. 备注中不要输入竖线 '|'，避免字段错位。\n";
    cout << "  3. 如果数据文件不存在，第一次添加记录时会自动创建。\n";
    cout << "  4. 可以复制 data/ 目录下的文件作为备份。\n";
    cout << "  5. 程序使用相对路径，整个项目文件夹可以复制到其他位置运行。\n";
    cout << "  6. 以 _export.txt 结尾的文件是导出的报表，删除后可以重新导出。\n";

    cout << "\n";
    pauseScreen();
}

// Page 3: project and team information.
static void showTeamPage() {
    printTitle("团队成员与分工");

    cout << "\n项目名称: " << APP_NAME << " (" << APP_SUBTITLE << ")\n";
    cout << "项目类型: 武汉大学人工智能学院《高级语言程序设计》课程设计\n";
    cout << "开发语言: C++11\n";
    cout << "运行形式: 控制台程序\n";

    cout << "\n团队成员与负责内容:\n";
    cout << "  王蕾睿: 主程序、公共模块、统计与文件、集成\n";
    cout << "  葛汉治: 收入管理模块\n";
    cout << "  廖凌峰: 支出管理模块\n";

    cout << "\n程序版本: v" << APP_VERSION << "\n";
    cout << "当前日期: " << todayString() << "\n";

    cout << "\n";
    pauseScreen();
}

// Page 4: frequently asked questions for beginners.
static void showFaqPage() {
    printTitle("常见问题");

    cout << "\n问 1: 为什么我输入字母后程序提示重新输入？\n";
    cout << "答: 菜单只接受数字，程序会一直提示直到输入正确为止。\n\n";

    cout << "问 2: 为什么日期输入 2026-02-30 不通过？\n";
    cout << "答: 程序会检查日期是否真实存在，包括每月天数和闰年。\n\n";

    cout << "问 3: 为什么查询不到刚添加的记录？\n";
    cout << "答: 请检查查询条件，例如月份、日期、类别或金额区间是否填写正确。\n\n";

    cout << "问 4: 数据会不会因为退出程序而丢失？\n";
    cout << "答: 不会。添加、修改、删除记录后都会立即写入 data/ 下的文件。\n\n";

    cout << "问 5: 如果 data/ 文件夹里没有任何数据文件怎么办？\n";
    cout << "答: 程序会把它当作空数据，第一次添加记录时自动创建文件。\n\n";

    cout << "问 6: 统计报表导出到哪里？\n";
    cout << "答: 导出到 " << REPORT_FILE_PATH << "，可以用记事本打开查看。\n\n";

    cout << "问 7: 为什么菜单中文显示正常，但数据文件打开是乱码？\n";
    cout << "答: 请使用支持 UTF-8 编码的编辑器打开数据文件。\n\n";

    cout << "问 8: 如何返回上一层菜单？\n";
    cout << "答: 在每个子菜单中输入 0 并回车即可返回。\n";

    cout << "\n";
    pauseScreen();
}

// Help submenu loop.
static void showHelpMenu() {
    while (true) {
        clearScreen();
        printTitle("帮助 / 关于");
        cout << "1. 使用说明\n";
        cout << "2. 数据文件说明\n";
        cout << "3. 团队成员与分工\n";
        cout << "4. 常见问题\n";
        cout << "0. 返回主菜单\n";
        printLine('-', 60);

        int choice = readIntInRange("请选择功能 (0-4): ", 0, 4);
        if (choice == 0) {
            break;
        } else if (choice == 1) {
            clearScreen();
            showGuidePage();
        } else if (choice == 2) {
            clearScreen();
            showDataFilePage();
        } else if (choice == 3) {
            clearScreen();
            showTeamPage();
        } else if (choice == 4) {
            clearScreen();
            showFaqPage();
        }
    }
}

// ---------------------------------------------------------------------------
// Exit helpers
// ---------------------------------------------------------------------------

static bool confirmExit() {
    return readConfirm("确认退出程序吗？(y/n): ");
}

static void showGoodbye() {
    clearScreen();
    printLine('=', 60);
    cout << "  感谢使用 " << APP_NAME << " v" << APP_VERSION << "，再见！\n";
    cout << "  您的数据已保存在 data/ 目录中。\n";
    cout << "  退出日期: " << todayString() << "\n";
    printLine('=', 60);
}

// ---------------------------------------------------------------------------
// Main menu dispatching
// ---------------------------------------------------------------------------

static void handleMainChoice(int choice) {
    if (choice == 1) {
        clearScreen();
        incomeMenu();
    } else if (choice == 2) {
        clearScreen();
        expenseMenu();
    } else if (choice == 3) {
        clearScreen();
        statsMenu();
    } else if (choice == 4) {
        clearScreen();
        showHelpMenu();
    }
}

// ---------------------------------------------------------------------------
// Program entry
// ---------------------------------------------------------------------------

// The main loop: show the main menu and dispatch choices until the user exits.
static void runApplication() {
    initApplication();

    while (true) {
        clearScreen();
        showMainMenu();
        int choice = readIntInRange("请选择功能 (0-4): ", 0, 4);
        if (choice == 0) {
            if (confirmExit()) {
                showGoodbye();
                return;
            }
        } else {
            handleMainChoice(choice);
        }
    }
}

int main() {
    // The console must understand UTF-8 before the first line is printed.
    ConsoleEncoding console_encoding;
    setupConsoleEncoding(console_encoding);

    int exit_code = 0;
    try {
        runApplication();
    } catch (const InputClosed&) {
        // Standard input is closed, so no menu can continue. Data is written
        // after every change, so nothing that was saved is lost.
        cout << "\n\n输入已结束，程序退出。\n";
        cout << "已经保存的数据不受影响。\n";
    } catch (const std::exception& error) {
        cout << "\n\n程序遇到意外错误: " << error.what() << "\n";
        cout << "已经保存的数据不受影响。\n";
        exit_code = 1;
    }

    restoreConsoleEncoding(console_encoding);
    return exit_code;
}
