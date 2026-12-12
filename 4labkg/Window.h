#pragma once
#include <Windows.h>
#include "InputDevice.h"

class Window
{
public:
	bool Create(HINSTANCE hInstance, const wchar_t* title, int width, int height);
	void Close();

	HWND GetHandle() const { return hwnd; }
	bool IsExitRequested() const { return isExitRequested; }
	InputDevice& GetInput() { return input; }

	int GetWidth() const { return width; }
	int GetHeight() const { return height; }

	bool WasResized()
	{
		bool r = resized;
		resized = false;
		return r;
	}

private:
	static LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	LRESULT HandleMessage(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

	HWND hwnd = nullptr;
	bool isExitRequested = false;
	InputDevice input;

	int width = 0;
	int height = 0;
	bool resized = false;
};