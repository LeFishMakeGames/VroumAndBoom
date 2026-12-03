#pragma once
#include <cstdint>
#include "core.h"

using Vec3 = cyclone::Vector3;
using Real = cyclone::real;

struct EntityId {
    std::uint32_t slot = 0;
    std::uint32_t generation = 0;
    EntityId() = default;
    EntityId(std::uint32_t s, std::uint32_t g) : slot(s), generation(g) {}
    static EntityId worldGround() { return EntityId(0xFFFFFFFFu, 0u); }
    bool isWorldGround() const { return slot == 0xFFFFFFFFu; }
};
inline bool operator==(const EntityId& a, const EntityId& b) { return a.slot == b.slot && a.generation == b.generation; }
inline bool operator!=(const EntityId& a, const EntityId& b) { return !(a == b); }
inline bool operator<(const EntityId& a, const EntityId& b) {
    return a.slot != b.slot ? a.slot < b.slot : a.generation < b.generation;
}