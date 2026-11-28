#include "Game.h"

#include "ClassicTrick.h"
#include "ForcedCardTrick.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <sstream>
#include <vector>

namespace {

std::unique_ptr<MagicTrick> makeTrick(int type) {
    if (type == 1) return std::unique_ptr<MagicTrick>(new ForcedCardTrick());
    return std::unique_ptr<MagicTrick>(new ClassicTrick());
}

void printHeader() {
    std::cout << "\n==================================================\n";
    std::cout << "       C++ 扑克牌魔术系统  ·  阶段二\n";
    std::cout << "==================================================\n";
}

}  // namespace

Game::Game()
    : saveManager_("saves"), trickType_(0), score_(0), showFaces_(true) {}

int Game::readInt(int minVal, int maxVal) {
    int value = 0;
    while (true) {
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        if (std::cin.eof()) return minVal;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  [提示] 请输入 " << minVal << " ~ " << maxVal << " 之间的数字: ";
    }
}

std::string Game::readLine() {
    std::string line;
    std::getline(std::cin, line);
    return line;
}

void Game::pauseMenu(MagicContext& ctx, MagicTrick& trick) {
    std::cout << "\n-------- 暂停菜单 --------\n";
    std::cout << "  R. 继续魔术\n";
    std::cout << "  S. 保存进度并退出到主菜单\n";
    std::cout << "  Q. 退出程序\n";
    std::cout << "  选择: ";

    std::string choice;
    std::getline(std::cin, choice);
    if (choice == "S" || choice == "s") {
        SaveData data;
        data.playerName = ctx.playerName;
        data.deck = ctx.deck;
        data.trickType = trickType_;
        data.round = ctx.round;
        data.showFaces = ctx.showFaces;
        data.score = score_;
        if (saveManager_.save(data)) {
            std::cout << "  [已保存] 进度写入存档。\n";
            ctx.saved = true;
        } else {
            std::cout << "  [错误] 存档失败。\n";
        }
        ctx.interrupted = true;
    } else if (choice == "Q" || choice == "q") {
        ctx.interrupted = true;
        std::exit(0);
    } else {
        std::cout << "  [继续] 恢复魔术。\n";
    }
}

void Game::playTrick(MagicContext& ctx, MagicTrick& trick) {
    while (true) {
        ctx.interrupted = false;
        trick.play(ctx);
        if (!ctx.interrupted) break;
        pauseMenu(ctx, trick);
        if (ctx.interrupted) break;
    }
}

void Game::newGame() {
    std::cout << "\n请输入玩家名称: ";
    playerName_ = readLine();
    if (playerName_.empty()) playerName_ = "anonymous";

    std::cout << "选择魔术类型：\n";
    std::cout << "  1. " << ClassicTrick().name() << "\n";
    std::cout << "  2. " << ForcedCardTrick().name() << "\n";
    trickType_ = readInt(1, 2) - 1;

    std::cout << "是否显示牌面？(1=显示 0=隐藏): ";
    showFaces_ = (readInt(0, 1) == 1);

    MagicContext ctx;
    ctx.playerName = playerName_;
    ctx.showFaces = showFaces_;
    ctx.deck.initNumbers(21);

    std::unique_ptr<MagicTrick> trick = makeTrick(trickType_);
    playTrick(ctx, *trick);
}

void Game::continueGame() {
    std::vector<std::string> players = saveManager_.listPlayers();
    if (players.empty()) {
        std::cout << "\n  [提示] 暂无存档。\n";
        return;
    }

    std::cout << "\n存档列表：\n";
    for (size_t i = 0; i < players.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << players[i] << "\n";
    }
    std::cout << "选择要继续的存档编号: ";
    int index = readInt(1, static_cast<int>(players.size()));

    SaveData data;
    if (!saveManager_.load(players[index - 1], data)) {
        std::cout << "  [错误] 存档损坏或读取失败。\n";
        return;
    }

    playerName_ = data.playerName;
    trickType_ = data.trickType;
    score_ = data.score;
    showFaces_ = data.showFaces;

    MagicContext ctx;
    ctx.playerName = data.playerName;
    ctx.showFaces = data.showFaces;
    ctx.round = data.round;
    ctx.deck = data.deck;

    std::unique_ptr<MagicTrick> trick = makeTrick(trickType_);
    playTrick(ctx, *trick);
}

void Game::run() {
    try {
        while (true) {
            printHeader();
            std::cout << "  1. 开始新游戏\n";
            std::cout << "  2. 继续游戏（读档）\n";
            std::cout << "  3. 运算符演示\n";
            std::cout << "  0. 退出\n";
            std::cout << "  选择: ";

            int choice = readInt(0, 3);
            if (choice == 0) break;
            if (choice == 1) newGame();
            else if (choice == 2) continueGame();
            else if (choice == 3) {
                Deck a, b;
                a.initNumbers(3);
                b.initNumbers(2);
                std::cout << "  A = " << a << "\n  B = " << b << "\n";
                std::cout << "  A + B = " << (a + b) << "\n";
                std::cout << "  A * 2 = " << (a * 2) << "\n";
            }
        }
        std::cout << "\n感谢游玩！\n";
    } catch (const std::bad_alloc&) {
        std::cerr << "\n[错误] 内存分配失败。\n";
    } catch (const std::exception& e) {
        std::cerr << "\n[错误] " << e.what() << "\n";
    }
}
