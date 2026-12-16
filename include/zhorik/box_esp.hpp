#pragma once

#include <imgui.h>

#include <cmath>

#include "zhorik/projection.hpp"

namespace zhorik::esp {

using Vec3 = math::Vec3;
using Matrix4x4 = math::Matrix4x4;
using Bounds3 = math::Bounds3;

struct ScreenRect {
    ImVec2 min{};
    ImVec2 max{};
};

inline bool WorldToScreen(const Vec3& point,
                          const Matrix4x4& matrix,
                          const ImVec2& viewport,
                          ImVec2& out,
                          float nearW = 0.01f) noexcept {
    math::Vec2 projected{};
    if (!math::WorldToScreen(
            point, matrix, {viewport.x, viewport.y}, projected, nearW)) {
        return false;
    }

    out = {projected.x, projected.y};
    return true;
}

inline bool ProjectBounds(const Vec3& origin,
                          const Bounds3& bounds,
                          const Matrix4x4& viewMatrix,
                          const ImVec2& viewport,
                          ScreenRect& out,
                          float nearW = 0.01f) noexcept {
    math::ScreenRect projected{};
    if (!math::ProjectBounds(
            origin, bounds, viewMatrix, {viewport.x, viewport.y},
            projected, nearW)) {
        return false;
    }

    out = {
        {projected.min.x, projected.min.y},
        {projected.max.x, projected.max.y}
    };
    return true;
}

// The caller must pass true only for entities explicitly classified as bots.
// Player-controlled entities are intentionally excluded.
inline bool DrawBotBox(ImDrawList* drawList,
                       bool isBot,
                       const Vec3& origin,
                       const Bounds3& bounds,
                       const Matrix4x4& viewMatrix,
                       const ImVec2& viewport,
                       ImU32 color = IM_COL32(80, 220, 120, 255),
                       float thickness = 1.5f,
                       float nearW = 0.01f) noexcept {
    if (!isBot || drawList == nullptr ||
        !std::isfinite(thickness) || thickness <= 0.0f) {
        return false;
    }

    ScreenRect rect{};
    if (!ProjectBounds(origin, bounds, viewMatrix, viewport, rect, nearW))
        return false;

    drawList->AddRect(rect.min, rect.max, color, 0.0f, 0, thickness);
    return true;
}

} // namespace zhorik::esp
