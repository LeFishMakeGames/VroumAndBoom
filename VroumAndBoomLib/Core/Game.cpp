#include "Core/Game.h"

#include <algorithm>

#include "Input/InputController.h"
#include "Projectiles/HeavyProjectile.h"
#include "Projectiles/StandarProjectile.h"

namespace
{
    constexpr int SCREEN_WIDTH = 1080;
    constexpr int SCREEN_HEIGHT = 720;

    constexpr float FIXED_DT = 1.0f / 60.0f;
    constexpr float MAX_FRAME_TIME = 0.25f;
    constexpr size_t MAX_PROJECTILES = 32;

    constexpr unsigned MAX_CONTACTS = 512;
    constexpr unsigned VELOCITY_ITERATIONS = 100;
    constexpr unsigned POSITION_ITERATIONS = 100;
    constexpr cyclone::real WORLD_FRICTION = 0.6;
    constexpr cyclone::real WORLD_RESTITUTION = 0.15;
    constexpr cyclone::real WORLD_TOLERANCE = 0.05;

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
        case ProjectileKind::HEAVY: return "Heavy";
        case ProjectileKind::STANDARD:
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

    Rectangle GetPlayButtonRect()
    {
        constexpr float WIDTH = 220.0f;
        constexpr float HEIGHT = 64.0f;
        return {
            (SCREEN_WIDTH - WIDTH) * 0.5f,
            (SCREEN_HEIGHT - HEIGHT) * 0.5f + 20.0f,
            WIDTH,
            HEIGHT
        };
    }
}

Game::Game()
    : ground(MakeGround()),
      predictor(ground),
      physicsWorld(MAX_CONTACTS, VELOCITY_ITERATIONS, POSITION_ITERATIONS)
{
    physicsWorld.SetMaterial(WORLD_FRICTION, WORLD_RESTITUTION, WORLD_TOLERANCE);
    physicsWorld.RegisterPlane(ground);
}

void Game::Init()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Vroum & Boom 3D");
    SetTargetFPS(60);

    cameraManager.Init();
    cameraManager.SetTarget(launcher.GetPosition());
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
    if (state == ScreenState::MENU)
    {
        UpdateMenu();
    }
    else
    {
        UpdatePlaying(dt);
    }
}

