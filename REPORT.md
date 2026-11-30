# 课程设计报告：基于 C++ 面向对象的扑克牌魔术系统

## 目录

1. 项目背景与设计目的
2. 系统需求分析
3. 类的设计与实现
4. 核心算法
5. 运算符重载与多态的实现
6. 动态内存管理
7. 测试结果
8. 项目不足与改进方向
9. 附 A：完整源代码（33 个源文件全文，按文件逐个，未省略）

---

## 1. 项目背景与设计目的

### 1.1 项目背景

扑克牌"21 张牌魔术"是一个经典的数学魔术：魔术师将 21 张牌分成三列，观众默记一张牌并告知其所在列，魔术师通过三次"识别—整理—重发"操作，最终总能准确揭示观众所记的牌。其背后的原理是三进制位置编码，而非随机猜测。

本项目以一个控制台程序完整复现该魔术，并以此为载体，综合应用 C++ 面向对象程序设计的各项核心知识。

### 1.2 设计目的

- 掌握类与对象、封装、继承、多态的面向对象思想。
- 熟练使用动态内存管理（`new` / `delete`），正确实现深拷贝，避免浅拷贝与重复释放。
- 掌握运算符重载，使类用法自然、语义清晰。
- 使用文件读写实现游戏存档、排行榜与过程回放。
- 使用异常处理增强程序健壮性。
- 通过数学推导将固定的"21 张牌"推广到 15 / 21 / 27 张，理解算法本质。
- 培养模块化设计能力与规范化编码习惯。

---

## 2. 系统需求分析

### 2.1 功能需求

| 模块 | 需求 |
|---|---|
| 控制台界面 | 友好菜单，显示牌堆、当前轮数，引导选牌/选列/整理/揭示 |
| 牌堆初始化 | 随机生成不重复的 21（或 15/27）张牌；数字牌与标准扑克牌两种表示 |
| 经典魔术 | 三轮选列整理，最后一轮自动揭示目标牌，保证必中 |
| 迫牌魔术 | 观众任点一张牌，程序三轮自动迫位到 (N-1)/2 |
| 运算符重载 | `<<` 输出牌堆、`>>` 读入列号（非法输入循环重输）、`+`/`*`/`+=` 牌堆运算 |
| 动态内存 | `Card**` 动态数组，析构/拷贝构造/赋值运算符完整实现 |
| 存档系统 | 保存玩家、牌堆、魔术类型、轮数、进度（含迫牌目标牌号）；多玩家独立存档；暂停 P / 恢复 R / 保存 S（每轮均可暂停） |
| 多态设计 | `MagicTrick` 抽象基类 + `ClassicTrick` / `ForcedCardTrick` 派生类，基类指针调度 |
| 参数设置 | 15/21/27 张牌规模选择，数字牌/扑克牌两种牌面，隐藏牌面模式，动画/颜色/音效开关 |
| 计分系统 | 口径为**累计分**：观众模式（+10/-5，连续猜中统计）、魔术师模式（按用时计分），同一玩家同一模式的分数跨局、跨会话续算 |
| 排行榜 | 按累计分保存姓名与分数，自动排序，屏幕显示前 10 名，持久化，顶部标出历史最高累计；文件保留全部条目（否则被挤出前 10 的玩家会丢累计）；魔术师条目另存最快用时并跨会话保留 |
| 控制台美化 | 花色颜色、发牌逐张动画、揭晓提示、`PlaySound` 播放的 WAV 音效（首次运行自动合成 `sounds/`） |
| 异常处理 | `bad_alloc`、`ios_base::failure`、非法输入、损坏存档友好提示 |
| 拓展功能 | 魔术过程录制与回放 |

### 2.2 非功能需求

- 标准 C++11 或以上，可在 Visual Studio / Dev-C++ / VS Code 编译运行。
- 模块化设计，职责清晰，`main()` 仅作入口。
- 代码包含适当中文注释，关键算法可测试。

---

## 3. 类的设计与实现

### 3.1 类总览

| 类 | 职责 |
|---|---|
| `Card` | 表示一张牌：唯一编号、花色、点数、显示模式；`toString()` 生成牌面文字 |
| `Deck` | 牌堆：`Card**` 动态数组，洗牌、发牌、收牌、运算符重载 |
| `MagicContext` | 魔术上下文：牌堆、玩家、轮数、显示/动画/颜色/音效/计分状态、录制器指针 |
| `MagicTrick` | 抽象基类：纯虚函数 `play()` 与 `name()`，虚析构 |
| `ClassicTrick` | 经典 N 张牌魔术实现 |
| `ForcedCardTrick` | 迫牌魔术实现 |
| `SaveManager` | 存档持久化：多玩家独立文件（文件名走 `SafeFileName`）、损坏检测 |
| `CardCodec` | 牌的文本编解码：`.sav` 与 `.rpl` 共用一套语法与校验，只差分隔符 |
| `SafeFileName` | 玩家名 ↔ 文件名的唯一实现：按字节百分号编码，中文名不会互相覆盖 |
| `GameSettings` | 参数设置：牌堆规模合法性、目标位纯函数 |
| `ScoreManager` | 计分规则与排行榜持久化；`bestScoreFor` / `bestSecondsFor` 提供"该玩家该模式的历史累计分 / 最快用时"，供开局续算 |
| `ConsoleUtil` | 控制台美化：花色颜色、动画、延时、高亮、音效 |
| `TableView` | 三列牌面渲染：魔术进行中与回放共用，支持隐藏牌面/着色/动画 |
| `RoundLoop` | 三轮回合骨架：发牌 → 显示 → 取列 → 收牌 → 录音 → 音效 → 提示 |
| `Answer` | 一次提问的三种结局：拿到值 / 暂停 / 输入结束（不可混淆） |
| `Prompt` | 交互提问的唯一入口：P 暂停、空行继续、非法重问、流结束单独报告 |
| `ColumnChooser` | 抽象基类：每轮由谁决定"选哪一列"，由魔术派生类提供具体策略 |
| `ReplayRecorder` / `ReplayManager` | 魔术过程录制与回放 |
| `Game` | 主控：菜单、多态调度、暂停恢复、各模块集成 |

### 3.2 继承关系

```
MagicTrick (抽象基类，虚析构)
├── ClassicTrick
└── ForcedCardTrick

ColumnChooser (抽象基类，选列策略)
├── AudienceChooser   （ClassicTrick 内部：读观众选的 1/2/3）
└── ForceChooser      （ForcedCardTrick 内部：定位目标牌所在列）
```

`Game` 通过 `std::unique_ptr<MagicTrick>` 持有基类指针，运行时选择具体子类，通过虚函数 `play()` 调用，实现多态。两个魔术都只负责"选列策略"与揭晓文案，三轮骨架统一由 `RoundLoop` 承担。

### 3.3 关键类说明

**Card**：数据成员 `number_`（唯一编号）、`suit_`（花色 0~3）、`rank_`（点数 1~13）、`mode_`（显示模式）全部 private。`==`/`!=` 按唯一编号比较，保证任意两张牌可判定异同。

**Deck**：核心是 `Card** cards_` 动态指针数组，每个元素指向独立的 `Card` 对象。`initNumbers(n)` 生成 1~n 的唯一编号并洗牌；`initPoker(n)` 从 52 张标准牌中随机抽 n 张。`dealIntoColumns` 按 `i % 3` 发到三列；`collectColumns` 按 left→middle→right 顺序收牌。

**RoundLoop / ColumnChooser**：三轮回合骨架（发牌、显示、取列、收牌、录音、音效、整理提示）只在 `RoundLoop` 里实现一次。两个魔术通过 `ColumnChooser` 的派生类提供"这一轮选哪一列"：`AudienceChooser` 读观众输入，`ForceChooser` 自动定位目标牌。`RoundLoop` 接受输出流参数，测试可用 `ostringstream` 驱动三轮并逐位比对牌序。

**TableView**：三列牌面渲染原本在经典魔术、迫牌魔术、回放中各写一份，现统一到 `TableView`；隐藏牌面、花色着色、逐张动画由 `TableViewOptions` 控制，回放复用同一实现。

**MagicContext**：作为"数据总线"，在魔术执行中携带所有状态。阶段四新增 `recorder` 指针，用于可选录制。

---

## 4. 核心算法

### 4.1 21 张牌魔术的数学模型

设牌堆共 N 张（N 为 3 的倍数），每列 `m = N/3` 张。按行发牌时，位置 `p`（0 基）的牌进入第 `p mod 3` 列，在该列中的位置为 `floor(p/3)`。观众选中的列放到中间后收牌，新位置为：

```
f(p) = m + floor(p / 3)
```

三轮操作即对该映射迭代三次。目标牌无论初始位置如何，三轮后都会收敛到不动点 `p*`，满足：

```
p* = m + floor(p* / 3)
```

对 `N = 3m`，可验证 `p* = (N-1)/2`：

- N=21，m=7：p*=10（第 11 张）
- N=15，m=5：p*=7（第 8 张）
- N=27，m=9：p*=13（第 14 张）

**该结论由纯函数 `GameSettings::targetIndexFor(n)` 计算**，不再硬编码第 11 张，从而支持任意合法规模。

### 4.2 迫牌算法

迫牌魔术要求：观众在屏幕上任意点中一张牌，此后无论牌堆怎么重排，这张牌最后都停在 `(N-1)/2` 位。

实现要点：每轮发牌后由程序自动定位"含目标牌的那一列"，把这一列夹到另外两列中间收牌；观众只在第一轮点牌，后续不再参与选择。位置映射 `p → m + floor(p/3)` 的迭代对任意 `p` 都在三步内收敛到不动点 `(N-1)/2`，因此三轮必然到位。

> 关键修正：早期版本为了让一个"预先写死的牌号"到位，会在收牌前把锁定牌与所选列的中间牌**暗中交换**。结果是程序揭晓的牌与屏幕上展示的牌面不一致——观众按看到的牌推算出的是另一张，等于在牌面已经公布的情况下偷换牌。现在改成不含任何暗换的"自动迫位"：展示的牌面就是实际被收走的牌面，揭晓结果可由观众自己验算。

> 关键修正：早期版本采用"从原列移除锁定牌再插入所选列"，导致列大小不等、位置偏移；随后又改成"把锁定牌与所选列中间牌交换"，虽然位置对了，但破坏了牌面一致性。现在统一为"按目标牌自动选列 + 该列置中收牌"，不改变任何一张牌的身份。

### 4.3 发牌与收牌

- 发牌：`columns[i % 3].append(deck[i])`，保证按行发牌的列内顺序。
- 收牌：`collectColumns(left, selected, right)`，目标牌所在列置于中间，这是数学映射成立的前提。

---

## 5. 运算符重载与多态的实现

### 5.1 运算符重载

| 运算符 | 类 | 语义 |
|---|---|---|
| `<<` | Deck | 输出整叠牌的所有牌面 |
| `>>` | Deck | 读入观众选择的列号（1/2/3），非法输入循环提示直到合法；输入 P 记为暂停（`lastChoice_=0`） |
| `==` / `!=` | Card | 按唯一编号比较两张牌 |
| `+` | Deck | 合并两个牌堆 |
| `*` | Deck | 按指定倍数复制牌堆 |
| `+=` | Deck | 合并并赋值 |

`>>` 重载内部处理字母、越界数字、输入流结束等异常情况，保证程序不会因非法输入崩溃。

### 5.2 多态

`MagicTrick` 定义纯虚析构与纯虚函数 `play()`、`name()`。`ClassicTrick` 与 `ForcedCardTrick` 分别实现。`Game::makeTrick(type)` 返回 `std::unique_ptr<MagicTrick>`，主控统一通过基类指针调用 `trick->play(ctx)`，由虚函数分派到具体实现。`unique_ptr` 的虚析构保证派生对象正确释放。

---

## 6. 动态内存管理

- `Deck` 使用 `Card** cards_` 动态数组存储 `Card` 对象指针，`count_` 记录当前牌数，`capacity_` 记录容量。
- **析构函数** `release()` 逐个 `delete` 每张牌并 `delete[] cards_`，无内存泄漏。
- **拷贝构造函数** `copyFrom()` 深拷贝：分配新数组，逐张 `new Card(*other.card)`。采用异常安全写法——若中途 `new` 抛异常，回滚已分配对象，避免泄漏。
- **赋值运算符** 先 `release()` 再 `copyFrom()`，并处理自赋值（`this != &other`）。
- `append()` 在容量不足时按 2 倍扩容（异常安全：先分配新数组、复制、再释放旧数组）。
- 所有 `new` 处均可能抛 `std::bad_alloc`，由顶层 `Game::run()` 的 `catch` 捕获并友好提示。

---

## 7. 测试结果

自动化测试程序 `test_algorithm.exe` 共 **25 组测试全部通过**：

| 编号 | 测试内容 |
|---|---|
| 1 | 21 张牌全目标定位（逐一验证每张牌都能被定位到第 11 位） |
| 2 | 随机洗牌 100 轮，每轮随机挑目标牌 |
| 3 | 深拷贝、拷贝构造、赋值、自赋值 |
| 4 | `>>` 运算符非法输入恢复（含 P 暂停、输入结束不挂死） |
| 5 | 扑克牌模式 21 张不重复 |
| 6 | 发牌规则（三列各 7 张，第 i 张进 i%3 列） |
| 7 | 阶段一 6 项回归 |
| 8 | `Deck` 的 `+` / `*` / `+=` 运算符 |
| 9 | 多态与虚析构 |
| 10 | 存档读写与多玩家文件名安全（含迫牌目标牌号随档恢复） |
| 11 | 迫牌算法：21 张全目标自动迫位 |
| 12 | GameSettings 合法性检查与目标位纯函数 |
| 13 | 15/21/27 规模泛化（全目标 + 迫牌全牌面） |
| 14 | 计分规则（观众连击 + 魔术师计时） |
| 15 | 排行榜排序/持久化：文件保留全部条目，屏幕只列前 10 |
| 16 | 录制回放持久化与数据一致性 |
| 17 | `RoundLoop` 三轮骨架：注入式选列策略、输出流可替换、与独立模拟逐位一致 |
| 18 | `TableView` 隐藏牌面模式；`RoundLoop` 中途暂停时停在第 2 轮且牌堆未被改动 |
| 19 | 多玩家中文名存档独立性：`张三`/`李四` 两个文件互不覆盖，列表可还原原名，模式与牌面随档恢复 |
| 20 | 排行榜同名去重：同一玩家同一模式只留最高分，不同模式互不影响 |
| 21 | `CardCodec` 两种方言往返一致；越界、非数字、尾随字符、半截牌堆一律拒绝 |
| 22 | `SafeFileName` 中文名编码唯一且可还原，回放列表显示可读名字 |
| 23 | `Prompt` 三种结局可区分（值 / P / 输入结束），非法与越界输入重问 |
| 24 | 累计分续算：`bestScoreFor` 取同玩家同模式历史最大分，模式互不影响，新玩家从 0 起 |
| 25 | 最快用时持久化（只增快不覆盖、0 秒合法、旧三字段数据可读）；排行榜文件不截断，屏幕才截前 10 |

### 7.1 与任务书"第四部分：测试说明"逐条对应

| 任务书测试项 | 本项目对应的验证方式 |
|---|---|
| 21 张牌魔术能否正确猜中 | 测试 1、2（21 张逐张 / 随机 100 轮）；端到端经典流程 |
| 不同牌面表示方式 | 测试 5（扑克牌不重复）；端到端数字牌 / 扑克牌两种开局 |
| 错误输入 | 测试 4（`>>` 非法输入、P、输入结束）；各菜单 `readInt` 循环提示 |
| 存档和恢复 | 测试 10；端到端"第 3 轮存档 → 读档 → 揭晓牌一致" |
| 多玩家存档 | 测试 10、19（按玩家名分档、百分号编码，中文名不会互相覆盖） |
| 暂停与恢复 | 端到端暂停菜单：R 恢复、V 查看当前牌堆、S 存档；旧档缺目标牌时回退第 1 轮 |
| 运算符重载 | 测试 4、8（`<<` `>>` `+` `*` `+=` `==`） |
| 排行榜 | 测试 15、20、24、25（排序、屏幕前 10、重启可读、历史最高累计、同名取最高、跨局续算、文件不丢条目、用时持久化） |
| 异常处理 | 代码路径：`bad_alloc`、`ios_base::failure`、损坏存档与非法规模的友好提示 |

### 7.2 端到端冒烟测试覆盖
- 三种规模魔术流程正确（15→第 8 位、21→第 11 位、27→第 14 位）
- 观众模式猜中 +10、魔术师模式计时计分
- 排行榜降序显示、重启可读、顶部显示历史最高累计
- 累计分跨会话续算：同一玩家同一模式连跑两局，`ranking.txt` 从 `|10|` 变为 `|20|`，第二局开局即显示"累计积分 20"
- 最快用时跨会话：魔术师模式连跑两局，`ranking.txt` 条目带 `|用时` 字段，第二局开局即显示历史最快用时，排行榜"最快用时"列可读
- 排行榜文件超过 10 条时，被挤出屏幕前 10 的玩家下局仍能续算累计分（测试 25 锁定）
- 存档保存与读档继续（经典/迫牌均验证）
- 迫牌中途按 P 暂停并保存 → 从第 3 轮恢复 → 揭晓牌与第一轮锁定的牌一致
- 暂停菜单按 V 查看当前牌堆、按 R 恢复后继续当前轮
- 魔术师模式暂停 7 秒，用时仍记为 2 秒（暂停时长不计入成绩）
- 缺 `forced=` 的旧存档在第 2 轮恢复时回退第 1 轮，重新选牌后仍准确揭晓
- 录制一局并回放，逐轮展示三列、观众选择、揭晓结果
- 中文玩家名（`张三`/`李四`）分别存档 → 存档列表显示原名 → 读档继续，揭晓与猜中判定正确
- 魔术师模式结算后显示"完成局数 / 最快用时"，不再误显示"累计猜中 0/1"
- 从其它工作目录启动 exe，音效仍按 exe 同级的 `sounds/` 定位播放

### 7.3 本轮架构重构

| 原先的重复 | 重构后 |
|---|---|
| 新建局与读档各写一遍"设置 → `MagicContext`"的 6 字段映射，加字段要改两处 | `Game::assembleContext()` 一处映射；两条路径只补自己独有的牌堆 / 轮数 / 目标牌 |
| 音效与录制两问在两条开局路径各写一遍 | `Game::askRuntimeOptions()` 共用 |
| `makeTrick` + `playTrick` 两处重复 | `Game::runTrick()` |
| 牌的文本语法两套：`.sav` 空格逐行、`.rpl` 逗号分号，各写一份校验 | `CardCodec` 一套语法与校验，差异降级为两个分隔符 adapter |
| 玩家名 → 文件名两套（存档、回放），中文名都退化成下划线 | `SafeFileName` 一处百分号编码，两个调用方共用 |
| "暂停"被编码成 `0` / `false` / `-1` 三种返回值，输入结束被当成暂停 | `Answer` 三结局 + `Prompt` 唯一入口；`Deck::operator>>` 退化为 adapter |
| "读回历史累计"要在新建局、读档两处各解析一遍排行榜文件 | `ScoreManager::bestScoreFor(name, mode)` 一个接口，两处调用方共用；排行榜文本格式留在 `ScoreManager` 内部 |
| 排行榜"用时"字段要读写、要区分"0 秒"与"没有记录" | `bestSecondsFor(name, mode)` 返回负值表示无记录；写文件时只在魔术师且有记录时追加第 4 字段，旧三字段数据照样能读 |
| 每处提问各写一遍"读一行、去空白、认 P" | 五处调用点共用 `Prompt`，删掉 3 份本地助手 |

重构前后磁盘格式逐字节不变：测试 10（存档往返）、16（回放往返）未改一行断言仍全部通过。

### 7.4 本轮缺陷修复

