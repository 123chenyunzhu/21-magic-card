// 阶段一算法自动化测试：验证三轮后目标牌必在第 11 位、深拷贝、运算符重载等
#include "Card.h"
#include "Deck.h"

#include <cstdlib>
#include <iostream>
#include <sstream>

static int g_failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::cout << "  [FAIL] 第 " << __LINE__ << " 行断言未通过\n"; \
    ++g_failures; } } while (0)

// 模拟观众每轮都选“包含目标牌的那一列”，返回三轮后目标牌是否落在索引 10
bool runTrick(Deck deck, int targetNumber) {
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
    return deck.at(10).number() == targetNumber;
}

Deck makeSequentialDeck(int n) {
    Deck d;
    for (int i = 1; i <= n; ++i) {
        d.append(Card(i, (i - 1) % 4, (i - 1) % 13 + 1, FACE_NUMBER));
    }
    return d;
}

int main() {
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

    // 4) >> 运算符：字母、越界数字后仍能读到合法列号
    {
        std::istringstream iss("abc\n9\n2\n");
        Deck d;
        iss >> d;
        CHECK(d.lastChoice() == 2);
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

    if (g_failures == 0) {
        std::cout << "\n结果：全部通过 ✅\n";
        return 0;
    }
    std::cout << "\n结果：失败 " << g_failures << " 项 ❌\n";
    return 1;
}
