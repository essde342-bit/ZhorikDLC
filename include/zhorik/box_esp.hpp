#pragma once

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace zhorik::esp {

struct Vec3 {
    float x{};
    float y{};
    float z{};
};

struct Matrix4x4 {
    // Row-major world-to-clip matrix.
    float m[4][4]{};
};

struct Bounds3 {
    Vec3 mins{};
    Vec3 maxs{};
};

struct ScreenRect {
    ImVec2 min{};
    ImVec2 max{};
};

inline bool WorldToScreen(const Vec3& p,
                          const Matrix4x4& matrix,
                          const ImVec2& viewport,
                          ImVec2& out,
                          float nearW = 0.01f) noexcept {
    const float clipX = matrix.m[0][0] * p.x + matrix.m[0][1] * p.y +
                        matrix.m[0][2] * p.z + matrix.m[0][3];
    const float clipY = matrix.m[1][0] * p.x + matrix.m[1][1] * p.y +
                        matrix.m[1][2] * p.z + matrix.m[1][3];
    const float clipW = matrix.m[3][0] * p.x + matrix.m[3][1] * p.y +
                        matrix.m[3][2] * p.z + matrix.m[3][3];

    if (!std::isfinite(clipW) || clipW <= nearW)
        return false;

    const float ndcX = clipX / clipW;
    const float ndcY = clipY / clipW;

    out.x = (viewport.x * 0.5f) * (1.0f + ndcX);
    out.y = (viewport.y * 0.5f) * (1.0f - ndcY);

    return std::isfinite(out.x) && std::isfinite(out.y);
}

inline bool ProjectBounds(const Vec3& origin,
                           const Bounds3& bounds,
                           const Matrix4x4& viewMatrix,
                           const ImVec2& viewport,
                           ScreenRect& out) noexcept {
    const std::array<Vec3, 8> corners{{
        {origin.x + bounds.mins.x, origin.y + bounds.mins.y, origin.z + bounds.mins.z},
        {origin.x + bounds.maxs.x, origin.y + bounds.mins.y, origin.z + bounds.mins.z},
        {origin.x + bounds.mins.x, origin.y + bounds.maxs.y, origin.z + bounds.mins.z},
        {origin.x + bounds.maxs.x, origin.y + bounds.maxs.y, origin.z + bounds.mins.z},
        {origin.x + bounds.mins.x, origin.y + bounds.mins.y, origin.z + bounds.maxs.z},
        {origin.x + bounds.maxs.x, origin.y + bounds.mins.y, origin.z + bounds.maxs.z},
        {origin.x + bounds.mins.x, origin.y + bounds.maxs.y, origin.z + bounds.maxs.z},
        {origin.x + bounds.maxs.x, origin.y + bounds.maxs.y, origin.z + bounds.maxs.z}
    }};

    float left = viewport.x;
    float top = viewport.y;
    float right = 0.0f;
    float bottom = 0.0f;

    for (const Vec3& corner : corners) {
        ImVec2 screen{};
        if (!WorldToScreen(corner, viewMatrix, viewport, screen))
            return false;

        left = std::min(left, screen.x);
        top = std::min(top, screen.y);
        right = std::max(right, screen.x);
        bottom = std::max(bottom, screen.y);
    }

    if (right <= left || bottom <= top)
        return false;

    out = {{left, top}, {right, bottom}};
    return true;
}

// The caller must classify entities and pass isBot=true only for bots.
// This gate deliberately prevents drawing boxes for player-controlled entities.
inline bool DrawBotBox(ImDrawList* drawList,
                       bool isBot,
                       const Vec3& origin,
                       const Bounds3& bounds,
                       const Matrix4x4& viewMatrix,
                       const ImVec2& viewport,
                       ImU32 color = IM_COL32(80, 220, 120, 255),
                       float thickness = 1.5f) noexcept {
    if (!isBot || drawList == nullptr || thickness <= 0.0f)
        return false;

    ScreenRect rect{};
    if (!ProjectBounds(origin, bounds, viewMatrix, viewport, rect))
        return false;

    drawList->AddRect(rect.min, rect.max, color, 0.0f, 0, thickness);
    return true;
}

} // namespace zhorik::esp
