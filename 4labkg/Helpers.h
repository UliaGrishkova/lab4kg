#pragma once
#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <wrl.h>
#include <string>
#include <cstring>
#include <stdexcept>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

using Microsoft::WRL::ComPtr;

inline void ThrowIfFailed(HRESULT hr, const char* what)
{
	if (FAILED(hr))
		throw std::runtime_error(what);
}

inline D3D12_RESOURCE_BARRIER Transition(ID3D12Resource* res, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
{
	D3D12_RESOURCE_BARRIER b = {};
	b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	b.Transition.pResource = res;
	b.Transition.StateBefore = before;
	b.Transition.StateAfter = after;
	b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	return b;
}

inline D3D12_HEAP_PROPERTIES HeapProps(D3D12_HEAP_TYPE type)
{
	D3D12_HEAP_PROPERTIES p = {};
	p.Type = type;
	p.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
	p.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
	p.CreationNodeMask = 1;
	p.VisibleNodeMask = 1;
	return p;
}

inline D3D12_RESOURCE_DESC BufferDesc(UINT64 size)
{
	D3D12_RESOURCE_DESC d = {};
	d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	d.Width = size;
	d.Height = 1;
	d.DepthOrArraySize = 1;
	d.MipLevels = 1;
	d.Format = DXGI_FORMAT_UNKNOWN;
	d.SampleDesc.Count = 1;
	d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	return d;
}

inline ComPtr<ID3D12Resource> CreateDefaultBuffer(ID3D12Device* device, ID3D12GraphicsCommandList* cmdList,
	const void* data, UINT64 size, ComPtr<ID3D12Resource>& uploadBuffer)
{
	ComPtr<ID3D12Resource> buffer;
	D3D12_HEAP_PROPERTIES defaultHeap = HeapProps(D3D12_HEAP_TYPE_DEFAULT);
	D3D12_HEAP_PROPERTIES uploadHeap = HeapProps(D3D12_HEAP_TYPE_UPLOAD);
	D3D12_RESOURCE_DESC desc = BufferDesc(size);

	ThrowIfFailed(device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer)), "Create default buffer failed");
	ThrowIfFailed(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&uploadBuffer)), "Create upload buffer failed");

	void* mapped = nullptr;
	ThrowIfFailed(uploadBuffer->Map(0, nullptr, &mapped), "Map failed");
	memcpy(mapped, data, (size_t)size);
	uploadBuffer->Unmap(0, nullptr);

	D3D12_RESOURCE_BARRIER toCopy = Transition(buffer.Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_COPY_DEST);
	cmdList->ResourceBarrier(1, &toCopy);
	cmdList->CopyBufferRegion(buffer.Get(), 0, uploadBuffer.Get(), 0, size);
	D3D12_RESOURCE_BARRIER toRead = Transition(buffer.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_GENERIC_READ);
	cmdList->ResourceBarrier(1, &toRead);

	return buffer;
}

inline ComPtr<ID3DBlob> CompileShader(const wchar_t* file, const char* entry, const char* target)
{
	UINT flags = 0;
#ifdef _DEBUG
	flags = D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

	ComPtr<ID3DBlob> code;
	ComPtr<ID3DBlob> errors;
	HRESULT hr = D3DCompileFromFile(file, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
		entry, target, flags, 0, &code, &errors);

	if (FAILED(hr))
	{
		std::string msg = "Shader compile error: ";
		msg += entry;
		if (errors)
			msg += std::string("\n") + (char*)errors->GetBufferPointer();
		else
			msg += "\nPhong.hlsl not found";
		throw std::runtime_error(msg);
	}
	return code;
}