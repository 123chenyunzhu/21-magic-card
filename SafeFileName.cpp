#include "SafeFileName.h"

namespace {

const char* const kHex = "0123456789ABCDEF";

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

bool isPlainChar(unsigned char c) {
    if (c >= 'a' && c <= 'z') return true;
    if (c >= 'A' && c <= 'Z') return true;
    if (c >= '0' && c <= '9') return true;
    return c == '_' || c == '-';
}

}  // namespace

std::string SafeFileName::encode(const std::string& name, size_t maxLength) {
    std::string out;
    for (size_t i = 0; i < name.size() && out.size() + 3 <= maxLength; ++i) {
        unsigned char c = static_cast<unsigned char>(name[i]);
        if (isPlainChar(c)) {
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

std::string SafeFileName::decode(const std::string& stem) {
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
