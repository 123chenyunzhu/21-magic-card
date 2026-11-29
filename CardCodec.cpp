#include "CardCodec.h"

#include <sstream>
#include <vector>

namespace {

// 字段合法性：花色 0~3、点数 0~13（0 表示非扑克牌面未用）、牌面模式 0/1
bool validField(int number, int suit, int rank, int mode) {
    if (number < 0) return false;
    if (suit < 0 || suit > 3) return false;
    if (rank < 0 || rank > 13) return false;
    if (mode != FACE_NUMBER && mode != FACE_POKER) return false;
    return true;
}

// 严格解析一个整数：整段必须是数字，不接受 "12abc"
bool parseStrictInt(const std::string& text, int& value) {
    if (text.empty()) return false;
    std::istringstream iss(text);
    int parsed = 0;
    if (!(iss >> parsed)) return false;
    std::string rest;
    if (iss >> rest) return false;   // 还有残留字符，说明不是纯数字
    value = parsed;
    return true;
}

std::vector<std::string> split(const std::string& line, char sep) {
    std::vector<std::string> parts;
    if (line.empty()) return parts;
    size_t start = 0;
    while (true) {
        size_t pos = line.find(sep, start);
        if (pos == std::string::npos) {
            parts.push_back(line.substr(start));
            break;
        }
        parts.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

}  // namespace

std::string CardCodec::encode(const Card& card, char sep) {
    std::ostringstream oss;
    oss << card.number() << sep << card.suit() << sep << card.rank() << sep
        << static_cast<int>(card.mode());
    return oss.str();
}

bool CardCodec::decode(const std::string& token, char sep, Card& out) {
    std::vector<std::string> parts = split(token, sep);
    if (parts.size() != 4) return false;

    int number = 0, suit = 0, rank = 0, mode = 0;
    if (!parseStrictInt(parts[0], number)) return false;
    if (!parseStrictInt(parts[1], suit)) return false;
    if (!parseStrictInt(parts[2], rank)) return false;
    if (!parseStrictInt(parts[3], mode)) return false;
    if (!validField(number, suit, rank, mode)) return false;

    out = Card(number, suit, rank, static_cast<CardFaceMode>(mode));
    return true;
}

std::string CardCodec::encodeDeck(const Deck& deck, char sep, char sepDeck) {
    std::ostringstream oss;
    for (int i = 0; i < deck.size(); ++i) {
        if (i > 0) oss << sepDeck;
        oss << encode(deck.at(i), sep);
    }
    return oss.str();
}

bool CardCodec::decodeDeck(const std::string& line, char sep, char sepDeck,
                           Deck& out) {
    out.clear();
    std::vector<std::string> tokens = split(line, sepDeck);
    for (size_t i = 0; i < tokens.size(); ++i) {
        Card card;
        if (!decode(tokens[i], sep, card)) {
            out.clear();          // 半个牌堆比空牌堆更危险，直接作废
            return false;
        }
        out.append(card);
    }
    return true;
}
