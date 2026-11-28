#include "ForcedCardTrick.h"

#include <iostream>
#include <sstream>
#include <string>

#include "ConsoleUtil.h"
#include "Deck.h"
#include "GameSettings.h"
#include "RoundLoop.h"

namespace {

// 读"列号 行号"；输入 P 或读流结束返回 false（暂停）
bool readCardChoice(const Deck columns[3], std::istream& in, std::ostream& out,
                    int* col, int* row) {
    const int rows = columns[0].size();
    while (true) {
        std::string line;
        if (!std::getline(in, line)) return false;
        line = ConsoleUtil::trimLine(line);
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
        out << "  [提示] 请输入“列号 行号”（如 2 4；列 1~3，行 1~"
            << rows << "），或 P 暂停: ";
    }
}

// 回车继续 / P 暂停；返回 false 表示暂停
bool waitOrPause(std::istream& in, std::ostream& out) {
    out << "  回车继续，P 暂停: ";
    std::string line;
    if (!std::getline(in, line)) return false;
    line = ConsoleUtil::trimLine(line);
    if (line == "P" || line == "p") return false;
    return true;
}

int findColumn(const Deck columns[3], int cardNumber) {
    for (int c = 0; c < 3; ++c) {
        for (int i = 0; i < columns[c].size(); ++i) {
            if (columns[c].at(i).number() == cardNumber) return c;
        }
    }
    return -1;
}

// 迫牌选列：第一轮由观众点牌，之后每轮自动定位含目标牌的那一列
class ForceChooser : public ColumnChooser {
public:
    ForceChooser(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

    virtual ColumnChoice choose(int round, const Deck columns[3],
                               MagicContext& ctx) {
        (void)round;
        if (ctx.forcedNumber == 0) {
            out_ << "\n  请点一张牌（列号 行号，如 2 4），P 暂停: ";
            int col = 0, row = 0;
            if (!readCardChoice(columns, in_, out_, &col, &row)) {
                return ColumnChoice::pause();
            }
            ctx.forcedNumber = columns[col].at(row).number();
            out_ << "  [锁定] 你点中的牌是第 " << ctx.forcedNumber << " 号牌。\n";
            return ColumnChoice::pick(col);
        }

        // 第 2/3 轮由程序自动定位，但仍留暂停入口（P 暂停 / 回车继续）
        if (!waitOrPause(in_, out_)) return ColumnChoice::pause();
        int selected = findColumn(columns, ctx.forcedNumber);
        if (selected < 0) {
            out_ << "  [异常] 目标牌不在牌堆中，本次迫牌中止。\n";
            return ColumnChoice::pause();
        }
        return ColumnChoice::pick(selected);
    }

private:
    std::istream& in_;
    std::ostream& out_;
};

}  // namespace

// 收牌规则：把含目标牌的列夹在另外两列中间。
// 三轮之后目标牌的位置收敛到 (N-1)/2，因此牌面展示与实际收牌完全一致，
// 观众按看到的牌面即可自行推算出最终结果，不存在"暗换牌"。
bool ForcedCardTrick::gatherToMiddle(Deck& deck, const Deck columns[3],
                                     int cardNumber) {
    int selected = findColumn(columns, cardNumber);
    if (selected < 0) return false;  // 目标牌不在本局牌堆中，保持原状
    RoundLoop::gather(deck, columns, selected);
    return true;
}

std::string ForcedCardTrick::name() const {
    return "迫牌魔术（任意选牌，自动迫位）";
}

void ForcedCardTrick::play(MagicContext& ctx) {
    const int targetIndex = GameSettings::targetIndexFor(ctx.deck.size());

    // 目标牌号来自上下文：新局为 0（第一轮让观众点牌），读档则沿用存档里的值。
    // 旧存档没有 forced= 行却停在第 2/3 轮时，剩余轮数不足以收敛到中心，
    // 退回第 1 轮重来 —— "三轮必到中心"对任意起手牌堆都成立。
    if (ctx.forcedNumber <= 0 || ctx.forcedNumber > ctx.deck.size()) {
        ctx.forcedNumber = 0;
        if (ctx.round > 1) {
            std::cout << "  [提示] 该存档没有记录目标牌，将回到第 1 轮重新开始。\n";
            ctx.round = 1;
        }
    }

    std::cout << "\n>>> 迫牌魔术：你随便点中一张牌，我让你自己看着它停到第 "
              << (targetIndex + 1) << " 位。\n";
    std::cout << ">>> 每轮我都把含这张牌的那一列夹到中间收牌，三轮必到位。\n";

    ForceChooser chooser(std::cin, std::cout);
    RoundLoop loop;
    loop.run(ctx, chooser, std::cout);
    if (ctx.interrupted) return;

    // 揭晓前校验：算出来的结果必须真的等于观众点中的那张牌
    const Card& result = ctx.deck.at(targetIndex);
    if (result.number() != ctx.forcedNumber) {
        std::cout << "\n  [错误] 迫牌失败：第 " << (targetIndex + 1)
                  << " 位上不是目标牌，请检查洗牌与发牌逻辑。\n";
    }

    if (ctx.animate) {
        ConsoleUtil::printProgress("[揭晓中]", true, 3, 200);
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
    answer = ConsoleUtil::trimLine(answer);
    ctx.guessedRight = (answer == "y" || answer == "Y");
    if (ctx.guessedRight) {
        ConsoleUtil::soundSuccess(ctx.sound);
        std::cout << "  ✨ 迫牌成功！\n\n";
    } else {
        ConsoleUtil::soundFail(ctx.sound);
        std::cout << "  ( 本次迫牌未达到预期。\n\n";
    }
}