| 问题 | 现象 | 修法 |
|---|---|---|
| 中文玩家名存档互相覆盖 | `sanitize` 把中文全部替换成 `_`，`张三`/`李四` 落到同一个 `__.sav`，多玩家存档名存实亡 | 改为按字节百分号编码（`%E6%9D%8E…`），`listPlayers` 解码还原原名 |
| 存档不记游戏模式 | 观众模式的存档读回后按魔术师模式计时计分 | `SaveData` 增 `mode=`/`face=` 两行，读档时恢复 `settings_`（旧档缺行仍可读） |
| 读档后累计积分清零 | `score_` 恢复了但 `scoreState_.score` 仍是 0，下一局结算从 0 起算 | 读档时 `scoreState_.score = data.score` |
| 魔术师模式统计错位 | 显示"累计猜中 0/1"，但魔术师模式根本不需要猜牌 | 按模式分开展示：魔术师显示完成局数与最快用时 |
| 排行榜同名刷榜 | 同一玩家每局各占一条，多打几局就把 TOP 10 挤满 | 同名同模式只保留最高分（测试 20 锁定） |
| 音效依赖工作目录 | 从别的目录启动 exe 时 `sounds/` 相对路径失效，静音 | 用 `GetModuleFileNameA` 定位 exe 同级 `sounds/`，不可写再退回当前目录 |
| 缺"魔术开始"提示动画 | 任务书要求开始 / 整理 / 揭晓三种动画，实际只有后两种 | `RoundLoop::run` 首轮在真实控制台播放 `[魔术开始]` 提示 |
| "累计分"名不副实 | 每局开局 `scoreState_` 归零，跨会话累计被打回 0，再被"同名取最高"挡住，同一玩家后续会话几乎不可能刷新 | 开局按 `bestScoreFor(name, mode)` 读回历史累计作为起点；读档取"存档分 / 历史累计"较大者（测试 24 锁定） |
| 统计文案与口径不符 | 分数已改为累计，旁边仍写"累计猜中 x/y"，而计数其实是本场的 | 改为"本场猜中 / 本场最高连续 / 本场完成局数"，累计只用于分数 |
| 排行榜文件被截成 10 条 | `loadRanking` / `addRecord` 都 `resize(10)`，被挤出前 10 的玩家累计分和最快用时直接丢失，下局从 0 起 | 文件保留全部条目，只在 `printRanking` 里截前 10（测试 15、25 锁定） |
| 最快用时只在内存里 | 关掉程序"最快用时"就没了，下次开局又从头算 | 排行榜魔术师条目追加第 4 字段（用时），开局用 `bestSecondsFor` 续上；旧三字段数据视为无记录（测试 25 锁定） |
| "0 秒"与"没有记录"分不开 | 用时用 0 当哨兵，脚本极限跑法 0 秒的结果会被当成没记录 | 内部改用负值表示无记录，外部只在有时用时才写字段（测试 25 锁定） |

---

## 8. 项目不足与改进方向

### 8.1 当前不足

1. **控制台界面**：仍为字符界面，交互体验有限，未实现图形化扑克牌。
2. **音效素材单薄**：现为程序内合成的正弦波 WAV（`sounds/*.wav`），未使用真实音频素材与背景音乐。
3. **单线程**：动画延时采用阻塞式 `sleep`，期间无法响应输入。
4. **存档格式**：文本格式，未加密，玩家可手动篡改。
5. **计分规则较简单**：魔术师模式仅按时间计分，未综合考虑规模、魔术类型等因素。
6. **回放展示固定**：回放按录制时的显示模式展示，不支持回放中切换视角。

### 8.2 改进方向

1. **图形界面**：使用 Qt / SFML / EasyX 实现可视化扑克牌，支持鼠标选列（任务四拓展方向之一）。
2. **音效升级**：改用 `PlaySound` / miniaudio 播放真实音频素材，加入背景音乐与音量控制。
3. **网络对战**：通过 Socket 实现魔术师与观众双人互动。
4. **更丰富的计分**：引入难度系数、连击加成、历史趋势图。
5. **存档加密与校验**：对存档加入校验和或简单加密，防止篡改。
6. **单元测试框架**：引入 Catch2 / GoogleTest，使测试更规范、可持续集成。

---

## 附：编译与运行

编译环境：Windows 10/11 + Visual Studio（MSVC）或 MinGW-w64（g++ 8 以上）。
两套脚本均使用静态运行库（MSVC 下 `/MT`），生成的 exe 可直接拷贝运行，不需要额外安装 VC++ 运行库。

```bat
cd CardMagic
build.bat            :: MSVC，自动查找 vcvars64
build_mingw.bat      :: MinGW / Dev-C++，需 g++ 在 PATH，自动加 -luser32
CardMagic.exe
```

测试：

```bat
test_algorithm.exe
```

项目文件结构见 `README.md`。

---

*本报告基于项目实际实现编写，所有算法、类设计与测试结果均与源代码一致。*

---

## 附 A：完整源代码（按文件逐个提供，未省略）

下列代码由仓库中的源文件逐字节拼接生成，与编译 CardMagic.exe / test_algorithm.exe 的输入完全一致。
全文共 33 个文件：头文件 16 个、实现 15 个、入口 1 个、测试 1 个。

### A.1 基础数据、输入与显示（Card / CardCodec / Deck / Prompt / ConsoleUtil / TableView / RoundLoop）

#### Card.h（52 行）

```cpp
#ifndef CARD_H
#define CARD_H

#include <string>

// 牌面显示模式：数字牌 / 标准扑克牌
enum CardFaceMode {
    FACE_NUMBER = 0,
    FACE_POKER  = 1
};

// 花色编号：0=黑桃 1=红桃 2=梅花 3=方块
enum SuitType {
    SUIT_SPADE   = 0,
    SUIT_HEART   = 1,
    SUIT_CLUB    = 2,
    SUIT_DIAMOND = 3
};

// Card：表示一张牌。number_ 是唯一编号，保证任意两张牌可比较、可去重。
class Card {
private:
    int number_;        // 唯一编号（数字模式下的牌面值 1~N）
    int suit_;          // 花色 0~3
    int rank_;          // 点数 1~13（A~K）
    CardFaceMode mode_; // 显示模式

public:
    Card();
    Card(int number, int suit, int rank, CardFaceMode mode = FACE_NUMBER);
    Card(const Card& other);
    Card& operator=(const Card& other);
    ~Card();

    int number() const { return number_; }
    int suit() const { return suit_; }
    int rank() const { return rank_; }
    CardFaceMode mode() const { return mode_; }
    void setMode(CardFaceMode mode) { mode_ = mode; }

    // 按当前模式返回牌面文字
    std::string toString() const;

    // 按唯一编号比较（阶段二会进一步扩展运算符语义）
    bool operator==(const Card& other) const;
    bool operator!=(const Card& other) const;

    static const char* suitName(int suit);
    static const char* rankName(int rank);
};

#endif // CARD_H
```

#### Card.cpp（59 行）

```cpp
#include "Card.h"
#include <sstream>

namespace {
    const char* const kSuits[4] = { "黑桃", "红桃", "梅花", "方块" };
    const char* const kRanks[13] = {
        "A", "2", "3", "4", "5", "6", "7",
        "8", "9", "10", "J", "Q", "K"
    };
}

Card::Card() : number_(0), suit_(0), rank_(0), mode_(FACE_NUMBER) {}

Card::Card(int number, int suit, int rank, CardFaceMode mode)
    : number_(number), suit_(suit), rank_(rank), mode_(mode) {}

Card::Card(const Card& other)
    : number_(other.number_), suit_(other.suit_),
      rank_(other.rank_), mode_(other.mode_) {}

Card& Card::operator=(const Card& other) {
    if (this != &other) {
        number_ = other.number_;
        suit_   = other.suit_;
        rank_   = other.rank_;
        mode_   = other.mode_;
    }
    return *this;
}

Card::~Card() {}

std::string Card::toString() const {
    std::ostringstream oss;
    if (mode_ == FACE_POKER) {
        oss << suitName(suit_) << rankName(rank_);
    } else {
        oss << number_;
    }
    return oss.str();
}

bool Card::operator==(const Card& other) const {
    return number_ == other.number_;
}

bool Card::operator!=(const Card& other) const {
    return !(*this == other);
}

const char* Card::suitName(int suit) {
    if (suit < 0 || suit > 3) return "?";
    return kSuits[suit];
}

const char* Card::rankName(int rank) {
    if (rank < 1 || rank > 13) return "?";
    return kRanks[rank - 1];
}
```

#### CardCodec.h（23 行）

```cpp
#ifndef CARDCODEC_H
#define CARDCODEC_H

#include "Card.h"
#include "Deck.h"
#include <string>

// 牌的文本编解码：一个语法、一套校验。
// .sav 与 .rpl 只差分隔符，不再各写一份语法与合法性判断。
class CardCodec {
public:
    // 单张牌：number<sep>suit<sep>rank<sep>mode（sep 为 ' ' 或 ','）
    static std::string encode(const Card& card, char sep);
    // 解析成功返回 true；字段个数不对、非数字、数值越界都返回 false
    static bool decode(const std::string& token, char sep, Card& out);

    // 整叠牌：牌与牌之间用 sepDeck 连接（空叠返回空串）
    static std::string encodeDeck(const Deck& deck, char sep, char sepDeck);
    static bool decodeDeck(const std::string& line, char sep, char sepDeck,
                           Deck& out);
};

#endif // CARDCODEC_H
```

#### CardCodec.cpp（91 行）

```cpp
#include "CardCodec.h"

#include <sstream>
#include <vector>

namespace {

// 字段合法性：花色 0~3、点数 0~13（0 表示非扑克牌面未用）、牌面模式 0/1
bool validField(int number, int suit, int rank, int mode) {
    if (number < 0) return false;
    if (suit < 0 || suit > 3) return false;
    if (rank < 0 || rank > 13) return false;
    if (mode != FACE_NUMBER && mode != FACE_POKER) return false;
    return true;
}

// 严格解析一个整数：整段必须是数字，不接受 "12abc"
bool parseStrictInt(const std::string& text, int& value) {
    if (text.empty()) return false;
    std::istringstream iss(text);
    int parsed = 0;
    if (!(iss >> parsed)) return false;
    std::string rest;
    if (iss >> rest) return false;   // 还有残留字符，说明不是纯数字
    value = parsed;
    return true;
}

std::vector<std::string> split(const std::string& line, char sep) {
    std::vector<std::string> parts;
    if (line.empty()) return parts;
    size_t start = 0;
    while (true) {
        size_t pos = line.find(sep, start);
        if (pos == std::string::npos) {
            parts.push_back(line.substr(start));
            break;
        }
        parts.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

}  // namespace

std::string CardCodec::encode(const Card& card, char sep) {
    std::ostringstream oss;
    oss << card.number() << sep << card.suit() << sep << card.rank() << sep
        << static_cast<int>(card.mode());
    return oss.str();
}

bool CardCodec::decode(const std::string& token, char sep, Card& out) {
    std::vector<std::string> parts = split(token, sep);
    if (parts.size() != 4) return false;

    int number = 0, suit = 0, rank = 0, mode = 0;
    if (!parseStrictInt(parts[0], number)) return false;
    if (!parseStrictInt(parts[1], suit)) return false;
    if (!parseStrictInt(parts[2], rank)) return false;
    if (!parseStrictInt(parts[3], mode)) return false;
    if (!validField(number, suit, rank, mode)) return false;

    out = Card(number, suit, rank, static_cast<CardFaceMode>(mode));
    return true;
}

std::string CardCodec::encodeDeck(const Deck& deck, char sep, char sepDeck) {
    std::ostringstream oss;
    for (int i = 0; i < deck.size(); ++i) {
        if (i > 0) oss << sepDeck;
        oss << encode(deck.at(i), sep);
    }
    return oss.str();
}

bool CardCodec::decodeDeck(const std::string& line, char sep, char sepDeck,
                           Deck& out) {
    out.clear();
    std::vector<std::string> tokens = split(line, sepDeck);
    for (size_t i = 0; i < tokens.size(); ++i) {
        Card card;
        if (!decode(tokens[i], sep, card)) {
            out.clear();          // 半个牌堆比空牌堆更危险，直接作废
            return false;
        }
        out.append(card);
    }
    return true;
}
```

#### Deck.h（61 行）

```cpp
#ifndef DECK_H
#define DECK_H

#include "Card.h"
#include "Prompt.h"
#include <iosfwd>

// Deck：使用 Card** 动态数组管理一叠牌，自行实现深拷贝与释放。
class Deck {
private:
    Card** cards_;      // 动态指针数组，每个元素指向一个独立的 Card 对象
    int capacity_;      // 当前容量
    int count_;         // 当前牌数
    Answer lastAnswer_; // >> 读到的答案：列号 / 暂停 / 输入结束

    void copyFrom(const Deck& other);  // 深拷贝（异常安全）
    void release();                    // 释放所有动态资源

public:
    Deck();
    explicit Deck(int capacity);
    Deck(const Deck& other);
    Deck& operator=(const Deck& other);
    ~Deck();

    int size() const { return count_; }
    // >> 的完整答案：调用方据此区分"选了第几列"与"暂停 / 输入结束"
    Answer lastAnswer() const { return lastAnswer_; }
    // 兼容接口：0 表示没拿到列号（暂停或输入结束），供课程要求的 >> 演示使用
    int lastChoice() const { return lastAnswer_.hasValue() ? lastAnswer_.first : 0; }

    Card& at(int index);
    const Card& at(int index) const;

    // 初始化：数字牌 1~n（随机洗牌且唯一）
    void initNumbers(int n, CardFaceMode mode = FACE_NUMBER);
    // 初始化：标准扑克牌中随机抽取 n 张（不重复，n<=52）
    void initPoker(int n);

    void append(const Card& card);          // 追加一张（复制语义）
    void insertAt(int index, const Card& card);  // 在指定位置插入
    Card removeAt(int index);               // 移除并返回该牌的副本
    void clear();                           // 清空牌堆

    // 按行发牌到三列：第 i 张发往第 i%3 列
    void dealIntoColumns(Deck columns[3]) const;
    // 收牌：依次叠放 left、middle、right（观众选择列必须置于 middle）
    void collectColumns(const Deck& left, const Deck& middle, const Deck& right);

    // 运算符重载：合并两叠 / 复制 n 份
    Deck operator+(const Deck& other) const;
    Deck operator*(int times) const;
    Deck& operator+=(const Deck& other);

    // 输出整叠牌
    friend std::ostream& operator<<(std::ostream& os, const Deck& deck);
    // 读入观众选择的列号（1/2/3），非法输入循环提示直到合法
    friend std::istream& operator>>(std::istream& is, Deck& deck);
};

#endif // DECK_H
```

#### Deck.cpp（254 行）

```cpp
#include "Deck.h"

#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <new>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// 全进程只播种一次的随机引擎。
// 旧实现每次初始化都 srand(time(NULL))，同一秒内连续洗牌会得到完全相同的牌序。
std::mt19937& randomEngine() {
    static std::mt19937 engine(
        (static_cast<unsigned int>(std::random_device()()) ^
         static_cast<unsigned int>(std::time(NULL))));
    return engine;
}

// Fisher-Yates 洗牌，使用 mt19937 而非 rand()
void shuffleVector(std::vector<int>& ids) {
    std::mt19937& engine = randomEngine();
    for (size_t i = ids.size(); i > 1; --i) {
        std::uniform_int_distribution<size_t> dist(0, i - 1);
        std::swap(ids[i - 1], ids[dist(engine)]);
    }
}

}  // namespace

Deck::Deck() : cards_(NULL), capacity_(0), count_(0), lastAnswer_(Answer()) {}

Deck::Deck(int capacity) : cards_(NULL), capacity_(0), count_(0), lastAnswer_(Answer()) {
    if (capacity > 0) {
        cards_ = new Card*[capacity];   // 可能抛 std::bad_alloc
        capacity_ = capacity;
    }
}

Deck::Deck(const Deck& other)
    : cards_(NULL), capacity_(0), count_(0), lastAnswer_(other.lastAnswer_) {
    copyFrom(other);
}

Deck& Deck::operator=(const Deck& other) {
    if (this != &other) {
        release();
        lastAnswer_ = other.lastAnswer_;
        copyFrom(other);
    }
    return *this;
}

Deck::~Deck() {
    release();
}

void Deck::release() {
    if (cards_ != NULL) {
        for (int i = 0; i < count_; ++i) {
            delete cards_[i];
            cards_[i] = NULL;
        }
        delete[] cards_;
        cards_ = NULL;
    }
    capacity_ = 0;
    count_ = 0;
}

void Deck::copyFrom(const Deck& other) {
    if (other.count_ == 0) return;

    Card** tmp = new Card*[other.count_];
    int copied = 0;
    try {
        for (; copied < other.count_; ++copied) {
            tmp[copied] = new Card(*other.cards_[copied]);
        }
    } catch (...) {
        for (int i = 0; i < copied; ++i) delete tmp[i];
        delete[] tmp;
        throw;
    }

    cards_ = tmp;
    capacity_ = other.count_;
    count_ = other.count_;
}

Card& Deck::at(int index) {
    if (index < 0 || index >= count_) {
        throw std::out_of_range("Deck::at: 索引越界");
    }
    return *cards_[index];
}

const Card& Deck::at(int index) const {
    if (index < 0 || index >= count_) {
        throw std::out_of_range("Deck::at: 索引越界");
    }
    return *cards_[index];
}

void Deck::append(const Card& card) {
    if (count_ >= capacity_) {
        int newCap = (capacity_ == 0) ? 8 : capacity_ * 2;
        Card** tmp = new Card*[newCap];       // 可能抛 std::bad_alloc
        for (int i = 0; i < count_; ++i) {
            tmp[i] = cards_[i];
        }
        delete[] cards_;
        cards_ = tmp;
        capacity_ = newCap;
    }
    cards_[count_] = new Card(card);          // 可能抛 std::bad_alloc
    ++count_;
}

void Deck::insertAt(int index, const Card& card) {
    if (index < 0 || index > count_) {
        throw std::out_of_range("Deck::insertAt: 索引越界");
    }
    if (count_ >= capacity_) {
        int newCap = (capacity_ == 0) ? 8 : capacity_ * 2;
        Card** tmp = new Card*[newCap];
        for (int i = 0; i < count_; ++i) tmp[i] = cards_[i];
        delete[] cards_;
        cards_ = tmp;
        capacity_ = newCap;
    }
    // 先分配新牌再移动指针：若 new 抛 bad_alloc，牌堆必须保持原样，
    // 否则移位后的数组会出现两个相同指针，析构时二次 delete
    Card* fresh = new Card(card);
    for (int i = count_; i > index; --i) {
        cards_[i] = cards_[i - 1];
    }
    cards_[index] = fresh;
    ++count_;
}

Card Deck::removeAt(int index) {
    if (index < 0 || index >= count_) {
        throw std::out_of_range("Deck::removeAt: 索引越界");
    }
    Card result(*cards_[index]);
    delete cards_[index];
    for (int i = index; i < count_ - 1; ++i) {
        cards_[i] = cards_[i + 1];
    }
    cards_[count_ - 1] = NULL;
    --count_;
    return result;
}

void Deck::clear() {
    release();
}

Deck Deck::operator+(const Deck& other) const {
    Deck result(*this);
    for (int i = 0; i < other.count_; ++i) {
        result.append(other.at(i));
    }
    return result;
}

Deck& Deck::operator+=(const Deck& other) {
    if (this != &other) {
        for (int i = 0; i < other.count_; ++i) {
            append(other.at(i));
        }
    }
    return *this;
}

Deck Deck::operator*(int times) const {
    Deck result;
    if (times <= 0) return result;
    for (int t = 0; t < times; ++t) {
        for (int i = 0; i < count_; ++i) {
            result.append(at(i));
        }
    }
    return result;
}

void Deck::initNumbers(int n, CardFaceMode mode) {
    clear();
    if (n <= 0) return;

    std::vector<int> nums(n);
    for (int i = 0; i < n; ++i) nums[i] = i + 1;

    shuffleVector(nums);

    for (int i = 0; i < n; ++i) {
        // 数字牌也给每张分配真实花色，花色颜色功能才有可见效果（红/白交替）
        append(Card(nums[i], (nums[i] - 1) % 4, (nums[i] - 1) % 13 + 1, mode));
    }
}

void Deck::initPoker(int n) {
    clear();
    const int TOTAL = 52;
    int limit = (n > TOTAL) ? TOTAL : n;
    if (limit <= 0) return;

    std::vector<int> ids(TOTAL);
    for (int i = 0; i < TOTAL; ++i) ids[i] = i;

    shuffleVector(ids);

    for (int i = 0; i < limit; ++i) {
        int suit = ids[i] / 13;
        int rank = ids[i] % 13 + 1;
        // number_ 用 1..limit 保证唯一，显示时按花色+点数
        append(Card(i + 1, suit, rank, FACE_POKER));
    }
}

void Deck::dealIntoColumns(Deck columns[3]) const {
    for (int c = 0; c < 3; ++c) columns[c].clear();
    // 按行发牌：位置 i 的牌进入第 i%3 列，成为该列的第 i/3 张
    for (int i = 0; i < count_; ++i) {
        columns[i % 3].append(*cards_[i]);
    }
}

void Deck::collectColumns(const Deck& left, const Deck& middle, const Deck& right) {
    clear();
    for (int i = 0; i < left.size(); ++i)   append(left.at(i));
    for (int i = 0; i < middle.size(); ++i) append(middle.at(i));
    for (int i = 0; i < right.size(); ++i)  append(right.at(i));
}

std::ostream& operator<<(std::ostream& os, const Deck& deck) {
    for (int i = 0; i < deck.count_; ++i) {
        if (i > 0) os << "  ";
        os << deck.cards_[i]->toString();
    }
    return os;
}

std::istream& operator>>(std::istream& is, Deck& deck) {
    // 课程要求的 >> 重载保留为 adapter：真正"读一行 → 三种结局"的规则在 Prompt，
    // 这里只把答案挂到牌堆上，供 lastChoice() / lastAnswer() 取用。
    deck.lastAnswer_ = Prompt::askInt(is, std::cout, "", 1, 3);
    return is;
}
```

