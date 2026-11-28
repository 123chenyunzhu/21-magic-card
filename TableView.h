#ifndef TABLEVIEW_H
#define TABLEVIEW_H

#include <iosfwd>

class Deck;

// 三列表格的显示选项：牌面/隐藏、花色着色、逐张动画
struct TableViewOptions {
    bool showFaces;   // true=显示牌面，false=只显示"第 r 张"
    bool useColor;    // true=按花色着色（仅当输出到控制台时生效）
    bool animate;     // true=逐张延时（仅当输出到控制台时生效）
    int delayMs;      // 每张牌之间的延时

    TableViewOptions(bool faces = true, bool color = false,
                     bool animateDeal = false, int delay = 55)
        : showFaces(faces), useColor(color), animate(animateDeal), delayMs(delay) {}
};

// 三列牌面渲染：魔术进行中与回放共用同一个 interface
class TableView {
public:
    // 把三列牌写到 os；os 不是 std::cout 时输出纯文本（便于测试断言）
    void render(const Deck columns[3], const TableViewOptions& options,
                std::ostream& os) const;
};

#endif // TABLEVIEW_H
