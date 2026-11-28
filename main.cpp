// 阶段一：21 张牌魔术（基础版）
// 编译：cl /EHsc /utf-8 /Fe:CardMagic.exe *.cpp
#include "Card.h"
#include "Deck.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace {

const int kDeckSize = 21;

void printHeader() {
    std::cout << "\n==================================================\n";
    std::cout << "            21 张牌魔术  ·  阶段一（基础版）\n";
    std::cout << "==================================================\n";
}

// 按三列并排显示，每列 7 张
void printColumns(const Deck columns[3]) {
    const int rows = columns[0].size();
    std::cout << "\n  " << std::left << std::setw(12) << "第 1 列"
              << std::setw(12) << "第 2 列"
              << "第 3 列\n";
    std::cout << "  --------------------------------------------\n";
    for (int r = 0; r < rows; ++r) {
        std::cout << "  ";
        for (int c = 0; c < 3; ++c) {
            std::ostringstream oss;
            oss << columns[c].at(r).toString();
            std::cout << std::left << std::setw(12) << oss.str();
        }
        std::cout << "\n";
    }
}

// 读入一个整数菜单项，非法则重输
int readMenuInt(int minVal, int maxVal) {
    int value = 0;
    while (true) {
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            return value;
        }
        if (std::cin.eof()) return minVal;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  [提示] 请输入 " << minVal << " ~ " << maxVal << " 之间的数字: ";
    }
}

// 把观众选中的一列放到中间，另外两列分列左右
void rebuildDeck(Deck& deck, const Deck columns[3], int selected) {
    Deck others[2];
    int idx = 0;
    for (int c = 0; c < 3; ++c) {
        if (c != selected) others[idx++] = columns[c];
    }
    deck.collectColumns(others[0], columns[selected], others[1]);
}

}  // namespace

int main() {
    try {
        printHeader();
        std::cout << "  请选择牌面表示方式：\n";
        std::cout << "    1. 数字牌（1 ~ 21）\n";
        std::cout << "    2. 标准扑克牌（随机 21 张，不重复）\n";
        std::cout << "    0. 退出\n";
        std::cout << "  你的选择: ";
        int modeChoice = readMenuInt(0, 2);
        if (modeChoice == 0) return 0;

        Deck deck;
        if (modeChoice == 1) {
            deck.initNumbers(kDeckSize, FACE_NUMBER);
        } else {
            deck.initPoker(kDeckSize);
        }

        std::cout << "\n[初始化] 已生成 " << deck.size() << " 张牌：\n  " << deck << "\n";
        std::cout << "\n>>> 请观众默记其中一张牌，不要告诉程序。\n";
        std::cout << ">>> 准备好后按回车键开始魔术 ...";
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cin.get();

        for (int round = 1; round <= 3; ++round) {
            std::cout << "\n---------------- 第 " << round << " 轮 ----------------\n";
            Deck columns[3];
            deck.dealIntoColumns(columns);   // 按行发成三列
            printColumns(columns);

            std::cout << "\n  你记住的牌在第几列？请输入 1 / 2 / 3: ";
            std::cin >> deck;                // >> 重载：非法输入循环重输
            int selected = deck.lastChoice() - 1;

            rebuildDeck(deck, columns, selected);
            std::cout << "  [整理中] 已将该列放到中间，重新收牌完成。\n";
        }

        std::cout << "\n==================================================\n";
        std::cout << "  ★ 魔术揭晓：第 11 张牌是 —— "
                  << deck.at(10).toString() << "\n";
        std::cout << "==================================================\n";
        std::cout << "  这张牌是你默记的那一张吗？(y/n): ";
        char answer = 'n';
        std::cin >> answer;
        if (answer == 'y' || answer == 'Y') {
            std::cout << "\n  ✨ 魔术成功！\n\n";
        } else {
            std::cout << "\n  ( 算法保证应为目标牌，请检查每一轮选择的列是否包含目标牌。\n\n";
        }
    } catch (const std::bad_alloc&) {
        std::cerr << "\n[错误] 内存分配失败，程序终止。\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "\n[错误] " << e.what() << "\n";
        return 1;
    }
    return 0;
}
