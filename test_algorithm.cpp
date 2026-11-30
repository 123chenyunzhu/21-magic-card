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
