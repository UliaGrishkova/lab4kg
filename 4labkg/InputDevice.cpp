#include "InputDevice.h"
#include <vector>

void InputDevice::Init(HWND hwnd)
{
	RAWINPUTDEVICE rid[2] = {};

	rid[0].usUsagePage = 0x01;
	rid[0].usUsage = 0x02;
	rid[0].hwndTarget = hwnd;

	rid[1].usUsagePage = 0x01;
	rid[1].usUsage = 0x06;
	rid[1].hwndTarget = hwnd;

	RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE));
}

void InputDevice::HandleRawInput(LPARAM lParam)
{
	UINT size = 0;
	GetRawInputData((HRAWINPUT)lParam, RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));
	if (size == 0)
		return;

	std::vector<BYTE> data(size);
	if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, data.data(), &size, sizeof(RAWINPUTHEADER)) != size)
		return;

	RAWINPUT* raw = (RAWINPUT*)data.data();

	if (raw->header.dwType == RIM_TYPEKEYBOARD)
	{
		UINT key = raw->data.keyboard.VKey;
		if (raw->data.keyboard.Flags & RI_KEY_BREAK)
			keys.erase(key);
		else
			keys.insert(key);
	}
	else if (raw->header.dwType == RIM_TYPEMOUSE)
	{
		RAWMOUSE& m = raw->data.mouse;
		if (!(m.usFlags & MOUSE_MOVE_ABSOLUTE))
		{
			MouseOffsetX += (float)m.lLastX;
			MouseOffsetY += (float)m.lLastY;
		}

		if (m.usButtonFlags & RI_MOUSE_LEFT_BUTTON_DOWN) LeftButton = true;
		if (m.usButtonFlags & RI_MOUSE_LEFT_BUTTON_UP) LeftButton = false;
		if (m.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_DOWN) RightButton = true;
		if (m.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_UP) RightButton = false;
		if (m.usButtonFlags & RI_MOUSE_WHEEL)
			WheelDelta += (float)(short)m.usButtonData / WHEEL_DELTA;
	}
}

void InputDevice::Clear()
{
	keys.clear();
	LeftButton = false;
	RightButton = false;
	EndFrame();
}

void InputDevice::EndFrame()
{
	MouseOffsetX = 0.0f;
	MouseOffsetY = 0.0f;
	WheelDelta = 0.0f;
}