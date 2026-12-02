#include "CollisionEvent.h"
#include <algorithm>

namespace
{
struct Agg { Vec3 point, normal; Real speed; };

PairKey makeKey(EntityId a, EntityId b, bool& swapped) 
{
    swapped = (b < a);
    PairKey k; k.a = swapped ? b : a; k.b = swapped ? a : b;
    return k;
}

CollisionEvent makeEvent(CollisionEventType t, const PairKey& k, const Vec3& p,
                         const Vec3& n, Real speed, std::uint64_t step) 
{
    CollisionEvent e;
    e.type = t; e.idA = k.a; e.idB = k.b;
    e.point = p; e.normal = n; e.impactSpeed = speed; e.stepIndex = step;
    return e;
}
} 

void CollisionEventGenerator::generate(const std::vector<ContactSnapshot>& snaps, Coverage coverage,
                                       std::uint64_t stepIndex, std::vector<CollisionEvent>& out) 
{
    using namespace EventThresholds;

    std::map<PairKey, Agg> present;
    for (const ContactSnapshot& s : snaps) 
    {
        bool swapped = false;
        PairKey key = makeKey(s.idA, s.idB, swapped);
        Vec3 n = swapped ? Vec3(-s.normal.x, -s.normal.y, -s.normal.z) : s.normal;
        auto it = present.find(key);
        if (it == present.end()) {
            Agg a; a.point = s.point; a.normal = n; a.speed = s.closingSpeed;
            present.insert(std::make_pair(key, a));
        } 
        else if (s.closingSpeed > it->second.speed) 
        {
            it->second.point = s.point; it->second.normal = n; it->second.speed = s.closingSpeed;
        }
    }

    for (const auto& kv : present) 
    {
        const PairKey& key = kv.first;
        const Agg& a = kv.second;
        auto st = active_.find(key);
        if (st == active_.end())
        {
            if (a.speed >= kEnterSpeed) 
            {
                CollisionPairState s;
                s.lastPoint = a.point; s.lastNormal = a.normal; s.lastSpeed = a.speed;
                active_.insert(std::make_pair(key, s));
                out.push_back(makeEvent(CollisionEventType::Enter, key, a.point, a.normal, a.speed, stepIndex));
            }
            continue;
        }
        CollisionPairState& s = st->second;
        s.missingFrames = 0;
        s.lastPoint = a.point; s.lastNormal = a.normal; s.lastSpeed = a.speed;
        if (a.speed <= kQuietSpeed) 
        {
            if (++s.quietFrames >= kQuietStepsToExit)
            {
                out.push_back(makeEvent(CollisionEventType::Exit, key, a.point, a.normal, a.speed, stepIndex));
                active_.erase(st);
            }
        } 
        else 
        {
            s.quietFrames = 0;
        }
    }
    if (coverage == Coverage::Complete) 
    {
        for (auto it = active_.begin(); it != active_.end();) 
        {
            if (present.count(it->first))
            {
                ++it; continue;
            }
            CollisionPairState& s = it->second;
            s.quietFrames = 0;
            if (++s.missingFrames >= kMissingStepsToExit) 
            {
                out.push_back(makeEvent(CollisionEventType::Exit, it->first, s.lastPoint,
                                        s.lastNormal, s.lastSpeed, stepIndex));
                it = active_.erase(it);
            } 
            else 
            {
                ++it;
            }
        }
    }
}

void CollisionEventGenerator::reset()
{
    active_.clear();
}

void CollisionEventGenerator::purgeEntity(EntityId id)
{
    for (auto it = active_.begin(); it != active_.end();)
    {
        if (it->first.a == id || it->first.b == id) it = active_.erase(it);
        else ++it;
    }
}

CollisionEventDispatcher::Token CollisionEventDispatcher::subscribe(ICollisionListener* l) 
{
    Entry e; e.token = next_++; e.listener = l;
    entries_.push_back(e);
    return e.token;
}

void CollisionEventDispatcher::unsubscribe(Token token) 
{
    for (std::size_t i = 0; i < entries_.size(); ++i) 
    {
        if (entries_[i].token != token) continue;
        if (depth_ > 0)
        {
            entries_[i].listener = nullptr; dirty_ = true;
        }
        else entries_.erase(entries_.begin() + i);
        return;
    }
}

void CollisionEventDispatcher::publish(const std::vector<CollisionEvent>& events)
{
    std::vector<CollisionEvent> local(events);
    ++depth_;
    const std::size_t n = entries_.size();
    for (const CollisionEvent& ev : local) 
    {
        for (std::size_t i = 0; i < n; ++i) 
        {
            ICollisionListener* l = entries_[i].listener;
            if (l) l->onCollision(ev);
        }
    }
    if (--depth_ == 0 && dirty_) 
    {
        entries_.erase(std::remove_if(entries_.begin(), entries_.end(),
                       [](const Entry& e)
                       {
                           return e.listener == nullptr;
                       }), entries_.end());
        dirty_ = false;
    }
}

std::size_t CollisionEventDispatcher::listenerCount() const 
{
    std::size_t c = 0;
    for (const Entry& e : entries_) if (e.listener) ++c;
    return c;
}