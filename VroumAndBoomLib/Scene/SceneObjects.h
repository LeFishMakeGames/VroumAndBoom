#pragma once
#include <memory>
#include <vector>

#include "EntityId.h"
#include "ObjectPool.h"
#include "GameEntity.h"

class SceneObjects
{
public:
    
    template <typename... Args>
    EntityId Create(Args&&... args);
    
    GameEntity* Get(EntityId id);
    
    void RequestRemove(EntityId id);
    
    void FlushRemovals();
    
    
private:
    using EntityPtr = std::unique_ptr<GameEntity>;

    ObjectPool<EntityPtr, 1000> pool;
    std::vector<EntityId> removals;
    
};


