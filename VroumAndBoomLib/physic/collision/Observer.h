#pragma once
#include <unordered_map>
#include <vector>
#include "contacts.h"
#include "CollisionEvent.h"

class SnapshotObserver : public cyclone::ContactObserver
{
public:
    void Bind(const cyclone::RigidBody* body, EntityId id)
    {
        ids[body] = id;
    }

    void Unbind(const cyclone::RigidBody* body)
    {
        ids.erase(body);
    }

    void BeginStep() { snapshots.clear(); }

    const std::vector<ContactSnapshot>& Snapshots() const
    {
        return snapshots;
    }

    void onContactsPrepared(const cyclone::Contact* contacts, unsigned count) override
    {
        for (unsigned i = 0; i < count; ++i)
        {
            const cyclone::Contact& c = contacts[i];
            EntityId a, b;
            if (!c.body[0] || !Lookup(c.body[0], a)) continue;
            if (c.body[1])
            {
                if (!Lookup(c.body[1], b)) continue;
            }
            else b = EntityId::WorldGround();

            ContactSnapshot s;
            s.idA = a;
            s.idB = b;
            s.point = c.contactPoint;
            s.normal = c.contactNormal;
            s.closingSpeed = c.getClosingSpeed();
            snapshots.push_back(s);
        }
    }

private:
    bool Lookup(const cyclone::RigidBody* b, EntityId& out) const
    {
        auto it = ids.find(b);
        if (it == ids.end()) return false;
        out = it->second;
        return true;
    }

    std::unordered_map<const cyclone::RigidBody*, EntityId> ids;
    std::vector<ContactSnapshot> snapshots;
};
