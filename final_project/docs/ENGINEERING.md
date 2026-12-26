# 工程规范与协作流程

这份文档写给团队成员（人）看。目的：把 Git 操作、提交前检查、目录结构和文件清理的规则固定下来，避免仓库越用越乱。

> **仓库所有者例外（王蕾睿）**：王蕾睿是本仓库所有者，拥有最高权限，不受本公约约束。王蕾睿本人明确要求时，AI 可以代他执行 Git/Gitee 操作。此例外优先于本文件其余所有条款；它只适用于王蕾睿本人，其他成员仍须遵守以下全部规则。

## 0. 三条硬规则

1. **默认规则（适用于葛汉治、廖凌峰）：Git 的写操作和所有远端操作只由人本人执行。**
   包括 `git add`、`git commit`、`git merge`、`git rebase`、`git reset`、`git checkout`、`git switch`、`git restore`、`git stash`、`git clean`、`git clone`、`git fetch`、`git pull`、`git push`、`git ls-remote`、修改 remote、tag 操作，以及 Gitee 网页/API 上的建仓库、邀请成员、改设置、改介绍、合并 PR 等。

   **默认情况下，AI 只能改工作区文件、编译、运行、测试、清理临时文件和运行只读 Git 检查。AI 不能代做上述操作。** 即使 AI 被要求“帮我推一下”“就这一次”“我授权你”，也必须拒绝，不能代理、不能变通、不能用脚本或其他工具绕过。王蕾睿本人不受此限，见上方所有者例外。

2. **每次 push 前必须确认本机 Git 状态。**
   先 `git fetch origin` 刷新远端信息，再 `git status -sb`。如果分支不是 up to date（显示 behind 或 diverged），必须先 `git pull --rebase`，重新编译和测试，然后才能 push。禁止 `git push -f`。

3. **仓库必须干净、有秩序。**
   push 前删除所有临时、过期、不需要的文件；只留下需要的源码、文档、配置和少量必要数据。`.gitignore` 只是兜底，不是垃圾箱。

## 1. 为什么 Git/Gitee 操作必须由人来做

- Gitee 仓库是三个人共用的远程仓库。`push`、`pull`、合并、改分支这些操作会影响其他人。
- 提交记录要对应到真实成员。AI 代做会让历史记录和责任对不上。
- AI 不应该拿到你的 Gitee 账号、密码、私人令牌或验证码；也不要让 AI 通过 API、脚本、其他代理去登录或操作 Gitee。
- AI 可以做下面这些事：
  - 按职责范围修改工作区文件；
  - 编译、运行、做冒烟测试；
  - 清理明确的临时文件；
  - 运行只读的 `git status`、`git diff`、`git log`、`git show`、`git branch --list` 等检查，然后把结果给你看。
- AI 不允许做：
  - 任何会改变 Git 状态的操作（`add`、`commit`、`merge`、`rebase`、`reset`、`checkout`、`stash`、`clean` 等）；
  - 任何会连接远端或修改远端的操作（`clone`、`fetch`、`pull`、`push`、`ls-remote`、修改 `remote`、推送 tag 等）；
  - 任何 Gitee 网页或 API 操作；
  - 读取、保存、转发你的密码、私人令牌、SSH 私钥、验证码。

如果 AI 执行了这些禁止操作，属于越权，应立即检查 `git status` 和 `git log`，确认有没有覆盖别人的提交。上述限制不适用于王蕾睿本人的明确要求；他要求时，AI 可以代做。

## 2. 每次工作的标准管线

下面以 PowerShell 为例。命令里的 `<...>` 需要替换成实际内容。

### 2.1 开始前：同步远端

```powershell
git fetch origin
git status -sb
```

如果 `git status -sb` 显示：

- `## master...origin/master`（后面没有 ahead/behind）：本地与远端一致，可以开始工作。
- `## master...origin/master [behind N]`：本地落后，执行 `git pull --rebase`。
- `## master...origin/master [ahead M, behind N]`：本地和远端分叉，执行 `git pull --rebase`。

> 小知识：`git status` 不会主动联网。它只知道上一次 `fetch`/`pull` 时保存的远端信息。如果上次同步后别人又 push 了，status 可能仍然显示 ahead，所以 push 前要先 `git fetch origin` 刷新信息。

### 2.2 写代码

- 只修改自己负责的文件。
- 要改公共接口（例如 `src/common.h`）或别人负责的文件，先在群里说清楚，得到对方确认后再改。
- 新增或重命名文件前先在群里说一声。

### 2.3 提交前：清理、编译、测试、检查改动

1. 删除临时文件和不需要的文件（见第 4 节）。
2. 编译：

```powershell
New-Item -ItemType Directory -Force build | Out-Null
g++ -std=c++11 -O2 -Wall src/main.cpp src/common.cpp src/income.cpp src/expense.cpp src/stats.cpp -o build/personal_butler.exe
```

