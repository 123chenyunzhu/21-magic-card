#ifndef ROUNDLOOP_H
#define ROUNDLOOP_H

#include "Deck.h"
#include <iosfwd>

class MagicContext;

// 一轮的结果：选中某一列，或观众要求暂停
struct ColumnChoice {
    enum Status { PICK, PAUSE };
    Status status;
    int column;      // 0~2，仅 PICK 有效

    static ColumnChoice pick(int column) {
        ColumnChoice choice;
        choice.status = PICK;
        choice.column = column;
        return choice;
    }
    static ColumnChoice pause() {
        ColumnChoice choice;
        choice.status = PAUSE;
        choice.column = -1;
        return choice;
    }
};

// 策略 adapter 的 seam：魔术之间唯一的差别就是"这一轮选哪一列"
class ColumnChooser {
public:
    virtual ~ColumnChooser() {}
    virtual ColumnChoice choose(int round, const Deck columns[3],
                                MagicContext& ctx) = 0;
};

// 三轮回合骨架：发牌 → 显示 → 取列 → 收牌 → 录音 → 音效 → 整理提示
class RoundLoop {
public:
    // 从 ctx.round 跑到第 3 轮；中途暂停则置 ctx.interrupted 并返回
    void run(MagicContext& ctx, ColumnChooser& chooser, std::ostream& os);

    // 收牌：把 selectedColumn 夹在另外两列中间
    static void gather(Deck& deck, const Deck columns[3], int selectedColumn);
};

#endif // ROUNDLOOP_H
