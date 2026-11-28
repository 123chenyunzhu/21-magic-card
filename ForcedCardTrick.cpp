#include "ForcedCardTrick.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "Deck.h"
#include "GameSettings.h"
#include "ConsoleUtil.h"
#include "ReplayManager.h"

namespace {

const int kForcedNumber = 7;  // 预先锁定的牌编号

bool containsCard(const Deck& deck, int number) {
    for (int i = 0; i < deck.size(); ++i) {
        if (deck.at(i).number() == number) return true;
    }
    return false;
}

void printColumns(const Deck columns[3], bool showFaces, bool useColor,
                  bool animate) {
    const int rows = columns[0].size();
    std::cout << "\n  " << std::left << std::setw(12) << "第 1 列"
              << std::setw(12) << "第 2 列" << "第 3 列\n";
    std::cout << "  --------------------------------------------\n";
    for (int r = 0; r < rows; ++r) {
        std::cout << "  ";
        for (int c = 0; c < 3; ++c) {
            const Card& card = columns[c].at(r);
            std::ostringstream oss;
            std::string text;
            if (showFaces) {
                text = card.toString();
            } else {
                oss << "第 " << (r + 1) << " 张";
                text = oss.str();
            }
            int suit = (showFaces && useColor) ? card.suit() : 0;
            bool colored = showFaces && useColor;
            ConsoleUtil::printCardAnimated(text, suit, colored, animate, 12);
            int pad = 12 - static_cast<int>(text.size());
            if (pad < 0) pad = 0;
            std::cout << std::string(pad, ' ');
        }
        std::cout << "\n";
    }
}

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

}  // namespace

// 迫牌核心：把锁定牌与观众所选列的中间牌交换（列大小保持不变），
// 再把该列放到中间收牌。这样每轮收牌后锁定牌精确落在目标位置。
void ForcedCardTrick::forceRebuild(Deck& deck, const Deck columns[3],
                                   int selected, int forcedNumber) {
    Deck cols[3];
    for (int c = 0; c < 3; ++c) cols[c] = columns[c];  // 深拷贝

    int forcedCol = -1;
    int forcedPos = -1;
    for (int c = 0; c < 3 && forcedCol < 0; ++c) {
        for (int i = 0; i < cols[c].size(); ++i) {
            if (cols[c].at(i).number() == forcedNumber) {
                forcedCol = c;
                forcedPos = i;
                break;
            }
        }
    }
    if (forcedCol < 0) return;  // 牌堆中不含锁定牌，保持原状

    int mid = cols[selected].size() / 2;
    Card forced = cols[forcedCol].at(forcedPos);
    cols[forcedCol].at(forcedPos) = cols[selected].at(mid);
    cols[selected].at(mid) = forced;

    Deck others[2];
    int othersIdx = 0;
    for (int c = 0; c < 3; ++c) {
        if (c != selected) others[othersIdx++] = cols[c];
    }
    deck.collectColumns(others[0], cols[selected], others[1]);
}

std::string ForcedCardTrick::name() const {
    return "迫牌魔术（强制第 7 号牌）";
}

void ForcedCardTrick::play(MagicContext& ctx) {
    const int targetIndex = GameSettings::targetIndexFor(ctx.deck.size());

    std::cout << "\n>>> 迫牌魔术：我已在心中锁定一张牌。\n";
    std::cout << ">>> 请你在每一轮任意选择一列，我会按你的选择整理牌堆。\n";
    std::cout << ">>> 提示：锁定的牌是编号为 " << kForcedNumber << " 的牌。\n";

    if (ctx.round < 1) ctx.round = 1;
    for (; ctx.round <= 3; ++ctx.round) {
        std::cout << "\n---------------- 第 " << ctx.round << " 轮 ----------------\n";

        Deck columns[3];
        ctx.deck.dealIntoColumns(columns);
        printColumns(columns, ctx.showFaces, ctx.useColor, ctx.animate);

        std::cout << "\n  请选择一列？(1/2/3，P 暂停): ";
        int selected = readChoice();
        if (selected == 0) {
            ctx.interrupted = true;
            return;
        }
        forceRebuild(ctx.deck, columns, selected - 1, kForcedNumber);
        if (ctx.recorder != NULL) {
            ctx.recorder->addStep(ctx.round, columns, selected, ctx.deck);
        }
        std::cout << "  [整理中] 按你的选择重新收牌完成。\n";
    }

    if (ctx.animate) {
        std::cout << "\n  [揭晓中] ";
        ConsoleUtil::sleepMs(500);
    }
    std::ostringstream reveal;
    reveal << "★ 我锁定的牌是 —— 第 " << (targetIndex + 1) << " 张："
           << ctx.deck.at(targetIndex).toString();
    std::cout << "\n==================================================\n  ";
    ConsoleUtil::printHighlight(reveal.str(), ctx.useColor);
    std::cout << "\n==================================================\n";
    std::cout << "  逼牌成功了吗？(y/n): ";
    std::string answer;
    std::getline(std::cin, answer);
    ctx.guessedRight = (answer == "y" || answer == "Y");
    if (ctx.guessedRight) {
        std::cout << "  ✨ 迫牌成功！\n\n";
    } else {
        std::cout << "  ( 本次迫牌未达到预期。\n\n";
    }
}
