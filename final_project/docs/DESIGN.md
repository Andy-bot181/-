# 项目全景设计、功能说明与详细分工

本文档给全体成员看，是课程设计阶段的总蓝图。目标是把“个人小管家”做成一个**能编译、能跑通、功能完整、数据不丢**的 C++11 控制台程序，同时保证**每位成员提交的代码不少于 1500 行**。

> 说明：本文档给出的是基线方向和公共约定，不是限制。成员可以在自己负责的文件内增加功能、调整实现方式；只要不影响公共接口和其他成员的文件即可。

---

## 1. 项目总目标

- 项目名称：个人小管家（家庭收支管理系统）
- 程序形态：单机控制台程序，标准 C++11，只用标准库，不引入第三方库、数据库或图形界面。
- 核心功能：收入管理、支出管理、统计报表、本地文件存储、主菜单交互。
- 数据存储：本地文本文件，放在 `data/` 下，使用相对路径。
- 质量目标：**可用、稳定、数据正确、退出重进数据还在**，不追求运行性能和代码简短。

### 1.1 每人 1500 行代码的办法（重要）

本项目功能量不算大，正常精简写法可能每人只有几百行。为满足课程 1500 行的要求，允许并鼓励**展开式、直白式**写法：

- 多个功能分别写成独立函数，不要为了省行数复用复杂的通用函数；
- 查询、筛选、汇总可以用显式的 `for`、`while`、`do-while` 循环逐个遍历、逐个比较、逐个累加；
- 表格打印、菜单绘制、输入校验可以多写几行，重复一些相似的提示和判断；
- 统计功能按“月份/年份/类别/趋势/排行”分别实现多套循环，不必抽象成一套通用引擎；
- 可以使用简单的数组/向量遍历，不必追求 STL 算法、设计模式或时间复杂度过优化。

底线要求（凑行数的同时不能破坏可用性）：

- 不能写永远不会执行的死代码、死循环、空转消耗 CPU、刷大量空行/注释来凑数；
- 不能为了行数破坏已经约定好的公共接口；
- 新增代码必须真的参与程序流程，命名清楚，关键逻辑写上中文或英文注释；
- 以“能跑通、别人能看懂、数据正确”为准。

### 1.2 代码行数参考分配

| 成员 | 文件 | 目标行数（建议） | 合计 |
| --- | --- | --- | --- |
| 王蕾睿 | `src/main.cpp` | 400 ~ 600 | |
| 王蕾睿 | `src/common.cpp` | 400 ~ 600 | |
| 王蕾睿 | `src/stats.cpp` | 700 ~ 1000 | ≥ 1500 行 |
| 葛汉治 | `src/income.cpp` | 1400 ~ 1800 | ≥ 1500 行 |
| 廖凌峰 | `src/expense.cpp` | 1400 ~ 1800 | ≥ 1500 行 |

头文件（`.h`）一般几十到一百多行，不计入主要目标，但代码会算在个人贡献里。

---

## 2. 系统全景

### 2.1 模块结构

```text
                       +----------------------+
                       |      src/main.cpp     |
                       |  主程序 / 主菜单调度   |
                       +----------+-----------+
                                  |
          +-----------------------+-----------------------+
          |                       |                       |
+---------v---------+   +---------v---------+   +---------v---------+
|  收入管理模块       |   |  支出管理模块       |   |  统计报表模块       |
|  income.h/.cpp    |   |  expense.h/.cpp   |   |  stats.h/.cpp     |
|  葛汉治             |   |  廖凌峰             |   |  王蕾睿             |
+---------+---------+   +---------+---------+   +---------+---------+
          |                       |                       |
          |  读写 data/income.txt  |  读写 data/expense.txt |
          |                       |                       |
          +-----------+-----------+-----------------------+
                      |
             +--------v---------+
             |  公共模块         |
             |  common.h/.cpp   |
             |  输入校验/日期/   |
             |  金额格式/表格/   |
             |  字符串工具       |
             |  王蕾睿           |
             +------------------+
```

