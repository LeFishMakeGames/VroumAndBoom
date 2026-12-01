#include "GameState.h"

#include "raylib.h"



GameState::GameState(int screenWidth, int screenHeight)
{
    gslist = Menus;
    if (gslist == unassigned) return;
    menu = new Menu(screenWidth, screenHeight);
}

void GameState::Update(float dt)
{
    if (IsKeyPressed(KEY_T) || !(gslist == Menus))
    {
        gslist = Menus;
    }
    if (IsKeyPressed(KEY_SPACE) ||  ! gslist == Playing)
    {
        gslist = Playing;
    }
    if (IsKeyPressed(KEY_P) ||  ! gslist == Paused)
    {
        gslist = Paused;
    }
    if (IsKeyPressed(KEY_P) ||   gslist == Paused)
    {
        gslist = Playing;
    }
    
    switch (gslist)
    {
        
    case Menus:
        menu->Render(rect);
        break;
        
    case Playing:
        
        break;
        
    case Paused:
        
        break;
    }
    
    
}

void GameState::Render()
{
    Update(GetFrameTime());
}
