#pragma once
#include "Helpers.h"
#include "Window.h"
#include "GameTimer.h"
#include "Cube.h"

class Game
{
public:
	Game(HINSTANCE hInstance, int width, int height);
	~Game();

	bool Initialize();
	int Run();

	static const DXGI_FORMAT BackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	static const DXGI_FORMAT DepthStencilFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;

private:
	void InitDirect3D();
	void CreateCommandObjects();
	void CreateSwapChain();
	void CreateDescriptorHeaps();
	void OnResize();
	void FlushCommandQueue();

	void Update(float dt);
	void Draw();
	void CalculateFrameStats();

	ID3D12Resource* CurrentBackBuffer() const;
	D3D12_CPU_DESCRIPTOR_HANDLE CurrentBackBufferView() const;
	D3D12_CPU_DESCRIPTOR_HANDLE DepthStencilView() const;

	static const int SwapChainBufferCount = 2;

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

	ComPtr<IDXGISwapChain> swapChain;
	ComPtr<ID3D12Resource> swapChainBuffers[SwapChainBufferCount];
	ComPtr<ID3D12Resource> depthStencilBuffer;
	int currBackBuffer = 0;

	ComPtr<ID3D12DescriptorHeap> rtvHeap;
	ComPtr<ID3D12DescriptorHeap> dsvHeap;
	UINT rtvDescriptorSize = 0;

	D3D12_VIEWPORT viewport = {};
	D3D12_RECT scissorRect = {};

	Cube cube;
};