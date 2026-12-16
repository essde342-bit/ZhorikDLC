#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

namespace zhorik::math {

struct Vec2 {
    float x{};
    float y{};
};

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
    Vec2 min{};
    Vec2 max{};
};

namespace detail {

struct ClipPoint {
    float x{};
    float y{};
    float w{};
};

inline bool IsFinite(const Vec2& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y);
}

inline bool IsFinite(const Vec3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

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

inline bool IsValidViewport(const Vec2& viewport) noexcept {
    return IsFinite(viewport) && viewport.x > 0.0f && viewport.y > 0.0f;
}

inline bool IsValidNearW(float nearW) noexcept {
    return std::isfinite(nearW) && nearW > 0.0f;
}

inline bool ProjectClipPoint(const ClipPoint& point,
                             const Vec2& viewport,
                             float nearW,
                             Vec2& out) noexcept {
    if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
        !std::isfinite(point.w) || point.w < nearW) {
        return false;
    }

    const float ndcX = point.x / point.w;
    const float ndcY = point.y / point.w;
    const Vec2 projected{
        (viewport.x * 0.5f) * (1.0f + ndcX),
        (viewport.y * 0.5f) * (1.0f - ndcY)
    };

    if (!IsFinite(projected))
        return false;

    out = projected;
    return true;
}

} // namespace detail

inline bool WorldToScreen(const Vec3& point,
                          const Matrix4x4& matrix,
                          const Vec2& viewport,
                          Vec2& out,
                          float nearW = 0.01f) noexcept {
    if (!detail::IsFinite(point) || !detail::IsValidViewport(viewport) ||
        !detail::IsValidNearW(nearW)) {
        return false;
    }

    Vec2 projected{};
    if (!detail::ProjectClipPoint(
            detail::ToClip(point, matrix), viewport, nearW, projected)) {
        return false;
    }

    out = projected;
    return true;
}

inline bool ProjectBounds(const Vec3& origin,
                          const Bounds3& bounds,
                          const Matrix4x4& viewMatrix,
                          const Vec2& viewport,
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
        Vec2 screen{};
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
        includePoint({
            a.x + (b.x - a.x) * t,
            a.y + (b.y - a.y) * t,
            nearW
        });
    }

    if (!hasProjectedPoint)
        return false;

    left = std::clamp(left, 0.0f, viewport.x);
    top = std::clamp(top, 0.0f, viewport.y);
    right = std::clamp(right, 0.0f, viewport.x);
    bottom = std::clamp(bottom, 0.0f, viewport.y);

    if (right <= left || bottom <= top)
        return false;

    out = {{left, top}, {right, bottom}};
    return true;
}

} // namespace zhorik::math
