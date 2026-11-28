#include "ForcedCardTrick.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "ConsoleUtil.h"
#include "Deck.h"
#include "GameSettings.h"
#include "ReplayManager.h"

namespace {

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
            ConsoleUtil::printCardAnimated(text, suit, colored, animate, 55);
            int pad = 12 - static_cast<int>(text.size());
            if (pad < 0) pad = 0;
            std::cout << std::string(pad, ' ');
        }
        std::cout << "\n";
    }
}

// 读"列号 行号"；输入 P 或读流结束返回 false（暂停）
bool readCardChoice(const Deck columns[3], int* col, int* row) {
    const int rows = columns[0].size();
    while (true) {
        std::string line;
        if (!std::getline(std::cin, line)) return false;
        if (line == "P" || line == "p") return false;
        std::istringstream iss(line);
        int c = 0, r = 0;
        std::string extra;
        if ((iss >> c >> r) && !(iss >> extra) &&
            c >= 1 && c <= 3 && r >= 1 && r <= rows) {
            *col = c - 1;
            *row = r - 1;
            return true;
        }
        std::cout << "  [提示] 请输入“列号 行号”（如 2 4；列 1~3，行 1~"
                  << rows << "），或 P 暂停: ";
    }
}

int findColumn(const Deck columns[3], int cardNumber) {
    for (int c = 0; c < 3; ++c) {
        for (int i = 0; i < columns[c].size(); ++i) {
            if (columns[c].at(i).number() == cardNumber) return c;
        }
    }
    return -1;
}

}  // namespace

// 收牌规则：把含目标牌的列夹在另外两列中间。
// 三轮之后目标牌的位置收敛到 (N-1)/2，因此牌面展示与实际收牌完全一致，
// 观众按看到的牌面即可自行推算出最终结果，不存在"暗换牌"。
bool ForcedCardTrick::gatherToMiddle(Deck& deck, const Deck columns[3],
                                     int cardNumber) {
    int selected = findColumn(columns, cardNumber);
    if (selected < 0) return false;  // 目标牌不在本局牌堆中，保持原状

    Deck others[2];
    int idx = 0;
    for (int c = 0; c < 3; ++c) {
        if (c != selected) others[idx++] = columns[c];
    }
    deck.collectColumns(others[0], columns[selected], others[1]);
    return true;
}

std::string ForcedCardTrick::name() const {
    return "迫牌魔术（任意选牌，自动迫位）";
}

void ForcedCardTrick::play(MagicContext& ctx) {
    const int targetIndex = GameSettings::targetIndexFor(ctx.deck.size());

    // 续玩（读档）时目标牌信息无法持久化，退化为"当前揭示位上的牌"，
    // 该位置在正常流程里已稳定，属于可接受的兜底。
    int forcedNumber = (ctx.round > 1) ? ctx.deck.at(targetIndex).number() : 0;

    std::cout << "\n>>> 迫牌魔术：你随便点中一张牌，我让你自己看着它停到第 "
              << (targetIndex + 1) << " 位。\n";
    std::cout << ">>> 每轮我都把含这张牌的那一列夹到中间收牌，三轮必到位。\n";

    if (ctx.round < 1) ctx.round = 1;
    for (; ctx.round <= 3; ++ctx.round) {
        std::cout << "\n---------------- 第 " << ctx.round
                  << " 轮 ----------------\n";

        Deck columns[3];
        ctx.deck.dealIntoColumns(columns);
        printColumns(columns, ctx.showFaces, ctx.useColor, ctx.animate);
        ConsoleUtil::soundDeal(ctx.sound);

        int selected = -1;
        if (forcedNumber == 0) {
            std::cout << "\n  请点一张牌（列号 行号，如 2 4），P 暂停: ";
            int col = 0, row = 0;
            if (!readCardChoice(columns, &col, &row)) {
                ctx.interrupted = true;
                return;
            }
            selected = col;
            forcedNumber = columns[col].at(row).number();
            std::cout << "  [锁定] 你点中的牌是第 " << forcedNumber << " 号牌。\n";
        } else {
            selected = findColumn(columns, forcedNumber);
            if (selected < 0) {
                std::cout << "  [异常] 目标牌不在牌堆中，本次迫牌中止。\n";
                ctx.interrupted = true;
                return;
            }
        }

        gatherToMiddle(ctx.deck, columns, forcedNumber);
        ConsoleUtil::soundCollect(ctx.sound);
        if (ctx.recorder != NULL) {
            ctx.recorder->addStep(ctx.round, columns, selected + 1, ctx.deck);
        }
        std::cout << "  [整理中] 含目标牌的列已夹到中间，重新收牌完成。\n";
    }

    // 揭晓前校验：算出来的结果必须真的等于观众点中的那张牌
    const Card& result = ctx.deck.at(targetIndex);
    if (result.number() != forcedNumber) {
        std::cout << "\n  [错误] 迫牌失败：第 " << (targetIndex + 1)
                  << " 位上不是目标牌，请检查洗牌与发牌逻辑。\n";
    }

    if (ctx.animate) {
        std::cout << "\n  [揭晓中] ";
        ConsoleUtil::sleepMs(500);
    }
    std::ostringstream reveal;
    reveal << "★ 你点的牌是 —— 第 " << (targetIndex + 1) << " 位上的："
           << result.toString();
    std::cout << "\n==================================================\n  ";
    ConsoleUtil::printHighlight(reveal.str(), ctx.useColor);
    std::cout << "\n==================================================\n";
    std::cout << "  这是你点中的那张牌吗？(y/n): ";
    std::string answer;
    std::getline(std::cin, answer);
    ctx.guessedRight = (answer == "y" || answer == "Y");
    if (ctx.guessedRight) {
        ConsoleUtil::soundSuccess(ctx.sound);
        std::cout << "  ✨ 迫牌成功！\n\n";
    } else {
        ConsoleUtil::soundFail(ctx.sound);
        std::cout << "  ( 本次迫牌未达到预期。\n\n";
    }
}
