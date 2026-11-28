#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

#include <vector>

// 游戏参数设置：牌堆规模、显示模式、动画/颜色/音效、计分模式
class GameSettings {
public:
    static const int MODE_AUDIENCE = 0;  // 观众模式：按猜中与否计分
    static const int MODE_MAGICIAN = 1;  // 魔术师练习模式：按完成时间计分

    static const int FACE_NUMBER = 0;    // 数字牌面（1..N）
    static const int FACE_POKER  = 1;    // 标准扑克牌面（花色+点数）

private:
    int deckSize_;   // 15 / 21 / 27
    bool showFaces_; // true=显示牌面 false=只显示位置
    bool animate_;   // 发牌逐张动画
    bool useColor_;  // 花色颜色
    bool sound_;     // 音效
    int faceMode_;   // FACE_NUMBER / FACE_POKER
    int gameMode_;   // MODE_AUDIENCE / MODE_MAGICIAN

public:
    GameSettings();

    int  deckSize() const { return deckSize_; }
    bool showFaces() const { return showFaces_; }
    bool animate() const { return animate_; }
    bool useColor() const { return useColor_; }
    bool sound() const { return sound_; }
    int  faceMode() const { return faceMode_; }
    int  gameMode() const { return gameMode_; }

    void setDeckSize(int n);
    void setShowFaces(bool v) { showFaces_ = v; }
    void setAnimate(bool v) { animate_ = v; }
    void setUseColor(bool v) { useColor_ = v; }
    void setSound(bool v) { sound_ = v; }
    void setFaceMode(int m) { faceMode_ = (m == FACE_POKER) ? FACE_POKER : FACE_NUMBER; }
    void setGameMode(int m);

    // 支持的牌堆规模
    static std::vector<int> supportedSizes();
    static bool isValidSize(int n);

    // 三轮后目标牌的下标（纯函数）：(N-1)/2，N 需为 3 的倍数
    static int targetIndexFor(int n);
};

#endif // GAMESETTINGS_H