void Game::UpdateMenu()
{
    const Rectangle playBtn = GetPlayButtonRect();
    const Vector2 mouse = GetMousePosition();
    const bool hovered = CheckCollisionPointRec(mouse, playBtn);

    if ((hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
        IsKeyPressed(KEY_ENTER) ||
        IsKeyPressed(KEY_SPACE))
    {
        BuildLevel();
        state = ScreenState::PLAYING;
    }
}

void Game::UpdatePlaying(float dt)
{
    if (IsKeyPressed(KEY_R))
    {
        BuildLevel();
        return;
    }
    if (IsKeyPressed(KEY_M))
    {
        ClearEntities();
        state = ScreenState::MENU;
        return;
    }

    cameraManager.Update(dt);
    launcher.Update(dt);

    if (Input::Get().fire) pendingFire = true;

    accumulator += std::min(dt, MAX_FRAME_TIME);
    while (accumulator >= FIXED_DT)
    {
        FixedTick(FIXED_DT);
        accumulator -= FIXED_DT;
    }
}

EntityId Game::AllocateEntityId()
{
    EntityId id;
    id.slot = nextEntitySlot++;
    id.generation = 1;
    return id;
}

void Game::ClearEntities()
{
    for (const auto& projectile : projectiles)
    {
        physicsWorld.UnregisterObject(projectile->GetId());
    }
    projectiles.clear();

    for (const auto& brick : bricks)
    {
        physicsWorld.UnregisterObject(brick->GetId());
    }
    bricks.clear();

    physicsWorld.Reset();
    accumulator = 0.0f;
    pendingFire = false;
}

void Game::BuildLevel()
{
    ClearEntities();

    const Vector3 halfExtents{ 0.5f, 0.5f, 0.5f };
    constexpr float CUBE_SIZE = 1.0f;
    constexpr float Z_SPACING = 1.06f;
    constexpr float BASE_X = 6.0f;
    constexpr int TIERS = 4;

    const Color tierColors[TIERS] = { BROWN, ORANGE, GOLD, RED };

    for (int row = 0; row < TIERS; ++row)
    {
        const int count = TIERS - row;
        const float y = halfExtents.y + row * CUBE_SIZE;
        const float startZ = -0.5f * (count - 1) * Z_SPACING;

        for (int col = 0; col < count; ++col)
        {
            const float z = startZ + col * Z_SPACING;

            auto brick = std::make_unique<Brick>();
            brick->Init(AllocateEntityId(), { BASE_X, y, z }, halfExtents, 2.0f, tierColors[row]);
            brick->RegisterPhysics(physicsWorld);
            bricks.push_back(std::move(brick));
        }
    }
}

void Game::SpawnProjectile()
{
    const ShotSettings settings = launcher.GetShotSettings();

    std::unique_ptr<Projectile> projectile;
    switch (settings.projectileKind)
    {
    case ProjectileKind::HEAVY:
        projectile = std::make_unique<HeavyProjectile>();
        break;
    case ProjectileKind::STANDARD:
    default:
        projectile = std::make_unique<StandardProjectile>();
        break;
    }

    projectile->SetId(AllocateEntityId());
    projectile->Fire(settings);
    projectile->RegisterPhysics(physicsWorld);

    if (projectiles.size() >= MAX_PROJECTILES)
    {
        physicsWorld.UnregisterObject(projectiles.front()->GetId());
        projectiles.erase(projectiles.begin());
    }
    projectiles.push_back(std::move(projectile));
}

void Game::FixedTick(float dt)
{
    if (pendingFire)
    {
        SpawnProjectile();
        pendingFire = false;
    }

    for (auto& projectile : projectiles)
    {
        projectile->AdvanceAge(dt);
    }

    physicsWorld.Step(dt);

    for (auto it = projectiles.begin(); it != projectiles.end();)
    {
        if ((*it)->IsExpired())
        {
            physicsWorld.UnregisterObject((*it)->GetId());
            it = projectiles.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

void Game::Render()
{
    if (state == ScreenState::MENU)
    {
        RenderMenu();
    }
    else
    {
        RenderPlaying();
    }
}

void Game::RenderMenu()
{
    const char* title = "VROUM & BOOM 3D";
    constexpr int TITLE_SIZE = 48;
    const int titleWidth = MeasureText(title, TITLE_SIZE);
    DrawText(title, (SCREEN_WIDTH - titleWidth) / 2, 180, TITLE_SIZE, DARKBLUE);

    const char* subtitle = "Detruis la pile de cubes devant le canon";
    constexpr int SUB_SIZE = 22;
    const int subWidth = MeasureText(subtitle, SUB_SIZE);
    DrawText(subtitle, (SCREEN_WIDTH - subWidth) / 2, 245, SUB_SIZE, DARKGRAY);

    const Rectangle playBtn = GetPlayButtonRect();
    const bool hovered = CheckCollisionPointRec(GetMousePosition(), playBtn);
    const Color btnColor = hovered ? SKYBLUE : BLUE;

    DrawRectangleRec(playBtn, btnColor);
    DrawRectangleLinesEx(playBtn, 3.0f, DARKBLUE);

    const char* playText = "PLAY";
    constexpr int PLAY_SIZE = 30;
    const int playTextWidth = MeasureText(playText, PLAY_SIZE);
    DrawText(playText,
             static_cast<int>(playBtn.x + (playBtn.width - playTextWidth) * 0.5f),
             static_cast<int>(playBtn.y + (playBtn.height - PLAY_SIZE) * 0.5f),
             PLAY_SIZE, WHITE);
}

void Game::RenderPlaying()
{
    cameraManager.Render();
    cameraManager.Begin();

    DrawGrid(40, 1.0f);
    launcher.Render();

    const std::vector<Vector3> trajectory = predictor.PredictUntilContact(launcher.GetShotSettings());
    DrawTrajectory(trajectory);

    for (auto& brick : bricks)
    {
        brick->Draw();
    }

    for (auto& projectile : projectiles)
    {
        projectile->Draw();
    }

    cameraManager.End();

    DrawText(TextFormat("Projectile : %s   Vitesse : %.1f m/s",
                        KindName(launcher.GetKind()), launcher.GetSpeed()),
             10, 10, 20, DARKGRAY);
    DrawText("A/D yaw   W/S pitch   Q/E vitesse   1/2 projectile   Espace tirer   R reset   M menu",
             10, 36, 16, GRAY);

    const Vector3 impact = trajectory.back();
    DrawText(TextFormat("Apercu : %d points, impact (%.1f, %.1f, %.1f)   Briques : %d",
                        static_cast<int>(trajectory.size()), impact.x, impact.y, impact.z,
                        static_cast<int>(bricks.size())),
             10, 60, 16, DARKGREEN);
}
