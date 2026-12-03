#include "Menu.h"

Menu::Menu(int screenWidth, int screenHeight)
{
}

void Menu::Init()
{
}

void Menu::Update(float dt)
{
    
}

void Menu::Render(rectangle rect)
{
    BeginDrawing();
    
    
    
    DrawRectangle(rect.Left, rect.Top, rect.Width, rect.Height, GREEN );
    
    EndDrawing();
}
