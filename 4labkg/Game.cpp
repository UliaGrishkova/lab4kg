#include "Game.h"

Game::Game(HINSTANCE hInstance, int width, int height)
	: hInstance(hInstance), clientWidth(width), clientHeight(height)
{
}

bool Game::Initialize()
{
	if (!window.Create(hInstance, L"Game", clientWidth, clientHeight))
		return false;

	return true;
}


int Game::Run()
{
	MSG msg = {};
	timer.Reset();

	while (!window.IsExitRequested())
	{
		while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		timer.Tick();
		CalculateFrameStats();
		Update(timer.DeltaTime());
		Draw();

		window.GetInput().EndFrame();
	}

	return (int)msg.wParam;
}

void Game::Update(float dt)
{
	if (window.GetInput().IsKeyDown(VK_ESCAPE))
		window.Close();
}

void Game::Draw()
{
}

void Game::CalculateFrameStats()
{
	static int frameCount = 0;
	static float timeElapsed = 0.0f;

	frameCount++;

	if (timer.TotalTime() - timeElapsed >= 1.0f)
	{
		float fps = (float)frameCount;
		float mspf = 1000.0f / fps;

		std::wstring title = L"Game    fps: " + std::to_wstring((int)fps)
			+ L"    mspf: " + std::to_wstring(mspf);
		SetWindowText(window.GetHandle(), title.c_str());

		frameCount = 0;
		timeElapsed += 1.0f;
	}
}