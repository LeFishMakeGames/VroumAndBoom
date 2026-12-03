#pragma once
#include <cstdint>

struct EntityId
{
    static constexpr std::uint32_t INVALID_SLOT = 0;

    std::uint32_t slot = INVALID_SLOT;
    std::uint32_t generation = 0;

    EntityId() = default;
    EntityId(std::uint32_t s, std::uint32_t g) : slot(s), generation(g) {}

    static EntityId WorldGround() { return EntityId(0xFFFFFFFFu, 0u); }
    bool IsWorldGround() const { return slot == 0xFFFFFFFFu; }
    bool IsValid() const { return slot != INVALID_SLOT; }
};

inline bool operator==(const EntityId& a, const EntityId& b)
{
    return a.slot == b.slot && a.generation == b.generation;
}

inline bool operator!=(const EntityId& a, const EntityId& b)
{
    return !(a == b);
}

inline bool operator<(const EntityId& a, const EntityId& b)
{
    return a.slot != b.slot ? a.slot < b.slot : a.generation < b.generation;
}
