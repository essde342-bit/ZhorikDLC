#pragma once

#include <cstdint>
#include <string>

#include "zhorik/projection.hpp"

namespace zhorik::app {

enum class EntityKind {
    Bot,
    Player
};

struct EntitySnapshot {
    std::uint32_t id{};
    std::string name;
    EntityKind kind{EntityKind::Bot};
    bool alive{true};
    math::Vec3 origin{};
    math::Bounds3 bounds{};
};

inline bool IsEligibleBot(const EntitySnapshot& entity) noexcept {
    return entity.kind == EntityKind::Bot && entity.alive;
}

} // namespace zhorik::app
