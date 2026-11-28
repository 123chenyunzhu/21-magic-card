// 阶段一/二自动化测试：三轮算法、内存管理、运算符重载、多态、存档
#include "Card.h"
#include "Deck.h"
#include "ClassicTrick.h"
#include "ForcedCardTrick.h"
#include "SaveManager.h"

#include <cstdlib>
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

        CHECK(sm.save(data));
        CHECK(sm.exists("test_player"));

        SaveData loaded;
        CHECK(sm.load("test_player", loaded));
        CHECK(loaded.deck.size() == 21);
        CHECK(loaded.deck.at(10).number() == 11);
        CHECK(loaded.trickType == 1 && loaded.round == 3);
        CHECK(loaded.showFaces == false && loaded.score == 88);

        std::vector<std::string> players = sm.listPlayers();
        CHECK(!players.empty());

        CHECK(!sm.load("no_such_player", loaded));  // 不存在的存档
    }
    std::cout << "  [10/10] 存档读写与多玩家文件名测试完成\n";

    // 10) 迫牌算法：任意选择序列下，三轮后锁定牌必在目标位
    for (int target = 1; target <= 21; ++target) {
        for (int s1 = 0; s1 < 3; ++s1) {
            for (int s2 = 0; s2 < 3; ++s2) {
                for (int s3 = 0; s3 < 3; ++s3) {
                    Deck d = makeSequentialDeck(21);
                    int choices[3] = { s1, s2, s3 };
                    for (int r = 0; r < 3; ++r) {
                        Deck cols[3];
                        d.dealIntoColumns(cols);
                        ForcedCardTrick::forceRebuild(d, cols, choices[r], target);
                    }
                    CHECK(d.at(10).number() == target);
                }
            }
        }
    }
    std::cout << "  [11/11] 迫牌算法 567 种选择组合验证完成\n";

    if (g_failures == 0) {
        std::cout << "\n结果：全部通过 ✅\n";
        return 0;
    }
    std::cout << "\n结果：失败 " << g_failures << " 项 ❌\n";
    return 1;
}
