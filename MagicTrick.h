#ifndef MAGICTRICK_H
#define MAGICTRICK_H

#include "Deck.h"
#include <string>

class ReplayRecorder;  // 前向声明：录制器（阶段四）

// 魔术上下文：在牌堆之外携带玩家、轮数、牌面显示等状态
struct MagicContext {
    Deck deck;
    std::string playerName;
    int round;              // 当前轮数（1~3）
    bool showFaces;         // true=显示牌面 false=只显示位置
    bool interrupted;       // 观众按 P 暂停后置 true
    bool saved;             // 已保存到存档后置 true
    bool animate;           // 发牌逐张动画开关（阶段三）
    bool useColor;          // 花色颜色开关（阶段三）
    bool sound;             // 音效开关（阶段三）
    int gameMode;           // 0=观众模式 1=魔术师练习模式（阶段三）
    int forcedNumber;       // 迫牌魔术的目标牌编号（0=尚未选出），存档恢复用
    bool guessedRight;      // 本次魔术观众是否猜中（阶段三计分用）
    ReplayRecorder* recorder;  // 可选录制器（阶段四），NULL 表示不录制

    MagicContext()
        : round(1), showFaces(true), interrupted(false), saved(false),
          animate(true), useColor(true), sound(true), gameMode(0),
          forcedNumber(0), guessedRight(false), recorder(NULL) {}
};

// 抽象基类：所有魔术的公共接口
class MagicTrick {
public:
    virtual ~MagicTrick() {}                     // 虚析构，确保派生类正确释放
    virtual std::string name() const = 0;       // 魔术名称
    virtual void play(MagicContext& ctx) = 0;   // 执行一次完整魔术
};

#endif // MAGICTRICK_H