#### Prompt.h（48 行）

```cpp
#ifndef PROMPT_H
#define PROMPT_H

#include <iosfwd>
#include <string>

// 一次提问的答案：只有三种结局。
// 以前"观众按了 P"被编码成 0 / false / -1 三种返回值，而且"输入结束"被当成暂停，
// 调用方必须逐处记住约定。现在统一在这里区分：拿到值 / 暂停 / 输入结束。
struct Answer {
    enum Outcome { VALUE, PAUSE, END };

    Outcome outcome;
    int first;    // 第一个数值（列号 / 行号 / 回车=0）
    int second;   // 第二个数值（行号）

    Answer() : outcome(END), first(0), second(0) {}

    bool hasValue() const { return outcome == VALUE; }
    bool stopped() const { return outcome != VALUE; }  // 暂停或输入结束

    static Answer value(int v, int w = 0);
    static Answer pause();
    static Answer end();
};

// 交互提问的唯一入口：P/p 暂停、空行继续、流结束可区分、非法输入循环提示。
class Prompt {
public:
    // 读一个整数（minValue~maxValue）
    static Answer askInt(std::istream& in, std::ostream& out,
                         const std::string& prefix, int minValue, int maxValue);

    // 读"列号 行号"：列固定 1~3，行 1~rows
    static Answer askPair(std::istream& in, std::ostream& out,
                          const std::string& prefix, int rows,
                          const std::string& retryHint);

    // 回车继续 / P 暂停
    static Answer waitEnter(std::istream& in, std::ostream& out,
                            const std::string& prefix);

    // y/n：回车或 n 视为否，输入结束也视为否
    static bool askYesNo(std::istream& in, std::ostream& out,
                         const std::string& prefix);
};

#endif // PROMPT_H
```

#### Prompt.cpp（110 行）

```cpp
#include "Prompt.h"

#include <istream>
#include <ostream>
#include <sstream>

#include "ConsoleUtil.h"

namespace {

bool isPauseToken(const std::string& line) {
    return line == "P" || line == "p";
}

}  // namespace

Answer Answer::value(int v, int w) {
    Answer a;
    a.outcome = VALUE;
    a.first = v;
    a.second = w;
    return a;
}

Answer Answer::pause() {
    Answer a;
    a.outcome = PAUSE;
    return a;
}

Answer Answer::end() {
    Answer a;
    a.outcome = END;
    return a;
}

Answer Prompt::askInt(std::istream& in, std::ostream& out,
                      const std::string& prefix, int minValue, int maxValue) {
    while (true) {
        out << prefix;
        out.flush();

        std::string line;
        if (!std::getline(in, line)) return Answer::end();
        line = ConsoleUtil::trimLine(line);

        if (isPauseToken(line)) return Answer::pause();
        if (line.empty()) {                              // 空行不是合法整数，重问
            out << "  [提示] 只能输入 " << minValue << "~" << maxValue
                << "，或 P 暂停，请重新输入: ";
            continue;
        }

        std::istringstream iss(line);
        int v = 0;
        std::string extra;
        if ((iss >> v) && !(iss >> extra) && v >= minValue && v <= maxValue) {
            return Answer::value(v);
        }
        out << "  [提示] 只能输入 " << minValue << "~" << maxValue
            << "，或 P 暂停，请重新输入: ";
    }
}

Answer Prompt::askPair(std::istream& in, std::ostream& out,
                       const std::string& prefix, int rows,
                       const std::string& retryHint) {
    while (true) {
        out << prefix;
        out.flush();

        std::string line;
        if (!std::getline(in, line)) return Answer::end();
        line = ConsoleUtil::trimLine(line);

        if (isPauseToken(line)) return Answer::pause();

        std::istringstream iss(line);
        int c = 0, r = 0;
        std::string extra;
        if ((iss >> c >> r) && !(iss >> extra) &&
            c >= 1 && c <= 3 && r >= 1 && r <= rows) {
            return Answer::value(c, r);
        }
        out << retryHint;
    }
}

Answer Prompt::waitEnter(std::istream& in, std::ostream& out,
                         const std::string& prefix) {
    out << prefix;
    out.flush();

    std::string line;
    if (!std::getline(in, line)) return Answer::end();   // 输入结束不再冒充"继续"
    line = ConsoleUtil::trimLine(line);
    if (isPauseToken(line)) return Answer::pause();
    return Answer::value(0);
}

bool Prompt::askYesNo(std::istream& in, std::ostream& out,
                      const std::string& prefix) {
    out << prefix;
    out.flush();

    std::string line;
    if (!std::getline(in, line)) return false;
    line = ConsoleUtil::trimLine(line);
    return line == "y" || line == "Y" || line == "yes" || line == "YES";
}
```

#### ConsoleUtil.h（43 行）

```cpp
#ifndef CONSOLEUTIL_H
#define CONSOLEUTIL_H

#include <string>

// 控制台美化工具：花色颜色、逐张动画、延时
class ConsoleUtil {
public:
    // 依据花色编号输出牌面：0黑桃/2梅花=白色，1红桃/3方块=红色
    // enabled=false 时退化为普通输出
    static void printCard(const std::string& text, int suit, bool enabled);

    // 逐张打印一串牌，每张之间延时（毫秒）。enabled=false 时一次打印全部
    static void printDealLine(const std::string& cardsText, bool animate, int delayMs);

    // 显示一张牌的文字（带颜色），用于动画中的单张
    static void printCardAnimated(const std::string& text, int suit,
                                  bool enabled, bool animate, int delayMs);

    // 延时指定毫秒
    static void sleepMs(int ms);

    // 音效：以频率(Hz)/时长(ms)发声，enabled=false 时静音
    static void beep(int freqHz, int durationMs, bool enabled);

    // 场景音效：发牌、收牌、成功揭晓、失败揭晓
    static void soundDeal(bool enabled);
    static void soundCollect(bool enabled);
    static void soundSuccess(bool enabled);
    static void soundFail(bool enabled);

    // 醒目提示（青色加亮）
    static void printHighlight(const std::string& text, bool enabled);

    // 阶段提示动画：输出文字后逐点打印省略号，animate=false 时直接换行
    static void printProgress(const std::string& text, bool animate,
                              int cycles = 3, int delayMs = 220);

    // 去掉一行输入首尾的空白与残留回车（管道/脚本喂入时行尾可能是 \r）
    static std::string trimLine(const std::string& text);
};

#endif // CONSOLEUTIL_H
```

#### ConsoleUtil.cpp（316 行）

```cpp
#include "ConsoleUtil.h"

#include <cerrno>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <direct.h>
#include <io.h>                      // _access
#pragma comment(lib, "user32.lib")   // MessageBeep 兜底提示音
#pragma comment(lib, "winmm.lib")    // PlaySound 播放 WAV
#else
#include <sys/stat.h>
#endif

namespace {

bool isRedSuit(int suit) {
    return suit == 1 || suit == 3;  // 红桃、方块
}

#ifdef _WIN32

const double kPi = 3.14159265358979323846;

// 合成一个简单的 16bit/单声道 WAV：按给定频率序列逐音符生成正弦波，
// 每个音符首尾各 6ms 淡入淡出，避免爆音。
bool writeToneWav(const char* path, const std::vector<int>& freqs, int msPerNote) {
    const int sampleRate = 22050;
    const int channels = 1;
    const int bits = 16;
    const int fade = sampleRate * 6 / 1000;

    std::vector<short> data;
    for (size_t n = 0; n < freqs.size(); ++n) {
        int count = sampleRate * msPerNote / 1000;
        for (int i = 0; i < count; ++i) {
            double env = 1.0;
            if (i < fade) env = double(i) / fade;
            else if (i > count - fade) env = double(count - i) / fade;
            double v = std::sin(2.0 * kPi * freqs[n] * i / sampleRate) * 0.30 * env;
            data.push_back(static_cast<short>(v * 32767));
        }
    }

    std::ofstream out(path, std::ios::binary);
    if (!out) return false;

    unsigned int dataSize = static_cast<unsigned int>(data.size() * sizeof(short));
    unsigned int riffSize = 36 + dataSize;
    unsigned int fmtSize = 16;
    unsigned int byteRate = static_cast<unsigned int>(sampleRate * channels * bits / 8);
    unsigned short pcm = 1;
    unsigned short ch = static_cast<unsigned short>(channels);
    unsigned int sr = static_cast<unsigned int>(sampleRate);
    unsigned short blockAlign = static_cast<unsigned short>(channels * bits / 8);
    unsigned short bps = static_cast<unsigned short>(bits);

    out.write("RIFF", 4);
    out.write(reinterpret_cast<const char*>(&riffSize), 4);
    out.write("WAVE", 4);
    out.write("fmt ", 4);
    out.write(reinterpret_cast<const char*>(&fmtSize), 4);
    out.write(reinterpret_cast<const char*>(&pcm), 2);
    out.write(reinterpret_cast<const char*>(&ch), 2);
    out.write(reinterpret_cast<const char*>(&sr), 4);
    out.write(reinterpret_cast<const char*>(&byteRate), 4);
    out.write(reinterpret_cast<const char*>(&blockAlign), 2);
    out.write(reinterpret_cast<const char*>(&bps), 2);
    out.write("data", 4);
    out.write(reinterpret_cast<const char*>(&dataSize), 4);
    if (dataSize > 0) out.write(reinterpret_cast<const char*>(&data[0]), dataSize);
    return out.good();
}

std::string exeDir() {
    char buf[MAX_PATH] = {0};
    DWORD n = GetModuleFileNameA(NULL, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return std::string();
    std::string path(buf, n);
    size_t pos = path.find_last_of("\\/");
    return pos == std::string::npos ? std::string() : path.substr(0, pos);
}

// 音效目录：优先 exe 同级的 sounds/，不可写时退回当前工作目录，
// 这样从别的目录启动 exe 也不会因为相对路径找不到 WAV。
std::string soundDir() {
    static std::string cached;
    static bool resolved = false;
    if (resolved) return cached;
    resolved = true;
    std::vector<std::string> candidates;
    std::string base = exeDir();
    if (!base.empty()) candidates.push_back(base + "/sounds");
    candidates.push_back("sounds");
    for (size_t i = 0; i < candidates.size(); ++i) {
        const std::string& dir = candidates[i];
        if (_access(dir.c_str(), 0) == 0 ||
            _mkdir(dir.c_str()) == 0 || errno == EEXIST) {
            cached = dir;
            break;
        }
    }
    return cached;
}

std::string soundFile(const char* name) {
    std::string dir = soundDir();
    if (dir.empty()) return std::string();
    return dir + "/" + name;
}

// 音效资源只在第一次播放时生成一次，生成失败则退回 Beep
bool ensureSoundFiles() {
    static int state = 0;   // 0=未尝试 1=可用 -1=不可用
    if (state != 0) return state > 0;
    if (soundDir().empty()) {
        state = -1;
        return false;
    }
    bool ok = writeToneWav(soundFile("deal.wav").c_str(), std::vector<int>(1, 1000), 40) &&
              writeToneWav(soundFile("collect.wav").c_str(), std::vector<int>(1, 520), 70) &&
              writeToneWav(soundFile("success.wav").c_str(), std::vector<int>{660, 880, 1320}, 110) &&
              writeToneWav(soundFile("fail.wav").c_str(), std::vector<int>{440, 300}, 140);
    state = ok ? 1 : -1;
    return ok;
}

bool playWav(const char* name) {
    if (!ensureSoundFiles()) return false;
    std::string file = soundFile(name);
    if (file.empty()) return false;
    return PlaySoundA(file.c_str(), NULL, SND_FILENAME | SND_SYNC);
}

#endif

#ifdef _WIN32
WORD colorAttr(int suit) {
    // 亮白 = FOREGROUND_INTENSITY|R|G|B；亮红 = FOREGROUND_INTENSITY|R
    if (isRedSuit(suit)) {
        return FOREGROUND_RED | FOREGROUND_INTENSITY;
    }
    return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE |
           FOREGROUND_INTENSITY;
}
#endif

void setSuitColor(int suit, bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h != INVALID_HANDLE_VALUE) SetConsoleTextAttribute(h, colorAttr(suit));
#else
    std::cout << (isRedSuit(suit) ? "\033[91m" : "\033[97m");
#endif
}

void resetColor(bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h != INVALID_HANDLE_VALUE) {
        SetConsoleTextAttribute(h,
            FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    }
#else
    std::cout << "\033[0m";
#endif
}

}  // namespace

void ConsoleUtil::sleepMs(int ms) {
    if (ms > 0) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void ConsoleUtil::beep(int freqHz, int durationMs, bool enabled) {
    if (!enabled || durationMs <= 0) return;
#ifdef _WIN32
    // Beep 走系统默认输出设备，频率 37~32767Hz，失败时退回系统提示音
    if (freqHz < 37) freqHz = 37;
    if (freqHz > 32767) freqHz = 32767;
    if (!Beep(static_cast<DWORD>(freqHz), static_cast<DWORD>(durationMs))) {
        MessageBeep(MB_OK);
    }
#else
    std::cout << "\a";
    std::cout.flush();
#endif
}

void ConsoleUtil::soundDeal(bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    if (playWav("deal.wav")) return;          // 优先播放真实 WAV（路径已按 exe 定位）
#endif
    beep(1000, 30, enabled);                   // 兜底：系统合成音
}

void ConsoleUtil::soundCollect(bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    if (playWav("collect.wav")) return;
#endif
    beep(520, 70, enabled);
}

void ConsoleUtil::soundSuccess(bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    if (playWav("success.wav")) return;
#endif
    beep(660, 110, enabled);
    beep(880, 110, enabled);
    beep(1320, 110, enabled);
}

void ConsoleUtil::soundFail(bool enabled) {
    if (!enabled) return;
#ifdef _WIN32
    if (playWav("fail.wav")) return;
#endif
    beep(440, 140, enabled);
    beep(300, 140, enabled);
}

void ConsoleUtil::printCard(const std::string& text, int suit, bool enabled) {
    setSuitColor(suit, enabled);
    std::cout << text;
    resetColor(enabled);
}

void ConsoleUtil::printCardAnimated(const std::string& text, int suit,
                                    bool enabled, bool animate, int delayMs) {
    printCard(text, suit, enabled);
    std::cout.flush();
    if (animate) sleepMs(delayMs);
}

void ConsoleUtil::printDealLine(const std::string& cardsText, bool animate,
                                int delayMs) {
    if (!animate) {
        std::cout << cardsText << "\n";
        return;
    }
    // 逐字符输出并按空白分隔模拟逐张发牌
    std::ostringstream token;
    for (size_t i = 0; i < cardsText.size(); ++i) {
        char c = cardsText[i];
        token << c;
        if (c == ' ' || i + 1 == cardsText.size()) {
            std::cout << token.str();
            std::cout.flush();
            token.str("");
            sleepMs(delayMs);
        }
    }
    std::cout << "\n";
}

void ConsoleUtil::printProgress(const std::string& text, bool animate,
                                int cycles, int delayMs) {
    std::cout << "  " << text;
    if (!animate) {
        std::cout << "\n";
        return;
    }
    for (int i = 0; i < cycles; ++i) {
        std::cout << "." << std::flush;
        sleepMs(delayMs);
    }
    std::cout << "\n";
}

void ConsoleUtil::printHighlight(const std::string& text, bool enabled) {
    if (!enabled) {
        std::cout << text;
        return;
    }
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    WORD old = 0;
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (GetConsoleScreenBufferInfo(h, &info)) old = info.wAttributes;
    SetConsoleTextAttribute(h, FOREGROUND_GREEN | FOREGROUND_BLUE |
                               FOREGROUND_INTENSITY);
    std::cout << text;
    SetConsoleTextAttribute(h, old);
#else
    std::cout << "\033[96m" << text << "\033[0m";
#endif
}

std::string ConsoleUtil::trimLine(const std::string& text) {
    // 管道或重定向喂入时，行尾可能残留 \r；菜单/暂停/是否猜中都要按去掉空白的值比较
    size_t begin = 0;
    size_t end = text.size();
    while (begin < end && (text[begin] == ' ' || text[begin] == '\t' ||
                           text[begin] == '\r' || text[begin] == '\n')) {
        ++begin;
    }
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                           text[end - 1] == '\r' || text[end - 1] == '\n')) {
        --end;
    }
    return text.substr(begin, end - begin);
}
```

#### TableView.h（28 行）

```cpp
#ifndef TABLEVIEW_H
#define TABLEVIEW_H

#include <iosfwd>

class Deck;

// 三列表格的显示选项：牌面/隐藏、花色着色、逐张动画
struct TableViewOptions {
    bool showFaces;   // true=显示牌面，false=只显示"第 r 张"
    bool useColor;    // true=按花色着色（仅当输出到控制台时生效）
    bool animate;     // true=逐张延时（仅当输出到控制台时生效）
    int delayMs;      // 每张牌之间的延时

    TableViewOptions(bool faces = true, bool color = false,
                     bool animateDeal = false, int delay = 55)
        : showFaces(faces), useColor(color), animate(animateDeal), delayMs(delay) {}
};

// 三列牌面渲染：魔术进行中与回放共用同一个 interface
class TableView {
public:
    // 把三列牌写到 os；os 不是 std::cout 时输出纯文本（便于测试断言）
    void render(const Deck columns[3], const TableViewOptions& options,
                std::ostream& os) const;
};

#endif // TABLEVIEW_H
```

#### TableView.cpp（49 行）

