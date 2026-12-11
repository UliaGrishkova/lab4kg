#include "Window.h"
#include <string>


int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
	Window window;
	if (!window.Create(hInstance, L"Game", 1280, 720))
	{
		MessageBox(nullptr, L"Window creation failed", L"Error", MB_OK);
		return 0;
	}

	MSG msg = {};
	while (!window.IsExitRequested())
	{
		while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		InputDevice& input = window.GetInput();

		if (input.IsKeyDown(VK_ESCAPE))
			window.Close();

		std::wstring title = L"Game   mouse: " + std::to_wstring(input.MouseX) + L", " + std::to_wstring(input.MouseY);
		if (input.LeftButton)
			title += L"   LMB";
		if (input.IsKeyDown('W'))
			title += L"   W";
		SetWindowText(window.GetHandle(), title.c_str());

		input.EndFrame();
	}

	
	return 0;



}