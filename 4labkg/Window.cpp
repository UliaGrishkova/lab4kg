#include "Window.h"

bool Window::Create(HINSTANCE hInstance, const wchar_t* title, int width, int height)
{
	WNDCLASSEX wc = {};
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszClassName = L"WindowClass";
	wc.hIconSm = wc.hIcon;

	if (!RegisterClassEx(&wc))
		return false;

	RECT rect = { 0, 0, width, height };
	AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

	hwnd = CreateWindowEx(WS_EX_APPWINDOW, L"WindowClass", title, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
		nullptr, nullptr, hInstance, this);

	if (!hwnd)
		return false;

	input.Init(hwnd);

	ShowWindow(hwnd, SW_SHOW);
	UpdateWindow(hwnd);
	return true;
}

void Window::Close()
{
	DestroyWindow(hwnd);
}

LRESULT CALLBACK Window::WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (uMsg == WM_CREATE)
	{
		CREATESTRUCT* cs = (CREATESTRUCT*)lParam;
		SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
	}

	Window* window = (Window*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
	if (window)
		return window->HandleMessage(hwnd, uMsg, wParam, lParam);

	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

LRESULT Window::HandleMessage(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg)
	{
	case WM_INPUT:
		input.HandleRawInput(lParam);
		break;

	case WM_MOUSEMOVE:
		input.MouseX = LOWORD(lParam);
		input.MouseY = HIWORD(lParam);
		return 0;

	case WM_KILLFOCUS:
		input.Clear();
		return 0;

	case WM_DESTROY:
		isExitRequested = true;
		PostQuitMessage(0);
		return 0;

	case WM_SIZE:
		width = LOWORD(lParam);
		height = HIWORD(lParam);
		resized = true;
		return 0;
	}

	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}