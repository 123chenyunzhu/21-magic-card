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

// 排行榜条目：一个玩家在一个模式下的历史最佳（累计分只增不减，
// 魔术师模式另记最快用时；观众模式该字段为 0）
struct RankEntry {
    std::string name;
    int score;
    std::string mode;    // "audience" / "magician"
    double bestSeconds;  // 最快用时（秒）；负值表示没有记录

    RankEntry() : score(0), bestSeconds(-1.0) {}
    RankEntry(const std::string& n, int s, const std::string& m,
              double sec = -1.0)
        : name(n), score(s), mode(m), bestSeconds(sec) {}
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
    // 口径是"累计分"：同一玩家同一模式只保留一条，分数只增不减；
    // seconds 仅在魔术师模式使用，记录最快用时（0 表示本次不提供）
    bool addRecord(const std::string& name, int score, const std::string& mode,
                   double seconds = 0.0);
    std::vector<RankEntry> loadRanking() const;   // 全部记录，已按分数降序
    void printRanking() const;                    // 控制台只显示前 10 名

    // 该玩家在该模式下的历史累计分（没有记录返回 0），用于跨局、跨会话续算
    int bestScoreFor(const std::string& name, const std::string& mode) const;

    // 该玩家在该模式下的历史最快用时（秒，没有记录返回 -1）。
    // 只对魔术师模式有意义：用时能区分"0 秒内完成"和"没有记录"，所以用负值表示后者。
    double bestSecondsFor(const std::string& name, const std::string& mode) const;
};

#endif // SCOREMANAGER_H
