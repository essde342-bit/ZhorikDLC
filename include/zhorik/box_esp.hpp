#pragma once

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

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

namespace detail {

struct ClipPoint {
    float x{};
    float y{};
    float w{};
};

inline ClipPoint ToClip(const Vec3& p, const Matrix4x4& matrix) noexcept {
    return {
        matrix.m[0][0] * p.x + matrix.m[0][1] * p.y +
            matrix.m[0][2] * p.z + matrix.m[0][3],
        matrix.m[1][0] * p.x + matrix.m[1][1] * p.y +
            matrix.m[1][2] * p.z + matrix.m[1][3],
        matrix.m[3][0] * p.x + matrix.m[3][1] * p.y +
            matrix.m[3][2] * p.z + matrix.m[3][3]
    };
}

inline bool IsFinite(const Vec3& value) noexcept {
    return std::isfinite(value.x) &&
           std::isfinite(value.y) &&
           std::isfinite(value.z);
}

inline bool IsValidViewport(const ImVec2& viewport) noexcept {
    return std::isfinite(viewport.x) && std::isfinite(viewport.y) &&
           viewport.x > 0.0f && viewport.y > 0.0f;
}

inline bool IsValidNearW(float nearW) noexcept {
    return std::isfinite(nearW) && nearW > 0.0f;
}

inline bool ProjectClipPoint(const ClipPoint& point,
                             const ImVec2& viewport,
                             float nearW,
                             ImVec2& out) noexcept {
    if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
        !std::isfinite(point.w) || point.w < nearW) {
        return false;
    }

    const float ndcX = point.x / point.w;
    const float ndcY = point.y / point.w;
    const ImVec2 projected{
        (viewport.x * 0.5f) * (1.0f + ndcX),
        (viewport.y * 0.5f) * (1.0f - ndcY)
    };

    if (!std::isfinite(projected.x) || !std::isfinite(projected.y))
        return false;

    out = projected;
    return true;
}

} // namespace detail

inline bool WorldToScreen(const Vec3& p,
                          const Matrix4x4& matrix,
                          const ImVec2& viewport,
                          ImVec2& out,
                          float nearW = 0.01f) noexcept {
    if (!detail::IsFinite(p) || !detail::IsValidViewport(viewport) ||
        !detail::IsValidNearW(nearW)) {
        return false;
    }

    ImVec2 projected{};
    if (!detail::ProjectClipPoint(detail::ToClip(p, matrix),
                                  viewport, nearW, projected)) {
        return false;
    }

    out = projected;
    return true;
}

inline bool ProjectBounds(const Vec3& origin,
                          const Bounds3& bounds,
                          const Matrix4x4& viewMatrix,
                          const ImVec2& viewport,
                          ScreenRect& out,
                          float nearW = 0.01f) noexcept {
    if (!detail::IsFinite(origin) ||
        !detail::IsFinite(bounds.mins) ||
        !detail::IsFinite(bounds.maxs) ||
        bounds.mins.x > bounds.maxs.x ||
        bounds.mins.y > bounds.maxs.y ||
        bounds.mins.z > bounds.maxs.z ||
        !detail::IsValidViewport(viewport) ||
        !detail::IsValidNearW(nearW)) {
        return false;
    }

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

    // The 12 edges of the AABB, used to clip it against the near-W plane.
    constexpr std::array<std::array<std::size_t, 2>, 12> edges{{
        {{0, 1}}, {{0, 2}}, {{1, 3}}, {{2, 3}},
        {{4, 5}}, {{4, 6}}, {{5, 7}}, {{6, 7}},
        {{0, 4}}, {{1, 5}}, {{2, 6}}, {{3, 7}}
    }};

    std::array<detail::ClipPoint, 8> clipCorners{};
    for (std::size_t i = 0; i < corners.size(); ++i) {
        if (!detail::IsFinite(corners[i]))
            return false;

        clipCorners[i] = detail::ToClip(corners[i], viewMatrix);
        if (!std::isfinite(clipCorners[i].x) ||
            !std::isfinite(clipCorners[i].y) ||
            !std::isfinite(clipCorners[i].w)) {
            return false;
        }
    }

    float left = std::numeric_limits<float>::infinity();
    float top = std::numeric_limits<float>::infinity();
    float right = -std::numeric_limits<float>::infinity();
    float bottom = -std::numeric_limits<float>::infinity();
    bool hasProjectedPoint = false;

    const auto includePoint = [&](const detail::ClipPoint& point) noexcept {
        ImVec2 screen{};
        if (!detail::ProjectClipPoint(point, viewport, nearW, screen))
            return;

        left = std::min(left, screen.x);
        top = std::min(top, screen.y);
        right = std::max(right, screen.x);
        bottom = std::max(bottom, screen.y);
        hasProjectedPoint = true;
    };

    for (const detail::ClipPoint& point : clipCorners) {
        if (point.w >= nearW)
            includePoint(point);
    }

    for (const auto& edge : edges) {
        const detail::ClipPoint& a = clipCorners[edge[0]];
        const detail::ClipPoint& b = clipCorners[edge[1]];
        const bool aInside = a.w >= nearW;
        const bool bInside = b.w >= nearW;

        if (aInside == bInside)
            continue;

        const float denominator = b.w - a.w;
        if (denominator == 0.0f)
            continue;

        const float t = (nearW - a.w) / denominator;
        const detail::ClipPoint intersection{
            a.x + (b.x - a.x) * t,
            a.y + (b.y - a.y) * t,
            nearW
        };
        includePoint(intersection);
    }

    if (!hasProjectedPoint)
        return false;

    // Clip the resulting screen rectangle to the viewport.
    left = std::clamp(left, 0.0f, viewport.x);
    top = std::clamp(top, 0.0f, viewport.y);
    right = std::clamp(right, 0.0f, viewport.x);
    bottom = std::clamp(bottom, 0.0f, viewport.y);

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
