#pragma once
#include <map>
#include <vector>
#include "PhysicTypes.h"

namespace EventThresholds
{
    constexpr double kEnterSpeed = 1.0;
    constexpr double kQuietSpeed = 0.2;
    constexpr int    kQuietStepsToExit = 3;
    constexpr int    kMissingStepsToExit = 2;
}

enum class CollisionEventType { Enter, Exit };

struct ContactSnapshot 
{
    EntityId idA, idB;
    Vec3 point, normal;
    Real closingSpeed = 0;
};

struct CollisionEvent
{
    CollisionEventType type = CollisionEventType::Enter;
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

enum class Coverage { Complete, Incomplete };

class CollisionEventGenerator
{
public:

    void generate(const std::vector<ContactSnapshot>& snapshots, Coverage coverage,
                  std::uint64_t stepIndex, std::vector<CollisionEvent>& out);
    void reset();
    void purgeEntity(EntityId id);
    std::size_t activePairCount() const { return active_.size(); }
private:
    std::map<PairKey, CollisionPairState> active_;
};

class ICollisionListener 
{
public:
    virtual ~ICollisionListener() = default;
    virtual void onCollision(const CollisionEvent& event) = 0;
};

class CollisionEventDispatcher 
{
public:
    using Token = std::uint32_t;
    Token subscribe(ICollisionListener* listener);
    void unsubscribe(Token token);
    void publish(const std::vector<CollisionEvent>& events);
    std::size_t listenerCount() const;
private:
    struct Entry { Token token; ICollisionListener* listener; };
    std::vector<Entry> entries_;
    Token next_ = 1;
    int depth_ = 0;
    bool dirty_ = false;
};