### 2.2 数据流

1. 程序启动：`main.cpp` 初始化，确保 `data/` 可用，尝试加载收入和支出数据文件。
2. 用户在主菜单选择功能：
   - 进入收入管理：调用 `incomeMenu()`，增删改查后写回 `data/income.txt`；
   - 进入支出管理：调用 `expenseMenu()`，增删改查后写回 `data/expense.txt`；
   - 进入统计报表：调用 `statsMenu()`，通过收入/支出模块的加载接口读取数据，汇总后在屏幕上显示（可选导出报表文件）。
3. 退出程序：保存/提示保存结果，返回 0。

### 2.3 菜单结构

```text
================ 个人小管家 - 主菜单 ================
1. 收入管理
2. 支出管理
3. 统计报表
4. 帮助 / 关于
0. 退出程序
====================================================
```

收入管理子菜单：

```text
---------------- 收入管理 ----------------
1. 添加收入记录
2. 查询收入记录
3. 修改收入记录
4. 删除收入记录
5. 打印全部收入记录
6. 收入快捷统计（按类别/月份汇总）
0. 返回主菜单
------------------------------------------
```

支出管理子菜单：

```text
---------------- 支出管理 ----------------
1. 添加支出记录
2. 查询支出记录
3. 修改支出记录
4. 删除支出记录
5. 打印全部支出记录
6. 支出预算设置与检查
7. 支出快捷统计（按类别/月份汇总）
0. 返回主菜单
------------------------------------------
```

统计报表子菜单：

```text
---------------- 统计报表 ----------------
1. 收支总览（总收入、总支出、结余、笔数）
2. 按月份统计（指定月份）
3. 按年份统计（指定年份，分月列出）
4. 按类别统计（收入类别 / 支出类别）
5. 月度趋势（最近 N 个月或全部有数据的月份）
6. 单笔金额排行（收入 Top / 支出 Top）
7. 导出报表到 data/report.txt
0. 返回主菜单
------------------------------------------
```

> 以上菜单和编号是基线。成员可以在自己的子菜单内增加选项，只要保留已有功能且不越界修改别人的文件。

---

## 3. 数据设计

### 3.1 记录结构体（定义在 `src/common.h`）

收入记录：

```cpp
struct IncomeRecord {
    int id;                 // 编号，从 1 开始自增
    std::string date;       // 日期，格式 YYYY-MM-DD，例如 2026-12-15
    std::string category;   // 类别：工资/奖金/投资收益/兼职/红包/其他
    double amount;          // 金额，必须大于 0，保留两位小数
    std::string account;    // 入账账户：现金/银行卡/微信/支付宝/其他
    std::string note;       // 备注，可为空，不能包含 '|' 和换行
};
```

支出记录：

```cpp
struct ExpenseRecord {
    int id;                 // 编号，从 1 开始自增
    std::string date;       // 日期，格式 YYYY-MM-DD
    std::string category;   // 类别：餐饮/交通/购物/居住/娱乐/医疗/教育/通讯/其他
    double amount;          // 金额，必须大于 0，保留两位小数
    std::string pay_method; // 支付方式：现金/银行卡/微信/支付宝/其他
    std::string note;       // 备注，可为空，不能包含 '|' 和换行
};
```

### 3.2 文件格式

- 收入数据文件：`data/income.txt`
- 支出数据文件：`data/expense.txt`
- 每行一条记录，字段用英文竖线 `|` 分隔，UTF-8 编码，无表头：

```text
data/income.txt:
1|2026-12-01|工资|8000.00|银行卡|12月工资
2|2026-12-08|兼职|500.00|微信|周末家教

data/expense.txt:
1|2026-12-02|餐饮|35.50|微信|午饭
2|2026-12-03|交通|6.00|支付宝|地铁
```

字段顺序：

- 收入：`id|date|category|amount|account|note`
- 支出：`id|date|category|amount|pay_method|note`

读写规则：

