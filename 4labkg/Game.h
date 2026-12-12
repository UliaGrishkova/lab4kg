#pragma once
#include "Helpers.h"
#include "Window.h"
#include "GameTimer.h"

class Game
{
public:
	Game(HINSTANCE hInstance, int width, int height);
	~Game();

	bool Initialize();
	int Run();

private:
	void InitDirect3D();
	void CreateCommandObjects();
	void FlushCommandQueue();

	void Update(float dt);
	void Draw();
	void CalculateFrameStats();

	HINSTANCE hInstance;
	int clientWidth;
	int clientHeight;

	Window window;
	GameTimer timer;

	ComPtr<IDXGIFactory4> factory;
	ComPtr<ID3D12Device> device;

	ComPtr<ID3D12Fence> fence;
	UINT64 currentFence = 0;

	ComPtr<ID3D12CommandQueue> commandQueue;
	ComPtr<ID3D12CommandAllocator> commandAllocator;
	ComPtr<ID3D12GraphicsCommandList> commandList;
};