```cpp
#include "TableView.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "ConsoleUtil.h"
#include "Deck.h"

void TableView::render(const Deck columns[3], const TableViewOptions& options,
                       std::ostream& os) const {
    const int rows = columns[0].size();
    const bool toConsole = (&os == &std::cout);   // 颜色与延时只对真实控制台生效

    os << "\n  " << std::left << std::setw(12) << "第 1 列"
       << std::setw(12) << "第 2 列" << "第 3 列\n";
    os << "  --------------------------------------------\n";

    for (int r = 0; r < rows; ++r) {
        os << "  ";
        for (int c = 0; c < 3; ++c) {
            const Card& card = columns[c].at(r);
            std::string text;
            if (options.showFaces) {
                text = card.toString();
            } else {
                std::ostringstream oss;
                oss << "第 " << (r + 1) << " 张";
                text = oss.str();
            }

            const bool colored = options.showFaces && options.useColor;
            if (colored && toConsole) {
                ConsoleUtil::printCard(text, card.suit(), true);
            } else {
                os << text;
            }
            if (toConsole && options.animate) {
                ConsoleUtil::sleepMs(options.delayMs);
            }

            int pad = 12 - static_cast<int>(text.size());
            if (pad < 0) pad = 0;
            os << std::string(pad, ' ');
        }
        os << "\n";
    }
}
```

#### RoundLoop.h（47 行）

```cpp
#ifndef ROUNDLOOP_H
#define ROUNDLOOP_H

#include "Deck.h"
#include <iosfwd>

class MagicContext;

// 一轮的结果：选中某一列，或观众要求暂停
struct ColumnChoice {
    enum Status { PICK, PAUSE };
    Status status;
    int column;      // 0~2，仅 PICK 有效

    static ColumnChoice pick(int column) {
        ColumnChoice choice;
        choice.status = PICK;
        choice.column = column;
        return choice;
    }
    static ColumnChoice pause() {
        ColumnChoice choice;
        choice.status = PAUSE;
        choice.column = -1;
        return choice;
    }
};

// 策略 adapter 的 seam：魔术之间唯一的差别就是"这一轮选哪一列"
class ColumnChooser {
public:
    virtual ~ColumnChooser() {}
    virtual ColumnChoice choose(int round, const Deck columns[3],
                                MagicContext& ctx) = 0;
};

// 三轮回合骨架：发牌 → 显示 → 取列 → 收牌 → 录音 → 音效 → 整理提示
class RoundLoop {
public:
    // 从 ctx.round 跑到第 3 轮；中途暂停则置 ctx.interrupted 并返回
    void run(MagicContext& ctx, ColumnChooser& chooser, std::ostream& os);

    // 收牌：把 selectedColumn 夹在另外两列中间
    static void gather(Deck& deck, const Deck columns[3], int selectedColumn);
};

#endif // ROUNDLOOP_H
```

#### RoundLoop.cpp（60 行）

```cpp
#include "RoundLoop.h"

#include <iostream>
#include <ostream>

#include "ConsoleUtil.h"
#include "MagicTrick.h"
#include "ReplayManager.h"
#include "TableView.h"

void RoundLoop::gather(Deck& deck, const Deck columns[3], int selectedColumn) {
    Deck others[2];
    int idx = 0;
    for (int c = 0; c < 3; ++c) {
        if (c != selectedColumn) others[idx++] = columns[c];
    }
    deck.collectColumns(others[0], columns[selectedColumn], others[1]);
}

void RoundLoop::run(MagicContext& ctx, ColumnChooser& chooser, std::ostream& os) {
    if (ctx.round < 1) ctx.round = 1;

    TableView view;
    const TableViewOptions options(ctx.showFaces, ctx.useColor, ctx.animate, 55);
    const bool toConsole = (&os == &std::cout);

    // 任务书要求"魔术开始 / 整理 / 揭晓"三种提示动画。
    // 开始动画只在真实控制台上播放：非 cout（回放 / 测试）会破坏逐字比对，
    // 且这段纯属观感，不改变任何数值结果。
    if (ctx.round == 1 && toConsole) {
        ConsoleUtil::printProgress("[魔术开始] 洗牌、切牌，准备第一轮发牌", ctx.animate);
    }

    for (; ctx.round <= 3; ++ctx.round) {
        os << "\n---------------- 第 " << ctx.round << " 轮 ----------------\n";

        Deck columns[3];
        ctx.deck.dealIntoColumns(columns);
        view.render(columns, options, os);
        ConsoleUtil::soundDeal(ctx.sound);

        ColumnChoice choice = chooser.choose(ctx.round, columns, ctx);
        if (choice.status == ColumnChoice::PAUSE) {
            ctx.interrupted = true;
            return;
        }

        gather(ctx.deck, columns, choice.column);
        ConsoleUtil::soundCollect(ctx.sound);
        if (ctx.recorder != NULL) {
            ctx.recorder->addStep(ctx.round, columns, choice.column + 1, ctx.deck);
        }
        if (toConsole) {
            ConsoleUtil::printProgress("[整理中] 已将选中的列放到中间，收牌完成",
                                       ctx.animate);
        } else {
            os << "  [整理中] 已将选中的列放到中间，收牌完成\n";
        }
    }
}
```

### A.2 魔术业务（多态基类与两个派生类）

#### MagicTrick.h（39 行）

```cpp
#ifndef MAGICTRICK_H
#define MAGICTRICK_H

#include "Deck.h"
#include <string>

class ReplayRecorder;  // 前向声明：录制器（阶段四）

// 魔术上下文：在牌堆之外携带玩家、轮数、牌面显示等状态
struct MagicContext {
    Deck deck;
    std::string playerName;
    int round;              // 当前轮数（1~3）
    bool showFaces;         // true=显示牌面 false=只显示位置
    bool interrupted;       // 观众按 P 暂停后置 true
    bool saved;             // 已保存到存档后置 true
    bool animate;           // 发牌逐张动画开关（阶段三）
    bool useColor;          // 花色颜色开关（阶段三）
    bool sound;             // 音效开关（阶段三）
    int gameMode;           // 0=观众模式 1=魔术师练习模式（阶段三）
    int forcedNumber;       // 迫牌魔术的目标牌编号（0=尚未选出），存档恢复用
    bool guessedRight;      // 本次魔术观众是否猜中（阶段三计分用）
    ReplayRecorder* recorder;  // 可选录制器（阶段四），NULL 表示不录制

    MagicContext()
        : round(1), showFaces(true), interrupted(false), saved(false),
          animate(true), useColor(true), sound(true), gameMode(0),
          forcedNumber(0), guessedRight(false), recorder(NULL) {}
};

// 抽象基类：所有魔术的公共接口
class MagicTrick {
public:
    virtual ~MagicTrick() {}                     // 虚析构，确保派生类正确释放
    virtual std::string name() const = 0;       // 魔术名称
    virtual void play(MagicContext& ctx) = 0;   // 执行一次完整魔术
};

#endif // MAGICTRICK_H
```

#### ClassicTrick.h（13 行）

```cpp
#ifndef CLASSICTRICK_H
#define CLASSICTRICK_H

#include "MagicTrick.h"

// 经典 21 张牌魔术：观众每轮指出目标牌所在列，三轮后目标落在第 11 位
class ClassicTrick : public MagicTrick {
public:
    std::string name() const;
    void play(MagicContext& ctx);
};

#endif // CLASSICTRICK_H
```

#### ClassicTrick.cpp（84 行）

```cpp
#include "ClassicTrick.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "ConsoleUtil.h"
#include "Deck.h"
#include "GameSettings.h"
#include "Prompt.h"
#include "RoundLoop.h"

namespace {

// 观众选列：读 Deck 重载的 >>（1/2/3 合法，P 暂停）
class AudienceChooser : public ColumnChooser {
public:
    AudienceChooser(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

    virtual ColumnChoice choose(int round, const Deck columns[3],
                               MagicContext& ctx) {
        (void)round;
        (void)columns;
        out_ << "\n  记住的牌在第几列？(1/2/3，P 暂停): ";
        in_ >> ctx.deck;   // >> 是 adapter，三种结局在 lastAnswer() 里
        Answer answer = ctx.deck.lastAnswer();
        if (!answer.hasValue()) return ColumnChoice::pause();
        return ColumnChoice::pick(answer.first - 1);
    }

private:
    std::istream& in_;
    std::ostream& out_;
};

}  // namespace

std::string ClassicTrick::name() const {
    return "经典 N 张牌魔术（15/21/27）";
}

void ClassicTrick::play(MagicContext& ctx) {
    const int targetIndex = GameSettings::targetIndexFor(ctx.deck.size());

    if (ctx.round < 1) ctx.round = 1;

    // 任务一.3 第 2 步：先提示观众默记一张牌，且不告知程序
    if (ctx.round == 1) {
        std::cout << "\n>>> 准备：我会把 " << ctx.deck.size()
                  << " 张牌分成三列铺开。\n";
        std::cout << ">>> 铺开后请默记其中一张，不要告诉程序。\n";
        Answer ready = Prompt::waitEnter(std::cin, std::cout,
                                         "  按回车开始第一轮（P 暂停）: ");
        if (ready.stopped()) {          // P 或输入结束都退回主菜单
            ctx.interrupted = true;
            return;
        }
    }

    AudienceChooser chooser(std::cin, std::cout);
    RoundLoop loop;
    loop.run(ctx, chooser, std::cout);
    if (ctx.interrupted) return;

    if (ctx.animate) {
        ConsoleUtil::printProgress("[揭晓中]", true, 3, 200);
    }
    std::ostringstream reveal;
    reveal << "★ 魔术揭晓：第 " << (targetIndex + 1) << " 张牌是 —— "
           << ctx.deck.at(targetIndex).toString();
    std::cout << "\n==================================================\n  ";
    ConsoleUtil::printHighlight(reveal.str(), ctx.useColor);
    std::cout << "\n==================================================\n";
    ctx.guessedRight = Prompt::askYesNo(std::cin, std::cout,
                                        "  这是你默记的那张牌吗？(y/n): ");
    if (ctx.guessedRight) {
        ConsoleUtil::soundSuccess(ctx.sound);
        std::cout << "  ✨ 魔术成功！\n\n";
    } else {
        ConsoleUtil::soundFail(ctx.sound);
        std::cout << "  ( 魔术未猜中，请确认每轮选择的列包含目标牌。\n\n";
    }
}
```

#### ForcedCardTrick.h（19 行）

```cpp
#ifndef FORCEDCARDTRICK_H
#define FORCEDCARDTRICK_H

#include "MagicTrick.h"

// 迫牌魔术：观众在第一轮自由点中任意一张牌，此后程序每轮把"含这张牌的列"
// 放到中间收牌。三轮后这张牌必然停在 (N-1)/2 号位（21 张时即第 11 位）。
// 与经典魔术的区别：经典是观众每轮自报"牌在哪列"，迫牌是程序替观众自动完成
// 定位与收牌，展示出来的牌面全程真实，不做任何暗换。
class ForcedCardTrick : public MagicTrick {
public:
    std::string name() const;
    void play(MagicContext& ctx);

    // 迫牌核心（公开以便自动化测试）：把含指定牌的列放到中间收牌
    static bool gatherToMiddle(Deck& deck, const Deck columns[3], int cardNumber);
};

#endif // FORCEDCARDTRICK_H
```

#### ForcedCardTrick.cpp（129 行）

```cpp
#include "ForcedCardTrick.h"

#include <iostream>
#include <sstream>
#include <string>

#include "ConsoleUtil.h"
#include "Deck.h"
#include "GameSettings.h"
#include "Prompt.h"
#include "RoundLoop.h"

namespace {

int findColumn(const Deck columns[3], int cardNumber) {
    for (int c = 0; c < 3; ++c) {
        for (int i = 0; i < columns[c].size(); ++i) {
            if (columns[c].at(i).number() == cardNumber) return c;
        }
    }
    return -1;
}

// 迫牌选列：第一轮由观众点牌，之后每轮自动定位含目标牌的那一列
class ForceChooser : public ColumnChooser {
public:
    ForceChooser(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

    virtual ColumnChoice choose(int round, const Deck columns[3],
                               MagicContext& ctx) {
        (void)round;
        if (ctx.forcedNumber == 0) {
            const int rows = columns[0].size();
            std::ostringstream hint;
            hint << "  [提示] 请输入“列号 行号”（如 2 4；列 1~3，行 1~"
                 << rows << "），或 P 暂停: ";
            Answer answer = Prompt::askPair(
                in_, out_, "\n  请点一张牌（列号 行号，如 2 4），P 暂停: ",
                rows, hint.str());
            if (!answer.hasValue()) return ColumnChoice::pause();
            const int col = answer.first - 1;
            const int row = answer.second - 1;
            ctx.forcedNumber = columns[col].at(row).number();
            out_ << "  [锁定] 你点中的牌是第 " << ctx.forcedNumber << " 号牌。\n";
            return ColumnChoice::pick(col);
        }

        // 第 2/3 轮由程序自动定位，但仍留暂停入口（P 暂停 / 回车继续）
        Answer ready = Prompt::waitEnter(in_, out_, "  回车继续，P 暂停: ");
        if (ready.stopped()) return ColumnChoice::pause();
        int selected = findColumn(columns, ctx.forcedNumber);
        if (selected < 0) {
            out_ << "  [异常] 目标牌不在牌堆中，本次迫牌中止。\n";
            return ColumnChoice::pause();
        }
        return ColumnChoice::pick(selected);
    }

private:
    std::istream& in_;
    std::ostream& out_;
};

}  // namespace

// 收牌规则：把含目标牌的列夹在另外两列中间。
// 三轮之后目标牌的位置收敛到 (N-1)/2，因此牌面展示与实际收牌完全一致，
// 观众按看到的牌面即可自行推算出最终结果，不存在"暗换牌"。
bool ForcedCardTrick::gatherToMiddle(Deck& deck, const Deck columns[3],
                                     int cardNumber) {
    int selected = findColumn(columns, cardNumber);
    if (selected < 0) return false;  // 目标牌不在本局牌堆中，保持原状
    RoundLoop::gather(deck, columns, selected);
    return true;
}

std::string ForcedCardTrick::name() const {
    return "迫牌魔术（任意选牌，自动迫位）";
}

void ForcedCardTrick::play(MagicContext& ctx) {
    const int targetIndex = GameSettings::targetIndexFor(ctx.deck.size());

    // 目标牌号来自上下文：新局为 0（第一轮让观众点牌），读档则沿用存档里的值。
    // 旧存档没有 forced= 行却停在第 2/3 轮时，剩余轮数不足以收敛到中心，
    // 退回第 1 轮重来 —— "三轮必到中心"对任意起手牌堆都成立。
    if (ctx.forcedNumber <= 0 || ctx.forcedNumber > ctx.deck.size()) {
        ctx.forcedNumber = 0;
        if (ctx.round > 1) {
            std::cout << "  [提示] 该存档没有记录目标牌，将回到第 1 轮重新开始。\n";
            ctx.round = 1;
        }
    }

    std::cout << "\n>>> 迫牌魔术：你随便点中一张牌，我让你自己看着它停到第 "
              << (targetIndex + 1) << " 位。\n";
    std::cout << ">>> 每轮我都把含这张牌的那一列夹到中间收牌，三轮必到位。\n";

    ForceChooser chooser(std::cin, std::cout);
    RoundLoop loop;
    loop.run(ctx, chooser, std::cout);
    if (ctx.interrupted) return;

    // 揭晓前校验：算出来的结果必须真的等于观众点中的那张牌
    const Card& result = ctx.deck.at(targetIndex);
    if (result.number() != ctx.forcedNumber) {
        std::cout << "\n  [错误] 迫牌失败：第 " << (targetIndex + 1)
                  << " 位上不是目标牌，请检查洗牌与发牌逻辑。\n";
    }

    if (ctx.animate) {
        ConsoleUtil::printProgress("[揭晓中]", true, 3, 200);
    }
    std::ostringstream reveal;
    reveal << "★ 你点的牌是 —— 第 " << (targetIndex + 1) << " 位上的："
           << result.toString();
    std::cout << "\n==================================================\n  ";
    ConsoleUtil::printHighlight(reveal.str(), ctx.useColor);
    std::cout << "\n==================================================\n";
    ctx.guessedRight = Prompt::askYesNo(std::cin, std::cout,
                                        "  这是你点中的那张牌吗？(y/n): ");
    if (ctx.guessedRight) {
        ConsoleUtil::soundSuccess(ctx.sound);
        std::cout << "  ✨ 迫牌成功！\n\n";
    } else {
        ConsoleUtil::soundFail(ctx.sound);
        std::cout << "  ( 本次迫牌未达到预期。\n\n";
    }
}
```

### A.3 持久化与配置（SaveManager / SafeFileName / ScoreManager / ReplayManager / GameSettings）

#### GameSettings.h（51 行）

```cpp
#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

#include <vector>

// 游戏参数设置：牌堆规模、显示模式、动画/颜色/音效、计分模式
class GameSettings {
public:
    static const int MODE_AUDIENCE = 0;  // 观众模式：按猜中与否计分
    static const int MODE_MAGICIAN = 1;  // 魔术师练习模式：按完成时间计分

    static const int FACE_NUMBER = 0;    // 数字牌面（1..N）
    static const int FACE_POKER  = 1;    // 标准扑克牌面（花色+点数）

private:
    int deckSize_;   // 15 / 21 / 27
    bool showFaces_; // true=显示牌面 false=只显示位置
    bool animate_;   // 发牌逐张动画
    bool useColor_;  // 花色颜色
    bool sound_;     // 音效
    int faceMode_;   // FACE_NUMBER / FACE_POKER
    int gameMode_;   // MODE_AUDIENCE / MODE_MAGICIAN

public:
    GameSettings();

    int  deckSize() const { return deckSize_; }
    bool showFaces() const { return showFaces_; }
    bool animate() const { return animate_; }
    bool useColor() const { return useColor_; }
    bool sound() const { return sound_; }
    int  faceMode() const { return faceMode_; }
    int  gameMode() const { return gameMode_; }

    void setDeckSize(int n);
    void setShowFaces(bool v) { showFaces_ = v; }
    void setAnimate(bool v) { animate_ = v; }
    void setUseColor(bool v) { useColor_ = v; }
    void setSound(bool v) { sound_ = v; }
    void setFaceMode(int m) { faceMode_ = (m == FACE_POKER) ? FACE_POKER : FACE_NUMBER; }
    void setGameMode(int m);

    // 支持的牌堆规模
    static std::vector<int> supportedSizes();
    static bool isValidSize(int n);

    // 三轮后目标牌的下标（纯函数）：(N-1)/2，N 需为 3 的倍数
    static int targetIndexFor(int n);
};

#endif // GAMESETTINGS_H
```

#### GameSettings.cpp（37 行）

```cpp
#include "GameSettings.h"

#include <algorithm>

GameSettings::GameSettings()
    : deckSize_(21), showFaces_(true), animate_(true),
      useColor_(true), sound_(true), faceMode_(FACE_NUMBER),
      gameMode_(MODE_AUDIENCE) {}

void GameSettings::setDeckSize(int n) {
    if (isValidSize(n)) deckSize_ = n;
}

void GameSettings::setGameMode(int m) {
    if (m == MODE_AUDIENCE || m == MODE_MAGICIAN) gameMode_ = m;
}

std::vector<int> GameSettings::supportedSizes() {
    std::vector<int> sizes;
    sizes.push_back(15);
    sizes.push_back(21);
    sizes.push_back(27);
    return sizes;
}

bool GameSettings::isValidSize(int n) {
    std::vector<int> sizes = supportedSizes();
    return std::find(sizes.begin(), sizes.end(), n) != sizes.end();
}

int GameSettings::targetIndexFor(int n) {
    // 泛化推导：三轮收牌把目标牌位置 p 映射为 m + floor(p/3)（m=N/3，选中列置中）。
    // 解不动点 p = m + floor(p/3)，对 N=3m 得 p = (N-1)/2。
    // 验证：N=21→10、N=15→7、N=27→13。
    if (n <= 0) return 0;              // 防御非法规模
    return (n - 1) / 2;
}
```

#### ScoreManager.h（63 行）

