#include "ClassicTrick.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

#include "Deck.h"

namespace {

void printColumns(const Deck columns[3], bool showFaces) {
    const int rows = columns[0].size();
    std::cout << "\n  " << std::left << std::setw(12) << "第 1 列"
              << std::setw(12) << "第 2 列" << "第 3 列\n";
    std::cout << "  --------------------------------------------\n";
    for (int r = 0; r < rows; ++r) {
        std::cout << "  ";
        for (int c = 0; c < 3; ++c) {
            std::ostringstream oss;
            if (showFaces) {
                oss << columns[c].at(r).toString();
            } else {
                oss << "第 " << (r + 1) << " 张";
            }
            std::cout << std::left << std::setw(12) << oss.str();
        }
        std::cout << "\n";
    }
}

// 返回 1/2/3；P=暂停，返回 0
int readChoice() {
    while (true) {
        std::string line;
        if (!std::getline(std::cin, line)) return 0;
        if (line == "P" || line == "p") return 0;
        if (line == "1" || line == "2" || line == "3") {
            return line[0] - '0';
        }
        std::cout << "  [提示] 请输入 1 / 2 / 3，或输入 P 暂停: ";
    }
}

void rebuild(Deck& deck, const Deck columns[3], int selected) {
    Deck others[2];
    int idx = 0;
    for (int c = 0; c < 3; ++c) {
        if (c != selected) others[idx++] = columns[c];
    }
    deck.collectColumns(others[0], columns[selected], others[1]);
}

}  // namespace

std::string ClassicTrick::name() const {
    return "经典 21 张牌魔术";
}

void ClassicTrick::play(MagicContext& ctx) {
    const int targetIndex = (ctx.deck.size() - 1) / 2;

    if (ctx.round < 1) ctx.round = 1;
    for (; ctx.round <= 3; ++ctx.round) {
        std::cout << "\n---------------- 第 " << ctx.round << " 轮 ----------------\n";

        Deck columns[3];
        ctx.deck.dealIntoColumns(columns);
        printColumns(columns, ctx.showFaces);

        std::cout << "\n  记住的牌在第几列？(1/2/3，P 暂停): ";
        int selected = readChoice();
        if (selected == 0) {
            ctx.interrupted = true;
            return;
        }
        rebuild(ctx.deck, columns, selected - 1);
        std::cout << "  [整理中] 已将该列放到中间，重新收牌完成。\n";
    }

    std::cout << "\n==================================================\n";
    std::cout << "  ★ 魔术揭晓：第 " << (targetIndex + 1) << " 张牌是 —— "
              << ctx.deck.at(targetIndex).toString() << "\n";
    std::cout << "==================================================\n";
    std::cout << "  这是你默记的那张牌吗？(y/n): ";
    std::string answer;
    std::getline(std::cin, answer);
    if (answer == "y" || answer == "Y") {
        std::cout << "  ✨ 魔术成功！\n\n";
    } else {
        std::cout << "  ( 魔术未猜中，请确认每轮选择的列包含目标牌。\n\n";
    }
}
