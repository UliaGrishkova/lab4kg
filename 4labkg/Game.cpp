#include "Game.h"

Game::Game(HINSTANCE hInstance, int width, int height)
	: hInstance(hInstance), clientWidth(width), clientHeight(height)
{
}

Game::~Game()
{
	if (device)
		FlushCommandQueue();
}

bool Game::Initialize()
{
	if (!window.Create(hInstance, L"Game", clientWidth, clientHeight))
		return false;

	InitDirect3D();

	return true;
}


int Game::Run()
{
	MSG msg = {};
	timer.Reset();

	while (!window.IsExitRequested())
	{
		while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		timer.Tick();
		CalculateFrameStats();
		Update(timer.DeltaTime());
		Draw();

		window.GetInput().EndFrame();
	}

	return (int)msg.wParam;
}

void Game::Update(float dt)
{
	if (window.GetInput().IsKeyDown(VK_ESCAPE))
		window.Close();
}

void Game::Draw()
{
}

void Game::CalculateFrameStats()
{
	static int frameCount = 0;
	static float timeElapsed = 0.0f;

	frameCount++;

	if (timer.TotalTime() - timeElapsed >= 1.0f)
	{
		float fps = (float)frameCount;
		float mspf = 1000.0f / fps;

		std::wstring title = L"Game    fps: " + std::to_wstring((int)fps)
			+ L"    mspf: " + std::to_wstring(mspf);
		SetWindowText(window.GetHandle(), title.c_str());

		frameCount = 0;
		timeElapsed += 1.0f;
	}
}

void Game::InitDirect3D()
{
#ifdef _DEBUG
	ComPtr<ID3D12Debug> debug;
	if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug))))
		debug->EnableDebugLayer();
#endif

	ThrowIfFailed(CreateDXGIFactory1(IID_PPV_ARGS(&factory)), "CreateDXGIFactory1 failed");

	HRESULT hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device));
	if (FAILED(hr))
	{
		ComPtr<IDXGIAdapter> warp;
		ThrowIfFailed(factory->EnumWarpAdapter(IID_PPV_ARGS(&warp)), "EnumWarpAdapter failed");
		ThrowIfFailed(D3D12CreateDevice(warp.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)),
			"D3D12CreateDevice failed");
	}

	ThrowIfFailed(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)), "CreateFence failed");

	CreateCommandObjects();
}

void Game::CreateCommandObjects()
{
	D3D12_COMMAND_QUEUE_DESC queueDesc = {};
	queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	ThrowIfFailed(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&commandQueue)),
		"CreateCommandQueue failed");

	ThrowIfFailed(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
		IID_PPV_ARGS(&commandAllocator)), "CreateCommandAllocator failed");

	ThrowIfFailed(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
		commandAllocator.Get(), nullptr, IID_PPV_ARGS(&commandList)), "CreateCommandList failed");

	commandList->Close();
}

void Game::FlushCommandQueue()
{
	currentFence++;
	ThrowIfFailed(commandQueue->Signal(fence.Get(), currentFence), "Signal failed");

	if (fence->GetCompletedValue() < currentFence)
	{
		HANDLE eventHandle = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		ThrowIfFailed(fence->SetEventOnCompletion(currentFence, eventHandle), "SetEventOnCompletion failed");
		WaitForSingleObject(eventHandle, INFINITE);
		CloseHandle(eventHandle);
	}
}