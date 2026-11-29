#ifndef GAME_H
#define GAME_H

#include "MagicTrick.h"
#include "SaveManager.h"
#include "GameSettings.h"
#include "ScoreManager.h"
#include "ReplayManager.h"
#include <memory>
#include <string>

// 主控：菜单、多态调度、暂停恢复、存档
class Game {
private:
    SaveManager saveManager_;
    ScoreManager scoreManager_;
    ReplayManager replayManager_;
    GameSettings settings_;
    std::string playerName_;
    int trickType_;
    int score_;
    bool showFaces_;
    bool wantReplay_;             // 本局是否录制回放
    ScoreState scoreState_;       // 当前计分状态
    double bestSeconds_;          // 魔术师模式最快用时（0 表示还没有记录）

    int readInt(int minVal, int maxVal);
    std::string readLine();
    // 设置 → 上下文：字段映射只在这里写一次，新增字段不必改两处
    MagicContext assembleContext() const;
    // 两条开局路径共用的运行期提问（音效、录制）
    void askRuntimeOptions(MagicContext& ctx);
    // 造出对应魔术并跑完（含暂停后的重跑）
    void runTrick(MagicContext& ctx);
    void newGame();
    void continueGame();
    void playTrick(MagicContext& ctx, MagicTrick& trick);
    void pauseMenu(MagicContext& ctx, MagicTrick& trick);
    void showCurrentDeck(const MagicContext& ctx) const;   // 暂停时查看当前牌堆
    void previewDeck();                                    // 主菜单牌堆预览
    void settleScore(MagicContext& ctx, double elapsedSeconds);
    void showScore() const;
    void replayMenu();             // 回放列表与播放入口

public:
    Game();
    void run();
};

#endif // GAME_H
