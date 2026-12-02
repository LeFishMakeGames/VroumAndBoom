#include "Core/Game.h"
#include "raylib.h"

#include "resource_dir.h"

int main ()
{
    Game game;
    game.Init();
    game.Run();
    return 0;
}
