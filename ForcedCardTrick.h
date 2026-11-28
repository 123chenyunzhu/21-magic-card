#ifndef FORCEDCARDTRICK_H
#define FORCEDCARDTRICK_H

#include "MagicTrick.h"

// 迫牌魔术：程序预先锁定一张牌，通过三轮分列引导，使观众"自由"选中的牌
// 最终落在固定位置；演示继承与多态的另一分支。
class ForcedCardTrick : public MagicTrick {
public:
    std::string name() const;
    void play(MagicContext& ctx);

    // 迫牌核心（公开以便自动化测试）：把锁定牌换入所选列中间后收牌
    static void forceRebuild(Deck& deck, const Deck columns[3], int selected,
                             int forcedNumber);
};

#endif // FORCEDCARDTRICK_H
