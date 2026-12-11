#pragma once
#include "Window.h"
#include "GameTimer.h"
#include <string>

class Game
{
public:
	Game(HINSTANCE hInstance, int width, int height);

	bool Initialize();
	int Run();

private:
	void Update(float dt);
	void Draw();
	void CalculateFrameStats();

	HINSTANCE hInstance;
	int clientWidth;
	int clientHeight;

	Window window;
	GameTimer timer;
};