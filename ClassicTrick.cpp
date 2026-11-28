#include "ClassicTrick.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

#include "ConsoleUtil.h"
#include "Deck.h"
#include "GameSettings.h"
#include "RoundLoop.h"

namespace {

// 观众选列：读 Deck 重载的 >>（1/2/3 合法，P 暂停）
class AudienceChooser : public ColumnChooser {
public:
    AudienceChooser(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

    virtual ColumnChoice choose(int round, const Deck columns[3],
                               MagicContext& ctx) {
        (void)round;
        (void)columns;
        out_ << "\n  记住的牌在第几列？(1/2/3，P 暂停): ";
        in_ >> ctx.deck;   // 非法输入由 >> 内部提示并重问
        in_.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        int selected = ctx.deck.lastChoice();   // 0 表示观众暂停
        if (selected == 0) return ColumnChoice::pause();
        return ColumnChoice::pick(selected - 1);
    }

private:
    std::istream& in_;
    std::ostream& out_;
};

}  // namespace

std::string ClassicTrick::name() const {
    return "经典 N 张牌魔术（15/21/27）";
}

void ClassicTrick::play(MagicContext& ctx) {
    const int targetIndex = GameSettings::targetIndexFor(ctx.deck.size());

    if (ctx.round < 1) ctx.round = 1;

    // 任务一.3 第 2 步：先提示观众默记一张牌，且不告知程序
    if (ctx.round == 1) {
        std::cout << "\n>>> 准备：我会把 " << ctx.deck.size()
                  << " 张牌分成三列铺开。\n";
        std::cout << ">>> 铺开后请默记其中一张，不要告诉程序。\n";
        std::cout << "  按回车开始第一轮（P 暂停）: ";
        std::string ready;
        if (std::getline(std::cin, ready)) {
            ready = ConsoleUtil::trimLine(ready);
            if (ready == "P" || ready == "p") {   // 暂停入口
                ctx.interrupted = true;
                return;
            }
        }
    }

    AudienceChooser chooser(std::cin, std::cout);
    RoundLoop loop;
    loop.run(ctx, chooser, std::cout);
    if (ctx.interrupted) return;

    if (ctx.animate) {
        ConsoleUtil::printProgress("[揭晓中]", true, 3, 200);
    }
    std::ostringstream reveal;
    reveal << "★ 魔术揭晓：第 " << (targetIndex + 1) << " 张牌是 —— "
           << ctx.deck.at(targetIndex).toString();
    std::cout << "\n==================================================\n  ";
    ConsoleUtil::printHighlight(reveal.str(), ctx.useColor);
    std::cout << "\n==================================================\n";
    std::cout << "  这是你默记的那张牌吗？(y/n): ";
    std::string answer;
    std::getline(std::cin, answer);
    answer = ConsoleUtil::trimLine(answer);
    ctx.guessedRight = (answer == "y" || answer == "Y");
    if (ctx.guessedRight) {
        ConsoleUtil::soundSuccess(ctx.sound);
        std::cout << "  ✨ 魔术成功！\n\n";
    } else {
        ConsoleUtil::soundFail(ctx.sound);
        std::cout << "  ( 魔术未猜中，请确认每轮选择的列包含目标牌。\n\n";
    }
}
