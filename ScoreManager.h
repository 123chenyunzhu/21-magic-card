#ifndef SCOREMANAGER_H
#define SCOREMANAGER_H

#include <string>
#include <vector>

// 单条计分状态（观众模式或魔术师模式共用）
struct ScoreState {
    int score;          // 当前积分
    int streak;         // 当前连续猜中次数
    int bestStreak;     // 最高连续猜中次数
    int correctCount;   // 累计猜中次数
    int playCount;      // 累计游戏次数

    ScoreState()
        : score(0), streak(0), bestStreak(0), correctCount(0), playCount(0) {}
};

// 排行榜条目
struct RankEntry {
    std::string name;
    int score;
    std::string mode;   // "audience" / "magician"

    RankEntry() : score(0) {}
    RankEntry(const std::string& n, int s, const std::string& m)
        : name(n), score(s), mode(m) {}
};

// 计分与排行榜管理
class ScoreManager {
private:
    std::string rankingFile_;

public:
    explicit ScoreManager(const std::string& file = "ranking.txt");

    // —— 计分规则（纯函数，便于测试）——
    // 观众模式：猜中 +10 且连击+1，猜错 -5 且连击清零
    static void applyAudience(ScoreState& st, bool guessedRight);
    // 魔术师模式：按用时（秒）计分，60 分满分线性递减至最低 10 分
    static int scoreForSeconds(double seconds);

    // —— 排行榜持久化 ——
    // 口径是"累计分"：同一玩家同一模式只保留一条，分数只增不减
    bool addRecord(const std::string& name, int score, const std::string& mode);
    std::vector<RankEntry> loadRanking() const;   // 已按分数降序，最多 10 条
    void printRanking() const;                    // 控制台输出前 10 名

    // 该玩家在该模式下的历史累计分（没有记录返回 0），用于跨局、跨会话续算
    int bestScoreFor(const std::string& name, const std::string& mode) const;
};

#endif // SCOREMANAGER_H
