#include "Core/Game.h"

#include <algorithm>

#include "Projectiles/HeavyProjectile.h"
#include "Input/InputController.h"
#include "Projectiles/StandarProjectile.h"

namespace
{
    constexpr float kFixedDt = 1.0f / 60.0f;
    constexpr float kMaxFrameTime = 0.25f;
    constexpr size_t kMaxProjectiles = 32;
    constexpr unsigned kResolverIterations = 40;
    constexpr cyclone::real kGroundFriction = 0.9;
    constexpr cyclone::real kGroundRestitution = 0.2;

    cyclone::CollisionPlane MakeGround()
    {
        cyclone::CollisionPlane plane;
        plane.direction = cyclone::Vector3::UP;
        plane.offset = 0.0;
        return plane;
    }

    const char* KindName(ProjectileKind kind)
    {
        switch (kind)
        {
        case ProjectileKind::Heavy: return "Heavy";
        case ProjectileKind::Standard:
        default: return "Standard";
        }
    }

    void DrawTrajectory(const std::vector<Vector3>& points)
    {
        if (points.size() < 2) return;

        for (size_t i = 0; i + 1 < points.size(); ++i)
        {
            DrawLine3D(points[i], points[i + 1], DARKGREEN);
        }
        for (size_t i = 0; i < points.size(); i += 4)
        {
            DrawSphere(points[i], 0.06f, DARKGREEN);
        }

        DrawSphere(points.back(), 0.2f, ORANGE);
    }
}

Game::Game()
    : ground_(MakeGround()),
      predictor_(ground_),
      resolver_(kResolverIterations),
      contacts_(kMaxProjectiles)
{
}

void Game::Init()
{
    const int screenWidth = 1080;
    const int screenHeight = 720;
    
    InitWindow(screenWidth, screenHeight, "raylib [core] example - basic window");
    SetTargetFPS(60);
    
    camera_manager.Init();
}

void Game::Run()
{
    while (!WindowShouldClose())
    {
        const float frameTime = GetFrameTime();

        Input::Update();
        Update(frameTime);
        
        BeginDrawing();

        ClearBackground(RAYWHITE);
        Render();
        EndDrawing();
    }
    CloseWindow();
}

void Game::Update(float dt)
{
    camera_manager.Update(dt);
    launcher_.Update(dt);

    if (Input::Get().fire) pendingFire_ = true;

    accumulator_ += std::min(dt, kMaxFrameTime);
    while (accumulator_ >= kFixedDt)
    {
        FixedTick(kFixedDt);
        accumulator_ -= kFixedDt;
    }
}

void Game::SpawnProjectile()
{
    const ShotSettings settings = launcher_.GetShotSettings();

    std::unique_ptr<Projectile> projectile;
    switch (settings.projectileKind)
    {
    case ProjectileKind::Heavy:
        projectile = std::make_unique<HeavyProjectile>();
        break;
    case ProjectileKind::Standard:
    default:
        projectile = std::make_unique<StandardProjectile>();
        break;
    }
    projectile->Fire(settings);

    if (projectiles_.size() >= kMaxProjectiles)
    {
        projectiles_.erase(projectiles_.begin());
    }
    projectiles_.push_back(std::move(projectile));
}

void Game::FixedTick(float dt)
{
    if (pendingFire_)
    {
        SpawnProjectile();
        pendingFire_ = false;
    }

    for (auto& projectile : projectiles_)
    {
        projectile->Integrate(dt);
    }

    cyclone::CollisionData data;
    data.contactArray = contacts_.data();
    data.reset(static_cast<unsigned>(contacts_.size()));
    data.friction = kGroundFriction;
    data.restitution = kGroundRestitution;
    data.tolerance = 0.1;

    for (auto& projectile : projectiles_)
    {
        if (!data.hasMoreContacts()) break;
        cyclone::CollisionDetector::sphereAndHalfSpace(projectile->GetSphere(), ground_, &data);
    }

    resolver_.resolveContacts(contacts_.data(), data.contactCount, dt);

    for (auto& projectile : projectiles_)
    {
        projectile->RefreshTransforms();
    }

    std::erase_if(projectiles_, [](const std::unique_ptr<Projectile>& projectile)
    {
        return projectile->IsExpired();
    });
}

void Game::Render()
{
    camera_manager.Render();
    camera_manager.begin();
    
    DrawGrid(40, 1.0f);
    launcher_.Render();

    const std::vector<Vector3> trajectory = predictor_.PredictUntilContact(launcher_.GetShotSettings());
    DrawTrajectory(trajectory);

    for (auto& projectile : projectiles_)
    {
        projectile->Draw();
    }
    camera_manager.End();

    DrawText(TextFormat("Projectile : %s   Vitesse : %.1f m/s",
                        KindName(launcher_.GetKind()), launcher_.GetSpeed()),
             10, 10, 20, DARKGRAY);
    const Vector3 impact = trajectory.back();
    DrawText(TextFormat("Aperçu : %d points, impact (%.1f, %.1f, %.1f)",
                        (int)trajectory.size(), impact.x, impact.y, impact.z),
             10, 60, 16, DARKGREEN);

    DrawText("A/D yaw   W/S pitch   Q/E vitesse   1/2 projectile   Espace tirer",
             10, 36, 16, GRAY);
}