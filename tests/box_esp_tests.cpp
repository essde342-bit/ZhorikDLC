#include "zhorik/box_esp.hpp"

#include <cmath>
#include <iostream>

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::cerr << "CHECK failed: " #condition << " at " << __FILE__     \
                      << ':' << __LINE__ << '\\n';                              \
            return false;                                                       \
        }                                                                       \
    } while (false)

namespace {

bool Near(float actual, float expected, float epsilon = 0.001f) {
    return std::fabs(actual - expected) <= epsilon;
}

zhorik::esp::Matrix4x4 IdentityProjection() {
    zhorik::esp::Matrix4x4 matrix{};
    matrix.m[0][0] = 1.0f;
    matrix.m[1][1] = 1.0f;
    matrix.m[3][3] = 1.0f;
    return matrix;
}

bool TestWorldToScreenCenter() {
    const auto matrix = IdentityProjection();
    ImVec2 screen{};

    CHECK(zhorik::esp::WorldToScreen(
        {0.0f, 0.0f, 0.0f}, matrix, {800.0f, 600.0f}, screen));
    CHECK(Near(screen.x, 400.0f));
    CHECK(Near(screen.y, 300.0f));
    return true;
}

bool TestProjectBounds() {
    const auto matrix = IdentityProjection();
    const zhorik::esp::Bounds3 bounds{
        {-0.5f, -0.5f, -0.5f},
        {0.5f, 0.5f, 0.5f}
    };
    zhorik::esp::ScreenRect rect{};

    CHECK(zhorik::esp::ProjectBounds(
        {0.0f, 0.0f, 0.0f}, bounds, matrix, {800.0f, 600.0f}, rect));
    CHECK(Near(rect.min.x, 200.0f));
    CHECK(Near(rect.min.y, 150.0f));
    CHECK(Near(rect.max.x, 600.0f));
    CHECK(Near(rect.max.y, 450.0f));
    return true;
}

bool TestViewportClipping() {
    const auto matrix = IdentityProjection();
    const zhorik::esp::Bounds3 bounds{
        {-0.5f, -0.5f, -0.5f},
        {0.5f, 0.5f, 0.5f}
    };
    zhorik::esp::ScreenRect rect{};

    CHECK(zhorik::esp::ProjectBounds(
        {1.25f, 0.0f, 0.0f}, bounds, matrix, {800.0f, 600.0f}, rect));
    CHECK(Near(rect.min.x, 700.0f));
    CHECK(Near(rect.max.x, 800.0f));

    CHECK(!zhorik::esp::ProjectBounds(
        {3.0f, 0.0f, 0.0f}, bounds, matrix, {800.0f, 600.0f}, rect));
    return true;
}

bool TestNearPlaneClipping() {
    auto matrix = IdentityProjection();
    matrix.m[3][3] = 0.0f;
    matrix.m[3][2] = 1.0f;

    const zhorik::esp::Bounds3 bounds{
        {-0.1f, -0.1f, -1.0f},
        {0.1f, 0.1f, 1.0f}
    };
    zhorik::esp::ScreenRect rect{};

    CHECK(zhorik::esp::ProjectBounds(
        {0.0f, 0.0f, 0.0f}, bounds, matrix, {800.0f, 600.0f}, rect));
    CHECK(Near(rect.min.x, 0.0f));
    CHECK(Near(rect.min.y, 0.0f));
    CHECK(Near(rect.max.x, 800.0f));
    CHECK(Near(rect.max.y, 600.0f));
    return true;
}

bool TestBotOnlyDrawingGate() {
    const auto matrix = IdentityProjection();
    const zhorik::esp::Bounds3 bounds{
        {-0.5f, -0.5f, -0.5f},
        {0.5f, 0.5f, 0.5f}
    };
    ImDrawList drawList{};

    CHECK(!zhorik::esp::DrawBotBox(
        &drawList, false, {}, bounds, matrix, {800.0f, 600.0f}));
    CHECK(drawList.rectCount == 0);

    CHECK(zhorik::esp::DrawBotBox(
        &drawList, true, {}, bounds, matrix, {800.0f, 600.0f}));
    CHECK(drawList.rectCount == 1);

    CHECK(!zhorik::esp::DrawBotBox(
        &drawList, true, {}, bounds, matrix, {800.0f, 600.0f},
        IM_COL32(80, 220, 120, 255), -1.0f));
    CHECK(drawList.rectCount == 1);
    return true;
}

bool TestInvalidInput() {
    const auto matrix = IdentityProjection();
    zhorik::esp::ScreenRect rect{};
    const zhorik::esp::Bounds3 invalidBounds{
        {1.0f, 0.0f, 0.0f},
        {-1.0f, 1.0f, 1.0f}
    };

    CHECK(!zhorik::esp::ProjectBounds(
        {}, invalidBounds, matrix, {800.0f, 600.0f}, rect));
    CHECK(!zhorik::esp::WorldToScreen(
        {}, matrix, {0.0f, 600.0f}, rect.min));
    return true;
}

} // namespace

int main() {
    const bool passed =
        TestWorldToScreenCenter() &&
        TestProjectBounds() &&
        TestViewportClipping() &&
        TestNearPlaneClipping() &&
        TestBotOnlyDrawingGate() &&
        TestInvalidInput();

    if (!passed)
        return 1;

    std::cout << "All bot box ESP tests passed.\\n";
    return 0;
}
