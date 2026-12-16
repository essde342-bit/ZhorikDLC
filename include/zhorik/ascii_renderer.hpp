#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "zhorik/entities.hpp"

namespace zhorik::app {

class AsciiCanvas {
public:
    AsciiCanvas(int width, int height)
        : width_(std::max(width, 10)),
          height_(std::max(height, 6)),
          cells_(static_cast<std::size_t>(height_),
                 std::string(static_cast<std::size_t>(width_), ' ')) {}

    bool DrawRectangle(const math::ScreenRect& rect,
                       const math::Vec2& viewport,
                       const std::string& label = {}) {
        if (!math::detail::IsValidViewport(viewport))
            return false;

        const auto toX = [&](float x) {
            const float scaled = x / viewport.x * static_cast<float>(width_ - 1);
            return std::clamp(static_cast<int>(std::lround(scaled)), 0, width_ - 1);
        };
        const auto toY = [&](float y) {
            const float scaled = y / viewport.y * static_cast<float>(height_ - 1);
            return std::clamp(static_cast<int>(std::lround(scaled)), 0, height_ - 1);
        };

        const int x0 = toX(rect.min.x);
        const int y0 = toY(rect.min.y);
        const int x1 = toX(rect.max.x);
        const int y1 = toY(rect.max.y);
        if (x1 <= x0 || y1 <= y0)
            return false;

        for (int x = x0 + 1; x < x1; ++x) {
            Put(x, y0, '-');
            Put(x, y1, '-');
        }
        for (int y = y0 + 1; y < y1; ++y) {
            Put(x0, y, '|');
            Put(x1, y, '|');
        }

        Put(x0, y0, '+');
        Put(x1, y0, '+');
        Put(x0, y1, '+');
        Put(x1, y1, '+');

        if (!label.empty())
            PutText(x0, y0 > 0 ? y0 - 1 : y0, label);

        return true;
    }

    std::string ToString() const {
        std::string output;
        for (const auto& row : cells_) {
            output += row;
            output.push_back('\n');
        }
        return output;
    }

private:
    void Put(int x, int y, char value) {
        if (x < 0 || x >= width_ || y < 0 || y >= height_)
            return;
        cells_[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] = value;
    }

    void PutText(int x, int y, const std::string& text) {
        for (std::size_t i = 0; i < text.size(); ++i) {
            const auto px = x + static_cast<int>(i);
            if (px >= width_)
                break;
            Put(px, y, text[i]);
        }
    }

    int width_;
    int height_;
    std::vector<std::string> cells_;
};

struct RenderOptions {
    bool showBoxes{true};
    bool showLabels{true};
    float nearW{0.01f};
};

struct RenderStats {
    std::size_t totalEntities{};
    std::size_t livingBots{};
    std::size_t boxesDrawn{};
    std::size_t skippedBots{};
    std::size_t ignoredPlayers{};
};

inline RenderStats RenderBotOverlay(
    const std::vector<EntitySnapshot>& entities,
    const math::Matrix4x4& viewMatrix,
    const math::Vec2& viewport,
    AsciiCanvas& canvas,
    const RenderOptions& options = {}) {
    RenderStats stats{};
    stats.totalEntities = entities.size();

    for (const auto& entity : entities) {
        if (entity.kind != EntityKind::Bot) {
            ++stats.ignoredPlayers;
            continue;
        }

        if (!IsEligibleBot(entity))
            continue;

        ++stats.livingBots;
        if (!options.showBoxes) {
            ++stats.skippedBots;
            continue;
        }

        math::ScreenRect rect{};
        if (!math::ProjectBounds(
                entity.origin, entity.bounds, viewMatrix,
                viewport, rect, options.nearW)) {
            ++stats.skippedBots;
            continue;
        }

        std::string label;
        if (options.showLabels)
            label = "BOT#" + std::to_string(entity.id) + " " + entity.name;

        if (canvas.DrawRectangle(rect, viewport, label))
            ++stats.boxesDrawn;
        else
            ++stats.skippedBots;
    }

    return stats;
}

} // namespace zhorik::app
