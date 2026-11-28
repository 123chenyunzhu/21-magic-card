# 21 Magic Card

基于 C++ 面向对象的扑克牌魔术系统（课程设计项目）。

## 当前进度

- **阶段一（已完成并验证）**：21 张牌魔术基础功能
  - Card / Deck 类，Card** 动态数组与深拷贝
  - `<<` / `>>` 运算符重载（非法输入循环重输）
  - 数字牌 / 标准扑克牌两种牌面
  - 三轮魔术算法，目标牌必落第 11 位
  - 控制台主界面 + 自动化测试

## 目录结构

```
CardMagic/
├── Card.h / Card.cpp
├── Deck.h / Deck.cpp
├── main.cpp
├── test_algorithm.cpp
├── build.bat
└── .gitignore
```

## 编译运行（MSVC / Visual Studio）

```bat
build.bat
CardMagic.exe
```

## 测试

```bat
test_algorithm.exe
```

测试用例覆盖：21 张牌全目标定位、100 轮随机洗牌、拷贝构造/赋值/自赋值、
`>>` 非法输入恢复、扑克牌去重、发牌规则。全部通过。
