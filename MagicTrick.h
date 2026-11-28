#ifndef MAGICTRICK_H
#define MAGICTRICK_H

#include "Deck.h"
#include <string>

// 魔术上下文：在牌堆之外携带玩家、轮数、牌面显示等状态
struct MagicContext {
    Deck deck;
    std::string playerName;
    int round;              // 当前轮数（1~3）
    bool showFaces;         // true=显示牌面 false=只显示位置
    bool interrupted;       // 观众按 P 暂停后置 true
    bool saved;             // 已保存到存档后置 true

    MagicContext()
        : round(1), showFaces(true), interrupted(false), saved(false) {}
};

// 抽象基类：所有魔术的公共接口
class MagicTrick {
public:
    virtual ~MagicTrick() {}                     // 虚析构，确保派生类正确释放
    virtual std::string name() const = 0;       // 魔术名称
    virtual void play(MagicContext& ctx) = 0;   // 执行一次完整魔术
};

#endif // MAGICTRICK_H
