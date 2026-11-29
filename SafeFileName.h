#ifndef SAFEFILENAME_H
#define SAFEFILENAME_H

#include <string>

// 玩家名 → 文件名的唯一实现。
// 不能用"非字母数字一律替换成下划线"：中文名会全部退化成 ___，
// 不同玩家（以及不同回放）就会撞到同一个文件。这里按字节百分号编码。
class SafeFileName {
public:
    // 编码长度上限，防止超长名字撑爆路径
    static std::string encode(const std::string& name, size_t maxLength = 120);
    // 还原显示用名字；非编码字符原样返回
    static std::string decode(const std::string& stem);
};

#endif // SAFEFILENAME_H
