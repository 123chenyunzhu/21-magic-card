#ifndef FORCEDCARDTRICK_H
#define FORCEDCARDTRICK_H

#include "MagicTrick.h"

// 迫牌魔术：观众在第一轮自由点中任意一张牌，此后程序每轮把"含这张牌的列"
// 放到中间收牌。三轮后这张牌必然停在 (N-1)/2 号位（21 张时即第 11 位）。
// 与经典魔术的区别：经典是观众每轮自报"牌在哪列"，迫牌是程序替观众自动完成
// 定位与收牌，展示出来的牌面全程真实，不做任何暗换。
class ForcedCardTrick : public MagicTrick {
public:
    std::string name() const;
    void play(MagicContext& ctx);

    // 迫牌核心（公开以便自动化测试）：把含指定牌的列放到中间收牌
    static bool gatherToMiddle(Deck& deck, const Deck columns[3], int cardNumber);
};

#endif // FORCEDCARDTRICK_H
