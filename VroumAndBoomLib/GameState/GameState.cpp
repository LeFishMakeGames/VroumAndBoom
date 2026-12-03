#include "GameState.h"

#include "raylib.h"



GameState::GameState(int screenWidth, int screenHeight)
{
    gslist = MENUS;
    if (gslist == UNASSIGNED) return;
    menu = new Menu(screenWidth, screenHeight);
}

void GameState::Update(float dt)
{
    if (IsKeyPressed(KEY_T) || !(gslist == MENUS))
    {
        gslist = MENUS;
    }
    if (IsKeyPressed(KEY_SPACE) ||  ! gslist == PLAYING)
    {
        gslist = PLAYING;
    }
    if (IsKeyPressed(KEY_P) ||  ! gslist == PAUSED)
    {
        gslist = PAUSED;
    }
    if (IsKeyPressed(KEY_P) ||   gslist == PAUSED)
    {
        gslist = PLAYING;
    }
    
    switch (gslist)
    {
        
    case MENUS:
        menu->Render(rect);
        break;
        
    case PLAYING:
        
        break;
        
    case PAUSED:
        
        break;
    }
    
    
}

void GameState::Render()
{
    Update(GetFrameTime());
}