- 文件不存在时视为空数据，第一次保存时创建文件；
- 读取时跳过空行；字段数量不足或无法解析的行跳过并给出提示，不要把程序搞崩；
- 金额写文件时固定两位小数；
- 备注中的 `|` 在输入时替换为空格或其他字符，保证每行始终 6 个字段；
- 自增编号取 `最大 id + 1`；删除记录后不复用已删除的编号；
- 每次增、删、改后立即保存到文件，防止异常退出丢数据。

### 3.3 预算文件（仅支出模块可选）

廖凌峰可为预算功能使用 `data/expense_budget.txt`（属于 `data/expense*` 范围），格式自定，例如每行 `YYYY-MM|预算金额`。不实现预算也不影响基线功能，但建议实现，可以增加功能完整度和代码行数。

---

## 4. 公共接口设计（`src/common.h`）

> `src/common.h` 由王蕾睿维护，其他成员只读引用。成员如果想加公共函数，先在群里说明需求，由王蕾睿统一加入，避免各自改同一个头文件造成冲突。

### 4.1 常量

```cpp
const std::string INCOME_FILE_PATH  = "data/income.txt";
const std::string EXPENSE_FILE_PATH = "data/expense.txt";
const std::string REPORT_FILE_PATH  = "data/report.txt";
```

数据路径一律使用相对路径，禁止写死 `D:\...` 等本机绝对路径。

### 4.2 输入输出与校验工具

```cpp
// 通用工具
std::string trim(const std::string& text);
std::vector<std::string> splitString(const std::string& text, char delimiter);
bool containsText(const std::string& text, const std::string& keyword);
bool fileExists(const std::string& path);

// 日期与金额
bool isValidDate(const std::string& date);      // 校验 YYYY-MM-DD 是否合法（含闰年）
std::string todayString();                      // 返回今天日期 YYYY-MM-DD
std::string formatMoney(double value);          // 输出两位小数字符串
bool parseMoney(const std::string& text, double& value); // 严格解析金额

// 控制台输入
std::string readLine(const std::string& prompt);
std::string readNonEmptyLine(const std::string& prompt);
int readIntInRange(const std::string& prompt, int min_value, int max_value);
double readDoubleInRange(const std::string& prompt, double min_value, double max_value);
bool readConfirm(const std::string& prompt);    // y/n 确认，循环直到输入合法

// 显示辅助
void clearScreen();
void pauseScreen();
void printLine(char symbol, int length);
void printTitle(const std::string& title);
void printPrompt(const std::string& prompt);
```

要求：

- 所有输入函数遇到非法输入（字母、空输入、越界）都要循环提示重新输入，程序不能卡死或直接乱跳；
- `isValidDate` 要检查年份、月份 1-12、每月天数、闰年 2 月 29 天；
- 金额输入检查大于 0、不超过合理上限（例如 1000000000），保留两位小数。

---

## 5. 各模块详细设计

### 5.1 主程序 `src/main.cpp`（王蕾睿）

职责：

- 程序入口 `int main()`，设置控制台编码/标题（可选），初始化数据目录；
- 主循环显示主菜单，读取选择，分发到：
  - `incomeMenu()`（`income.h`）
  - `expenseMenu()`（`expense.h`）
  - `statsMenu()`（`stats.h`）
  - 帮助/关于页面（项目介绍、成员分工、数据文件位置、操作提示）
  - 退出确认，退出前提示数据已实时保存；
- 处理非法菜单输入（通过 `readIntInRange` 循环）；
- 负责整体集成：确保所有模块函数声明和定义一致，编译命令和文档一致。

建议拆分的函数（方便达标）：

- `void showMainMenu();`
- `void showHelp();`
- `bool confirmExit();`
- `void initApplication();`
- `void printWelcome();`

### 5.2 公共模块 `src/common.cpp`（王蕾睿）

实现 `common.h` 中所有函数，建议拆成独立函数逐个实现，不短路、不取巧：