```cpp
#ifndef SCOREMANAGER_H
#define SCOREMANAGER_H

#include <string>
#include <vector>

// 单条计分状态（观众模式或魔术师模式共用）
struct ScoreState {
    int score;          // 当前积分
    int streak;         // 当前连续猜中次数
    int bestStreak;     // 最高连续猜中次数
    int correctCount;   // 累计猜中次数
    int playCount;      // 累计游戏次数

    ScoreState()
        : score(0), streak(0), bestStreak(0), correctCount(0), playCount(0) {}
};

// 排行榜条目：一个玩家在一个模式下的历史最佳（累计分只增不减，
// 魔术师模式另记最快用时；观众模式该字段为 0）
struct RankEntry {
    std::string name;
    int score;
    std::string mode;    // "audience" / "magician"
    double bestSeconds;  // 最快用时（秒）；负值表示没有记录

    RankEntry() : score(0), bestSeconds(-1.0) {}
    RankEntry(const std::string& n, int s, const std::string& m,
              double sec = -1.0)
        : name(n), score(s), mode(m), bestSeconds(sec) {}
};

// 计分与排行榜管理
class ScoreManager {
private:
    std::string rankingFile_;

public:
    explicit ScoreManager(const std::string& file = "ranking.txt");

    // —— 计分规则（纯函数，便于测试）——
    // 观众模式：猜中 +10 且连击+1，猜错 -5 且连击清零
    static void applyAudience(ScoreState& st, bool guessedRight);
    // 魔术师模式：按用时（秒）计分，60 分满分线性递减至最低 10 分
    static int scoreForSeconds(double seconds);

    // —— 排行榜持久化 ——
    // 口径是"累计分"：同一玩家同一模式只保留一条，分数只增不减；
    // seconds 仅在魔术师模式使用，记录最快用时（0 表示本次不提供）
    bool addRecord(const std::string& name, int score, const std::string& mode,
                   double seconds = 0.0);
    std::vector<RankEntry> loadRanking() const;   // 全部记录，已按分数降序
    void printRanking() const;                    // 控制台只显示前 10 名

    // 该玩家在该模式下的历史累计分（没有记录返回 0），用于跨局、跨会话续算
    int bestScoreFor(const std::string& name, const std::string& mode) const;

    // 该玩家在该模式下的历史最快用时（秒，没有记录返回 -1）。
    // 只对魔术师模式有意义：用时能区分"0 秒内完成"和"没有记录"，所以用负值表示后者。
    double bestSecondsFor(const std::string& name, const std::string& mode) const;
};

#endif // SCOREMANAGER_H
```

#### ScoreManager.cpp（210 行）

```cpp
#include "ScoreManager.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {

// 按条目分数降序排列；同分按姓名升序，保证排序稳定可预测
bool rankLess(const RankEntry& a, const RankEntry& b) {
    if (a.score != b.score) return a.score > b.score;
    return a.name < b.name;
}

// 去掉玩家名中的换行/竖线，避免破坏排行榜文本格式
std::string sanitizeRankName(const std::string& name) {
    std::string out;
    for (size_t i = 0; i < name.size() && out.size() < 32; ++i) {
        char c = name[i];
        if (c == '\n' || c == '\r' || c == '|') out.push_back('_');
        else out.push_back(c);
    }
    if (out.empty()) out = "anonymous";
    return out;
}

}  // namespace

ScoreManager::ScoreManager(const std::string& file) : rankingFile_(file) {}

void ScoreManager::applyAudience(ScoreState& st, bool guessedRight) {
    ++st.playCount;
    if (guessedRight) {
        st.score += 10;
        ++st.streak;
        ++st.correctCount;
        if (st.streak > st.bestStreak) st.bestStreak = st.streak;
    } else {
        st.score -= 5;
        st.streak = 0;
    }
}

int ScoreManager::scoreForSeconds(double seconds) {
    // 60 秒内完成得满分 60；每多 1 秒扣 1 分，最低 10 分
    if (seconds < 0) seconds = 0;
    int s = 60 - static_cast<int>(std::floor(seconds));
    if (s < 10) s = 10;
    if (s > 60) s = 60;
    return s;
}

bool ScoreManager::addRecord(const std::string& name, int score,
                             const std::string& mode, double seconds) {
    try {
        std::vector<RankEntry> entries = loadRanking();
        const std::string nm = sanitizeRankName(name);
        // 同一玩家、同一模式只保留一条：分数取高、用时取低
        bool merged = false;
        // 用时只对魔术师模式有意义；观众模式传进来的值一律忽略
        const bool withTime = (mode == "magician") && (seconds >= 0.0);
        for (size_t i = 0; i < entries.size(); ++i) {
            if (entries[i].name == nm && entries[i].mode == mode) {
                if (score > entries[i].score) entries[i].score = score;
                if (withTime &&
                    (entries[i].bestSeconds < 0.0 ||
                     seconds < entries[i].bestSeconds)) {
                    entries[i].bestSeconds = seconds;
                }
                merged = true;
                break;
            }
        }
        if (!merged) {
            entries.push_back(RankEntry(nm, score, mode,
                                        withTime ? seconds : -1.0));
        }
        std::sort(entries.begin(), entries.end(), rankLess);
        // 注意：文件里保留全部条目，只在显示时截前 10。
        // 若在这里截断，被挤出前 10 的玩家会把累计分弄丢，下一局又从 0 起算。

        std::ofstream out(rankingFile_.c_str(), std::ios::trunc);
        if (!out) return false;
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out << "RANKING_V1\n";
        for (size_t i = 0; i < entries.size(); ++i) {
            out << entries[i].name << "|" << entries[i].score << "|"
                << entries[i].mode;
            // 用时字段按需写出（只有魔术师且有记录才写），观众条目与旧数据保持三字段形态
            if (entries[i].bestSeconds >= 0.0) {
                out << "|" << std::fixed << std::setprecision(2)
                    << entries[i].bestSeconds;
            }
            out << "\n";
        }
        out.close();
        return true;
    } catch (const std::ios_base::failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

int ScoreManager::bestScoreFor(const std::string& name,
                               const std::string& mode) const {
    const std::string nm = sanitizeRankName(name);
    std::vector<RankEntry> entries = loadRanking();
    int best = 0;
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].name == nm && entries[i].mode == mode &&
            entries[i].score > best) {
            best = entries[i].score;
        }
    }
    return best;
}

double ScoreManager::bestSecondsFor(const std::string& name,
                                    const std::string& mode) const {
    const std::string nm = sanitizeRankName(name);
    std::vector<RankEntry> entries = loadRanking();
    double best = -1.0;
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].name != nm || entries[i].mode != mode) continue;
        if (entries[i].bestSeconds < 0.0) continue;
        if (best < 0.0 || entries[i].bestSeconds < best) {
            best = entries[i].bestSeconds;
        }
    }
    return best;
}

std::vector<RankEntry> ScoreManager::loadRanking() const {
    std::vector<RankEntry> entries;
    try {
        std::ifstream in(rankingFile_.c_str());
        if (!in) return entries;
        in.exceptions(std::ios::badbit);

        std::string line;
        if (!std::getline(in, line) || line != "RANKING_V1") return entries;

        while (std::getline(in, line)) {
            if (line.empty()) continue;
            std::string name, mode;
            int score = 0;
            double seconds = -1.0;
            size_t p1 = line.find('|');
            size_t p2 = (p1 == std::string::npos) ? std::string::npos
                                                  : line.find('|', p1 + 1);
            if (p1 == std::string::npos || p2 == std::string::npos) continue;
            name = line.substr(0, p1);
            // 模式之后可能还有"|用时"（可选字段），旧数据没有也能读
            size_t p3 = line.find('|', p2 + 1);
            mode = (p3 == std::string::npos) ? line.substr(p2 + 1)
                                             : line.substr(p2 + 1, p3 - p2 - 1);
            std::istringstream iss(line.substr(p1 + 1, p2 - p1 - 1));
            if (!(iss >> score)) continue;
            if (p3 != std::string::npos) {
                std::istringstream ts(line.substr(p3 + 1));
                if (!(ts >> seconds)) seconds = -1.0;
                if (seconds < 0.0) seconds = -1.0;
            } else {
                seconds = -1.0;   // 旧数据没有该字段：无记录
            }
            entries.push_back(RankEntry(name, score, mode, seconds));
        }
        std::sort(entries.begin(), entries.end(), rankLess);
    } catch (const std::ios_base::failure&) {
        return std::vector<RankEntry>();
    } catch (const std::exception&) {
        return std::vector<RankEntry>();
    }
    return entries;
}

void ScoreManager::printRanking() const {
    std::vector<RankEntry> entries = loadRanking();
    std::cout << "\n========== 排行榜 TOP 10 ==========\n";
    if (entries.empty()) {
        std::cout << "  暂无记录。\n";
        return;
    }
    std::cout << "  " << std::left << std::setw(8) << "名次"
              << std::setw(20) << "玩家" << std::setw(10) << "累计分"
              << std::setw(14) << "最快用时" << "模式\n";
    std::cout << "  ----------------------------------------------------------\n";
    // 排序后第一条即历史最高分，单独标出
    std::cout << "  历史最高累计：" << entries[0].score << "（"
              << entries[0].name << "）\n\n";
    const size_t shown = (entries.size() < 10) ? entries.size() : 10;
    for (size_t i = 0; i < shown; ++i) {
        std::ostringstream timeText;
        if (entries[i].bestSeconds >= 0.0) {
            timeText << std::fixed << std::setprecision(1)
                     << entries[i].bestSeconds << " 秒";
        } else {
            timeText << "-";
        }
        std::cout << "  " << std::left << std::setw(8) << (i + 1)
                  << std::setw(20) << entries[i].name
                  << std::setw(10) << entries[i].score
                  << std::setw(14) << timeText.str()
                  << (entries[i].mode == "magician" ? "魔术师" : "观众") << "\n";
    }
}
```

#### SaveManager.h（41 行）

```cpp
#ifndef SAVEMANAGER_H
#define SAVEMANAGER_H

#include "MagicTrick.h"
#include <string>
#include <vector>

// 存档数据结构：保存玩家、牌堆、魔术类型、轮数与进度
struct SaveData {
    std::string playerName;
    Deck deck;
    int trickType;      // 0=经典 1=迫牌
    int round;          // 1~3
    bool showFaces;
    int score;
    int forcedNumber;   // 迫牌魔术的目标牌编号（经典魔术为 0）
    int gameMode;       // 0=观众 1=魔术师，恢复后计分方式要和存档一致
    int faceMode;       // 0=数字牌面 1=扑克牌面

    SaveData()
        : trickType(0), round(1), showFaces(true), score(0), forcedNumber(0),
          gameMode(0), faceMode(0) {}
};

// 存档管理：每个玩家一个独立文件，文件名做安全化处理
class SaveManager {
private:
    std::string dir_;
    // 文件名编码/还原统一由 SafeFileName 负责，这里不再各写一份

public:
    explicit SaveManager(const std::string& directory = "saves");

    std::string pathFor(const std::string& player) const;
    bool exists(const std::string& player) const;
    bool save(const SaveData& data);   // 失败返回 false，不抛异常
    bool load(const std::string& player, SaveData& data);
    std::vector<std::string> listPlayers() const;
};

#endif // SAVEMANAGER_H
```

#### SaveManager.cpp（134 行）

```cpp
#include "SaveManager.h"

#include "CardCodec.h"
#include "SafeFileName.h"

#include <cctype>
#include <cstdlib>
#include <direct.h>
#include <fstream>
#include <io.h>
#include <sstream>
#include <string>

namespace {

bool ensureDirectory(const std::string& path) {
    if (_access(path.c_str(), 0) == 0) return true;
    return _mkdir(path.c_str()) == 0 || errno == EEXIST;
}

}  // namespace

SaveManager::SaveManager(const std::string& directory) : dir_(directory) {}

std::string SaveManager::pathFor(const std::string& player) const {
    // 编码与还原都由 SafeFileName 统一负责（.sav 与 .rpl 共用）
    return dir_ + "/" + SafeFileName::encode(player) + ".sav";
}

bool SaveManager::exists(const std::string& player) const {
    std::ifstream in(pathFor(player).c_str());
    return in.good();
}

bool SaveManager::save(const SaveData& data) {
    try {
        if (!ensureDirectory(dir_)) return false;

        std::ofstream out(pathFor(data.playerName).c_str(), std::ios::trunc);
        if (!out) return false;
        out.exceptions(std::ios::failbit | std::ios::badbit);

        out << "MAGIC_SAVE_V1\n";
        out << "player=" << data.playerName << "\n";
        out << "trick=" << data.trickType << "\n";
        out << "round=" << data.round << "\n";
        out << "show=" << (data.showFaces ? 1 : 0) << "\n";
        out << "score=" << data.score << "\n";
        out << "forced=" << data.forcedNumber << "\n";
        out << "mode=" << data.gameMode << "\n";
        out << "face=" << data.faceMode << "\n";
        out << "cards=" << data.deck.size() << "\n";
        for (int i = 0; i < data.deck.size(); ++i) {
            out << CardCodec::encode(data.deck.at(i), ' ') << "\n";
        }
        out.close();
        return true;
    } catch (const std::ios_base::failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

bool SaveManager::load(const std::string& player, SaveData& data) {
    try {
        std::ifstream in(pathFor(player).c_str());
        if (!in) return false;
        in.exceptions(std::ios::badbit);

        std::string line;
        if (!std::getline(in, line) || line != "MAGIC_SAVE_V1") return false;

        data = SaveData();
        data.playerName = player;
        int n = -1;

        while (std::getline(in, line)) {
            if (line.compare(0, 7, "player=") == 0) {
                data.playerName = line.substr(7);
            } else if (line.compare(0, 6, "trick=") == 0) {
                data.trickType = std::atoi(line.substr(6).c_str());
            } else if (line.compare(0, 6, "round=") == 0) {
                data.round = std::atoi(line.substr(6).c_str());
            } else if (line.compare(0, 5, "show=") == 0) {
                data.showFaces = (std::atoi(line.substr(5).c_str()) != 0);
            } else if (line.compare(0, 6, "score=") == 0) {
                data.score = std::atoi(line.substr(6).c_str());
            } else if (line.compare(0, 7, "forced=") == 0) {
                data.forcedNumber = std::atoi(line.substr(7).c_str());
            } else if (line.compare(0, 5, "mode=") == 0) {
                // 旧存档没有这两行，保持默认值即可（观众模式 + 数字牌面）
                data.gameMode = std::atoi(line.substr(5).c_str());
            } else if (line.compare(0, 5, "face=") == 0) {
                data.faceMode = std::atoi(line.substr(5).c_str());
            } else if (line.compare(0, 6, "cards=") == 0) {
                n = std::atoi(line.substr(6).c_str());
            } else if (!line.empty()) {
                // 牌的语法与合法性判断统一交给 CardCodec
                Card card;
                if (!CardCodec::decode(line, ' ', card)) return false;
                data.deck.append(card);
            }
        }

        if (n < 0 || data.deck.size() != n) return false;
        if (data.round < 1 || data.round > 3) return false;
        return true;
    } catch (const std::ios_base::failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

std::vector<std::string> SaveManager::listPlayers() const {
    std::vector<std::string> players;
    std::string pattern = dir_ + "/*.sav";
    intptr_t handle = 0;
    struct _finddata_t info;

    handle = _findfirst(pattern.c_str(), &info);
    if (handle == -1) return players;

    do {
        std::string name = info.name;
        if (name.size() <= 4) continue;                        // 跳过异常的短文件名
        // 文件名是百分号编码，列表里要还原成玩家真正的名字
        players.push_back(SafeFileName::decode(name.substr(0, name.size() - 4)));
    } while (_findnext(handle, &info) == 0);

    _findclose(handle);
    return players;
}
```

#### SafeFileName.h（17 行）

```cpp
#ifndef SAFEFILENAME_H
#define SAFEFILENAME_H

#include <string>

// 玩家名 → 文件名的唯一实现。
// 不能用"非字母数字一律替换成下划线"：中文名会全部退化成 ___，
// 不同玩家（以及不同回放）就会撞到同一个文件。这里按字节百分号编码。
class SafeFileName {
public:
    // 编码长度上限，防止超长名字撑爆路径
    static std::string encode(const std::string& name, size_t maxLength = 120);
    // 还原显示用名字；非编码字符原样返回
    static std::string decode(const std::string& stem);
};

#endif // SAFEFILENAME_H
```

#### SafeFileName.cpp（54 行）

```cpp
#include "SafeFileName.h"

namespace {

const char* const kHex = "0123456789ABCDEF";

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

bool isPlainChar(unsigned char c) {
    if (c >= 'a' && c <= 'z') return true;
    if (c >= 'A' && c <= 'Z') return true;
    if (c >= '0' && c <= '9') return true;
    return c == '_' || c == '-';
}

}  // namespace

std::string SafeFileName::encode(const std::string& name, size_t maxLength) {
    std::string out;
    for (size_t i = 0; i < name.size() && out.size() + 3 <= maxLength; ++i) {
        unsigned char c = static_cast<unsigned char>(name[i]);
        if (isPlainChar(c)) {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back('%');
            out.push_back(kHex[c >> 4]);
            out.push_back(kHex[c & 0x0F]);
        }
    }
    if (out.empty()) out = "anonymous";
    return out;
}

std::string SafeFileName::decode(const std::string& stem) {
    std::string out;
    for (size_t i = 0; i < stem.size(); ++i) {
        if (stem[i] == '%' && i + 2 < stem.size()) {
            int hi = hexValue(stem[i + 1]);
            int lo = hexValue(stem[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out.push_back(static_cast<char>(hi * 16 + lo));
                i += 2;
                continue;
            }
        }
        out.push_back(stem[i]);
    }
    return out;
}
```

#### ReplayManager.h（77 行）

```cpp
#ifndef REPLAYMANAGER_H
#define REPLAYMANAGER_H

#include "Deck.h"
#include <iostream>
#include <string>
#include <vector>

// 单轮回放快照：发牌后的三列、观众选择、收牌后的牌堆
struct ReplayStep {
    int round;           // 轮号 1~3
    Deck columns[3];     // 发牌后的三列
    int selected;        // 观众选择的列（1/2/3）
    Deck deckAfter;      // 收牌后的整叠牌

    ReplayStep() : round(0), selected(0) {}
};

// 一局完整回放记录
struct ReplayRecord {
    std::string playerName;
    int trickType;       // 0=经典 1=迫牌
    int deckSize;        // 15/21/27
    bool showFaces;      // 是否显示牌面
    int finalIndex;      // 揭示位索引
    bool guessedRight;   // 是否猜中
    std::vector<ReplayStep> steps;

    ReplayRecord()
        : trickType(0), deckSize(21), showFaces(true),
          finalIndex(0), guessedRight(false) {}
};

// 录制器：魔术进行中逐轮累积步骤，结束后产出 ReplayRecord
class ReplayRecorder {
private:
    ReplayRecord record_;
    bool recording_;

public:
    ReplayRecorder();
    void begin(const std::string& player, int trickType, int deckSize,
               bool showFaces, int finalIndex);
    void addStep(int round, const Deck columns[3], int selected,
                 const Deck& deckAfter);
    // 结束录制并设置结果，返回完整记录
    ReplayRecord finish(bool guessedRight);
    bool isRecording() const { return recording_; }
};

// 回放管理：文件持久化、列出、逐步回放
class ReplayManager {
private:
    std::string dir_;
    // 文件名编码交给 SafeFileName，和存档共用一套规则

    // 把牌堆序列化为一行：num,suit,rank,mode;...（实现委托 CardCodec）
    static std::string serializeDeck(const Deck& deck);
    static bool parseDeck(const std::string& line, Deck& deck);

public:
    explicit ReplayManager(const std::string& directory = "replays");

    bool save(const ReplayRecord& rec, std::string* outFile = NULL);
    bool load(const std::string& file, ReplayRecord& rec);
    std::vector<std::string> list() const;          // 返回文件名列表
    std::string displayName(const std::string& file) const;

    // 逐步回放：每步等待回车确认；useColor 控制花色着色
    void playback(const ReplayRecord& rec, std::istream& in,
                  bool useColor, bool animate) const;
    // 单独打印某一步（供测试与回放复用）
    static void printStep(std::ostream& os, const ReplayStep& step,
                          bool showFaces, bool useColor);
};

#endif // REPLAYMANAGER_H
```

