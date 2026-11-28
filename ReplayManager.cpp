#include "ReplayManager.h"

#include "ConsoleUtil.h"

#include <cctype>
#include <cstdlib>
#include <direct.h>
#include <fstream>
#include <iomanip>
#include <io.h>
#include <sstream>

namespace {

bool ensureDirectory(const std::string& path) {
    if (_access(path.c_str(), 0) == 0) return true;
    return _mkdir(path.c_str()) == 0 || errno == EEXIST;
}

}  // namespace

// —— ReplayRecorder ——

ReplayRecorder::ReplayRecorder() : recording_(false) {}

void ReplayRecorder::begin(const std::string& player, int trickType,
                           int deckSize, bool showFaces, int finalIndex) {
    record_ = ReplayRecord();
    record_.playerName = player;
    record_.trickType = trickType;
    record_.deckSize = deckSize;
    record_.showFaces = showFaces;
    record_.finalIndex = finalIndex;
    recording_ = true;
}

void ReplayRecorder::addStep(int round, const Deck columns[3], int selected,
                             const Deck& deckAfter) {
    if (!recording_) return;
    ReplayStep step;
    step.round = round;
    step.selected = selected;
    for (int c = 0; c < 3; ++c) step.columns[c] = columns[c];
    step.deckAfter = deckAfter;
    record_.steps.push_back(step);
}

ReplayRecord ReplayRecorder::finish(bool guessedRight) {
    record_.guessedRight = guessedRight;
    recording_ = false;
    return record_;
}

// —— ReplayManager ——

ReplayManager::ReplayManager(const std::string& directory) : dir_(directory) {}

std::string ReplayManager::sanitize(const std::string& name) {
    std::string out;
    for (size_t i = 0; i < name.size() && out.size() < 40; ++i) {
        unsigned char c = static_cast<unsigned char>(name[i]);
        if (std::isalnum(c) || c == '_' || c == '-') out.push_back(static_cast<char>(c));
        else out.push_back('_');
    }
    if (out.empty()) out = "anonymous";
    return out;
}

std::string ReplayManager::serializeDeck(const Deck& deck) {
    std::ostringstream oss;
    for (int i = 0; i < deck.size(); ++i) {
        if (i > 0) oss << ";";
        const Card& c = deck.at(i);
        oss << c.number() << "," << c.suit() << "," << c.rank() << ","
            << static_cast<int>(c.mode());
    }
    return oss.str();
}

