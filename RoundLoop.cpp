#include "RoundLoop.h"

#include <iostream>
#include <ostream>

#include "ConsoleUtil.h"
#include "MagicTrick.h"
#include "ReplayManager.h"
#include "TableView.h"

void RoundLoop::gather(Deck& deck, const Deck columns[3], int selectedColumn) {
    Deck others[2];
    int idx = 0;
    for (int c = 0; c < 3; ++c) {
        if (c != selectedColumn) others[idx++] = columns[c];
    }
    deck.collectColumns(others[0], columns[selectedColumn], others[1]);
}

void RoundLoop::run(MagicContext& ctx, ColumnChooser& chooser, std::ostream& os) {
    if (ctx.round < 1) ctx.round = 1;

    TableView view;
    const TableViewOptions options(ctx.showFaces, ctx.useColor, ctx.animate, 55);
    const bool toConsole = (&os == &std::cout);

    for (; ctx.round <= 3; ++ctx.round) {
        os << "\n---------------- 第 " << ctx.round << " 轮 ----------------\n";

        Deck columns[3];
        ctx.deck.dealIntoColumns(columns);
        view.render(columns, options, os);
        ConsoleUtil::soundDeal(ctx.sound);

        ColumnChoice choice = chooser.choose(ctx.round, columns, ctx);
        if (choice.status == ColumnChoice::PAUSE) {
            ctx.interrupted = true;
            return;
        }

        gather(ctx.deck, columns, choice.column);
        ConsoleUtil::soundCollect(ctx.sound);
        if (ctx.recorder != NULL) {
            ctx.recorder->addStep(ctx.round, columns, choice.column + 1, ctx.deck);
        }
        if (toConsole) {
            ConsoleUtil::printProgress("[整理中] 已将选中的列放到中间，收牌完成",
                                       ctx.animate);
        } else {
            os << "  [整理中] 已将选中的列放到中间，收牌完成\n";
        }
    }
}
