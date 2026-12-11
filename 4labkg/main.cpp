#include "Game.h"


int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
	Game game(hInstance, 1280, 720);

	if (!game.Initialize())
	{
		MessageBox(nullptr, L"Game initialization failed", L"Error", MB_OK);
		return 0;
	}
	
	return game.Run();



}