#pragma once
#include <unordered_map>
#include <vector>
#include "contacts.h"
#include "CollisionEvent.h"

class SnapshotObserver : public cyclone::Contact 
{
public:
    void bind(const cyclone::RigidBody* body, EntityId id)
    {
        ids_[body] = id;
    }
    void unbind(const cyclone::RigidBody* body)
    {
        ids_.erase(body);
    }
    void beginStep()
    {
        snapshots_.clear();
    }
    const std::vector<ContactSnapshot>& snapshots() const
    {
        return snapshots_;
    }

    void onContactsPrepared(const cyclone::Contact* contacts, unsigned count) 
    {
        for (unsigned i = 0; i < count; ++i) 
        {
            const cyclone::Contact& c = contacts[i];
            EntityId a, b;
            if (!c.body[0] || !lookup(c.body[0], a)) continue;
            if (c.body[1])
            {
                if (!lookup(c.body[1], b)) continue;
            }
            else b = EntityId::worldGround();          // plan : pas de corps
            ContactSnapshot s;
            s.idA = a; s.idB = b;
            s.point = c.contactPoint;
            s.normal = c.contactNormal;                // pointe de B vers A (convention Cyclone)
            s.closingSpeed = c.getClosingSpeed();      // valeur préparée, rotation incluse
            snapshots_.push_back(s);
        }
    }
private:
    bool lookup(const cyclone::RigidBody* b, EntityId& out) const 
    {
        auto it = ids_.find(b);
        if (it == ids_.end()) return false;
        out = it->second; return true;
    }
    std::unordered_map<const cyclone::RigidBody*, EntityId> ids_;
    std::vector<ContactSnapshot> snapshots_;
};