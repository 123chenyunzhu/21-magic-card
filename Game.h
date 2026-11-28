#ifndef GAME_H
#define GAME_H

#include "MagicTrick.h"
#include "SaveManager.h"
#include "GameSettings.h"
#include "ScoreManager.h"
#include <memory>
#include <string>

// 主控：菜单、多态调度、暂停恢复、存档
class Game {
private:
    SaveManager saveManager_;
    ScoreManager scoreManager_;
    GameSettings settings_;
    std::string playerName_;
    int trickType_;
    int score_;
    bool showFaces_;
    ScoreState scoreState_;   // 当前计分状态

    int readInt(int minVal, int maxVal);
    std::string readLine();
    void newGame();
    void continueGame();
    void playTrick(MagicContext& ctx, MagicTrick& trick);
    void pauseMenu(MagicContext& ctx, MagicTrick& trick);
    void settleScore(MagicContext& ctx, double elapsedSeconds);
    void showScore() const;

public:
    Game();
    void run();
};

#endif // GAME_H
