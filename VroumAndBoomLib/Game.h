#pragma once
#include "GameState/GameState.h"
#include "Window.h"
#include "raylib.h"
#include "Camera/CameraManager.h"

class Game
{
public:
    
    void Init();
    void Run();

private:
    void Update(float dt);
    void Render();
    
    CameraManager camera_manager;
    GameState* state;
    Window window;
};
