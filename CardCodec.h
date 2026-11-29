#ifndef CARDCODEC_H
#define CARDCODEC_H

#include "Card.h"
#include "Deck.h"
#include <string>

// 牌的文本编解码：一个语法、一套校验。
// .sav 与 .rpl 只差分隔符，不再各写一份语法与合法性判断。
class CardCodec {
public:
    // 单张牌：number<sep>suit<sep>rank<sep>mode（sep 为 ' ' 或 ','）
    static std::string encode(const Card& card, char sep);
    // 解析成功返回 true；字段个数不对、非数字、数值越界都返回 false
    static bool decode(const std::string& token, char sep, Card& out);

    // 整叠牌：牌与牌之间用 sepDeck 连接（空叠返回空串）
    static std::string encodeDeck(const Deck& deck, char sep, char sepDeck);
    static bool decodeDeck(const std::string& line, char sep, char sepDeck,
                           Deck& out);
};

#endif // CARDCODEC_H
