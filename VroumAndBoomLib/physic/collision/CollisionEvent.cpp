#include "CollisionEvent.h"
#include <algorithm>

namespace
{
    struct Agg { Vec3 point, normal; Real speed; };

    PairKey MakeKey(EntityId a, EntityId b, bool& swapped)
    {
        swapped = (b < a);
        PairKey k;
        k.a = swapped ? b : a;
        k.b = swapped ? a : b;
        return k;
    }

    CollisionEvent MakeEvent(CollisionEventType t, const PairKey& k, const Vec3& p,
                             const Vec3& n, Real speed, std::uint64_t step)
    {
        CollisionEvent e;
        e.type = t;
        e.idA = k.a;
        e.idB = k.b;
        e.point = p;
        e.normal = n;
        e.impactSpeed = speed;
        e.stepIndex = step;
        return e;
    }
}

void CollisionEventGenerator::Generate(const std::vector<ContactSnapshot>& snaps, Coverage coverage,
                                       std::uint64_t stepIndex, std::vector<CollisionEvent>& out)
{
    using namespace EventThresholds;

    std::map<PairKey, Agg> present;
    for (const ContactSnapshot& s : snaps)
    {
        bool swapped = false;
        PairKey key = MakeKey(s.idA, s.idB, swapped);
        Vec3 n = swapped ? Vec3(-s.normal.x, -s.normal.y, -s.normal.z) : s.normal;
        auto it = present.find(key);
        if (it == present.end())
        {
            Agg a;
            a.point = s.point;
            a.normal = n;
            a.speed = s.closingSpeed;
            present.insert(std::make_pair(key, a));
        }
        else if (s.closingSpeed > it->second.speed)
        {
            it->second.point = s.point;
            it->second.normal = n;
            it->second.speed = s.closingSpeed;
        }
    }

    for (const auto& kv : present)
    {
        const PairKey& key = kv.first;
        const Agg& a = kv.second;
        auto st = active.find(key);
        if (st == active.end())
        {
            if (a.speed >= ENTER_SPEED)
            {
                CollisionPairState s;
                s.lastPoint = a.point;
                s.lastNormal = a.normal;
                s.lastSpeed = a.speed;
                active.insert(std::make_pair(key, s));
                out.push_back(MakeEvent(CollisionEventType::ENTER, key, a.point, a.normal, a.speed, stepIndex));
            }
            continue;
        }
        CollisionPairState& s = st->second;
        s.missingFrames = 0;
        s.lastPoint = a.point;
        s.lastNormal = a.normal;
        s.lastSpeed = a.speed;
        if (a.speed <= QUIET_SPEED)
        {
            if (++s.quietFrames >= QUIET_STEPS_TO_EXIT)
            {
                out.push_back(MakeEvent(CollisionEventType::EXIT, key, a.point, a.normal, a.speed, stepIndex));
                active.erase(st);
            }
        }
        else
        {
            s.quietFrames = 0;
        }
    }
    if (coverage == Coverage::COMPLETE)
    {
        for (auto it = active.begin(); it != active.end();)
        {
            if (present.count(it->first))
            {
                ++it;
                continue;
            }
            CollisionPairState& s = it->second;
            s.quietFrames = 0;
            if (++s.missingFrames >= MISSING_STEPS_TO_EXIT)
            {
                out.push_back(MakeEvent(CollisionEventType::EXIT, it->first, s.lastPoint,
                                        s.lastNormal, s.lastSpeed, stepIndex));
                it = active.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }
}

void CollisionEventGenerator::Reset()
{
    active.clear();
}

void CollisionEventGenerator::PurgeEntity(EntityId id)
{
    for (auto it = active.begin(); it != active.end();)
    {
        if (it->first.a == id || it->first.b == id) it = active.erase(it);
        else ++it;
    }
}

CollisionEventDispatcher::Token CollisionEventDispatcher::Subscribe(ICollisionListener* l)
{
    Entry e;
    e.token = next++;
    e.listener = l;
    entries.push_back(e);
    return e.token;
}

void CollisionEventDispatcher::Unsubscribe(Token token)
{
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        if (entries[i].token != token) continue;
        if (depth > 0)
        {
            entries[i].listener = nullptr;
            dirty = true;
        }
        else
        {
            entries.erase(entries.begin() + i);
        }
        return;
    }
}

void CollisionEventDispatcher::Publish(const std::vector<CollisionEvent>& events)
{
    std::vector<CollisionEvent> local(events);
    ++depth;
    const std::size_t n = entries.size();
    for (const CollisionEvent& ev : local)
    {
        for (std::size_t i = 0; i < n; ++i)
        {
            ICollisionListener* l = entries[i].listener;
            if (l) l->OnCollision(ev);
        }
    }
    if (--depth == 0 && dirty)
    {
        entries.erase(std::remove_if(entries.begin(), entries.end(),
                       [](const Entry& e)
                       {
                           return e.listener == nullptr;
                       }), entries.end());
        dirty = false;
    }
}

std::size_t CollisionEventDispatcher::ListenerCount() const
{
    std::size_t c = 0;
    for (const Entry& e : entries) if (e.listener) ++c;
    return c;
}
