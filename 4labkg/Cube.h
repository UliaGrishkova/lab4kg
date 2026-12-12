#pragma once
#include "Helpers.h"
#include "InputDevice.h"

struct Vertex
{
	DirectX::XMFLOAT3 Pos;
	DirectX::XMFLOAT3 Normal;
	DirectX::XMFLOAT4 Color;
};

struct ObjectConstants
{
	DirectX::XMFLOAT4X4 World;
	DirectX::XMFLOAT4X4 WorldViewProj;
	DirectX::XMFLOAT3 EyePos;
	float Shininess;
	DirectX::XMFLOAT3 LightDir;
	float Ambient;
	DirectX::XMFLOAT3 LightColor;
	float Specular;
};

class Cube
{
public:
	~Cube();

	void Initialize(ID3D12Device* device, ID3D12GraphicsCommandList* cmdList);
	void Update(float dt, InputDevice& input, float aspectRatio);
	void Draw(ID3D12GraphicsCommandList* cmdList);

private:
	void BuildGeometry(ID3D12Device* device, ID3D12GraphicsCommandList* cmdList);
	void BuildConstantBuffer(ID3D12Device* device);
	void BuildRootSignature(ID3D12Device* device);
	void BuildPSO(ID3D12Device* device);

	ComPtr<ID3D12Resource> vertexBuffer;
	ComPtr<ID3D12Resource> indexBuffer;
	ComPtr<ID3D12Resource> vertexUpload;
	ComPtr<ID3D12Resource> indexUpload;
	D3D12_VERTEX_BUFFER_VIEW vbView = {};
	D3D12_INDEX_BUFFER_VIEW ibView = {};
	UINT indexCount = 0;

	ComPtr<ID3D12DescriptorHeap> cbvHeap;
	ComPtr<ID3D12Resource> constantBuffer;
	BYTE* mappedData = nullptr;

	ComPtr<ID3D12RootSignature> rootSignature;
	ComPtr<ID3D12PipelineState> pso;

	float yaw = 0.6f;
	float pitch = 0.45f;
	float radius = 6.0f;
	float angle = 0.0f;
};