- 字符串处理：`trim`、`splitString`、`containsText`；
- 校验：`isValidDate`（逐项判断）、`parseMoney`（逐字符检查数字和小数点）；
- 输入：`readLine`、`readNonEmptyLine`、`readIntInRange`、`readDoubleInRange`、`readConfirm`，全部用 `while`/`do-while` 循环处理非法输入；
- 格式化：`formatMoney`（用 `iomanip` 或手动处理）；
- 界面：`clearScreen`（`system("cls")`，可按 `#ifdef _WIN32` 兼容）、`pauseScreen`、`printLine`、`printTitle`、`printPrompt`；
- 文件辅助：`fileExists`。

### 5.3 收入管理模块 `src/income.h` / `src/income.cpp`（葛汉治）

头文件对外声明（最终以王蕾睿提交的接口骨架为准）：

```cpp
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
```

功能要求：

1. 加载/保存：
   - 读取 `data/income.txt`，逐行解析，出错行给出提示；
   - 保存时逐条写出，金额两位小数；
2. 添加收入：
   - 自动生成 id；
   - 输入日期（默认今天或手动输入，校验合法性）、类别（可列出选项）、金额、入账账户、备注；
   - 输入过程用循环保证合法，确认后追加并保存；
3. 查询收入：
   - 查询子菜单：按编号、按日期、按月份、按类别、按金额区间、按备注关键字、组合条件（日期+类别等）；
   - 无结果时明确提示“未找到符合条件的收入记录”；
   - 结果用表格打印；
4. 修改收入：
   - 输入要修改的编号，找不到则提示；
   - 可逐项修改日期/类别/金额/账户/备注，每项支持“直接回车保留原值”；
   - 修改后保存；
5. 删除收入：
   - 按编号删除，显示记录内容，二次确认 `y/n`，确认后删除并保存；
   - 可额外提供“按月份批量删除”等选项（自选）；
6. 打印全部收入：
   - 表格列出：编号、日期、类别、金额、账户、备注；
   - 支持排序子选项：按编号、按日期先后、按金额高低、按类别；
   - 空数据时提示“暂无收入记录”；
7. 收入快捷统计：
   - 按类别汇总金额与笔数；
   - 按月份汇总金额与笔数；
   - 总收入、平均每笔金额、最大/最小单笔金额；
8. 其他发挥：收入来源管理、导出 `data/income_export.txt`、按账户汇总等，放在自己文件范围内自行决定。

### 5.4 支出管理模块 `src/expense.h` / `src/expense.cpp`（廖凌峰）

头文件对外声明（与收入模块对称）：

```cpp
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
```

功能要求：

1. 加载/保存：读写 `data/expense.txt`，规则同收入模块；
2. 添加支出：
   - 字段：日期、类别、金额、支付方式、备注；校验规则同收入；
3. 查询支出：
   - 按编号、按日期、按月份、按类别、按金额区间、按支付方式、按备注关键字、组合条件；
   - 结果表格输出；
4. 修改支出：按编号查找，逐项修改，回车保留原值，保存；
5. 删除支出：按编号删除，显示后二次确认；可自选按月份批量删除；
6. 打印全部支出：
   - 表格列出：编号、日期、类别、金额、支付方式、备注；
   - 支持排序：按编号、按日期、按金额、按类别；
7. 支出预算设置与检查（建议实现，扩展空间大）：
   - 为某个年月设置预算，保存在 `data/expense_budget.txt`；
   - 查看某月已支出、预算、剩余、是否超支并给出提示（超支显示警告文字）；
   - 可列出所有已设置预算的月份；
8. 支出快捷统计：
   - 按类别汇总、按月份汇总、按支付方式汇总；
   - 总支出、平均每笔、最大/最小单笔；
9. 其他发挥：超支提醒、分类排行、按支付方式占比等。

### 5.5 统计报表模块 `src/stats.h` / `src/stats.cpp`（王蕾睿）

头文件对外声明：

```cpp
#ifndef STATS_H
#define STATS_H
#include "common.h"
#include "income.h"
#include "expense.h"

void statsMenu();
void showSummary();
void showMonthStats();
void showYearStats();
void showCategoryStats();
void showTrendStats();
void showTopStats();
void exportReport();
#endif
```

