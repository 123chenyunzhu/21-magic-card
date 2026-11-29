#include "Prompt.h"

#include <istream>
#include <ostream>
#include <sstream>

#include "ConsoleUtil.h"

namespace {

bool isPauseToken(const std::string& line) {
    return line == "P" || line == "p";
}

}  // namespace

Answer Answer::value(int v, int w) {
    Answer a;
    a.outcome = VALUE;
    a.first = v;
    a.second = w;
    return a;
}

Answer Answer::pause() {
    Answer a;
    a.outcome = PAUSE;
    return a;
}

Answer Answer::end() {
    Answer a;
    a.outcome = END;
    return a;
}

Answer Prompt::askInt(std::istream& in, std::ostream& out,
                      const std::string& prefix, int minValue, int maxValue) {
    while (true) {
        out << prefix;
        out.flush();

        std::string line;
        if (!std::getline(in, line)) return Answer::end();
        line = ConsoleUtil::trimLine(line);

        if (isPauseToken(line)) return Answer::pause();
        if (line.empty()) {                              // 空行不是合法整数，重问
            out << "  [提示] 只能输入 " << minValue << "~" << maxValue
                << "，或 P 暂停，请重新输入: ";
            continue;
        }

        std::istringstream iss(line);
        int v = 0;
        std::string extra;
        if ((iss >> v) && !(iss >> extra) && v >= minValue && v <= maxValue) {
            return Answer::value(v);
        }
        out << "  [提示] 只能输入 " << minValue << "~" << maxValue
            << "，或 P 暂停，请重新输入: ";
    }
}

Answer Prompt::askPair(std::istream& in, std::ostream& out,
                       const std::string& prefix, int rows,
                       const std::string& retryHint) {
    while (true) {
        out << prefix;
        out.flush();

        std::string line;
        if (!std::getline(in, line)) return Answer::end();
        line = ConsoleUtil::trimLine(line);

        if (isPauseToken(line)) return Answer::pause();

        std::istringstream iss(line);
        int c = 0, r = 0;
        std::string extra;
        if ((iss >> c >> r) && !(iss >> extra) &&
            c >= 1 && c <= 3 && r >= 1 && r <= rows) {
            return Answer::value(c, r);
        }
        out << retryHint;
    }
}

Answer Prompt::waitEnter(std::istream& in, std::ostream& out,
                         const std::string& prefix) {
    out << prefix;
    out.flush();

    std::string line;
    if (!std::getline(in, line)) return Answer::end();   // 输入结束不再冒充"继续"
    line = ConsoleUtil::trimLine(line);
    if (isPauseToken(line)) return Answer::pause();
    return Answer::value(0);
}

bool Prompt::askYesNo(std::istream& in, std::ostream& out,
                      const std::string& prefix) {
    out << prefix;
    out.flush();

    std::string line;
    if (!std::getline(in, line)) return false;
    line = ConsoleUtil::trimLine(line);
    return line == "y" || line == "Y" || line == "yes" || line == "YES";
}
