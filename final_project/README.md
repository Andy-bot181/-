# 个人小管家——家庭收支管理系统（课程设计提交）

本目录为《高级语言程序设计》课程设计作业提交，包含实验报告与完整可编译项目源码。

## 提交内容

| 路径 | 说明 |
| --- | --- |
| `个人小管家实验报告-廖凌峰-2026302192006.docx` | Word 实验报告（姓名：廖凌峰，学号：2026302192006，人工智能学院，武汉大学） |
| `src/` | 项目全部 C++11 源码 |
| `docs/DESIGN.md`、`docs/ENGINEERING.md` | 原项目设计文档与工程规范 |
| `docs/PROJECT_README.md` | 原项目 README 说明 |
| `data/.gitkeep` | 运行数据目录占位；程序首次运行时会自动在 `data/` 下生成数据文件 |
| `.gitignore` | 忽略编译产物与临时文件 |

## 项目模块与分工

| 成员 | 负责模块 | 主要文件 |
| --- | --- | --- |
| 王蕾睿 | 主程序、公共模块、统计报表、集成 | `src/main.cpp`、`src/common.h`、`src/common.cpp`、`src/stats.h`、`src/stats.cpp` |
| 葛汉治 | 收入管理模块 | `src/income.h`、`src/income.cpp` |
| 廖凌峰 | 支出管理模块（本报告重点） | `src/expense.h`、`src/expense.cpp` |

## 编译与运行

在项目根目录中执行（Windows 下使用 MinGW-w64 g++；如已安装 Git Bash，可使用 `mkdir -p build`）：

```bash
mkdir -p build
g++ -std=c++11 -O2 -Wall src/main.cpp src/common.cpp src/income.cpp src/expense.cpp src/stats.cpp -o build/personal_butler.exe
./build/personal_butler.exe
```

Windows PowerShell 中也可以使用：

```powershell
New-Item -ItemType Directory -Force build | Out-Null
g++ -std=c++11 -O2 -Wall src/main.cpp src/common.cpp src/income.cpp src/expense.cpp src/stats.cpp -o build/personal_butler.exe
.\build\personal_butler.exe
```

编译产物位于 `build/`，属于临时文件，不需要提交。

## 功能概述

- 支出管理：添加、8 种方式查询、修改、单条或按月批量删除、4 种排序打印；
- 月度预算：设置/覆盖、查看执行情况、列出、删除预算，添加或修改支出后超支提醒；
- 快捷统计：支出总览、按类别/月份/支付方式汇总、类别排行、支付方式占比；
- 数据导出：将支出清单导出到 `data/expense_export.txt`；
- 数据保护：支持 UTF-8 BOM 文件读取，写回前检测原文件中的坏行，发现坏行时拒绝覆盖写入，避免数据丢失。

运行后数据文件位于 `data/`：`expense.txt`（支出记录）、`expense_budget.txt`（月度预算）、`expense_export.txt`（导出清单）；收入与统计模块会使用同目录下的其他数据文件。

## 实验报告说明

实验报告以支出管理模块为重点，同时介绍了整个个人小管家项目的架构、模块分工、数据存储、测试用例与运行结果；报告附录包含编译运行说明与源码文件清单。测试使用临时副本目录执行，未在提交目录中保留测试数据或编译产物。
