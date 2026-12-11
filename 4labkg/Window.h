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

private:
	static LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	LRESULT HandleMessage(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

	HWND hwnd = nullptr;
	bool isExitRequested = false;
	InputDevice input;
};