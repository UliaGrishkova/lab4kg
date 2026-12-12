#pragma once
#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl.h>
#include <string>
#include <stdexcept>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

inline void ThrowIfFailed(HRESULT hr, const char* what)
{
	if (FAILED(hr))
		throw std::runtime_error(what);
}