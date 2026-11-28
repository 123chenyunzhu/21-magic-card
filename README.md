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
  - `SaveManager` 存档系统：玩家独立存档、文件名安全化、进度恢复
  - 暂停（P）/ 保存退出（S）/ 恢复（R）交互

## 目录结构

```
CardMagic/
├── Card.h / Card.cpp              单张牌
├── Deck.h / Deck.cpp              牌堆与动态内存管理、运算符重载
├── MagicTrick.h                   抽象基类与上下文
├── ClassicTrick.h / .cpp          经典 21 张牌魔术
├── ForcedCardTrick.h / .cpp       迫牌魔术
├── SaveManager.h / .cpp           存档管理
├── Game.h / .cpp                  主控与多态调度
├── main.cpp                       程序入口
├── test_algorithm.cpp             自动化测试
├── build.bat                      MSVC 编译脚本
└── .gitignore
```

## 编译运行（MSVC / Visual Studio）

```bat
cd CardMagic
build.bat
CardMagic.exe
```

## 测试

```bat
test_algorithm.exe
```

测试覆盖：21 张牌全目标定位、100 轮随机洗牌、深拷贝/自赋值、`>>` 非法输入恢复、
扑克牌去重、发牌规则、`+`/`*`/`+=` 运算符、多态虚析构、存档读写、
迫牌算法 567 种选择组合（21 目标 × 3³）。全部通过。
