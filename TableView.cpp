#include "TableView.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "ConsoleUtil.h"
#include "Deck.h"

void TableView::render(const Deck columns[3], const TableViewOptions& options,
                       std::ostream& os) const {
    const int rows = columns[0].size();
    const bool toConsole = (&os == &std::cout);   // 颜色与延时只对真实控制台生效

    os << "\n  " << std::left << std::setw(12) << "第 1 列"
       << std::setw(12) << "第 2 列" << "第 3 列\n";
    os << "  --------------------------------------------\n";

    for (int r = 0; r < rows; ++r) {
        os << "  ";
        for (int c = 0; c < 3; ++c) {
            const Card& card = columns[c].at(r);
            std::string text;
            if (options.showFaces) {
                text = card.toString();
            } else {
                std::ostringstream oss;
                oss << "第 " << (r + 1) << " 张";
                text = oss.str();
            }

            const bool colored = options.showFaces && options.useColor;
            if (colored && toConsole) {
                ConsoleUtil::printCard(text, card.suit(), true);
            } else {
                os << text;
            }
            if (toConsole && options.animate) {
                ConsoleUtil::sleepMs(options.delayMs);
            }

            int pad = 12 - static_cast<int>(text.size());
            if (pad < 0) pad = 0;
            os << std::string(pad, ' ');
        }
        os << "\n";
    }
}
