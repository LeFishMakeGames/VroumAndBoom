#pragma once
#include <map>
#include <vector>
#include "PhysicTypes.h"

namespace EventThresholds
{
    constexpr double ENTER_SPEED = 1.0;
    constexpr double QUIET_SPEED = 0.2;
    constexpr int    QUIET_STEPS_TO_EXIT = 3;
    constexpr int    MISSING_STEPS_TO_EXIT = 2;
}

enum class CollisionEventType { ENTER, EXIT };

struct ContactSnapshot
{
    EntityId idA, idB;
    Vec3 point, normal;
    Real closingSpeed = 0;
};

struct CollisionEvent
{
    CollisionEventType type = CollisionEventType::ENTER;
    EntityId idA, idB;
    Vec3 point, normal;
    Real impactSpeed = 0;
    std::uint64_t stepIndex = 0;
};

struct PairKey
{
    EntityId a, b;
};

inline bool operator<(const PairKey& l, const PairKey& r)
{
    return l.a != r.a ? l.a < r.a : l.b < r.b;
}

struct CollisionPairState
{
    int quietFrames = 0;
    int missingFrames = 0;
    Vec3 lastPoint, lastNormal;
    Real lastSpeed = 0;
};

enum class Coverage { COMPLETE, INCOMPLETE };

class CollisionEventGenerator
{
public:
    void Generate(const std::vector<ContactSnapshot>& snapshots, Coverage coverage,
                  std::uint64_t stepIndex, std::vector<CollisionEvent>& out);
    void Reset();
    void PurgeEntity(EntityId id);
    std::size_t ActivePairCount() const { return active.size(); }

private:
    std::map<PairKey, CollisionPairState> active;
};

class ICollisionListener
{
public:
    virtual ~ICollisionListener() = default;
    virtual void OnCollision(const CollisionEvent& event) = 0;
};

class CollisionEventDispatcher
{
public:
    using Token = std::uint32_t;
    Token Subscribe(ICollisionListener* listener);
    void Unsubscribe(Token token);
    void Publish(const std::vector<CollisionEvent>& events);
    std::size_t ListenerCount() const;

private:
    struct Entry { Token token; ICollisionListener* listener; };
    std::vector<Entry> entries;
    Token next = 1;
    int depth = 0;
    bool dirty = false;
};
