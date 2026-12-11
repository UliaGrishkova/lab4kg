#pragma once
#include <Windows.h>
#include <unordered_set>

class InputDevice
{
public:
	void Init(HWND hwnd);
	void HandleRawInput(LPARAM lParam);
	void Clear();
	void EndFrame();

	bool IsKeyDown(UINT key) const { return keys.count(key) > 0; }

	int MouseX = 0;
	int MouseY = 0;
	float MouseOffsetX = 0.0f;
	float MouseOffsetY = 0.0f;
	float WheelDelta = 0.0f;
	bool LeftButton = false;
	bool RightButton = false;

private:
	std::unordered_set<UINT> keys;
};