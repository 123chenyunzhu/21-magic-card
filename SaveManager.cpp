#include "SaveManager.h"

#include <cctype>
#include <cstdlib>
#include <direct.h>
#include <fstream>
#include <io.h>
#include <sstream>
#include <string>

namespace {

bool ensureDirectory(const std::string& path) {
    if (_access(path.c_str(), 0) == 0) return true;
    return _mkdir(path.c_str()) == 0 || errno == EEXIST;
}

}  // namespace

SaveManager::SaveManager(const std::string& directory) : dir_(directory) {}

namespace {

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

}  // namespace

std::string SaveManager::sanitize(const std::string& name) {
    // 逐字节百分号编码：中文名 "张三" 这类名字若统一替换成下划线，
    // 不同玩家会撞到同一个 .sav 文件，多玩家存档直接失效。
    static const char* kHex = "0123456789ABCDEF";
    std::string out;
    for (size_t i = 0; i < name.size() && out.size() < 120; ++i) {
        unsigned char c = static_cast<unsigned char>(name[i]);
        bool safe = std::isalnum(c) || c == '_' || c == '-';
        if (safe) {
            out.push_back(static_cast<char>(c));
        } else {
            out.push_back('%');
            out.push_back(kHex[c >> 4]);
            out.push_back(kHex[c & 0x0F]);
        }
    }
    if (out.empty()) out = "anonymous";
    return out;
}

std::string SaveManager::decodeName(const std::string& stem) {
    std::string out;
    for (size_t i = 0; i < stem.size(); ++i) {
        if (stem[i] == '%' && i + 2 < stem.size()) {
            int hi = hexValue(stem[i + 1]);
            int lo = hexValue(stem[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out.push_back(static_cast<char>(hi * 16 + lo));
                i += 2;
                continue;
            }
        }
        out.push_back(stem[i]);
    }
    return out;
}

std::string SaveManager::pathFor(const std::string& player) const {
    return dir_ + "/" + sanitize(player) + ".sav";
}

bool SaveManager::exists(const std::string& player) const {
    std::ifstream in(pathFor(player).c_str());
    return in.good();
}

bool SaveManager::save(const SaveData& data) {
    try {
        if (!ensureDirectory(dir_)) return false;

        std::ofstream out(pathFor(data.playerName).c_str(), std::ios::trunc);
        if (!out) return false;
        out.exceptions(std::ios::failbit | std::ios::badbit);

        out << "MAGIC_SAVE_V1\n";
        out << "player=" << data.playerName << "\n";
        out << "trick=" << data.trickType << "\n";
        out << "round=" << data.round << "\n";
        out << "show=" << (data.showFaces ? 1 : 0) << "\n";
        out << "score=" << data.score << "\n";
        out << "forced=" << data.forcedNumber << "\n";
        out << "mode=" << data.gameMode << "\n";
        out << "face=" << data.faceMode << "\n";
        out << "cards=" << data.deck.size() << "\n";
        for (int i = 0; i < data.deck.size(); ++i) {
            const Card& c = data.deck.at(i);
            out << c.number() << " " << c.suit() << " " << c.rank() << " "
                << static_cast<int>(c.mode()) << "\n";
        }
        out.close();
        return true;
    } catch (const std::ios_base::failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

bool SaveManager::load(const std::string& player, SaveData& data) {
    try {
        std::ifstream in(pathFor(player).c_str());
        if (!in) return false;
        in.exceptions(std::ios::badbit);

        std::string line;
        if (!std::getline(in, line) || line != "MAGIC_SAVE_V1") return false;

        data = SaveData();
        data.playerName = player;
        int n = -1;

        while (std::getline(in, line)) {
            if (line.compare(0, 7, "player=") == 0) {
                data.playerName = line.substr(7);
            } else if (line.compare(0, 6, "trick=") == 0) {
                data.trickType = std::atoi(line.substr(6).c_str());
            } else if (line.compare(0, 6, "round=") == 0) {
                data.round = std::atoi(line.substr(6).c_str());
            } else if (line.compare(0, 5, "show=") == 0) {
                data.showFaces = (std::atoi(line.substr(5).c_str()) != 0);
            } else if (line.compare(0, 6, "score=") == 0) {
                data.score = std::atoi(line.substr(6).c_str());
            } else if (line.compare(0, 7, "forced=") == 0) {
                data.forcedNumber = std::atoi(line.substr(7).c_str());
            } else if (line.compare(0, 5, "mode=") == 0) {
                // 旧存档没有这两行，保持默认值即可（观众模式 + 数字牌面）
                data.gameMode = std::atoi(line.substr(5).c_str());
            } else if (line.compare(0, 5, "face=") == 0) {
                data.faceMode = std::atoi(line.substr(5).c_str());
            } else if (line.compare(0, 6, "cards=") == 0) {
                n = std::atoi(line.substr(6).c_str());
            } else if (!line.empty()) {
                std::istringstream iss(line);
                int number, suit, rank, mode;
                if (!(iss >> number >> suit >> rank >> mode)) return false;
                data.deck.append(Card(number, suit, rank,
                                      static_cast<CardFaceMode>(mode)));
            }
        }

        if (n < 0 || data.deck.size() != n) return false;
        if (data.round < 1 || data.round > 3) return false;
        return true;
    } catch (const std::ios_base::failure&) {
        return false;
    } catch (const std::exception&) {
        return false;
    }
}

std::vector<std::string> SaveManager::listPlayers() const {
    std::vector<std::string> players;
    std::string pattern = dir_ + "/*.sav";
    intptr_t handle = 0;
    struct _finddata_t info;

    handle = _findfirst(pattern.c_str(), &info);
    if (handle == -1) return players;

    do {
        std::string name = info.name;
        if (name.size() <= 4) continue;                        // 跳过异常的短文件名
        // 文件名是百分号编码，列表里要还原成玩家真正的名字
        players.push_back(decodeName(name.substr(0, name.size() - 4)));
    } while (_findnext(handle, &info) == 0);

    _findclose(handle);
    return players;
}