功能要求：

1. 收支总览：总收入、总支出、结余、收入笔数、支出笔数、平均每笔收入/支出、最大单笔收入/支出；
2. 按月份统计：输入 `YYYY-MM`，显示该月收入合计、支出合计、结余、收入/支出明细笔数、该月类别汇总；
3. 按年份统计：输入 `YYYY`，列出 1-12 月每月的收入、支出、结余，以及全年合计；
4. 按类别统计：
   - 收入按类别汇总金额、笔数、占比；
   - 支出按类别汇总金额、笔数、占比；
   - 按金额从高到低排序展示；
5. 月度趋势：统计有数据的月份，按月份先后列出收入、支出、结余，可计算环比增减；
6. 单笔排行：收入金额最高前 N 笔、支出金额最高前 N 笔，输入 N；
7. 导出报表：把总览、月份统计、类别统计等写入 `data/report.txt`（UTF-8），提示导出路径；
8. 实现方式：以上每一项都写成独立函数，内部用显式循环遍历 `std::vector` 逐条筛选、累加，允许重复写多套类似循环，不需要抽象成通用框架。

---

## 6. 分工总表

| 成员 | 角色 | 负责文件 | 核心任务 | 扩展发挥（可选） |
| --- | --- | --- | --- | --- |
| 王蕾睿 | 集成负责人 | `src/main.cpp`、`src/common.h`、`src/common.cpp`、`src/stats.h`、`src/stats.cpp`、`README.md`、`README.en.md`、`AGENTS.md`、`docs/**`、`.gitignore` | 接口骨架、主菜单、公共校验工具、全部统计报表、整体集成与文档 | 帮助页面、报表导出格式、启动欢迎界面、数据目录初始化 |
| 葛汉治 | 收入管理模块 | `src/income.h`、`src/income.cpp`、`data/income*` | 收入增删改查、多条件查询、排序打印、收入快捷统计、文件读写 | 收入来源/账户汇总、导出、按月份批量删除、常用类别 |
| 廖凌峰 | 支出管理模块 | `src/expense.h`、`src/expense.cpp`、`data/expense*` | 支出增删改查、多条件查询、排序打印、支出快捷统计、文件读写 | 支出预算与超支提醒、支付方式占比、分类排行 |

协作约定：

- 只改自己负责的文件；需要改别人的文件或 `src/common.h` 时，先说明并取得对方/王蕾睿确认；
- 公共接口以 `src/common.h` 和各模块 `.h` 为准，接口变更必须全员同步并重新编译；
- 可以增加自己范围内的功能，但基线功能必须全部可用；
- 新增文件前先在群里说明文件名和用途，数据文件只放在 `data/` 且使用自己的前缀；
- 不确定的地方先问，不要猜。

---

## 7. 开发顺序与里程碑

### 阶段一：接口骨架（王蕾睿先做）

1. 创建 `src/common.h`、`src/income.h`、`src/expense.h`、`src/stats.h`；
2. 创建 `src/common.cpp`、`src/main.cpp`、`src/stats.cpp`，以及收入/支出模块的最小可编译占位实现（占位实现由各模块负责人接手完善，或先由王蕾睿提交骨架后各自实现）；
3. 确保以下命令能编译通过：

```bash
mkdir -p build
g++ -std=c++11 -O2 -Wall src/main.cpp src/common.cpp src/income.cpp src/expense.cpp src/stats.cpp -o build/personal_butler.exe
```

4. 提交一次“骨架”提交，通知葛汉治、廖凌峰开始并行开发。

### 阶段二：并行开发

- 王蕾睿：完善 `common.cpp`、`main.cpp`、`stats.cpp`；
- 葛汉治：实现 `income.cpp` 全部基线功能；
- 廖凌峰：实现 `expense.cpp` 全部基线功能；
- 各自本地编译通过、自己用测试数据跑过增删改查后，再提交到 Gitee。

### 阶段三：集成联调

