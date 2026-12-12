#pragma comment(linker, "/SUBSYSTEM:WINDOWS")
#include "Game.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
	try
	{
		Game game(hInstance, 1280, 720);

		if (!game.Initialize())
		{
			MessageBox(nullptr, L"Game initialization failed", L"Error", MB_OK);
			return 0;
		}

		return game.Run();
	}
	catch (const std::exception& e)
	{
		MessageBoxA(nullptr, e.what(), "DirectX error", MB_OK);
		return 1;
	}
}