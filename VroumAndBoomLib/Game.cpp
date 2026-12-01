#include "Game.h"

void Game::Init()
{
    InitWindow( window.getWidth(), window.getHeight(), "raylib [core] example - basic window");
    SetTargetFPS(60);
    
    state = new GameState(window.getWidth(), window.getHeight());
    camera_manager.Init();
}

void Game::Run()
{
    while (!WindowShouldClose())
    {
        Update(GetFrameTime());
        
        BeginDrawing();
        
        ClearBackground(RAYWHITE);
        Render();
        EndDrawing();
    }
    CloseWindow();
}

void Game::Update(float dt)
{
    state->Update(dt);
    camera_manager.Update(dt);
}


void Game::Render()
{
    while (! state->gslist == Playing)
    {
    state->Render();
    }
    
    if (state->gslist == Playing)
    {
        camera_manager.Render();
        camera_manager.begin();
        
        DrawCube({0,0,0}, 2.0f, 2.0f, 2.0f, RED);
        DrawCubeWires({0,0,0}, 2.0f, 2.0f, 2.0f, MAROON);
        DrawGrid(10, 1.0f);
        
        camera_manager.End();
    }
}
