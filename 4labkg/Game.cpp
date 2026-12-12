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
	OnResize();

	ThrowIfFailed(commandList->Reset(commandAllocator.Get(), nullptr), "CommandList Reset failed");
	cube.Initialize(device.Get(), commandList.Get());
	ThrowIfFailed(commandList->Close(), "CommandList Close failed");

	ID3D12CommandList* lists[] = { commandList.Get() };
	commandQueue->ExecuteCommandLists(1, lists);
	FlushCommandQueue();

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

		if (window.WasResized())
		{
			clientWidth = window.GetWidth();
			clientHeight = window.GetHeight();
			if (clientWidth > 0 && clientHeight > 0)
				OnResize();
		}

		if (clientWidth == 0 || clientHeight == 0)
		{
			Sleep(100);
			continue;
		}

		timer.Tick();
		CalculateFrameStats();
		Update(timer.DeltaTime());
		if (!window.IsExitRequested())
			Draw();

		window.GetInput().EndFrame();
	}

	return (int)msg.wParam;
}

void Game::Update(float dt)
{
	if (window.GetInput().IsKeyDown(VK_ESCAPE))
	{
		window.Close();
		return;
	}

	cube.Update(dt, window.GetInput(), (float)clientWidth / (float)clientHeight);
}

void Game::Draw()
{
	ThrowIfFailed(commandAllocator->Reset(), "Allocator Reset failed");
	ThrowIfFailed(commandList->Reset(commandAllocator.Get(), nullptr), "CommandList Reset failed");

	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissorRect);

	D3D12_RESOURCE_BARRIER toRender = Transition(CurrentBackBuffer(),
		D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &toRender);

	const float clearColor[] = { 0.39f, 0.58f, 0.93f, 1.0f };
	commandList->ClearRenderTargetView(CurrentBackBufferView(), clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(DepthStencilView(),
		D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0, 0, nullptr);

	D3D12_CPU_DESCRIPTOR_HANDLE rtv = CurrentBackBufferView();
	D3D12_CPU_DESCRIPTOR_HANDLE dsv = DepthStencilView();
	commandList->OMSetRenderTargets(1, &rtv, TRUE, &dsv);

	cube.Draw(commandList.Get());

	D3D12_RESOURCE_BARRIER toPresent = Transition(CurrentBackBuffer(),
		D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &toPresent);

	ThrowIfFailed(commandList->Close(), "CommandList Close failed");
	ID3D12CommandList* lists[] = { commandList.Get() };
	commandQueue->ExecuteCommandLists(1, lists);

	ThrowIfFailed(swapChain->Present(1, 0), "Present failed");
	currBackBuffer = (currBackBuffer + 1) % SwapChainBufferCount;

	FlushCommandQueue();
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

	rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

	CreateCommandObjects();
	CreateSwapChain();
	CreateDescriptorHeaps();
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

void Game::CreateSwapChain()
{
	DXGI_SWAP_CHAIN_DESC sd = {};
	sd.BufferDesc.Width = clientWidth;
	sd.BufferDesc.Height = clientHeight;
	sd.BufferDesc.RefreshRate.Numerator = 60;
	sd.BufferDesc.RefreshRate.Denominator = 1;
	sd.BufferDesc.Format = BackBufferFormat;
	sd.SampleDesc.Count = 1;
	sd.SampleDesc.Quality = 0;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.BufferCount = SwapChainBufferCount;
	sd.OutputWindow = window.GetHandle();
	sd.Windowed = TRUE;
	sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

	ThrowIfFailed(factory->CreateSwapChain(commandQueue.Get(), &sd, &swapChain), "CreateSwapChain failed");
}

void Game::CreateDescriptorHeaps()
{
	D3D12_DESCRIPTOR_HEAP_DESC rtvDesc = {};
	rtvDesc.NumDescriptors = SwapChainBufferCount;
	rtvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	ThrowIfFailed(device->CreateDescriptorHeap(&rtvDesc, IID_PPV_ARGS(&rtvHeap)), "Create RTV heap failed");

	D3D12_DESCRIPTOR_HEAP_DESC dsvDesc = {};
	dsvDesc.NumDescriptors = 1;
	dsvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
	ThrowIfFailed(device->CreateDescriptorHeap(&dsvDesc, IID_PPV_ARGS(&dsvHeap)), "Create DSV heap failed");
}

ID3D12Resource* Game::CurrentBackBuffer() const
{
	return swapChainBuffers[currBackBuffer].Get();
}

D3D12_CPU_DESCRIPTOR_HANDLE Game::CurrentBackBufferView() const
{
	D3D12_CPU_DESCRIPTOR_HANDLE handle = rtvHeap->GetCPUDescriptorHandleForHeapStart();
	handle.ptr += (SIZE_T)currBackBuffer * rtvDescriptorSize;
	return handle;
}

D3D12_CPU_DESCRIPTOR_HANDLE Game::DepthStencilView() const
{
	return dsvHeap->GetCPUDescriptorHandleForHeapStart();
}

void Game::OnResize()
{
	FlushCommandQueue();

	for (int i = 0; i < SwapChainBufferCount; i++)
		swapChainBuffers[i].Reset();
	depthStencilBuffer.Reset();

	ThrowIfFailed(swapChain->ResizeBuffers(SwapChainBufferCount, clientWidth, clientHeight,
		BackBufferFormat, DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH), "ResizeBuffers failed");
	currBackBuffer = 0;

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = rtvHeap->GetCPUDescriptorHandleForHeapStart();
	for (int i = 0; i < SwapChainBufferCount; i++)
	{
		ThrowIfFailed(swapChain->GetBuffer(i, IID_PPV_ARGS(&swapChainBuffers[i])), "GetBuffer failed");
		device->CreateRenderTargetView(swapChainBuffers[i].Get(), nullptr, rtvHandle);
		rtvHandle.ptr += rtvDescriptorSize;
	}

	D3D12_RESOURCE_DESC depthDesc = {};
	depthDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	depthDesc.Width = clientWidth;
	depthDesc.Height = clientHeight;
	depthDesc.DepthOrArraySize = 1;
	depthDesc.MipLevels = 1;
	depthDesc.Format = DepthStencilFormat;
	depthDesc.SampleDesc.Count = 1;
	depthDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	depthDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

	D3D12_CLEAR_VALUE clearValue = {};
	clearValue.Format = DepthStencilFormat;
	clearValue.DepthStencil.Depth = 1.0f;
	clearValue.DepthStencil.Stencil = 0;

	D3D12_HEAP_PROPERTIES heapProps = HeapProps(D3D12_HEAP_TYPE_DEFAULT);

	ThrowIfFailed(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &depthDesc,
		D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue, IID_PPV_ARGS(&depthStencilBuffer)),
		"Create depth buffer failed");

	device->CreateDepthStencilView(depthStencilBuffer.Get(), nullptr, DepthStencilView());

	viewport.TopLeftX = 0.0f;
	viewport.TopLeftY = 0.0f;
	viewport.Width = (float)clientWidth;
	viewport.Height = (float)clientHeight;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;

	scissorRect = { 0, 0, clientWidth, clientHeight };
}