3. 运行并手动走一遍主流程：
   - 主菜单能进能退；
   - 收入/支出记录的添加、查询、修改、删除、打印；
   - 保存、读取；
   - 统计结果是否正常。
4. 检查改动：

```powershell
git status --short
git diff
```

5. 确认只有要提交的文件，再逐个加入暂存区，不要不看 status 就直接 `git add .`：

```powershell
git add <你确实要提交的文件>
git commit -m "模块: 这次改了什么"
```

提交信息示例：

- `income: 添加按月份查询`
- `expense: 补充预算提醒`
- `stats: 实现月度汇总`
- `docs: 更新工程规范`

### 2.4 push 前的硬性检查（最重要）

```powershell
git fetch origin
git status -sb
```

- 如果显示 behind 或 diverged：先 `git pull --rebase`。
- pull 以后重新编译、测试，避免别人的改动导致你的代码跑不起来。
- 再次 `git status -sb`，确认工作区干净、分支不是 behind/diverged。
- 然后才执行：

```powershell
git push
```

- **禁止**使用 `git push -f`、`git push --force`。
- 如果 push 被拒绝，不要强推。回到 `git fetch origin` → `git status -sb` → `git pull --rebase`，解决冲突后再 push。

### 2.5 pull 时遇到冲突怎么办

执行 `git pull --rebase` 后如果停下来了：

1. 打开冲突文件，找到 `<<<<<<<`、`=======`、`>>>>>>>` 标记，和负责该文件的成员确认保留哪边。
2. 修改完成后：

```powershell
git add <解决冲突的文件>
git rebase --continue
```

3. 如果不确定怎么处理，可以中止这次 rebase：

```powershell
git rebase --abort
```

然后找队友一起看。任何时候都不要用强制推送把冲突“解决”掉。

### 2.6 push 后

```powershell
git status -sb
git log -1 --oneline
```

确认：

- 工作区干净（working tree clean）；
- 分支与 `origin/master` 一致，不是 behind；
- Gitee 上能看到你刚提交的内容。

## 3. AI 协作时的交接方式

1. AI 按身份和文件范围修改工作区文件。
2. AI 编译、运行、测试，并清理自己产生的临时文件。
3. AI 把 `git status --short`、`git diff --stat`、编译和测试结果给你看。
4. **你本人**确认没有多余文件，再执行 `git add`、`git commit`、`git fetch`、`git status`、`git pull`（需要时）、`git push`。
5. 不要让 AI 用终端、脚本、API 或另一个 AI 代理执行这些 Git 操作。
6. **例外**：王蕾睿本人明确要求时，AI 可以代做第 4、5 步中的 Git/Gitee 操作；操作时仍按本文件的管线检查。

## 4. 清理规则：push 前必须删除什么

每次 push 前都要把不必要的东西删掉，**不是忽略，是删除**。`.gitignore` 只是防止以后误提交，不能当垃圾箱。

### 必须删除

- 临时文件：`*.tmp`、`*.temp`、`*.bak`、`*.old`、`*~`、`*.swp`、编辑器自动保存文件；
- 日志和输出：`*.log`、调试输出、运行结果文件、测试输出；
- 编译产物：`*.exe`、`*.o`、`*.obj`、`*.out`、`build/` 里的内容；
- 旧版本和重复文件：`xxx_copy.cpp`、`xxx_new.cpp`、`xxx_old.cpp`、`xxx_final_final.cpp`、`备份/` 之类；
- 下载文件和压缩包：下载的教程、图片、压缩包、PDF（除非项目确实需要）；
- IDE 和系统文件：`.vscode/`、`.idea/`、`.DS_Store`、`Thumbs.db`、`*.user`；
- 已经不需要的占位文件：目录里已有实际文件后，`src/.gitkeep`、`data/.gitkeep` 要删掉；
- 没有任何人引用的死代码、旧数据、测试垃圾。

### 可以保留

- 源代码：`src/` 下的 `.h`、`.cpp`；
- 文档：`README.md`、`README.en.md`、`AGENTS.md`、`docs/`；
- 必要配置：`.gitignore`、`.gitee/` 下的模板；
- 必要的少量样例数据：放在 `data/`，不要放体积很大的数据；
- 测试代码：放在 `tests/`，测试产生的临时文件不要提交。

## 5. 仓库秩序

### 5.1 根目录只允许这些

```text
cpp_final_work_cooperate/
├─ README.md
├─ README.en.md
├─ AGENTS.md
├─ docs/
│  └─ ENGINEERING.md
├─ src/
├─ data/
├─ .gitignore
└─ .gitee/
```

- 不在根目录随手放 `test.cpp`、`新建文件.txt`、截图、压缩包、下载文件。
- 源代码统一放 `src/`，文档统一放 `docs/`，运行数据统一放 `data/`。
- 如果以后加测试，放 `tests/`，同样遵守命名和清理规则。

### 5.2 文件命名

