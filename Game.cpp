#include "Game.h"

#include "ClassicTrick.h"
#include "ConsoleUtil.h"
#include "ForcedCardTrick.h"

#include <cstdlib>
#include <chrono>
#include <iomanip>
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
    std::cout << "       C++ 扑克牌魔术系统  ·  阶段四\n";
    std::cout << "==================================================\n";
}

}  // namespace

Game::Game()
    : saveManager_("saves"), scoreManager_("ranking.txt"),
      replayManager_("replays"), trickType_(0), score_(0),
      showFaces_(true), wantReplay_(false), bestSeconds_(-1.0) {}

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
    return ConsoleUtil::trimLine(line);   // 去掉首尾空白与管道残留的 \r
}

void Game::pauseMenu(MagicContext& ctx, MagicTrick& trick) {
    // 暂停菜单可反复查看牌堆，直到选择继续 / 存档 / 退出
    while (true) {
        std::cout << "\n-------- 暂停菜单 --------\n";
        std::cout << "  R. 继续魔术\n";
        std::cout << "  S. 保存进度并退出到主菜单\n";
        std::cout << "  V. 查看当前牌堆\n";
        std::cout << "  Q. 退出程序\n";
        std::cout << "  选择: ";

        std::string choice;
        if (!std::getline(std::cin, choice)) {   // 输入流结束按退出处理
            ctx.interrupted = true;
            return;
        }
        choice = ConsoleUtil::trimLine(choice);
        if (choice == "S" || choice == "s") {
            SaveData data;
            data.playerName = ctx.playerName;
            data.deck = ctx.deck;
            data.trickType = trickType_;
            data.round = ctx.round;
            data.showFaces = ctx.showFaces;
            data.score = score_;
            data.forcedNumber = ctx.forcedNumber;
            data.gameMode = ctx.gameMode;          // 一起存，恢复后计分方式不变
            data.faceMode = settings_.faceMode();
            if (saveManager_.save(data)) {
                std::cout << "  [已保存] 进度写入存档。\n";
                ctx.saved = true;
            } else {
                std::cout << "  [错误] 存档失败。\n";
            }
            ctx.interrupted = true;
            return;
        } else if (choice == "Q" || choice == "q") {
            ctx.interrupted = true;
            std::exit(0);
        } else if (choice == "V" || choice == "v") {
            showCurrentDeck(ctx);
            continue;
        } else {
            std::cout << "  [继续] 恢复魔术。\n";
            ctx.interrupted = false;   // 清除暂停标记，外层循环才会重跑当前轮
            return;
        }
    }
}

void Game::showCurrentDeck(const MagicContext& ctx) const {
    std::cout << "\n  -------- 当前牌堆（共 " << ctx.deck.size()
              << " 张，按收牌后的顺序）--------\n  ";
    if (ctx.showFaces) {
        std::cout << ctx.deck << "\n";   // 走 Deck 重载的 <<
    } else {
        for (int i = 0; i < ctx.deck.size(); ++i) {
            std::cout << "第 " << (i + 1) << " 张";
            if (i % 7 == 6) std::cout << "\n  ";
            else std::cout << "  ";
        }
        std::cout << "\n";
    }
}

void Game::previewDeck() {
    Deck deck;
    if (settings_.faceMode() == GameSettings::FACE_POKER) {
        deck.initPoker(settings_.deckSize());
    } else {
        deck.initNumbers(settings_.deckSize());
    }
    std::cout << "\n  -------- 牌堆预览（" << settings_.deckSize() << " 张，"
              << (settings_.faceMode() == GameSettings::FACE_POKER
                      ? "扑克牌" : "数字牌")
              << "）--------\n  "
              << deck << "\n";
    std::cout << "  [提示] 这是按当前设置随机洗出的一副牌，正式开局会重新洗牌。\n";
}

void Game::settleScore(MagicContext& ctx, double elapsedSeconds) {
    if (ctx.interrupted) return;  // 暂停退出的局不计分

    std::string mode = (ctx.gameMode == GameSettings::MODE_MAGICIAN)
                           ? "magician" : "audience";
    int gained = 0;

    if (ctx.gameMode == GameSettings::MODE_MAGICIAN) {
        gained = ScoreManager::scoreForSeconds(elapsedSeconds);
        scoreState_.score += gained;
        ++scoreState_.playCount;
        // 魔术师模式没有"猜中"概念，用最快用时作为横向比较指标
        if (bestSeconds_ < 0.0 || elapsedSeconds < bestSeconds_) {
            bestSeconds_ = elapsedSeconds;
        }
        std::cout << "\n  [魔术师模式] 用时 " << std::fixed
                  << std::setprecision(1) << elapsedSeconds
                  << " 秒，本次得分 +" << gained << "\n";
    } else {
        ScoreManager::applyAudience(scoreState_, ctx.guessedRight);
        gained = ctx.guessedRight ? 10 : -5;
        std::cout << "\n  [观众模式] 本次 " << (ctx.guessedRight ? "猜中 +10" : "猜错 -5")
                  << "，连续猜中 " << scoreState_.streak
                  << " 次，最高连续 " << scoreState_.bestStreak << " 次\n";
    }

    score_ = scoreState_.score;
    // 用时随成绩一起入库，排行榜与下次开局的"最快用时"才有据可查
    scoreManager_.addRecord(playerName_, score_, mode,
                            (ctx.gameMode == GameSettings::MODE_MAGICIAN)
                                ? elapsedSeconds : 0.0);
    showScore();
}

