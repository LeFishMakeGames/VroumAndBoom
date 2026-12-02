#pragma once
#include <memory>
#include <vector>

#include <../Cyclone_Library/collide_fine.h>

#include "Camera/CameraManager.h"
#include "raylib.h"
#include "Projectiles/Launcher.h"
#include "Projectiles/Projectile.h"
#include "Projectiles/TrajectoryPredictor.h"

class Game
{
public:
    Game();

    void Init();
    void Run();
    
private:
    void Update(float dt);
    void FixedTick(float dt);
    void Render();

    void SpawnProjectile();
    
    CameraManager camera_manager;
    Launcher launcher_;
    
    cyclone::CollisionPlane ground_;
    TrajectoryPredictor predictor_;


    cyclone::ContactResolver resolver_;
    std::vector<cyclone::Contact> contacts_;
    
    std::vector<std::unique_ptr<Projectile>> projectiles_;

    float accumulator_ = 0.0f;
    bool pendingFire_ = false;
};