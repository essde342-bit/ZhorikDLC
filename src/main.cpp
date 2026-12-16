#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "zhorik/ascii_renderer.hpp"
#include "zhorik/demo_data.hpp"

namespace {

constexpr int kCanvasWidth = 100;
constexpr int kCanvasHeight = 28;
constexpr zhorik::math::Vec2 kViewport{960.0f, 540.0f};

zhorik::math::Matrix4x4 MakeDemoViewProjection() {
    // Simple perspective-like matrix for the offline scene:
    // screenX = x / z, screenY = y / z, clipW = z.
    zhorik::math::Matrix4x4 matrix{};
    matrix.m[0][0] = 1.0f;
    matrix.m[1][1] = 1.0f;
    matrix.m[3][2] = 1.0f;
    return matrix;
}

void PrintHelp(const char* executable) {
    std::cout
        << "ZhorikDLC - offline bot box ESP demo\n\n"
        << "Usage: " << executable << " [options]\n\n"
        << "Options:\n"
        << "  --data <path>   Load an alternate entity CSV file\n"
        << "  --no-labels     Draw boxes without bot labels\n"
        << "  --no-boxes      Show scene statistics only\n"
        << "  --help          Show this help\n\n"
        << "This application uses local demo data only. It does not connect to CS2.\n";
}

} // namespace

int main(int argc, char** argv) {
    std::string dataPath = "data/demo_entities.csv";
    zhorik::app::RenderOptions options{};

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];

        if (argument == "--help" || argument == "-h") {
            PrintHelp(argv[0]);
            return 0;
        }
        if (argument == "--no-labels") {
            options.showLabels = false;
            continue;
        }
        if (argument == "--no-boxes") {
            options.showBoxes = false;
            continue;
        }
        if (argument == "--data") {
            if (i + 1 >= argc) {
                std::cerr << "Error: --data requires a file path.\n";
                return 2;
            }
            dataPath = argv[++i];
            continue;
        }

        std::cerr << "Unknown option: " << argument << "\n";
        PrintHelp(argv[0]);
        return 2;
    }

    try {
        std::ifstream input(dataPath);
        if (!input) {
            std::cerr << "Could not open entity data file: " << dataPath << "\n";
            return 1;
        }

        const auto entities = zhorik::app::data::ParseEntitiesCsv(input);
        const auto matrix = MakeDemoViewProjection();
        zhorik::app::AsciiCanvas canvas(kCanvasWidth, kCanvasHeight);

        const auto stats = zhorik::app::RenderBotOverlay(
            entities, matrix, kViewport, canvas, options);

        std::cout << "ZhorikDLC - OFFLINE BOT BOX ESP DEMO\n";
        std::cout << "Data: " << dataPath << "\n";
        std::cout << "------------------------------------\n";
        std::cout << canvas.ToString();
        std::cout << "------------------------------------\n";
        std::cout << "Entities in fixture : " << stats.totalEntities << "\n";
        std::cout << "Living bots         : " << stats.livingBots << "\n";
        std::cout << "Bot boxes drawn     : " << stats.boxesDrawn << "\n";
        std::cout << "Bots skipped        : " << stats.skippedBots << "\n";
        std::cout << "Player entities ignored: " << stats.ignoredPlayers << "\n";
        std::cout << "\nOnly living entities marked 'bot' are rendered.\n";
        std::cout << "This is an offline demonstration, not a CS2 process overlay.\n";
    } catch (const std::exception& error) {
        std::cerr << "Failed to load demo scene: " << error.what() << "\n";
        return 1;
    }

    return 0;
}
