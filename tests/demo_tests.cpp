#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "zhorik/ascii_renderer.hpp"
#include "zhorik/demo_data.hpp"

namespace {

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::cerr << "CHECK failed: " #condition << " at " << __FILE__     \
                      << ':' << __LINE__ << '\n';                               \
            return false;                                                       \
        }                                                                       \
    } while (false)

zhorik::math::Matrix4x4 MakeProjection() {
    zhorik::math::Matrix4x4 matrix{};
    matrix.m[0][0] = 1.0f;
    matrix.m[1][1] = 1.0f;
    matrix.m[3][2] = 1.0f;
    return matrix;
}

bool TestCsvParserAndBotFiltering() {
    std::istringstream csv(
        "# fixture\n"
        "1,bot,PracticeBot,1,0,0,5,-0.5,-0.8,-0.2,0.5,0.8,0.2\n"
        "2,player,HumanPlayer,1,0.2,0,5,-0.5,-0.8,-0.2,0.5,0.8,0.2\n"
        "3,bot,DeadBot,0,0,0,6,-0.5,-0.8,-0.2,0.5,0.8,0.2\n");

    const auto entities = zhorik::app::data::ParseEntitiesCsv(csv);
    CHECK(entities.size() == 3);
    CHECK(zhorik::app::IsEligibleBot(entities[0]));
    CHECK(!zhorik::app::IsEligibleBot(entities[1]));
    CHECK(!zhorik::app::IsEligibleBot(entities[2]));

    zhorik::app::AsciiCanvas canvas(80, 24);
    const auto stats = zhorik::app::RenderBotOverlay(
        entities, MakeProjection(), {960.0f, 540.0f}, canvas);

    CHECK(stats.totalEntities == 3);
    CHECK(stats.livingBots == 1);
    CHECK(stats.boxesDrawn == 1);
    CHECK(stats.ignoredPlayers == 1);
    CHECK(stats.skippedBots == 0);
    CHECK(canvas.ToString().find("BOT#1 PracticeBot") != std::string::npos);
    return true;
}

bool TestInvalidCsvRejected() {
    std::istringstream csv("9,unknown,Entity,1,0,0,5,-1,-1,-1,1,1,1\n");
    try {
        (void)zhorik::app::data::ParseEntitiesCsv(csv);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

bool TestInvalidBoundsRejected() {
    std::istringstream csv("9,bot,BadBounds,1,0,0,5,1,-1,-1,-1,1,1\n");
    try {
        (void)zhorik::app::data::ParseEntitiesCsv(csv);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

bool TestBoxesCanBeDisabled() {
    std::istringstream csv(
        "1,bot,PracticeBot,1,0,0,5,-0.5,-0.8,-0.2,0.5,0.8,0.2\n");
    const auto entities = zhorik::app::data::ParseEntitiesCsv(csv);

    zhorik::app::AsciiCanvas canvas(80, 24);
    zhorik::app::RenderOptions options{};
    options.showBoxes = false;

    const auto stats = zhorik::app::RenderBotOverlay(
        entities, MakeProjection(), {960.0f, 540.0f}, canvas, options);

    CHECK(stats.livingBots == 1);
    CHECK(stats.boxesDrawn == 0);
    CHECK(stats.skippedBots == 1);
    return true;
}

} // namespace

int main() {
    if (!TestCsvParserAndBotFiltering() ||
        !TestInvalidCsvRejected() ||
        !TestInvalidBoundsRejected() ||
        !TestBoxesCanBeDisabled()) {
        return 1;
    }

    std::cout << "All demo application tests passed.\n";
    return 0;
}