#### ReplayManager.cpp（225 行）

```cpp
#include "ReplayManager.h"

#include "CardCodec.h"
#include "ConsoleUtil.h"
#include "Prompt.h"
#include "SafeFileName.h"
#include "TableView.h"

#include <cctype>
#include <cstdlib>
#include <direct.h>
#include <fstream>
#include <iomanip>
#include <io.h>
#include <sstream>

namespace {

bool ensureDirectory(const std::string& path) {
    if (_access(path.c_str(), 0) == 0) return true;
    return _mkdir(path.c_str()) == 0 || errno == EEXIST;
}

}  // namespace

// —— ReplayRecorder ——

ReplayRecorder::ReplayRecorder() : recording_(false) {}

void ReplayRecorder::begin(const std::string& player, int trickType,
                           int deckSize, bool showFaces, int finalIndex) {
    record_ = ReplayRecord();
    record_.playerName = player;
    record_.trickType = trickType;
    record_.deckSize = deckSize;
    record_.showFaces = showFaces;
    record_.finalIndex = finalIndex;
    recording_ = true;
}

void ReplayRecorder::addStep(int round, const Deck columns[3], int selected,
                             const Deck& deckAfter) {
    if (!recording_) return;
    ReplayStep step;
    step.round = round;
    step.selected = selected;
    for (int c = 0; c < 3; ++c) step.columns[c] = columns[c];
    step.deckAfter = deckAfter;
    record_.steps.push_back(step);
}

ReplayRecord ReplayRecorder::finish(bool guessedRight) {
    record_.guessedRight = guessedRight;
    recording_ = false;
    return record_;
}

// —— ReplayManager ——

ReplayManager::ReplayManager(const std::string& directory) : dir_(directory) {}

std::string ReplayManager::serializeDeck(const Deck& deck) {
    // .rpl 用逗号分隔字段、分号分隔牌；语法与校验都在 CardCodec
    return CardCodec::encodeDeck(deck, ',', ';');
}

bool ReplayManager::parseDeck(const std::string& line, Deck& deck) {
    return CardCodec::decodeDeck(line, ',', ';', deck);
}

bool ReplayManager::save(const ReplayRecord& rec, std::string* outFile) {
    try {
        if (!ensureDirectory(dir_)) return false;
        // 文件名：玩家_s_魔术类型_s_序号，避免同名覆盖
        std::string base = SafeFileName::encode(rec.playerName);
        std::string file;
        for (int seq = 1; seq < 1000; ++seq) {
            std::ostringstream name;
            name << base << "_" << rec.trickType << "_" << seq << ".rpl";
            file = dir_ + "/" + name.str();
            if (_access(file.c_str(), 0) != 0) break;
        }
        std::ofstream out(file.c_str(), std::ios::trunc);
        if (!out) return false;
        out.exceptions(std::ios::failbit | std::ios::badbit);

        out << "REPLAY_V1\n";
        out << "player=" << rec.playerName << "\n";
        out << "trick=" << rec.trickType << "\n";
        out << "size=" << rec.deckSize << "\n";
        out << "show=" << (rec.showFaces ? 1 : 0) << "\n";
        out << "final=" << rec.finalIndex << "\n";
        out << "right=" << (rec.guessedRight ? 1 : 0) << "\n";
        out << "steps=" << rec.steps.size() << "\n";
        for (size_t i = 0; i < rec.steps.size(); ++i) {
            const ReplayStep& s = rec.steps[i];
            out << "[step]\n";
            out << "round=" << s.round << "\n";
            out << "sel=" << s.selected << "\n";
            out << "c0=" << serializeDeck(s.columns[0]) << "\n";
            out << "c1=" << serializeDeck(s.columns[1]) << "\n";
            out << "c2=" << serializeDeck(s.columns[2]) << "\n";
            out << "after=" << serializeDeck(s.deckAfter) << "\n";
            out << "[/step]\n";
        }
        out.close();
        if (outFile) *outFile = file;
        return true;
    } catch (const std::ios_base::failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

bool ReplayManager::load(const std::string& file, ReplayRecord& rec) {
    try {
        std::ifstream in(file.c_str());
        if (!in) return false;
        in.exceptions(std::ios::badbit);

        std::string line;
        if (!std::getline(in, line) || line != "REPLAY_V1") return false;
        rec = ReplayRecord();
        int nSteps = -1;

        while (std::getline(in, line)) {
            if (line == "[step]") {
                ReplayStep step;
                while (std::getline(in, line) && line != "[/step]") {
                    if (line.compare(0, 6, "round=") == 0) {
                        step.round = std::atoi(line.substr(6).c_str());
                    } else if (line.compare(0, 4, "sel=") == 0) {
                        step.selected = std::atoi(line.substr(4).c_str());
                    } else if (line.compare(0, 3, "c0=") == 0) {
                        if (!parseDeck(line.substr(3), step.columns[0])) return false;
                    } else if (line.compare(0, 3, "c1=") == 0) {
                        if (!parseDeck(line.substr(3), step.columns[1])) return false;
                    } else if (line.compare(0, 3, "c2=") == 0) {
                        if (!parseDeck(line.substr(3), step.columns[2])) return false;
                    } else if (line.compare(0, 6, "after=") == 0) {
                        if (!parseDeck(line.substr(6), step.deckAfter)) return false;
                    }
                }
                rec.steps.push_back(step);
            } else if (line.compare(0, 7, "player=") == 0) {
                rec.playerName = line.substr(7);
            } else if (line.compare(0, 6, "trick=") == 0) {
                rec.trickType = std::atoi(line.substr(6).c_str());
            } else if (line.compare(0, 5, "size=") == 0) {
                rec.deckSize = std::atoi(line.substr(5).c_str());
            } else if (line.compare(0, 5, "show=") == 0) {
                rec.showFaces = (std::atoi(line.substr(5).c_str()) != 0);
            } else if (line.compare(0, 6, "final=") == 0) {
                rec.finalIndex = std::atoi(line.substr(6).c_str());
            } else if (line.compare(0, 6, "right=") == 0) {
                rec.guessedRight = (std::atoi(line.substr(6).c_str()) != 0);
            } else if (line.compare(0, 6, "steps=") == 0) {
                nSteps = std::atoi(line.substr(6).c_str());
            }
        }
        if (nSteps < 0 || static_cast<int>(rec.steps.size()) != nSteps) return false;
        return true;
    } catch (const std::ios_base::failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

std::vector<std::string> ReplayManager::list() const {
    std::vector<std::string> files;
    std::string pattern = dir_ + "/*.rpl";
    intptr_t handle = 0;
    struct _finddata_t info;
    handle = _findfirst(pattern.c_str(), &info);
    if (handle == -1) return files;
    do {
        files.push_back(dir_ + "/" + info.name);
    } while (_findnext(handle, &info) == 0);
    _findclose(handle);
    return files;
}

std::string ReplayManager::displayName(const std::string& file) const {
    size_t slash = file.find_last_of("/\\");
    std::string name = (slash == std::string::npos) ? file : file.substr(slash + 1);
    return SafeFileName::decode(name);   // 把百分号编码还原成可读的玩家名
}

void ReplayManager::printStep(std::ostream& os, const ReplayStep& step,
                              bool showFaces, bool useColor) {
    os << "\n  ---- 第 " << step.round << " 轮：发牌后 ----\n";
    TableView view;
    view.render(step.columns, TableViewOptions(showFaces, useColor, false), os);
    os << "  >>> 观众选择了第 " << step.selected << " 列\n";
}

void ReplayManager::playback(const ReplayRecord& rec, std::istream& in,
                             bool useColor, bool animate) const {
    std::cout << "\n========== 魔术回放 ==========\n";
    std::cout << "  玩家: " << rec.playerName
              << "　魔术: " << (rec.trickType == 1 ? "迫牌" : "经典")
              << "　牌堆: " << rec.deckSize << " 张\n";
    for (size_t i = 0; i < rec.steps.size(); ++i) {
        printStep(std::cout, rec.steps[i], rec.showFaces, useColor);
        if (animate) ConsoleUtil::sleepMs(200);
        Prompt::waitEnter(in, std::cout, "  [按回车继续] ");   // 回放不响应暂停
    }

    if (rec.steps.empty()) {
        std::cout << "\n  [提示] 该回放没有记录任何轮次。\n";
        std::cout << "========== 回放结束 ==========\n";
        return;
    }

    std::cout << "\n  ---- 揭晓 ----\n";
    const ReplayStep& last = rec.steps.back();
    std::ostringstream reveal;
    reveal << "第 " << (rec.finalIndex + 1) << " 张牌是 —— "
           << last.deckAfter.at(rec.finalIndex).toString();
    ConsoleUtil::printHighlight(reveal.str(), useColor);
    std::cout << "\n  " << (rec.guessedRight ? "观众猜中了 ✓" : "观众未猜中") << "\n";
    std::cout << "========== 回放结束 ==========\n";
}
```

### A.4 主控与入口（Game / main）

#### Game.h（50 行）

```cpp
#ifndef GAME_H
#define GAME_H

#include "MagicTrick.h"
#include "SaveManager.h"
#include "GameSettings.h"
#include "ScoreManager.h"
#include "ReplayManager.h"
#include <memory>
#include <string>

// 主控：菜单、多态调度、暂停恢复、存档
class Game {
private:
    SaveManager saveManager_;
    ScoreManager scoreManager_;
    ReplayManager replayManager_;
    GameSettings settings_;
    std::string playerName_;
    int trickType_;
    int score_;
    bool showFaces_;
    bool wantReplay_;             // 本局是否录制回放
    ScoreState scoreState_;       // 当前计分状态
    double bestSeconds_;          // 魔术师模式最快用时（负值表示还没有记录）

    int readInt(int minVal, int maxVal);
    std::string readLine();
    // 设置 → 上下文：字段映射只在这里写一次，新增字段不必改两处
    MagicContext assembleContext() const;
    // 两条开局路径共用的运行期提问（音效、录制）
    void askRuntimeOptions(MagicContext& ctx);
    // 造出对应魔术并跑完（含暂停后的重跑）
    void runTrick(MagicContext& ctx);
    void newGame();
    void continueGame();
    void playTrick(MagicContext& ctx, MagicTrick& trick);
    void pauseMenu(MagicContext& ctx, MagicTrick& trick);
    void showCurrentDeck(const MagicContext& ctx) const;   // 暂停时查看当前牌堆
    void previewDeck();                                    // 主菜单牌堆预览
    void settleScore(MagicContext& ctx, double elapsedSeconds);
    void showScore() const;
    void replayMenu();             // 回放列表与播放入口

public:
    Game();
    void run();
};

#endif // GAME_H
```

#### Game.cpp（429 行）

```cpp
#include "Game.h"

#include "ClassicTrick.h"
#include "ConsoleUtil.h"
#include "ForcedCardTrick.h"

#include <cstdlib>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <sstream>
#include <vector>

namespace {

std::unique_ptr<MagicTrick> makeTrick(int type) {
    if (type == 1) return std::unique_ptr<MagicTrick>(new ForcedCardTrick());
    return std::unique_ptr<MagicTrick>(new ClassicTrick());
}

void printHeader() {
    std::cout << "\n==================================================\n";
    std::cout << "       C++ 扑克牌魔术系统  ·  阶段四\n";
    std::cout << "==================================================\n";
}

}  // namespace

Game::Game()
    : saveManager_("saves"), scoreManager_("ranking.txt"),
      replayManager_("replays"), trickType_(0), score_(0),
      showFaces_(true), wantReplay_(false), bestSeconds_(-1.0) {}

int Game::readInt(int minVal, int maxVal) {
    int value = 0;
    while (true) {
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        if (std::cin.eof()) return minVal;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  [提示] 请输入 " << minVal << " ~ " << maxVal << " 之间的数字: ";
    }
}

std::string Game::readLine() {
    std::string line;
    std::getline(std::cin, line);
    return ConsoleUtil::trimLine(line);   // 去掉首尾空白与管道残留的 \r
}

void Game::pauseMenu(MagicContext& ctx, MagicTrick& trick) {
    // 暂停菜单可反复查看牌堆，直到选择继续 / 存档 / 退出
    while (true) {
        std::cout << "\n-------- 暂停菜单 --------\n";
        std::cout << "  R. 继续魔术\n";
        std::cout << "  S. 保存进度并退出到主菜单\n";
        std::cout << "  V. 查看当前牌堆\n";
        std::cout << "  Q. 退出程序\n";
        std::cout << "  选择: ";

        std::string choice;
        if (!std::getline(std::cin, choice)) {   // 输入流结束按退出处理
            ctx.interrupted = true;
            return;
        }
        choice = ConsoleUtil::trimLine(choice);
        if (choice == "S" || choice == "s") {
            SaveData data;
            data.playerName = ctx.playerName;
            data.deck = ctx.deck;
            data.trickType = trickType_;
            data.round = ctx.round;
            data.showFaces = ctx.showFaces;
            data.score = score_;
            data.forcedNumber = ctx.forcedNumber;
            data.gameMode = ctx.gameMode;          // 一起存，恢复后计分方式不变
            data.faceMode = settings_.faceMode();
            if (saveManager_.save(data)) {
                std::cout << "  [已保存] 进度写入存档。\n";
                ctx.saved = true;
            } else {
                std::cout << "  [错误] 存档失败。\n";
            }
            ctx.interrupted = true;
            return;
        } else if (choice == "Q" || choice == "q") {
            ctx.interrupted = true;
            std::exit(0);
        } else if (choice == "V" || choice == "v") {
            showCurrentDeck(ctx);
            continue;
        } else {
            std::cout << "  [继续] 恢复魔术。\n";
            ctx.interrupted = false;   // 清除暂停标记，外层循环才会重跑当前轮
            return;
        }
    }
}

void Game::showCurrentDeck(const MagicContext& ctx) const {
    std::cout << "\n  -------- 当前牌堆（共 " << ctx.deck.size()
              << " 张，按收牌后的顺序）--------\n  ";
    if (ctx.showFaces) {
        std::cout << ctx.deck << "\n";   // 走 Deck 重载的 <<
    } else {
        for (int i = 0; i < ctx.deck.size(); ++i) {
            std::cout << "第 " << (i + 1) << " 张";
            if (i % 7 == 6) std::cout << "\n  ";
            else std::cout << "  ";
        }
        std::cout << "\n";
    }
}

void Game::previewDeck() {
    Deck deck;
    if (settings_.faceMode() == GameSettings::FACE_POKER) {
        deck.initPoker(settings_.deckSize());
    } else {
        deck.initNumbers(settings_.deckSize());
    }
    std::cout << "\n  -------- 牌堆预览（" << settings_.deckSize() << " 张，"
              << (settings_.faceMode() == GameSettings::FACE_POKER
                      ? "扑克牌" : "数字牌")
              << "）--------\n  "
              << deck << "\n";
    std::cout << "  [提示] 这是按当前设置随机洗出的一副牌，正式开局会重新洗牌。\n";
}

void Game::settleScore(MagicContext& ctx, double elapsedSeconds) {
    if (ctx.interrupted) return;  // 暂停退出的局不计分

    std::string mode = (ctx.gameMode == GameSettings::MODE_MAGICIAN)
                           ? "magician" : "audience";
    int gained = 0;

    if (ctx.gameMode == GameSettings::MODE_MAGICIAN) {
        gained = ScoreManager::scoreForSeconds(elapsedSeconds);
        scoreState_.score += gained;
        ++scoreState_.playCount;
        // 魔术师模式没有"猜中"概念，用最快用时作为横向比较指标
        if (bestSeconds_ < 0.0 || elapsedSeconds < bestSeconds_) {
            bestSeconds_ = elapsedSeconds;
        }
        std::cout << "\n  [魔术师模式] 用时 " << std::fixed
                  << std::setprecision(1) << elapsedSeconds
                  << " 秒，本次得分 +" << gained << "\n";
    } else {
        ScoreManager::applyAudience(scoreState_, ctx.guessedRight);
        gained = ctx.guessedRight ? 10 : -5;
        std::cout << "\n  [观众模式] 本次 " << (ctx.guessedRight ? "猜中 +10" : "猜错 -5")
                  << "，连续猜中 " << scoreState_.streak
                  << " 次，最高连续 " << scoreState_.bestStreak << " 次\n";
    }

    score_ = scoreState_.score;
    // 用时随成绩一起入库，排行榜与下次开局的"最快用时"才有据可查
    scoreManager_.addRecord(playerName_, score_, mode,
                            (ctx.gameMode == GameSettings::MODE_MAGICIAN)
                                ? elapsedSeconds : 0.0);
    showScore();
}

void Game::showScore() const {
    std::cout << "  [累计积分] " << scoreState_.score;
    if (settings_.gameMode() == GameSettings::MODE_MAGICIAN) {
        // 魔术师模式不猜牌，correctCount 永远是 0，显示"猜中"是误导
        std::cout << "　本场完成 " << scoreState_.playCount << " 局";
        if (bestSeconds_ >= 0.0) {
            std::cout << "　最快用时 " << std::fixed << std::setprecision(1)
                      << bestSeconds_ << " 秒";
        }
    } else {
        std::cout << "　本场猜中 " << scoreState_.correctCount << "/"
                  << scoreState_.playCount << "　本场最高连续 "
                  << scoreState_.bestStreak;
    }
    std::cout << "\n";
}

void Game::playTrick(MagicContext& ctx, MagicTrick& trick) {
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();

    // 录制准备：从当前牌堆规模推导揭示位
    ReplayRecorder recorder;
    if (wantReplay_) {
        recorder.begin(ctx.playerName, trickType_, ctx.deck.size(),
                       ctx.showFaces,
                       GameSettings::targetIndexFor(ctx.deck.size()));
        ctx.recorder = &recorder;
    }

    double pausedSeconds = 0.0;   // 暂停菜单停留的时间不计入魔术用时
    while (true) {
        ctx.interrupted = false;
        trick.play(ctx);
        if (!ctx.interrupted) break;
        std::chrono::steady_clock::time_point pauseStart =
            std::chrono::steady_clock::now();
        pauseMenu(ctx, trick);
        pausedSeconds += std::chrono::duration<double>(
            std::chrono::steady_clock::now() - pauseStart).count();
        if (ctx.interrupted) break;
        ctx.interrupted = false;   // 按 R 恢复：清掉暂停标记，重跑当前轮
    }
    ctx.recorder = NULL;

    std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(end - start).count() - pausedSeconds;
    if (elapsed < 0.0) elapsed = 0.0;   // 时钟异常保护
    settleScore(ctx, elapsed);

    // 录制收尾：仅在魔术完整走完（未中断）时保存
    if (wantReplay_ && !ctx.interrupted && recorder.isRecording()) {
        ReplayRecord rec = recorder.finish(ctx.guessedRight);
        std::string saved;
        if (replayManager_.save(rec, &saved)) {
            std::cout << "  [回放] 本局已录制，文件: "
                      << replayManager_.displayName(saved) << "\n";
        } else {
            std::cout << "  [回放] 录制保存失败。\n";
        }
    }
}

MagicContext Game::assembleContext() const {
    MagicContext ctx;
    ctx.playerName = playerName_;
    ctx.showFaces = settings_.showFaces();
    ctx.animate = settings_.animate();
    ctx.useColor = settings_.useColor();
    ctx.sound = settings_.sound();
    ctx.gameMode = settings_.gameMode();
    return ctx;
}

void Game::askRuntimeOptions(MagicContext& ctx) {
    // 两条开局路径都要问这两个问题，原来各写了一遍
    std::cout << "音效？(1=开 0=关): ";
    settings_.setSound(readInt(0, 1) == 1);
    ctx.sound = settings_.sound();

    std::cout << "录制本局魔术以便回放？(1=是 0=否): ";
    wantReplay_ = (readInt(0, 1) == 1);
}

void Game::runTrick(MagicContext& ctx) {
    std::unique_ptr<MagicTrick> trick = makeTrick(trickType_);
    playTrick(ctx, *trick);
}

void Game::newGame() {    std::cout << "\n请输入玩家名称: ";
    playerName_ = readLine();
    if (playerName_.empty()) playerName_ = "anonymous";

    scoreState_ = ScoreState();
    score_ = 0;

    // 牌堆规模选择（15/21/27）
    std::vector<int> sizes = GameSettings::supportedSizes();
    std::cout << "选择牌堆规模：\n";
    for (size_t i = 0; i < sizes.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << sizes[i] << " 张牌\n";
    }
    int sizeChoice = readInt(1, static_cast<int>(sizes.size()));
    settings_.setDeckSize(sizes[sizeChoice - 1]);

    std::cout << "选择魔术类型：\n";
    std::cout << "  1. " << ClassicTrick().name() << "\n";
    std::cout << "  2. " << ForcedCardTrick().name() << "\n";
    trickType_ = readInt(1, 2) - 1;

    std::cout << "是否显示牌面？(1=显示 0=隐藏): ";
    showFaces_ = (readInt(0, 1) == 1);
    settings_.setShowFaces(showFaces_);

    std::cout << "牌面样式：(1=数字牌 2=扑克牌·带花色): ";
    settings_.setFaceMode(readInt(1, 2) - 1);

    std::cout << "游戏模式：(1=观众模式 2=魔术师练习模式): ";
    settings_.setGameMode(readInt(1, 2) - 1);

    // 累计分口径：接着这个玩家在该模式下的历史累计继续加，而不是每局从 0 起
    const std::string modeKey = (settings_.gameMode() == GameSettings::MODE_MAGICIAN)
                                    ? "magician" : "audience";
    scoreState_.score = scoreManager_.bestScoreFor(playerName_, modeKey);
    // 最快用时同样跨会话保留，否则关一次程序"最快"就丢了
    bestSeconds_ = scoreManager_.bestSecondsFor(playerName_, modeKey);

    std::cout << "发牌动画？(1=开 0=关): ";
    settings_.setAnimate(readInt(0, 1) == 1);

    std::cout << "花色颜色？(1=开 0=关): ";
    settings_.setUseColor(readInt(0, 1) == 1);

    MagicContext ctx = assembleContext();
    askRuntimeOptions(ctx);

    if (settings_.faceMode() == GameSettings::FACE_POKER) {
        ctx.deck.initPoker(settings_.deckSize());   // 标准扑克牌面，花色颜色才有意义
    } else {
        ctx.deck.initNumbers(settings_.deckSize());
    }

    runTrick(ctx);
}

void Game::continueGame() {
    std::vector<std::string> players = saveManager_.listPlayers();
    if (players.empty()) {
        std::cout << "\n  [提示] 暂无存档。\n";
        return;
    }

    std::cout << "\n存档列表：\n";
    for (size_t i = 0; i < players.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << players[i] << "\n";
    }
    std::cout << "选择要继续的存档编号: ";
    int index = readInt(1, static_cast<int>(players.size()));

    SaveData data;
    if (!saveManager_.load(players[index - 1], data)) {
        std::cout << "  [错误] 存档损坏或读取失败。\n";
        return;
    }

    // 校验存档牌堆规模合法性，防止损坏存档导致后续越界
    if (!GameSettings::isValidSize(data.deck.size())) {
        std::cout << "  [错误] 存档中的牌堆规模不合法（" << data.deck.size()
                  << " 张），已拒绝读取。\n";
        return;
    }

    playerName_ = data.playerName;
    trickType_ = data.trickType;
    score_ = data.score;
    showFaces_ = data.showFaces;
    settings_.setDeckSize(data.deck.size());
    settings_.setShowFaces(data.showFaces);
    // 存档里的模式/牌面必须一起恢复：否则观众模式的存档会被按魔术师模式计时计分
    settings_.setGameMode(data.gameMode);
    settings_.setFaceMode(data.faceMode);
    // 累计分：取"存档里的分数"与"排行榜已记录的累计"中较大者，
    // 避免用旧存档覆盖掉之后刷出来的更高累计
    const int recorded = scoreManager_.bestScoreFor(
        data.playerName, (data.gameMode == GameSettings::MODE_MAGICIAN)
                             ? "magician" : "audience");
    scoreState_.score = (data.score > recorded) ? data.score : recorded;
    bestSeconds_ = scoreManager_.bestSecondsFor(
        data.playerName, (data.gameMode == GameSettings::MODE_MAGICIAN)
                             ? "magician" : "audience");

    // 与 newGame 共用同一份设置映射，只有存档独有的三项在这里补
    MagicContext ctx = assembleContext();
    ctx.round = data.round;
    ctx.deck = data.deck;
    ctx.forcedNumber = data.forcedNumber;
    if (ctx.forcedNumber < 0 || ctx.forcedNumber > data.deck.size()) {
        ctx.forcedNumber = 0;   // 存档被篡改时退化为重新选牌
    }

    askRuntimeOptions(ctx);
    runTrick(ctx);
}

void Game::replayMenu() {
    std::vector<std::string> files = replayManager_.list();
    if (files.empty()) {
        std::cout << "\n  [提示] 暂无回放记录。\n";
        return;
    }
    std::cout << "\n回放记录：\n";
    for (size_t i = 0; i < files.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << replayManager_.displayName(files[i]) << "\n";
    }
    std::cout << "选择要播放的回放编号: ";
    int index = readInt(1, static_cast<int>(files.size()));

    ReplayRecord rec;
    if (!replayManager_.load(files[index - 1], rec)) {
        std::cout << "  [错误] 回放文件损坏或读取失败。\n";
        return;
    }
    replayManager_.playback(rec, std::cin, settings_.useColor(), settings_.animate());
}

void Game::run() {
    try {
        while (true) {
            printHeader();
            std::cout << "  1. 开始新游戏\n";
            std::cout << "  2. 继续游戏（读档）\n";
            std::cout << "  3. 运算符演示\n";
            std::cout << "  4. 排行榜 TOP 10\n";
            std::cout << "  5. 回放魔术过程\n";
            std::cout << "  6. 牌堆预览（按当前设置）\n";
            std::cout << "  0. 退出\n";
            std::cout << "  选择: ";

            int choice = readInt(0, 6);
            if (choice == 0) break;
            if (choice == 1) newGame();
            else if (choice == 2) continueGame();
            else if (choice == 4) scoreManager_.printRanking();
            else if (choice == 5) replayMenu();
            else if (choice == 6) previewDeck();
            else if (choice == 3) {
                Deck a, b;
                a.initNumbers(3);
                b.initNumbers(2);
                std::cout << "  A = " << a << "\n  B = " << b << "\n";
                std::cout << "  A + B = " << (a + b) << "\n";
                std::cout << "  A * 2 = " << (a * 2) << "\n";
            }
        }
        std::cout << "\n感谢游玩！\n";
    } catch (const std::bad_alloc&) {
        std::cerr << "\n[错误] 内存分配失败。\n";
    } catch (const std::exception& e) {
        std::cerr << "\n[错误] " << e.what() << "\n";
    }
}
```