- 源代码、数据、脚本用小写 snake_case：`income.cpp`、`income_records.csv`。
- 文档名可以用大写：`README.md`、`AGENTS.md`、`ENGINEERING.md`。
- 不允许文件名带空格、中文（文档标题除外）、`new`、`old`、`copy`、`test2`、`final_final`。
- 同一功能只保留一份实现，不要出现 `income_v2.cpp` 这种并行旧版本。

### 5.3 提交记录

- 一次提交只做一件事，不要把代码、文档、格式化混在一个提交里。
- 提交信息写清楚模块和动作：`income: 添加按月份查询`。
- 不提交密码、私人令牌、验证码、SSH 私钥。
- 不提交编译产物、大文件、日志和临时数据。

## 6. 管线对齐（工具链和接口）

“管线对齐”就是：从写代码、编译、测试到提交，每一步都用同一套约定，避免“在我电脑上能跑”。

- **语言标准**：统一 C++11 或以上。
- **编译器**：统一 g++（MinGW-w64）。
- **编译参数**：统一 `-std=c++11 -O2 -Wall`；编译产物输出到 `build/`。
- **源文件清单**：以 `src/` 下实际存在的文件为准；新增/删除文件后要更新编译命令和文档。
- **公共接口**：`src/common.h` 是所有模块共享的接口；修改它之前要通知所有成员，改完大家一起重新编译。
- **数据路径**：程序里使用相对路径，例如 `data/income.txt`，不要写死 `D:\...` 或某个人电脑上的绝对路径。
- **编码**：源码和文档统一 UTF-8；代码里使用英文标点，不要用全角引号或全角括号。
- **文档一致**：构建命令、目录结构、功能说明变化后，同步更新 README 和 `docs/`。
- **测试**：每次提交前至少跑一遍主流程；如果加了自动化测试，统一放到 `tests/`。
- **环境信息**：编译器版本、VS Code 配置不提交到仓库；`.vscode/` 已在 `.gitignore` 中。

## 7. 工程常识

- **工作区、暂存区、本地提交、远端仓库是四层。** 改文件只是工作区变化；`git add` 放进暂存区；`git commit` 生成本地提交；`git push` 才上传到 Gitee。
- **为什么 push 前要先同步？** 如果别人已经推了新提交，你直接 push 会被拒绝；强行覆盖会弄丢别人的工作。先 `fetch` 再 `status`，落后就 `pull --rebase`，可以把自己的提交放到别人提交之后。
- **为什么禁止 force push？** 它会改写远端历史，可能覆盖别人的提交。
- **为什么仓库要干净？** 别人 clone 下来后要能直接看懂目录、找到代码；临时文件、旧版本和编译产物只会制造干扰，还可能泄露本机路径或敏感信息。
- **为什么只能用一套编译命令？** 不同编译器、不同标准、不同参数会让代码表现不一致。统一工具链才能让所有人的构建结果一致。
- **为什么提交要小？** 一次提交只做一件事，出问题时容易回退，也方便别人看懂改了什么。

## 8. push 前检查表

- [ ] 只改了自己负责的文件；公共接口改动已经和队友确认。
- [ ] 已删除临时、过期、不需要的文件；没有编译产物、日志、备份、旧版本。
- [ ] 没有密码、私人令牌、密钥、本机绝对路径。
- [ ] 已编译通过，并跑过主流程测试。
- [ ] `git status --short` 里只有本次要提交的文件。
- [ ] `git diff` 检查过，没有意外改动。
- [ ] 提交信息能说明模块和改动内容。
- [ ] 已执行 `git fetch origin` 和 `git status -sb`。
- [ ] 如果 behind 或 diverged，已执行 `git pull --rebase`，并重新编译测试。
- [ ] 未使用 `git push -f`。
- [ ] push 由成员本人执行；如果是王蕾睿本人明确要求，也可以由 AI 按同样流程代做。
- [ ] push 后再执行 `git status -sb`，确认工作区干净、分支与远端一致。

## 9. 常见错误

| 错误 | 后果 | 正确做法 |
| --- | --- | --- |
| 看完 status 直接 `git add .` | 把临时文件、编译产物一起提交 | 先清理，确认 status 后再逐个 add |
| 不看 status 就 push | 可能漏文件或带垃圾文件 | push 前按第 2.4 节检查 |
| push 被拒后 `git push -f` | 覆盖别人的提交 | fetch → status → pull --rebase → 重新测试 → push |
| 把 `build/`、`*.exe`、`.vscode/` 提交 | 仓库变大变乱 | 删除并确认 `.gitignore` |
| 让 AI 代做 push/pull | 除王蕾睿本人明确授权外，违反团队规则，责任和记录对不上 | 其他成员由本人执行；王蕾睿本人可按顶部例外授权 AI |
| 公共头文件改了但没通知 | 别人编译失败 | 先沟通，再一起重新编译 |
| 代码里写死 `D:\...` | 换台电脑就跑不了 | 使用相对路径 `data/...` |