bool ReplayManager::parseDeck(const std::string& line, Deck& deck) {
    deck.clear();
    if (line.empty()) return true;
    size_t start = 0;
    while (start <= line.size()) {
        size_t end = line.find(';', start);
        std::string token = (end == std::string::npos)
                                ? line.substr(start) : line.substr(start, end - start);
        int number, suit, rank, mode;
        // 逐个读逗号分隔的四个整数
        std::istringstream iss2(token);
        char comma1, comma2, comma3;
        if (!(iss2 >> number >> comma1 >> suit >> comma2 >> rank >> comma3 >> mode)) {
            return false;
        }
        if (comma1 != ',' || comma2 != ',' || comma3 != ',') return false;
        deck.append(Card(number, suit, rank, static_cast<CardFaceMode>(mode)));
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return true;
}

bool ReplayManager::save(const ReplayRecord& rec, std::string* outFile) {
    try {
        if (!ensureDirectory(dir_)) return false;
        // 文件名：玩家_s_魔术类型_s_序号，避免同名覆盖
        std::string base = sanitize(rec.playerName);
        std::string file;
        for (int seq = 1; seq < 1000; ++seq) {
            std::ostringstream name;
            name << base << "_" << rec.trickType << "_" << seq << ".rpl";
            file = dir_ + "/" + name.str();
            if (_access(file.c_str(), 0) != 0) break;
        }
        std::ofstream out(file.c_str(), std::ios::trunc);
        if (!out) return false;
        out.exceptions(std::ios::failbit | std::ios::badbit);

        out << "REPLAY_V1\n";
        out << "player=" << rec.playerName << "\n";
        out << "trick=" << rec.trickType << "\n";
        out << "size=" << rec.deckSize << "\n";
        out << "show=" << (rec.showFaces ? 1 : 0) << "\n";
        out << "final=" << rec.finalIndex << "\n";
        out << "right=" << (rec.guessedRight ? 1 : 0) << "\n";
        out << "steps=" << rec.steps.size() << "\n";
        for (size_t i = 0; i < rec.steps.size(); ++i) {
            const ReplayStep& s = rec.steps[i];
            out << "[step]\n";
            out << "round=" << s.round << "\n";
            out << "sel=" << s.selected << "\n";
            out << "c0=" << serializeDeck(s.columns[0]) << "\n";
            out << "c1=" << serializeDeck(s.columns[1]) << "\n";
            out << "c2=" << serializeDeck(s.columns[2]) << "\n";
            out << "after=" << serializeDeck(s.deckAfter) << "\n";
            out << "[/step]\n";
        }
        out.close();
        if (outFile) *outFile = file;
        return true;
    } catch (const std::ios_base::failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

bool ReplayManager::load(const std::string& file, ReplayRecord& rec) {
    try {
        std::ifstream in(file.c_str());
        if (!in) return false;
        in.exceptions(std::ios::badbit);

        std::string line;
        if (!std::getline(in, line) || line != "REPLAY_V1") return false;
        rec = ReplayRecord();
        int nSteps = -1;

        while (std::getline(in, line)) {
            if (line == "[step]") {
                ReplayStep step;
                while (std::getline(in, line) && line != "[/step]") {
                    if (line.compare(0, 6, "round=") == 0) {
                        step.round = std::atoi(line.substr(6).c_str());
                    } else if (line.compare(0, 4, "sel=") == 0) {
                        step.selected = std::atoi(line.substr(4).c_str());
                    } else if (line.compare(0, 3, "c0=") == 0) {
                        if (!parseDeck(line.substr(3), step.columns[0])) return false;
                    } else if (line.compare(0, 3, "c1=") == 0) {
                        if (!parseDeck(line.substr(3), step.columns[1])) return false;
                    } else if (line.compare(0, 3, "c2=") == 0) {
                        if (!parseDeck(line.substr(3), step.columns[2])) return false;
                    } else if (line.compare(0, 6, "after=") == 0) {
                        if (!parseDeck(line.substr(6), step.deckAfter)) return false;
                    }
                }
                rec.steps.push_back(step);
            } else if (line.compare(0, 7, "player=") == 0) {
                rec.playerName = line.substr(7);
            } else if (line.compare(0, 6, "trick=") == 0) {
                rec.trickType = std::atoi(line.substr(6).c_str());
            } else if (line.compare(0, 5, "size=") == 0) {
                rec.deckSize = std::atoi(line.substr(5).c_str());
            } else if (line.compare(0, 5, "show=") == 0) {
                rec.showFaces = (std::atoi(line.substr(5).c_str()) != 0);
            } else if (line.compare(0, 6, "final=") == 0) {
                rec.finalIndex = std::atoi(line.substr(6).c_str());
            } else if (line.compare(0, 6, "right=") == 0) {
                rec.guessedRight = (std::atoi(line.substr(6).c_str()) != 0);
            } else if (line.compare(0, 6, "steps=") == 0) {
                nSteps = std::atoi(line.substr(6).c_str());
            }
        }
        if (nSteps < 0 || static_cast<int>(rec.steps.size()) != nSteps) return false;
        return true;
    } catch (const std::ios_base::failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

std::vector<std::string> ReplayManager::list() const {
    std::vector<std::string> files;
    std::string pattern = dir_ + "/*.rpl";
    intptr_t handle = 0;
    struct _finddata_t info;
    handle = _findfirst(pattern.c_str(), &info);
    if (handle == -1) return files;
    do {
        files.push_back(dir_ + "/" + info.name);
    } while (_findnext(handle, &info) == 0);
    _findclose(handle);
    return files;
}

std::string ReplayManager::displayName(const std::string& file) const {
    size_t slash = file.find_last_of("/\\");
    return (slash == std::string::npos) ? file : file.substr(slash + 1);
}

void ReplayManager::printStep(std::ostream& os, const ReplayStep& step,
                              bool showFaces, bool useColor) {
    os << "\n  ---- 第 " << step.round << " 轮：发牌后 ----\n";
    const int rows = step.columns[0].size();
    os << "  " << std::left << std::setw(12) << "第 1 列"
       << std::setw(12) << "第 2 列" << "第 3 列\n";
    for (int r = 0; r < rows; ++r) {
        os << "  ";
        for (int c = 0; c < 3; ++c) {
            std::string text;
            if (showFaces) {
                text = step.columns[c].at(r).toString();
            } else {
                std::ostringstream oss;
                oss << "第 " << (r + 1) << " 张";
                text = oss.str();
            }
            int suit = (showFaces && useColor) ? step.columns[c].at(r).suit() : 0;
            ConsoleUtil::printCard(text, suit, showFaces && useColor);
            int pad = 12 - static_cast<int>(text.size());
            if (pad < 0) pad = 0;
            os << std::string(pad, ' ');
        }
        os << "\n";
    }
    os << "  >>> 观众选择了第 " << step.selected << " 列\n";
}

void ReplayManager::playback(const ReplayRecord& rec, std::istream& in,
                             bool useColor, bool animate) const {
    std::cout << "\n========== 魔术回放 ==========\n";
    std::cout << "  玩家: " << rec.playerName
              << "　魔术: " << (rec.trickType == 1 ? "迫牌" : "经典")
              << "　牌堆: " << rec.deckSize << " 张\n";
    for (size_t i = 0; i < rec.steps.size(); ++i) {
        printStep(std::cout, rec.steps[i], rec.showFaces, useColor);
        std::cout << "  [按回车继续] ";
        if (animate) ConsoleUtil::sleepMs(200);
        std::string dummy;
        std::getline(in, dummy);
    }
    std::cout << "\n  ---- 揭晓 ----\n";
    const ReplayStep& last = rec.steps.back();
    std::ostringstream reveal;
    reveal << "第 " << (rec.finalIndex + 1) << " 张牌是 —— "
           << last.deckAfter.at(rec.finalIndex).toString();
    ConsoleUtil::printHighlight(reveal.str(), useColor);
    std::cout << "\n  " << (rec.guessedRight ? "观众猜中了 ✓" : "观众未猜中") << "\n";
    std::cout << "========== 回放结束 ==========\n";
}