void Game::showScore() const {
    std::cout << "  [累计积分] " << scoreState_.score;
    if (settings_.gameMode() == GameSettings::MODE_MAGICIAN) {
        // 魔术师模式不猜牌，correctCount 永远是 0，显示"猜中"是误导
        std::cout << "　本场完成 " << scoreState_.playCount << " 局";
        if (bestSeconds_ >= 0.0) {
            std::cout << "　最快用时 " << std::fixed << std::setprecision(1)
                      << bestSeconds_ << " 秒";
        }
    } else {
        std::cout << "　本场猜中 " << scoreState_.correctCount << "/"
                  << scoreState_.playCount << "　本场最高连续 "
                  << scoreState_.bestStreak;
    }
    std::cout << "\n";
}

void Game::playTrick(MagicContext& ctx, MagicTrick& trick) {
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();

    // 录制准备：从当前牌堆规模推导揭示位
    ReplayRecorder recorder;
    if (wantReplay_) {
        recorder.begin(ctx.playerName, trickType_, ctx.deck.size(),
                       ctx.showFaces,
                       GameSettings::targetIndexFor(ctx.deck.size()));
        ctx.recorder = &recorder;
    }

    double pausedSeconds = 0.0;   // 暂停菜单停留的时间不计入魔术用时
    while (true) {
        ctx.interrupted = false;
        trick.play(ctx);
        if (!ctx.interrupted) break;
        std::chrono::steady_clock::time_point pauseStart =
            std::chrono::steady_clock::now();
        pauseMenu(ctx, trick);
        pausedSeconds += std::chrono::duration<double>(
            std::chrono::steady_clock::now() - pauseStart).count();
        if (ctx.interrupted) break;
        ctx.interrupted = false;   // 按 R 恢复：清掉暂停标记，重跑当前轮
    }
    ctx.recorder = NULL;

    std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(end - start).count() - pausedSeconds;
    if (elapsed < 0.0) elapsed = 0.0;   // 时钟异常保护
    settleScore(ctx, elapsed);

    // 录制收尾：仅在魔术完整走完（未中断）时保存
    if (wantReplay_ && !ctx.interrupted && recorder.isRecording()) {
        ReplayRecord rec = recorder.finish(ctx.guessedRight);
        std::string saved;
        if (replayManager_.save(rec, &saved)) {
            std::cout << "  [回放] 本局已录制，文件: "
                      << replayManager_.displayName(saved) << "\n";
        } else {
            std::cout << "  [回放] 录制保存失败。\n";
        }
    }
}

MagicContext Game::assembleContext() const {
    MagicContext ctx;
    ctx.playerName = playerName_;
    ctx.showFaces = settings_.showFaces();
    ctx.animate = settings_.animate();
    ctx.useColor = settings_.useColor();
    ctx.sound = settings_.sound();
    ctx.gameMode = settings_.gameMode();
    return ctx;
}

void Game::askRuntimeOptions(MagicContext& ctx) {
    // 两条开局路径都要问这两个问题，原来各写了一遍
    std::cout << "音效？(1=开 0=关): ";
    settings_.setSound(readInt(0, 1) == 1);
    ctx.sound = settings_.sound();

    std::cout << "录制本局魔术以便回放？(1=是 0=否): ";
    wantReplay_ = (readInt(0, 1) == 1);
}

void Game::runTrick(MagicContext& ctx) {
    std::unique_ptr<MagicTrick> trick = makeTrick(trickType_);
    playTrick(ctx, *trick);
}

