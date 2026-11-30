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
                             const std::string& mode) {
    try {
        std::vector<RankEntry> entries = loadRanking();
        const std::string nm = sanitizeRankName(name);
        // 同一玩家、同一模式只保留最高分：否则多打几局就会用同名条目
        // 把 TOP 10 挤满，"排行榜"名不副实
        bool merged = false;
        for (size_t i = 0; i < entries.size(); ++i) {
            if (entries[i].name == nm && entries[i].mode == mode) {
                if (score > entries[i].score) entries[i].score = score;
                merged = true;
                break;
            }
        }
        if (!merged) entries.push_back(RankEntry(nm, score, mode));
        std::sort(entries.begin(), entries.end(), rankLess);
        if (entries.size() > 10) entries.resize(10);

        std::ofstream out(rankingFile_.c_str(), std::ios::trunc);
        if (!out) return false;
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out << "RANKING_V1\n";
        for (size_t i = 0; i < entries.size(); ++i) {
            out << entries[i].name << "|" << entries[i].score << "|"
                << entries[i].mode << "\n";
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

std::vector<RankEntry> ScoreManager::loadRanking() const {    std::vector<RankEntry> entries;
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
            size_t p1 = line.find('|');
            size_t p2 = (p1 == std::string::npos) ? std::string::npos
                                                  : line.find('|', p1 + 1);
            if (p1 == std::string::npos || p2 == std::string::npos) continue;
            name = line.substr(0, p1);
            mode = line.substr(p2 + 1);
            std::istringstream iss(line.substr(p1 + 1, p2 - p1 - 1));
            if (!(iss >> score)) continue;
            entries.push_back(RankEntry(name, score, mode));
        }
        std::sort(entries.begin(), entries.end(), rankLess);
        if (entries.size() > 10) entries.resize(10);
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
    std::cout << "  " << std::left << std::setw(6) << "名次"
              << std::setw(20) << "玩家" << std::setw(10) << "累计分" << "模式\n";
    std::cout << "  ------------------------------------------------\n";
    // 排序后第一条即历史最高分，单独标出
    std::cout << "  历史最高累计：" << entries[0].score << "（"
              << entries[0].name << "）\n\n";
    for (size_t i = 0; i < entries.size(); ++i) {
        std::cout << "  " << std::left << std::setw(6) << (i + 1)
                  << std::setw(20) << entries[i].name
                  << std::setw(10) << entries[i].score
                  << (entries[i].mode == "magician" ? "魔术师" : "观众") << "\n";
    }
}
