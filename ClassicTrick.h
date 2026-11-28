#ifndef CLASSICTRICK_H
#define CLASSICTRICK_H

#include "MagicTrick.h"

// 经典 21 张牌魔术：观众每轮指出目标牌所在列，三轮后目标落在第 11 位
class ClassicTrick : public MagicTrick {
public:
    std::string name() const;
    void play(MagicContext& ctx);
};

#endif // CLASSICTRICK_H