void Game::newGame() {    std::cout << "\n请输入玩家名称: ";
    playerName_ = readLine();
    if (playerName_.empty()) playerName_ = "anonymous";

    scoreState_ = ScoreState();
    score_ = 0;

    // 牌堆规模选择（15/21/27）
    std::vector<int> sizes = GameSettings::supportedSizes();
    std::cout << "选择牌堆规模：\n";
    for (size_t i = 0; i < sizes.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << sizes[i] << " 张牌\n";
    }
    int sizeChoice = readInt(1, static_cast<int>(sizes.size()));
    settings_.setDeckSize(sizes[sizeChoice - 1]);

    std::cout << "选择魔术类型：\n";
    std::cout << "  1. " << ClassicTrick().name() << "\n";
    std::cout << "  2. " << ForcedCardTrick().name() << "\n";
    trickType_ = readInt(1, 2) - 1;

    std::cout << "是否显示牌面？(1=显示 0=隐藏): ";
    showFaces_ = (readInt(0, 1) == 1);
    settings_.setShowFaces(showFaces_);

    std::cout << "牌面样式：(1=数字牌 2=扑克牌·带花色): ";
    settings_.setFaceMode(readInt(1, 2) - 1);

    std::cout << "游戏模式：(1=观众模式 2=魔术师练习模式): ";
    settings_.setGameMode(readInt(1, 2) - 1);

    // 累计分口径：接着这个玩家在该模式下的历史累计继续加，而不是每局从 0 起
    const std::string modeKey = (settings_.gameMode() == GameSettings::MODE_MAGICIAN)
                                    ? "magician" : "audience";
    scoreState_.score = scoreManager_.bestScoreFor(playerName_, modeKey);
    // 最快用时同样跨会话保留，否则关一次程序"最快"就丢了
    bestSeconds_ = scoreManager_.bestSecondsFor(playerName_, modeKey);

    std::cout << "发牌动画？(1=开 0=关): ";
    settings_.setAnimate(readInt(0, 1) == 1);

    std::cout << "花色颜色？(1=开 0=关): ";
    settings_.setUseColor(readInt(0, 1) == 1);

    MagicContext ctx = assembleContext();
    askRuntimeOptions(ctx);

    if (settings_.faceMode() == GameSettings::FACE_POKER) {
        ctx.deck.initPoker(settings_.deckSize());   // 标准扑克牌面，花色颜色才有意义
    } else {
        ctx.deck.initNumbers(settings_.deckSize());
    }

    runTrick(ctx);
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

    // 校验存档牌堆规模合法性，防止损坏存档导致后续越界
    if (!GameSettings::isValidSize(data.deck.size())) {
        std::cout << "  [错误] 存档中的牌堆规模不合法（" << data.deck.size()
                  << " 张），已拒绝读取。\n";
        return;
    }

    playerName_ = data.playerName;
    trickType_ = data.trickType;
    score_ = data.score;
    showFaces_ = data.showFaces;
    settings_.setDeckSize(data.deck.size());
    settings_.setShowFaces(data.showFaces);
    // 存档里的模式/牌面必须一起恢复：否则观众模式的存档会被按魔术师模式计时计分
    settings_.setGameMode(data.gameMode);
    settings_.setFaceMode(data.faceMode);
    // 累计分：取"存档里的分数"与"排行榜已记录的累计"中较大者，
    // 避免用旧存档覆盖掉之后刷出来的更高累计
    const int recorded = scoreManager_.bestScoreFor(
        data.playerName, (data.gameMode == GameSettings::MODE_MAGICIAN)
                             ? "magician" : "audience");
    scoreState_.score = (data.score > recorded) ? data.score : recorded;
    bestSeconds_ = scoreManager_.bestSecondsFor(
        data.playerName, (data.gameMode == GameSettings::MODE_MAGICIAN)
                             ? "magician" : "audience");

    // 与 newGame 共用同一份设置映射，只有存档独有的三项在这里补
    MagicContext ctx = assembleContext();
    ctx.round = data.round;
    ctx.deck = data.deck;
    ctx.forcedNumber = data.forcedNumber;
    if (ctx.forcedNumber < 0 || ctx.forcedNumber > data.deck.size()) {
        ctx.forcedNumber = 0;   // 存档被篡改时退化为重新选牌
    }

    askRuntimeOptions(ctx);
    runTrick(ctx);
}

void Game::replayMenu() {
    std::vector<std::string> files = replayManager_.list();
    if (files.empty()) {
        std::cout << "\n  [提示] 暂无回放记录。\n";
        return;
    }
    std::cout << "\n回放记录：\n";
    for (size_t i = 0; i < files.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << replayManager_.displayName(files[i]) << "\n";
    }
    std::cout << "选择要播放的回放编号: ";
    int index = readInt(1, static_cast<int>(files.size()));

    ReplayRecord rec;
    if (!replayManager_.load(files[index - 1], rec)) {
        std::cout << "  [错误] 回放文件损坏或读取失败。\n";
        return;
    }
    replayManager_.playback(rec, std::cin, settings_.useColor(), settings_.animate());
}

void Game::run() {
    try {
        while (true) {
            printHeader();
            std::cout << "  1. 开始新游戏\n";
            std::cout << "  2. 继续游戏（读档）\n";
            std::cout << "  3. 运算符演示\n";
            std::cout << "  4. 排行榜 TOP 10\n";
            std::cout << "  5. 回放魔术过程\n";
            std::cout << "  6. 牌堆预览（按当前设置）\n";
            std::cout << "  0. 退出\n";
            std::cout << "  选择: ";

            int choice = readInt(0, 6);
            if (choice == 0) break;
            if (choice == 1) newGame();
            else if (choice == 2) continueGame();
            else if (choice == 4) scoreManager_.printRanking();
            else if (choice == 5) replayMenu();
            else if (choice == 6) previewDeck();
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
