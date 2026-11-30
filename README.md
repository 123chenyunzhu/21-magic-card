# 21 Magic Card

基于 C++ 面向对象的扑克牌魔术系统（课程设计项目）。

## 当前进度

- **阶段一（已完成并验证）**：21 张牌魔术基础功能
  - Card / Deck 类，Card** 动态数组与深拷贝
  - `<<` / `>>` 运算符重载（非法输入循环重输）
  - 数字牌 / 标准扑克牌两种牌面
  - 三轮魔术算法，目标牌必落第 11 位
- **阶段二（已完成并验证）**：进阶功能
  - `MagicTrick` 抽象基类 + `ClassicTrick` / `ForcedCardTrick` 多态调度
  - `Deck` 的 `+`（合并）、`*`（复制）、`+=` 运算符重载
  - `SaveManager` 存档系统：玩家独立存档、文件名百分号编码（中文名不会互相覆盖）、模式与牌面随档恢复、进度恢复
  - 暂停（P）/ 保存退出（S）/ 恢复（R）交互；经典与迫牌**每一轮**都可暂停，迫牌的目标牌号随存档一起恢复
- **阶段三（已完成并验证）**：高级功能
  - `GameSettings` 参数化：15/21/27 张牌，目标位由纯函数 `(N-1)/2` 数学推导
  - 两种牌面：数字牌（1..N）/ 标准扑克牌（花色+点数），花色真实参与着色
  - 隐藏牌面模式、发牌逐张动画（55ms/张）、花色颜色（红桃/方块红色，黑桃/梅花白色）
  - 音效：发牌 / 收牌 / 揭晓成功 / 揭晓失败四组音效；首次播放时自动合成 `sounds/*.wav`，用 `PlaySound` 播放，失败才退回 `Beep`，可一键开关
  - 双计分模式：观众模式（猜中+10/猜错-5，连续猜中统计）、魔术师模式（按用时计分）
  - `ScoreManager` 排行榜 TOP 10，分数口径为**累计分**（同一玩家同一模式跨局、跨会话续算），魔术师条目另存最快用时并跨会话保留；`ranking.txt` 文件持久化并保留全部条目（屏幕只列前 10，避免被挤出榜单的人丢累计），重启可读，顶部单独标出历史最高累计
  - UTF-8 控制台适配、`bad_alloc` / `ios_base::failure` 异常处理与友好提示
- **阶段四（已完成并验证）**：拓展功能 + 课程设计报告
  - 魔术过程录制与回放：逐轮记录牌堆快照与观众选择，`replays/` 文件持久化，逐步回放
  - `ReplayRecorder` / `ReplayManager` 类，回放支持花色颜色与动画
  - 主菜单新增「5. 回放魔术过程」「6. 牌堆预览（按当前设置）」
  - 暂停菜单新增「V. 查看当前牌堆」；按 R 恢复后从当前轮继续（不退回主菜单）
  - 魔术师模式计时排除暂停菜单停留时长
  - 完整课程设计报告见 `REPORT.md`

## 泛化算法说明

三轮收牌把目标牌位置 `p` 映射为 `m + floor(p/3)`（`m = N/3`，选中列置中）。
解不动点 `p = m + floor(p/3)`，对 `N = 3m` 得 `p = (N-1)/2`：
- 15 张 → 第 8 位（索引 7）
- 21 张 → 第 11 位（索引 10）
- 27 张 → 第 14 位（索引 13）

## 目录结构

```
CardMagic/
├── Card.h / Card.cpp              单张牌
├── CardCodec.h / .cpp             牌的文本编解码（.sav / .rpl 共用一套语法）
├── SafeFileName.h / .cpp          玩家名 → 文件名的唯一实现（百分号编码）
├── Deck.h / Deck.cpp              牌堆与动态内存管理、运算符重载
├── MagicTrick.h                   抽象基类与上下文
├── ClassicTrick.h / .cpp          经典 N 张牌魔术
├── ForcedCardTrick.h / .cpp       迫牌魔术
├── SaveManager.h / .cpp           存档管理
├── GameSettings.h / .cpp          参数设置与泛化目标位
├── ScoreManager.h / .cpp          计分与排行榜
├── ConsoleUtil.h / .cpp           控制台美化（颜色/动画/延时）
├── TableView.h / .cpp             三列牌面渲染（魔术与回放共用）
├── RoundLoop.h / .cpp             三轮回合骨架 + 选列策略 seam
├── Prompt.h / .cpp                交互提问唯一入口：值 / 暂停 / 输入结束
├── ReplayManager.h / .cpp         魔术过程录制与回放
├── Game.h / .cpp                  主控与多态调度
├── main.cpp                       程序入口
├── test_algorithm.cpp             自动化测试
├── build.bat                      MSVC 编译脚本（/MT 静态链接）
├── build_mingw.bat                MinGW / Dev-C++ / VS Code 编译脚本
├── REPORT.md                      课程设计报告
├── saves/                         玩家存档（运行时生成）
├── replays/                       回放记录（运行时生成）
├── sounds/                        音效 WAV（首次播放时自动生成）
├── ranking.txt                    排行榜（运行时生成）
└── .gitignore
```

## 编译运行

MSVC（Visual Studio 开发者命令行，脚本已自动找回 vcvars64）：
```bat
build.bat
CardMagic.exe
```

MinGW-w64 / Dev-C++ / VS Code（需 `g++` 在 PATH 中）：
```bat
build_mingw.bat
```

两套脚本都用 `/MT`（MSVC）或静态 libstdc++ 思路生成**不依赖 VC++ 运行库**的单文件 exe；
MinGW 版本显式加 `-luser32`，因为音效用的是 `Beep` / `MessageBeep`。

等价手写命令（需先运行 vcvars64.bat）：
```bat
cl /EHsc /MT /utf-8 /nologo /Fe:CardMagic.exe main.cpp Card.cpp Deck.cpp ^
   ClassicTrick.cpp ForcedCardTrick.cpp SaveManager.cpp Game.cpp ^
   GameSettings.cpp ScoreManager.cpp ConsoleUtil.cpp ReplayManager.cpp ^
   RoundLoop.cpp TableView.cpp
```

## 测试

```bat
test_algorithm.exe
```

共 25 组测试全部通过，覆盖：21 张牌全目标定位、100 轮随机洗牌、深拷贝/自赋值、
`>>` 非法输入恢复、扑克牌去重、发牌规则、`+`/`*`/`+=` 运算符、多态虚析构、
存档读写、迫牌算法全目标自动迫位、GameSettings 合法性检查、
15/21/27 规模泛化（全目标 + 迫牌全牌面）、观众/魔术师计分规则、
排行榜排序/持久化/同名取最高/累计分续算/最快用时持久化（含文件不截断）、录制回放持久化与数据一致性、
`RoundLoop` 注入式三轮骨架、`TableView` 隐藏模式与暂停中断、
多玩家中文名存档独立性、牌面编解码两种方言、文件名编码唯一性、提问答案三种结局。

> 计分口径：预留的分数一律按**累计分**理解——同一玩家（姓名）同一模式（观众 / 魔术师）
> 的历史分数只增不减，下一次开局自动接着上次的累计继续加，而不是每局从 0 重来。
> 魔术师模式的"最快用时"同样跨会话保留，与累计分一起存在 `ranking.txt` 里。
