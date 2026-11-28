#include "Card.h"
#include <sstream>

namespace {
    const char* const kSuits[4] = { "黑桃", "红桃", "梅花", "方块" };
    const char* const kRanks[13] = {
        "A", "2", "3", "4", "5", "6", "7",
        "8", "9", "10", "J", "Q", "K"
    };
}

Card::Card() : number_(0), suit_(0), rank_(0), mode_(FACE_NUMBER) {}

Card::Card(int number, int suit, int rank, CardFaceMode mode)
    : number_(number), suit_(suit), rank_(rank), mode_(mode) {}

Card::Card(const Card& other)
    : number_(other.number_), suit_(other.suit_),
      rank_(other.rank_), mode_(other.mode_) {}

Card& Card::operator=(const Card& other) {
    if (this != &other) {
        number_ = other.number_;
        suit_   = other.suit_;
        rank_   = other.rank_;
        mode_   = other.mode_;
    }
    return *this;
}

Card::~Card() {}

std::string Card::toString() const {
    std::ostringstream oss;
    if (mode_ == FACE_POKER) {
        oss << suitName(suit_) << rankName(rank_);
    } else {
        oss << number_;
    }
    return oss.str();
}

bool Card::operator==(const Card& other) const {
    return number_ == other.number_;
}

bool Card::operator!=(const Card& other) const {
    return !(*this == other);
}

const char* Card::suitName(int suit) {
    if (suit < 0 || suit > 3) return "?";
    return kSuits[suit];
}

const char* Card::rankName(int rank) {
    if (rank < 1 || rank > 13) return "?";
    return kRanks[rank - 1];
}
