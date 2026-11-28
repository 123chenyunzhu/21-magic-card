#ifndef REPLAYMANAGER_H
#define REPLAYMANAGER_H

#include "Deck.h"
#include <iostream>
#include <string>
#include <vector>

// 单轮回放快照：发牌后的三列、观众选择、收牌后的牌堆
struct ReplayStep {
    int round;           // 轮号 1~3
    Deck columns[3];     // 发牌后的三列
    int selected;        // 观众选择的列（1/2/3）
    Deck deckAfter;      // 收牌后的整叠牌

    ReplayStep() : round(0), selected(0) {}
};

// 一局完整回放记录
struct ReplayRecord {
    std::string playerName;
    int trickType;       // 0=经典 1=迫牌
    int deckSize;        // 15/21/27
    bool showFaces;      // 是否显示牌面
    int finalIndex;      // 揭示位索引
    bool guessedRight;   // 是否猜中
    std::vector<ReplayStep> steps;

    ReplayRecord()
        : trickType(0), deckSize(21), showFaces(true),
          finalIndex(0), guessedRight(false) {}
};

// 录制器：魔术进行中逐轮累积步骤，结束后产出 ReplayRecord
class ReplayRecorder {
private:
    ReplayRecord record_;
    bool recording_;

public:
    ReplayRecorder();
    void begin(const std::string& player, int trickType, int deckSize,
               bool showFaces, int finalIndex);
    void addStep(int round, const Deck columns[3], int selected,
                 const Deck& deckAfter);
    // 结束录制并设置结果，返回完整记录
    ReplayRecord finish(bool guessedRight);
    bool isRecording() const { return recording_; }
};

// 回放管理：文件持久化、列出、逐步回放
class ReplayManager {
private:
    std::string dir_;
    static std::string sanitize(const std::string& name);

    // 把牌堆序列化为一行：num,suit,rank,mode;...
    static std::string serializeDeck(const Deck& deck);
    static bool parseDeck(const std::string& line, Deck& deck);

public:
    explicit ReplayManager(const std::string& directory = "replays");

    bool save(const ReplayRecord& rec, std::string* outFile = NULL);
    bool load(const std::string& file, ReplayRecord& rec);
    std::vector<std::string> list() const;          // 返回文件名列表
    std::string displayName(const std::string& file) const;

    // 逐步回放：每步等待回车确认；useColor 控制花色着色
    void playback(const ReplayRecord& rec, std::istream& in,
                  bool useColor, bool animate) const;
    // 单独打印某一步（供测试与回放复用）
    static void printStep(std::ostream& os, const ReplayStep& step,
                          bool showFaces, bool useColor);
};

#endif // REPLAYMANAGER_H
