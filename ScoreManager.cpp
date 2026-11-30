#include "ScoreManager.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {

// 按条目分数降序排列；同分按姓名升序，保证排序稳定可预测
bool rankLess(const RankEntry& a, const RankEntry& b) {
    if (a.score != b.score) return a.score > b.score;
    return a.name < b.name;
}

// 去掉玩家名中的换行/竖线，避免破坏排行榜文本格式
std::string sanitizeRankName(const std::string& name) {
    std::string out;
    for (size_t i = 0; i < name.size() && out.size() < 32; ++i) {
        char c = name[i];
        if (c == '\n' || c == '\r' || c == '|') out.push_back('_');
        else out.push_back(c);
    }
    if (out.empty()) out = "anonymous";
    return out;
}

}  // namespace

ScoreManager::ScoreManager(const std::string& file) : rankingFile_(file) {}

void ScoreManager::applyAudience(ScoreState& st, bool guessedRight) {
    ++st.playCount;
    if (guessedRight) {
        st.score += 10;
        ++st.streak;
        ++st.correctCount;
        if (st.streak > st.bestStreak) st.bestStreak = st.streak;
    } else {
        st.score -= 5;
        st.streak = 0;
    }
}

int ScoreManager::scoreForSeconds(double seconds) {
    // 60 秒内完成得满分 60；每多 1 秒扣 1 分，最低 10 分
    if (seconds < 0) seconds = 0;
    int s = 60 - static_cast<int>(std::floor(seconds));
    if (s < 10) s = 10;
    if (s > 60) s = 60;
    return s;
}

bool ScoreManager::addRecord(const std::string& name, int score,
                             const std::string& mode, double seconds) {
    try {
        std::vector<RankEntry> entries = loadRanking();
        const std::string nm = sanitizeRankName(name);
        // 同一玩家、同一模式只保留一条：分数取高、用时取低
        bool merged = false;
        // 用时只对魔术师模式有意义；观众模式传进来的值一律忽略
        const bool withTime = (mode == "magician") && (seconds >= 0.0);
        for (size_t i = 0; i < entries.size(); ++i) {
            if (entries[i].name == nm && entries[i].mode == mode) {
                if (score > entries[i].score) entries[i].score = score;
                if (withTime &&
                    (entries[i].bestSeconds < 0.0 ||
                     seconds < entries[i].bestSeconds)) {
                    entries[i].bestSeconds = seconds;
                }
                merged = true;
                break;
            }
        }
        if (!merged) {
            entries.push_back(RankEntry(nm, score, mode,
                                        withTime ? seconds : -1.0));
        }
        std::sort(entries.begin(), entries.end(), rankLess);
        // 注意：文件里保留全部条目，只在显示时截前 10。
        // 若在这里截断，被挤出前 10 的玩家会把累计分弄丢，下一局又从 0 起算。

        std::ofstream out(rankingFile_.c_str(), std::ios::trunc);
        if (!out) return false;
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out << "RANKING_V1\n";
        for (size_t i = 0; i < entries.size(); ++i) {
            out << entries[i].name << "|" << entries[i].score << "|"
                << entries[i].mode;
            // 用时字段按需写出（只有魔术师且有记录才写），观众条目与旧数据保持三字段形态
            if (entries[i].bestSeconds >= 0.0) {
                out << "|" << std::fixed << std::setprecision(2)
                    << entries[i].bestSeconds;
            }
            out << "\n";
        }
        out.close();
        return true;
    } catch (const std::ios_base::failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

int ScoreManager::bestScoreFor(const std::string& name,
                               const std::string& mode) const {
    const std::string nm = sanitizeRankName(name);
    std::vector<RankEntry> entries = loadRanking();
    int best = 0;
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].name == nm && entries[i].mode == mode &&
            entries[i].score > best) {
            best = entries[i].score;
        }
    }
    return best;
}

double ScoreManager::bestSecondsFor(const std::string& name,
                                    const std::string& mode) const {
    const std::string nm = sanitizeRankName(name);
    std::vector<RankEntry> entries = loadRanking();
    double best = -1.0;
    for (size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].name != nm || entries[i].mode != mode) continue;
        if (entries[i].bestSeconds < 0.0) continue;
        if (best < 0.0 || entries[i].bestSeconds < best) {
            best = entries[i].bestSeconds;
        }
    }
    return best;
}

std::vector<RankEntry> ScoreManager::loadRanking() const {
    std::vector<RankEntry> entries;
    try {
        std::ifstream in(rankingFile_.c_str());
        if (!in) return entries;
        in.exceptions(std::ios::badbit);

        std::string line;
        if (!std::getline(in, line) || line != "RANKING_V1") return entries;

        while (std::getline(in, line)) {
            if (line.empty()) continue;
            std::string name, mode;
            int score = 0;
            double seconds = -1.0;
            size_t p1 = line.find('|');
            size_t p2 = (p1 == std::string::npos) ? std::string::npos
                                                  : line.find('|', p1 + 1);
            if (p1 == std::string::npos || p2 == std::string::npos) continue;
            name = line.substr(0, p1);
            // 模式之后可能还有"|用时"（可选字段），旧数据没有也能读
            size_t p3 = line.find('|', p2 + 1);
            mode = (p3 == std::string::npos) ? line.substr(p2 + 1)
                                             : line.substr(p2 + 1, p3 - p2 - 1);
            std::istringstream iss(line.substr(p1 + 1, p2 - p1 - 1));
            if (!(iss >> score)) continue;
            if (p3 != std::string::npos) {
                std::istringstream ts(line.substr(p3 + 1));
                if (!(ts >> seconds)) seconds = -1.0;
                if (seconds < 0.0) seconds = -1.0;
            } else {
                seconds = -1.0;   // 旧数据没有该字段：无记录
            }
            entries.push_back(RankEntry(name, score, mode, seconds));
        }
        std::sort(entries.begin(), entries.end(), rankLess);
    } catch (const std::ios_base::failure&) {
        return std::vector<RankEntry>();
    } catch (const std::exception&) {
        return std::vector<RankEntry>();
    }
    return entries;
}

void ScoreManager::printRanking() const {
    std::vector<RankEntry> entries = loadRanking();
    std::cout << "\n========== 排行榜 TOP 10 ==========\n";
    if (entries.empty()) {
        std::cout << "  暂无记录。\n";
        return;
    }
    std::cout << "  " << std::left << std::setw(8) << "名次"
              << std::setw(20) << "玩家" << std::setw(10) << "累计分"
              << std::setw(14) << "最快用时" << "模式\n";
    std::cout << "  ----------------------------------------------------------\n";
    // 排序后第一条即历史最高分，单独标出
    std::cout << "  历史最高累计：" << entries[0].score << "（"
              << entries[0].name << "）\n\n";
    const size_t shown = (entries.size() < 10) ? entries.size() : 10;
    for (size_t i = 0; i < shown; ++i) {
        std::ostringstream timeText;
        if (entries[i].bestSeconds >= 0.0) {
            timeText << std::fixed << std::setprecision(1)
                     << entries[i].bestSeconds << " 秒";
        } else {
            timeText << "-";
        }
        std::cout << "  " << std::left << std::setw(8) << (i + 1)
                  << std::setw(20) << entries[i].name
                  << std::setw(10) << entries[i].score
                  << std::setw(14) << timeText.str()
                  << (entries[i].mode == "magician" ? "魔术师" : "观众") << "\n";
    }
}
