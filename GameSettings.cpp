#include "GameSettings.h"

#include <algorithm>

GameSettings::GameSettings()
    : deckSize_(21), showFaces_(true), animate_(true),
      useColor_(true), sound_(true), faceMode_(FACE_NUMBER),
      gameMode_(MODE_AUDIENCE) {}

void GameSettings::setDeckSize(int n) {
    if (isValidSize(n)) deckSize_ = n;
}

void GameSettings::setGameMode(int m) {
    if (m == MODE_AUDIENCE || m == MODE_MAGICIAN) gameMode_ = m;
}

std::vector<int> GameSettings::supportedSizes() {
    std::vector<int> sizes;
    sizes.push_back(15);
    sizes.push_back(21);
    sizes.push_back(27);
    return sizes;
}

bool GameSettings::isValidSize(int n) {
    std::vector<int> sizes = supportedSizes();
    return std::find(sizes.begin(), sizes.end(), n) != sizes.end();
}

int GameSettings::targetIndexFor(int n) {
    // 泛化推导：三轮收牌把目标牌位置 p 映射为 m + floor(p/3)（m=N/3，选中列置中）。
    // 解不动点 p = m + floor(p/3)，对 N=3m 得 p = (N-1)/2。
    // 验证：N=21→10、N=15→7、N=27→13。
    if (n <= 0) return 0;              // 防御非法规模
    return (n - 1) / 2;
}