1. 拉取最新代码后全量编译（`-Wall` 尽量无警告）；
2. 按第 8 节测试清单逐项走一遍；
3. 修复接口不一致、数据格式不一致、中文乱码、菜单跳转等问题；
4. 统计每人的有效代码行数，不足 1500 行的继续在自己文件内补充真实功能或展开实现。

### 阶段四：收尾

- 清理 `build/`、`*.exe`、`*.o`、临时数据和测试残留；
- 删除不再需要的 `.gitkeep`（目录已有实际文件后）；
- 更新 README / docs 与实现一致；
- 最终验收测试，提交最终版本。

---

## 8. 测试与验收清单

基础环境：

- [ ] 使用统一编译命令编译通过，无错误；
- [ ] `-Wall` 下无明显警告（能修尽修）；
- [ ] 程序编码 UTF-8，中文菜单和提示显示正常，无乱码；
- [ ] 程序内所有数据路径为相对路径（`data/...`）。

数据文件：

- [ ] `data/` 初始没有文件时，程序正常进入菜单、正常添加记录并自动创建文件；
- [ ] 添加记录后退出程序，重新启动数据仍然存在；
- [ ] `data/income.txt`、`data/expense.txt` 格式为竖线分隔 6 字段，金额两位小数；
- [ ] 文件里混入空行或损坏行时程序不崩溃。

收入模块：

- [ ] 添加收入：合法输入成功，非法日期/金额/空必填项被要求重新输入；
- [ ] 查询收入：按编号、日期、月份、类别、金额区间、关键字都能查到正确结果，无结果有提示；
- [ ] 修改收入：能找到并修改，直接回车保留原值；
- [ ] 删除收入：二次确认后删除，取消则不删除；
- [ ] 打印收入：表格对齐、排序正确、空数据有提示；
- [ ] 收入快捷统计数字正确。

支出模块：

- [ ] 添加、查询、修改、删除、打印支出全部通过，规则与收入对称；
- [ ] 支出预算设置、查看、超支提醒（如实现）正确；
- [ ] 支出快捷统计数字正确。

统计模块：

- [ ] 总览的收入、支出、结余与手算一致；
- [ ] 按月份、按年份统计正确（跨年、无数据月份正常显示 0）；
- [ ] 按类别统计金额、笔数、占比正确且排序正确；
- [ ] 趋势与排行正确；
- [ ] 导出报表文件内容完整可读。

主程序：

- [ ] 主菜单各选项都能进入和返回，0 正常退出；
- [ ] 非法菜单输入不会崩溃或死循环；
- [ ] 帮助页面内容正确。

协作与仓库：

- [ ] 每位成员有效代码 ≥ 1500 行；
- [ ] 只提交了自己负责的文件，无编译产物、临时文件、日志；
- [ ] 提交信息符合 `模块: 内容` 格式，例如 `income: 实现收入增删改查`；
- [ ] push 前按 `docs/ENGINEERING.md` 完成 fetch、status、pull --rebase（如需要）、重新编译测试、push。

---

## 9. 常见问题约定

1. **中文乱码怎么办？**
   - 源码文件和终端都使用 UTF-8；VS Code 右下角确认编码为 UTF-8；
   - 源代码文件不要保存为 GBK；编译器命令不需要额外 `-fexec-charset`，保持 UTF-8 即可。
2. **`data/income.txt` 和 `data/expense.txt` 要不要提交？**
   - 运行产生的测试数据提交前删除；如确实需要样例数据，保持很小并在文档说明。不要提交大量测试垃圾。
3. **修改了公共头文件怎么办？**
   - 必须通知全员，所有人重新拉取并重新编译；不能只在自己电脑上能编过。
4. **两个人同时改了同一个文件怎么办？**
   - 正常情况下不会发生（各自文件范围不重叠）；如发生冲突，按 `docs/ENGINEERING.md` 第 2.5 节处理，不要强推。
5. **功能太多做不完怎么办？**
   - 优先保证基线功能和稳定性；扩展功能（预算、导出、排行等）可以在基线完成后继续加，也可用于补足代码行数。
