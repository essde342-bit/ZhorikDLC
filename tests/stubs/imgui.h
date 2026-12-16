#pragma once

#include <cstdint>

struct ImVec2 {
    float x{};
    float y{};

    constexpr ImVec2() = default;
    constexpr ImVec2(float xValue, float yValue) : x(xValue), y(yValue) {}
};

using ImU32 = std::uint32_t;

#define IM_COL32(R, G, B, A) \
    ((static_cast<ImU32>(A) << 24) | (static_cast<ImU32>(B) << 16) | \
     (static_cast<ImU32>(G) << 8) | static_cast<ImU32>(R))

class ImDrawList {
public:
    int rectCount{};

    void AddRect(const ImVec2&, const ImVec2&, ImU32,
                 float = 0.0f, int = 0, float = 1.0f) {
        ++rectCount;
    }
};
