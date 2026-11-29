#ifndef SAVEMANAGER_H
#define SAVEMANAGER_H

#include "MagicTrick.h"
#include <string>
#include <vector>

// 存档数据结构：保存玩家、牌堆、魔术类型、轮数与进度
struct SaveData {
    std::string playerName;
    Deck deck;
    int trickType;      // 0=经典 1=迫牌
    int round;          // 1~3
    bool showFaces;
    int score;
    int forcedNumber;   // 迫牌魔术的目标牌编号（经典魔术为 0）
    int gameMode;       // 0=观众 1=魔术师，恢复后计分方式要和存档一致
    int faceMode;       // 0=数字牌面 1=扑克牌面

    SaveData()
        : trickType(0), round(1), showFaces(true), score(0), forcedNumber(0),
          gameMode(0), faceMode(0) {}
};

// 存档管理：每个玩家一个独立文件，文件名做安全化处理
class SaveManager {
private:
    std::string dir_;

    // 玩家名 -> 文件名：非 [A-Za-z0-9_-] 字节做百分号编码，
    // 中文名不会全部退化成下划线而互相覆盖
    static std::string sanitize(const std::string& name);
    // 文件名 -> 玩家名：百分号编码还原，供存档列表显示
    static std::string decodeName(const std::string& stem);

public:
    explicit SaveManager(const std::string& directory = "saves");

    std::string pathFor(const std::string& player) const;
    bool exists(const std::string& player) const;
    bool save(const SaveData& data);   // 失败返回 false，不抛异常
    bool load(const std::string& player, SaveData& data);
    std::vector<std::string> listPlayers() const;
};

#endif // SAVEMANAGER_H
