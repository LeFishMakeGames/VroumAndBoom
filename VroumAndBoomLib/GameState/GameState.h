#pragma once

#include "State/Menu/Menu.h"

enum GameStateList
{
    UNASSIGNED,
    MENUS,
    PLAYING,
    PAUSED,
};

class GameState
{
public:
    GameStateList gslist;
    
    Menu* menu;
    rectangle rect;
    Window window;
    GameState(int screenWidth, int screenHeight);
    void Update(float dt);
    void Render();
};