#### main.cpp（17 行）

```cpp
// C++ 扑克牌魔术系统 —— 阶段二主控入口
#include "Game.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // 源码与输出均为 UTF-8；把 Windows 控制台切到 UTF-8 代码页，避免双击运行时中文乱码
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    Game game;
    game.run();
    return 0;
}
```

### A.5 自动化测试（test_algorithm.cpp）

#### test_algorithm.cpp（766 行）

```cpp
// 阶段一/二/三自动化测试：三轮算法、内存管理、运算符重载、多态、存档、计分排行榜
#include "Card.h"
#include "CardCodec.h"
#include "Deck.h"
#include "ClassicTrick.h"
#include "ForcedCardTrick.h"
#include "SaveManager.h"
#include "GameSettings.h"
#include "ScoreManager.h"
#include "ReplayManager.h"
#include "Prompt.h"
#include "SafeFileName.h"
#include "RoundLoop.h"
#include "TableView.h"

#include <cstdlib>
#include <cstdio>
#include <direct.h>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

static int g_failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::cout << "  [FAIL] 第 " << __LINE__ << " 行断言未通过\n"; \
    ++g_failures; } } while (0)

// 模拟观众每轮都选“包含目标牌的那一列”，返回三轮后目标牌是否落在泛化目标位
bool runTrick(Deck deck, int targetNumber) {
    const int targetIndex = GameSettings::targetIndexFor(deck.size());
    for (int round = 0; round < 3; ++round) {
        Deck columns[3];
        deck.dealIntoColumns(columns);

        int selected = -1;
        for (int c = 0; c < 3 && selected < 0; ++c) {
            for (int i = 0; i < columns[c].size(); ++i) {
                if (columns[c].at(i).number() == targetNumber) {
                    selected = c;
                    break;
                }
            }
        }
        if (selected < 0) return false;

        Deck others[2];
        int idx = 0;
        for (int c = 0; c < 3; ++c) {
            if (c != selected) others[idx++] = columns[c];
        }
        deck.collectColumns(others[0], columns[selected], others[1]);
    }
    return deck.at(targetIndex).number() == targetNumber;
}

Deck makeSequentialDeck(int n) {
    Deck d;
    for (int i = 1; i <= n; ++i) {
        d.append(Card(i, (i - 1) % 4, (i - 1) % 13 + 1, FACE_NUMBER));
    }
    return d;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    std::cout << "=== 阶段一：算法与内存管理测试 ===\n";

    // 1) 固定顺序牌堆：逐一验证 21 张牌都能被定位到第 11 位
    for (int target = 1; target <= 21; ++target) {
        CHECK(runTrick(makeSequentialDeck(21), target));
    }
    std::cout << "  [1/6] 21 张牌全目标定位测试完成\n";

    // 2) 随机洗牌 100 轮，每轮随机挑一张目标牌
    std::srand(20261128);
    for (int k = 0; k < 100; ++k) {
        Deck d;
        d.initNumbers(21);
        int target = 1 + std::rand() % 21;
        CHECK(runTrick(d, target));
    }
    std::cout << "  [2/6] 随机洗牌 100 轮测试完成\n";

    // 3) 深拷贝：拷贝构造与赋值运算符不应共享底层 Card 对象
    {
        Deck a = makeSequentialDeck(3);
        Deck b(a);
        a.clear();
        CHECK(b.size() == 3);
        CHECK(b.at(0).number() == 1);
        CHECK(b.at(2).number() == 3);

        Deck c;
        c = b;
        b.clear();
        CHECK(c.size() == 3);
        CHECK(c.at(1).number() == 2);
        c = c;  // 自赋值
        CHECK(c.size() == 3);
    }
    std::cout << "  [3/6] 拷贝构造 / 赋值 / 自赋值测试完成\n";

    // 4) >> 运算符：字母、越界数字后仍能读到合法列号；输入 P 视为暂停
    {
        std::istringstream iss("abc\n9\n2\n");
        Deck d;
        iss >> d;
        CHECK(d.lastChoice() == 2);
    }
    {
        std::istringstream iss("P\n");
        Deck d;
        iss >> d;
        CHECK(d.lastChoice() == 0);       // 0 = 暂停，交由调用方处理
    }
    std::cout << "  [4/6] >> 运算符非法输入恢复测试完成\n";

    // 5) 扑克牌模式：21 张不重复
    {
        Deck p;
        p.initPoker(21);
        CHECK(p.size() == 21);
        for (int i = 0; i < p.size(); ++i) {
            for (int j = i + 1; j < p.size(); ++j) {
                CHECK(!(p.at(i) == p.at(j)));
            }
        }
    }
    std::cout << "  [5/6] 扑克牌去重测试完成\n";

    // 6) 发牌：三列各 7 张，且第 i 张进入 i%3 列
    {
        Deck d = makeSequentialDeck(21);
        Deck cols[3];
        d.dealIntoColumns(cols);
        CHECK(cols[0].size() == 7 && cols[1].size() == 7 && cols[2].size() == 7);
        CHECK(cols[0].at(0).number() == 1);
        CHECK(cols[1].at(0).number() == 2);
        CHECK(cols[2].at(0).number() == 3);
        CHECK(cols[0].at(1).number() == 4);
    }
    std::cout << "  [6/6] 发牌规则测试完成\n";

    std::cout << "  [7/10] 阶段一 6 项回归测试完成\n";

    // 7) Deck + 与 * 运算符
    {
        Deck a = makeSequentialDeck(3);
        Deck b = makeSequentialDeck(2);
        Deck merged = a + b;
        CHECK(merged.size() == 5);
        CHECK(merged.at(0).number() == 1 && merged.at(4).number() == 2);

        Deck doubled = a * 2;
        CHECK(doubled.size() == 6);
        CHECK(doubled.at(0).number() == 1 && doubled.at(3).number() == 1);

        Deck c = a;
        c += b;
        CHECK(c.size() == 5);
        CHECK(a.size() == 3);  // += 不修改右值，也不影响原对象
    }
    std::cout << "  [8/10] Deck + / * / += 运算符测试完成\n";

    // 8) 多态：基类指针调用不同子类的 name()
    {
        MagicTrick* t1 = new ClassicTrick();
        MagicTrick* t2 = new ForcedCardTrick();
        CHECK(t1->name().find("经典") != std::string::npos);
        CHECK(t2->name().find("迫牌") != std::string::npos);
        delete t1;
        delete t2;
    }
    std::cout << "  [9/10] 多态与虚析构测试完成\n";

    // 9) 存档：保存 → 清空 → 读取，验证牌堆与进度完整恢复
    {
        SaveManager sm("saves_test");
        SaveData data;
        data.playerName = "test_player";
        data.deck = makeSequentialDeck(21);
        data.trickType = 1;
        data.round = 3;
        data.showFaces = false;
        data.score = 88;
        data.forcedNumber = 13;          // 迫牌目标牌号必须随存档一起恢复

        CHECK(sm.save(data));
        CHECK(sm.exists("test_player"));

        SaveData loaded;
        CHECK(sm.load("test_player", loaded));
        CHECK(loaded.deck.size() == 21);
        CHECK(loaded.deck.at(10).number() == 11);
        CHECK(loaded.trickType == 1 && loaded.round == 3);
        CHECK(loaded.showFaces == false && loaded.score == 88);
        CHECK(loaded.forcedNumber == 13);

        std::vector<std::string> players = sm.listPlayers();
        CHECK(!players.empty());

        CHECK(!sm.load("no_such_player", loaded));  // 不存在的存档
    }
    std::cout << "  [10/10] 存档读写与多玩家文件名测试完成\n";

    // 10) 迫牌算法：观众任点一张牌，三轮“含牌列夹中间”后必落在目标位
    for (int target = 1; target <= 21; ++target) {
        Deck d = makeSequentialDeck(21);
        for (int r = 0; r < 3; ++r) {
            Deck cols[3];
            d.dealIntoColumns(cols);
            CHECK(ForcedCardTrick::gatherToMiddle(d, cols, target));
        }
        CHECK(d.at(10).number() == target);
    }
    std::cout << "  [11/11] 迫牌算法 21 张全目标验证完成\n";

    // 12) GameSettings 合法性检查与目标位纯函数
    CHECK(GameSettings::isValidSize(15));
    CHECK(GameSettings::isValidSize(21));
    CHECK(GameSettings::isValidSize(27));
    CHECK(!GameSettings::isValidSize(18));   // 3 的倍数但非支持规模
    CHECK(!GameSettings::isValidSize(20));
    CHECK(!GameSettings::isValidSize(0));
    CHECK(GameSettings::targetIndexFor(15) == 7);
    CHECK(GameSettings::targetIndexFor(21) == 10);
    CHECK(GameSettings::targetIndexFor(27) == 13);
    {
        GameSettings gs;
        gs.setDeckSize(18);                  // 非法值应被忽略
        CHECK(gs.deckSize() == 21);
        gs.setDeckSize(27);
        CHECK(gs.deckSize() == 27);
    }
    {
        // 花色功能：数字牌也要带真实花色（否则"花色颜色"开关无效）
        Deck num;
        num.initNumbers(21);
        bool seen[4] = { false, false, false, false };
        int colored = 0;
        for (int i = 0; i < num.size(); ++i) {
            int s = num.at(i).suit();
            CHECK(s >= 0 && s <= 3);
            seen[s] = true;
            if (s == 1 || s == 3) ++colored;      // 红桃/方块应着红色
        }
        CHECK(seen[0] && seen[1] && seen[2] && seen[3]);  // 四种花色都出现
        CHECK(colored > 0);                                // 不再全是黑桃

        // 扑克牌面：花色/点数合法，且不止一种花色
        Deck poker;
        poker.initPoker(21);
        bool pokerSuit[4] = { false, false, false, false };
        int pokerSuitNum = 0;
        for (int i = 0; i < poker.size(); ++i) {
            CHECK(poker.at(i).mode() == FACE_POKER);
            int s = poker.at(i).suit();
            CHECK(s >= 0 && s <= 3);
            if (!pokerSuit[s]) { pokerSuit[s] = true; ++pokerSuitNum; }
            CHECK(poker.at(i).rank() >= 1 && poker.at(i).rank() <= 13);
        }
        CHECK(pokerSuitNum >= 2);

        // 牌面样式与音效开关
        GameSettings gs;
        CHECK(gs.faceMode() == GameSettings::FACE_NUMBER);
        CHECK(gs.sound());                               // 音效默认开启
        gs.setFaceMode(GameSettings::FACE_POKER);
        CHECK(gs.faceMode() == GameSettings::FACE_POKER);
        gs.setFaceMode(9);                               // 非法值回落数字牌
        CHECK(gs.faceMode() == GameSettings::FACE_NUMBER);
        gs.setSound(false);
        CHECK(!gs.sound());
    }
    std::cout << "  [12/12] GameSettings 合法性检查与目标位纯函数测试完成\n";

    // 13) 规模泛化：15/21/27 三种规模，逐一验证所有目标牌三轮后落在 (N-1)/2
    {
        int sizes[3] = { 15, 21, 27 };
        for (int k = 0; k < 3; ++k) {
            int n = sizes[k];
            int targetIdx = GameSettings::targetIndexFor(n);
            for (int target = 1; target <= n; ++target) {
                CHECK(runTrick(makeSequentialDeck(n), target));
            }
            // 迫牌：该规模下任点一张牌，三轮后必落到 (N-1)/2
            for (int forced = 1; forced <= n; ++forced) {
                Deck d = makeSequentialDeck(n);
                for (int r = 0; r < 3; ++r) {
                    Deck cols[3];
                    d.dealIntoColumns(cols);
                    CHECK(ForcedCardTrick::gatherToMiddle(d, cols, forced));
                }
                CHECK(d.at(targetIdx).number() == forced);
            }
        }
    }
    std::cout << "  [13/13] 15/21/27 规模泛化测试完成（全目标 + 迫牌全牌面）\n";

    // 14) 观众模式计分规则：猜中+10连击+1，猜错-5连击清零
    {
        ScoreState st;
        ScoreManager::applyAudience(st, true);
        CHECK(st.score == 10 && st.streak == 1 && st.bestStreak == 1);
        ScoreManager::applyAudience(st, true);
        CHECK(st.score == 20 && st.streak == 2 && st.bestStreak == 2);
        ScoreManager::applyAudience(st, false);
        CHECK(st.score == 15 && st.streak == 0 && st.bestStreak == 2);
        ScoreManager::applyAudience(st, true);
        CHECK(st.score == 25 && st.streak == 1 && st.bestStreak == 2);
        CHECK(st.correctCount == 3 && st.playCount == 4);
    }
    // 魔术师模式计分：60秒内满分60，越大越低，最低10
    CHECK(ScoreManager::scoreForSeconds(0) == 60);
    CHECK(ScoreManager::scoreForSeconds(10) == 50);
    CHECK(ScoreManager::scoreForSeconds(30) == 30);
    CHECK(ScoreManager::scoreForSeconds(59) == 10);
    CHECK(ScoreManager::scoreForSeconds(120) == 10);
    std::cout << "  [14/14] 计分规则（观众连击 + 魔术师计时）测试完成\n";

    // 15) 排行榜：写入、降序、持久化（文件保留全部，显示才截前 10）
    {
        const std::string file = "ranking_test.txt";
        std::remove(file.c_str());
        ScoreManager sm(file);
        // 写入 12 条：文件里全部保留，否则被挤出前 10 的玩家会丢累计分
        for (int i = 0; i < 12; ++i) {
            std::ostringstream name;
            name << "P" << i;
            CHECK(sm.addRecord(name.str(), i * 5, "audience"));
        }
        std::vector<RankEntry> entries = sm.loadRanking();
        CHECK(entries.size() == 12);
        CHECK(entries[0].name == "P11" && entries[0].score == 55);  // 最高分
        // 降序校验
        for (size_t i = 1; i < entries.size(); ++i) {
            CHECK(entries[i - 1].score >= entries[i].score);
        }
        // 模拟重启：新建实例重新读取
        ScoreManager sm2(file);
        std::vector<RankEntry> again = sm2.loadRanking();
        CHECK(again.size() == 12 && again[0].score == 55);
        std::remove(file.c_str());
    }
    std::cout << "  [15/15] 排行榜排序/持久化测试完成\n";

    // 16) 录制回放：录制三轮 → 保存 → 加载 → 数据一致性 + 回放展示
    {
        ReplayRecorder rec;
        rec.begin("replay_player", 0, 21, true, 10);
        // 模拟三轮：每轮发牌、记录
        Deck d = makeSequentialDeck(21);
        for (int r = 1; r <= 3; ++r) {
            Deck cols[3];
            d.dealIntoColumns(cols);
            rec.addStep(r, cols, (r % 3) + 1, d);
        }
        ReplayRecord record = rec.finish(true);
        CHECK(record.steps.size() == 3);
        CHECK(record.playerName == "replay_player" && record.deckSize == 21);
        CHECK(record.finalIndex == 10 && record.guessedRight);

        // 保存到独立目录
        ReplayManager rm("replays_test");
        std::string file;
        CHECK(rm.save(record, &file));
        CHECK(!file.empty());

        ReplayRecord loaded;
        CHECK(rm.load(file, loaded));
        CHECK(loaded.steps.size() == 3);
        CHECK(loaded.playerName == "replay_player" && loaded.finalIndex == 10);
        // 逐轮比对牌面数据
        for (size_t i = 0; i < loaded.steps.size(); ++i) {
            CHECK(loaded.steps[i].round == record.steps[i].round);
            CHECK(loaded.steps[i].selected == record.steps[i].selected);
            for (int c = 0; c < 3; ++c) {
                CHECK(loaded.steps[i].columns[c].size() == record.steps[i].columns[c].size());
                for (int k = 0; k < record.steps[i].columns[c].size(); ++k) {
                    CHECK(loaded.steps[i].columns[c].at(k).number() ==
                          record.steps[i].columns[c].at(k).number());
                }
            }
            CHECK(loaded.steps[i].deckAfter.size() == 21);
        }
        // 文件列表与非空校验
        CHECK(!rm.list().empty());
        // 回放展示（空输入流，每步不等待实际输入）
        std::istringstream emptyIn("\n\n\n");
        rm.playback(loaded, emptyIn, false, false);

        // 清理测试文件
        std::remove(file.c_str());
        rmdir("replays_test");
    }
    std::cout << "  [16/16] 录制回放持久化与数据一致性测试完成\n";

    // 17) RoundLoop：注入式策略 adapter，不碰 cin/cout 也能跑完三轮并收敛
    {
        class TargetChooser : public ColumnChooser {
        public:
            explicit TargetChooser(int target) : target_(target) {}
            virtual ColumnChoice choose(int, const Deck columns[3], MagicContext&) {
                for (int c = 0; c < 3; ++c) {
                    for (int i = 0; i < columns[c].size(); ++i) {
                        if (columns[c].at(i).number() == target_) {
                            return ColumnChoice::pick(c);
                        }
                    }
                }
                return ColumnChoice::pause();
            }
        private:
            int target_;
        };

        MagicContext ctx;
        ctx.deck = makeSequentialDeck(21);
        ctx.showFaces = true;
        ctx.animate = false;
        ctx.useColor = false;
        ctx.sound = false;
        TargetChooser chooser(7);
        RoundLoop loop;
        std::ostringstream out;
        loop.run(ctx, chooser, out);

        CHECK(ctx.round == 4);                 // 三轮跑完，未暂停
        CHECK(!ctx.interrupted);
        CHECK(ctx.deck.size() == 21);
        CHECK(out.str().find("第 1 轮") != std::string::npos);
        CHECK(out.str().find("第 3 轮") != std::string::npos);
        // 与"每轮只收目标牌所在列"的独立模拟逐位比对
        Deck expect = makeSequentialDeck(21);
        for (int r = 0; r < 3; ++r) {
            Deck cols[3];
            expect.dealIntoColumns(cols);
            int sel = -1;
            for (int c = 0; c < 3 && sel < 0; ++c) {
                for (int i = 0; i < cols[c].size(); ++i) {
                    if (cols[c].at(i).number() == 7) { sel = c; break; }
                }
            }
            Deck others[2];
            int idx = 0;
            for (int c = 0; c < 3; ++c) {
                if (c != sel) others[idx++] = cols[c];
            }
            expect.collectColumns(others[0], cols[sel], others[1]);
        }
        for (int i = 0; i < 21; ++i) {
            CHECK(ctx.deck.at(i).number() == expect.at(i).number());
        }
        CHECK(ctx.deck.at(GameSettings::targetIndexFor(21)).number() == 7);
    }
    std::cout << "  [17/17] RoundLoop 三轮骨架（注入流 + 策略 adapter）测试完成\n";

    // 18) TableView 隐藏模式与 RoundLoop 暂停中断
    {
        Deck d = makeSequentialDeck(9);
        Deck cols[3];
        d.dealIntoColumns(cols);

        std::ostringstream faces;
        TableView view;
        view.render(cols, TableViewOptions(true, false, false), faces);
        CHECK(faces.str().find("9") != std::string::npos);   // 显示牌面时能看到 9
        CHECK(faces.str().find("第 1 列") != std::string::npos);

        std::ostringstream hidden;
        view.render(cols, TableViewOptions(false, false, false), hidden);
        CHECK(hidden.str().find("第 3 张") != std::string::npos);   // 隐藏模式只显示位置
        CHECK(hidden.str().find(" 9 ") == std::string::npos);

        class PauseAtRound2 : public ColumnChooser {
        public:
            virtual ColumnChoice choose(int round, const Deck columns[3],
                                        MagicContext&) {
                if (round == 2) return ColumnChoice::pause();
                return ColumnChoice::pick(1);
            }
        };

        MagicContext ctx;
        ctx.deck = makeSequentialDeck(21);
        ctx.animate = false;
        ctx.useColor = false;
        ctx.sound = false;
        PauseAtRound2 chooser;
        RoundLoop loop;
        std::ostringstream out;
        loop.run(ctx, chooser, out);
        CHECK(ctx.interrupted);
        CHECK(ctx.round == 2);              // 停在第 2 轮，恢复后从这里重跑
        CHECK(ctx.deck.size() == 21);
    }
    std::cout << "  [18/18] TableView 隐藏模式与暂停中断测试完成\n";

    // 19) 多玩家存档：中文名不能互相覆盖，且模式/牌面要能一起恢复
    {
        std::system("if exist test_saves_tmp rmdir /s /q test_saves_tmp > nul");
        SaveManager sm("test_saves_tmp");

        SaveData a;
        a.playerName = "张三";
        a.deck = makeSequentialDeck(21);
        a.trickType = 1;
        a.round = 2;
        a.score = 30;
        a.forcedNumber = 7;
        a.gameMode = 1;
        a.faceMode = 1;
        CHECK(sm.save(a));

        SaveData b;
        b.playerName = "李四";
        b.deck = makeSequentialDeck(15);
        b.trickType = 0;
        b.round = 3;
        CHECK(sm.save(b));

        std::vector<std::string> players = sm.listPlayers();
        CHECK(players.size() == 2);            // 旧实现会把两个中文名都写成 "__.sav"
        bool hasZhang = false, hasLi = false;
        for (size_t i = 0; i < players.size(); ++i) {
            if (players[i] == "张三") hasZhang = true;
            if (players[i] == "李四") hasLi = true;
        }
        CHECK(hasZhang && hasLi);

        SaveData loaded;
        CHECK(sm.load("张三", loaded));
        CHECK(loaded.playerName == "张三");
        CHECK(loaded.round == 2);
        CHECK(loaded.forcedNumber == 7);
        CHECK(loaded.gameMode == 1);           // 魔术师模式随存档恢复
        CHECK(loaded.faceMode == 1);
        CHECK(loaded.deck.size() == 21);
    }
    std::cout << "  [19/19] 多玩家中文存档独立性测试完成\n";

    // 20) 排行榜：同一玩家同一模式只留最高分，不同模式互不影响
    {
        std::remove("test_ranking_tmp.txt");
        ScoreManager sm("test_ranking_tmp.txt");
        CHECK(sm.addRecord("张三", 30, "audience"));
        CHECK(sm.addRecord("张三", 20, "audience"));    // 更低分不覆盖
        CHECK(sm.addRecord("张三", 45, "magician"));    // 另一模式独立成条

        std::vector<RankEntry> rows = sm.loadRanking();
        CHECK(rows.size() == 2);
        CHECK(rows[0].score == 45 && rows[0].mode == "magician");
        CHECK(rows[1].score == 30 && rows[1].mode == "audience");

        CHECK(sm.addRecord("李四", 50, "audience"));
        rows = sm.loadRanking();
        CHECK(rows.size() == 3);
        CHECK(rows[0].name == "李四" && rows[0].score == 50);
        std::remove("test_ranking_tmp.txt");
    }
    std::cout << "  [20/20] 排行榜同名去重与模式隔离测试完成\n";

    // 21) CardCodec：两种文件方言共用一套语法与校验
    {
        Deck d = makeSequentialDeck(21);

        // 空格方言（.sav 每行一张）
        std::string token = CardCodec::encode(d.at(3), ' ');
        CHECK(token == "4 3 4 0");
        Card back;
        CHECK(CardCodec::decode(token, ' ', back));
        CHECK(back == d.at(3));
        CHECK(back.suit() == 3 && back.rank() == 4);

        // 逗号方言（.rpl 一叠一行）整叠往返
        std::string deckLine = CardCodec::encodeDeck(d, ',', ';');
        Deck parsed;
        CHECK(CardCodec::decodeDeck(deckLine, ',', ';', parsed));
        CHECK(parsed.size() == d.size());
        for (int i = 0; i < d.size() && i < parsed.size(); ++i) {
            CHECK(parsed.at(i).number() == d.at(i).number());
            CHECK(parsed.at(i).suit() == d.at(i).suit());
            CHECK(parsed.at(i).rank() == d.at(i).rank());
        }

        // 坏数据必须拒绝：方言不符、字段缺失、越界、非数字、尾随字符
        Card bad;
        CHECK(!CardCodec::decode("1,2,3,4", ' ', bad));
        CHECK(!CardCodec::decode("1 2 3", ' ', bad));
        CHECK(!CardCodec::decode("1 2 3 9", ' ', bad));
        CHECK(!CardCodec::decode("1 9 3 0", ' ', bad));
        CHECK(!CardCodec::decode("1 2 x 0", ' ', bad));
        CHECK(!CardCodec::decode("1 2 3 0abc", ' ', bad));

        Deck partial;
        CHECK(!CardCodec::decodeDeck("1,2,3,0;9,9,9,0", ',', ';', partial));
        CHECK(partial.size() == 0);      // 一坏整叠作废，不留半个牌堆

        Deck empty;
        CHECK(CardCodec::decodeDeck("", ',', ';', empty));
        CHECK(empty.size() == 0);
    }
    std::cout << "  [21/21] CardCodec 两种方言与坏数据拒绝测试完成\n";

    // 22) SafeFileName：中文名互不相同、可还原，回放列表显示可读名字
    {
        CHECK(SafeFileName::encode("张三") != SafeFileName::encode("李四"));
        CHECK(SafeFileName::encode("张三") == "%E5%BC%A0%E4%B8%89");
        CHECK(SafeFileName::decode(SafeFileName::encode("张三")) == "张三");
        CHECK(SafeFileName::encode("a/b:c*?").find('/') == std::string::npos);
        CHECK(SafeFileName::encode("") == "anonymous");

        std::system("if exist test_replays_tmp rmdir /s /q test_replays_tmp > nul");
        ReplayManager rm("test_replays_tmp");
        ReplayRecord rec;
        rec.playerName = "张三";
        rec.deckSize = 21;
        rec.finalIndex = 10;
        std::string file;
        CHECK(rm.save(rec, &file));
        std::vector<std::string> files = rm.list();
        CHECK(files.size() == 1);
        CHECK(rm.displayName(files[0]).find("张三") != std::string::npos);
    }
    std::cout << "  [22/22] SafeFileName 编码唯一性与回放文件名可读性测试完成\n";

    // 23) Prompt：三种结局可区分、非法输入重问
    {
        std::istringstream in1("2\n");
        std::ostringstream out1;
        Answer a1 = Prompt::askInt(in1, out1, "", 1, 3);
        CHECK(a1.hasValue() && a1.first == 2);

        std::istringstream in2("P\n");
        std::ostringstream out2;
        Answer a2 = Prompt::askInt(in2, out2, "", 1, 3);
        CHECK(a2.outcome == Answer::PAUSE && !a2.hasValue());

        std::istringstream in3("");            // 输入结束
        std::ostringstream out3;
        Answer a3 = Prompt::askInt(in3, out3, "", 1, 3);
        CHECK(a3.outcome == Answer::END);      // 旧实现把它当成暂停

        std::istringstream in4("abc\n9\n3\n"); // 非法 → 越界 → 合法
        std::ostringstream out4;
        Answer a4 = Prompt::askInt(in4, out4, "", 1, 3);
        CHECK(a4.hasValue() && a4.first == 3);
        CHECK(out4.str().find("[提示]") != std::string::npos);

        std::istringstream in5("2 4\n");
        std::ostringstream out5;
        Answer a5 = Prompt::askPair(in5, out5, "", 7, "retry: ");
        CHECK(a5.hasValue() && a5.first == 2 && a5.second == 4);

        std::istringstream in6("2 9\n1 1\n");  // 行号越界 → 重问
        std::ostringstream out6;
        Answer a6 = Prompt::askPair(in6, out6, "", 7, "retry: ");
        CHECK(a6.hasValue() && a6.first == 1 && a6.second == 1);
        CHECK(out6.str().find("retry") != std::string::npos);

        std::istringstream in7("\n");          // 回车继续
        std::ostringstream out7;
        Answer a7 = Prompt::waitEnter(in7, out7, "go: ");
        CHECK(a7.hasValue() && a7.first == 0);

        std::istringstream in8("");            // 输入结束不再冒充"继续"
        std::ostringstream out8;
        Answer a8 = Prompt::waitEnter(in8, out8, "go: ");
        CHECK(a8.outcome == Answer::END);

        std::istringstream in9("Y\n");
        std::ostringstream out9;
        CHECK(Prompt::askYesNo(in9, out9, "? "));
        std::istringstream in10("n\n");
        std::ostringstream out10;
        CHECK(!Prompt::askYesNo(in10, out10, "? "));
    }
    std::cout << "  [23/23] Prompt 三种结局与非法输入重问测试完成\n";

    // 24) 累计分口径：跨局续算取历史累计，模式互不影响
    {
        std::remove("test_rank2.txt");
        ScoreManager sm("test_rank2.txt");
        CHECK(sm.bestScoreFor("张三", "audience") == 0);   // 新玩家从 0 起
        CHECK(sm.addRecord("张三", 30, "audience"));
        CHECK(sm.addRecord("张三", 55, "magician"));
        CHECK(sm.bestScoreFor("张三", "audience") == 30);
        CHECK(sm.bestScoreFor("张三", "magician") == 55);
        CHECK(sm.bestScoreFor("李四", "audience") == 0);   // 换人不继承

        // 续算：30 + 10 = 40 写回，累计只增不减
        CHECK(sm.addRecord("张三", 40, "audience"));
        CHECK(sm.bestScoreFor("张三", "audience") == 40);
        CHECK(sm.bestScoreFor("张三", "magician") == 55);  // 另一模式不动
        std::remove("test_rank2.txt");
    }
    std::cout << "  [24/24] 累计分续算与模式隔离测试完成\n";

    // 25) 最快用时持久化 + 前 10 名截断不丢累计
    {
        std::remove("test_rank3.txt");
        ScoreManager sm("test_rank3.txt");
        CHECK(sm.bestSecondsFor("张三", "magician") == -1.0);  // 无记录
        CHECK(sm.addRecord("张三", 42, "magician", 18.5));
        CHECK(sm.bestSecondsFor("张三", "magician") == 18.5);  // 重启可读
        CHECK(sm.addRecord("张三", 50, "magician", 25.0));     // 更慢：不覆盖最快
        CHECK(sm.bestSecondsFor("张三", "magician") == 18.5);
        CHECK(sm.bestScoreFor("张三", "magician") == 50);      // 分数仍然只增
        CHECK(sm.addRecord("张三", 60, "magician", 12.0));     // 更快：更新
        CHECK(sm.bestSecondsFor("张三", "magician") == 12.0);
        CHECK(sm.bestSecondsFor("李四", "magician") == -1.0);  // 换人不继承
        // 0 秒内完成是合法成绩，不能被当成"没有记录"
        CHECK(sm.addRecord("脚本", 60, "magician", 0.0));
        CHECK(sm.bestSecondsFor("脚本", "magician") == 0.0);
        // 观众模式不记用时（保持三字段，旧数据形态）
        CHECK(sm.addRecord("王五", 10, "audience", 3.0));
        CHECK(sm.bestSecondsFor("王五", "audience") == -1.0);

        // 旧格式（三字段）仍可读，用时视为未知
        {
            std::ofstream old("test_rank4.txt");
            old << "RANKING_V1\n旧玩家|33|magician\n";
            old.close();
            ScoreManager legacy("test_rank4.txt");
            CHECK(legacy.bestScoreFor("旧玩家", "magician") == 33);
            CHECK(legacy.bestSecondsFor("旧玩家", "magician") == -1.0);
            std::remove("test_rank4.txt");
        }

        // 超过 10 条时文件保留全部：被挤出显示的玩家下次仍能续算累计
        for (int i = 1; i <= 12; ++i) {
            std::ostringstream nm;
            nm << "p" << i;
            CHECK(sm.addRecord(nm.str(), i, "audience"));
        }
        CHECK(sm.loadRanking().size() == 15);          // 全部入库，不截断
        CHECK(sm.bestScoreFor("p1", "audience") == 1); // 分数最低也不丢
        CHECK(sm.bestScoreFor("p12", "audience") == 12);
        std::ostringstream rank;
        {
            std::streambuf* oldBuf = std::cout.rdbuf(rank.rdbuf());
            sm.printRanking();
            std::cout.rdbuf(oldBuf);
        }
        CHECK(rank.str().find("p6") != std::string::npos);    // 第 10 名还在
        CHECK(rank.str().find("p5") == std::string::npos);    // 第 11 名起不显示
        std::remove("test_rank3.txt");
    }
    std::cout << "  [25/25] 最快用时持久化与前十截断测试完成\n";

    if (g_failures == 0) {
        std::cout << "\n结果：全部通过 ✅\n";
        return 0;
    }
    std::cout << "\n结果：失败 " << g_failures << " 项 ❌\n";
    return 1;
}
```
