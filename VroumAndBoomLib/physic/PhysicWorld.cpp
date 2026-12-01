#include "PhysicWorld.h"

void PhysicsWorld::step(cyclone::real dt) {
    for (auto& r : regs_)
        if (r.bodyPtr->getInverseMass() > 0) 
        {
            r.bodyPtr->integrate(dt);
        }

    for (auto& r : regs_) 
    {
        r.colliderPtr->calculateInternals();
    }
    data_.reset(contacts_.size());
    data_.friction = 0.5; data_.restitution = 0; data_.tolerance = 0.1;
    lastStepComplete_ = true;
    for (size_t i = 0; i < regs_.size(); ++i)
    {
        for (size_t j = i + 1; j < regs_.size(); ++j) 
        {
            if (!hasRoom())
            {
                lastStepComplete_ = false; return;
            }
        }
    }
    resolver_.resolveContacts(data_.contactArray, data_.contactCount, dt);
    for (auto& r : regs_) r.bodyPtr->calculateDerivedData();
}