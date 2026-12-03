#pragma once
#include <cstdint>
#include <memory>
#include <vector>

#include <../Cyclone_Library/collide_fine.h>

#include "Camera/CameraManager.h"
#include "raylib.h"
#include "Projectiles/Launcher.h"
#include "Projectiles/Projectile.h"
#include "Projectiles/TrajectoryPredictor.h"
#include "Scene/Brick.h"
#include "Scene/EntityId.h"
#include "physic/PhysicWorld.h"

class Game
{
public:
    enum class ScreenState
    {
        MENU,
        PLAYING
    };

    Game();

    void Init();
    void Run();

private:
    void Update(float dt);
    void UpdateMenu();
    void UpdatePlaying(float dt);
    void FixedTick(float dt);

    void Render();
    void RenderMenu();
    void RenderPlaying();

    void BuildLevel();
    void ClearEntities();
    void SpawnProjectile();
    EntityId AllocateEntityId();

    ScreenState state = ScreenState::MENU;

    CameraManager cameraManager;
    Launcher launcher;

    cyclone::CollisionPlane ground;
    TrajectoryPredictor predictor;
    PhysicsWorld physicsWorld;

    std::vector<std::unique_ptr<Projectile>> projectiles;
    std::vector<std::unique_ptr<Brick>> bricks;

    std::uint32_t nextEntitySlot = 1;
    float accumulator = 0.0f;
    bool pendingFire = false;
};
