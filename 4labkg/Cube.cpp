#include "Cube.h"
#include <vector>
#include <cstdint>
#include <algorithm>

using namespace DirectX;

Cube::~Cube()
{
	if (constantBuffer && mappedData)
		constantBuffer->Unmap(0, nullptr);
}

void Cube::Initialize(ID3D12Device* device, ID3D12GraphicsCommandList* cmdList)
{
	BuildGeometry(device, cmdList);
	BuildConstantBuffer(device);
	BuildRootSignature(device);
	BuildPSO(device);
}

void Cube::BuildGeometry(ID3D12Device* device, ID3D12GraphicsCommandList* cmdList)
{
	struct Face { XMFLOAT3 normal; XMFLOAT3 up; XMFLOAT4 color; };
	Face faces[6] = {
		{ XMFLOAT3(0, 0, -1), XMFLOAT3(0, 1, 0), XMFLOAT4(0.90f, 0.30f, 0.25f, 1) },
		{ XMFLOAT3(0, 0, 1),  XMFLOAT3(0, 1, 0), XMFLOAT4(0.25f, 0.55f, 0.90f, 1) },
		{ XMFLOAT3(-1, 0, 0), XMFLOAT3(0, 1, 0), XMFLOAT4(0.30f, 0.75f, 0.35f, 1) },
		{ XMFLOAT3(1, 0, 0),  XMFLOAT3(0, 1, 0), XMFLOAT4(0.95f, 0.75f, 0.20f, 1) },
		{ XMFLOAT3(0, 1, 0),  XMFLOAT3(0, 0, 1), XMFLOAT4(0.85f, 0.85f, 0.85f, 1) },
		{ XMFLOAT3(0, -1, 0), XMFLOAT3(0, 0, 1), XMFLOAT4(0.65f, 0.35f, 0.80f, 1) },
	};

	std::vector<Vertex> vertices;
	std::vector<uint16_t> indices;

	for (const Face& f : faces)
	{
		XMVECTOR n = XMLoadFloat3(&f.normal);
		XMVECTOR up = XMLoadFloat3(&f.up);
		XMVECTOR right = XMVector3Cross(up, -n);

		XMVECTOR corners[4] = { n - right - up, n - right + up, n + right + up, n + right - up };

		uint16_t start = (uint16_t)vertices.size();
		for (int i = 0; i < 4; i++)
		{
			Vertex v;
			XMStoreFloat3(&v.Pos, corners[i]);
			v.Normal = f.normal;
			v.Color = f.color;
			vertices.push_back(v);
		}

		uint16_t quad[6] = { 0, 1, 2, 0, 2, 3 };
		for (uint16_t q : quad)
			indices.push_back(start + q);
	}

	indexCount = (UINT)indices.size();
	UINT vbSize = (UINT)(vertices.size() * sizeof(Vertex));
	UINT ibSize = (UINT)(indices.size() * sizeof(uint16_t));

	vertexBuffer = CreateDefaultBuffer(device, cmdList, vertices.data(), vbSize, vertexUpload);
	indexBuffer = CreateDefaultBuffer(device, cmdList, indices.data(), ibSize, indexUpload);

	vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vbView.SizeInBytes = vbSize;
	vbView.StrideInBytes = sizeof(Vertex);

	ibView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
	ibView.SizeInBytes = ibSize;
	ibView.Format = DXGI_FORMAT_R16_UINT;
}

void Cube::BuildConstantBuffer(ID3D12Device* device)
{
	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.NumDescriptors = 1;
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
	ThrowIfFailed(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&cbvHeap)), "Create CBV heap failed");

	UINT cbSize = (sizeof(ObjectConstants) + 255) & ~255;

	D3D12_HEAP_PROPERTIES heap = HeapProps(D3D12_HEAP_TYPE_UPLOAD);
	D3D12_RESOURCE_DESC desc = BufferDesc(cbSize);
	ThrowIfFailed(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&constantBuffer)), "Create constant buffer failed");

	ThrowIfFailed(constantBuffer->Map(0, nullptr, (void**)&mappedData), "Map constant buffer failed");

	D3D12_CONSTANT_BUFFER_VIEW_DESC cbvDesc = {};
	cbvDesc.BufferLocation = constantBuffer->GetGPUVirtualAddress();
	cbvDesc.SizeInBytes = cbSize;
	device->CreateConstantBufferView(&cbvDesc, cbvHeap->GetCPUDescriptorHandleForHeapStart());
}

void Cube::BuildRootSignature(ID3D12Device* device)
{
	D3D12_DESCRIPTOR_RANGE range = {};
	range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
	range.NumDescriptors = 1;
	range.BaseShaderRegister = 0;
	range.RegisterSpace = 0;
	range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	D3D12_ROOT_PARAMETER param = {};
	param.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	param.DescriptorTable.NumDescriptorRanges = 1;
	param.DescriptorTable.pDescriptorRanges = &range;
	param.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	D3D12_ROOT_SIGNATURE_DESC desc = {};
	desc.NumParameters = 1;
	desc.pParameters = &param;
	desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

	ComPtr<ID3DBlob> serialized;
	ComPtr<ID3DBlob> errors;
	ThrowIfFailed(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &serialized, &errors),
		"SerializeRootSignature failed");

	ThrowIfFailed(device->CreateRootSignature(0, serialized->GetBufferPointer(), serialized->GetBufferSize(),
		IID_PPV_ARGS(&rootSignature)), "CreateRootSignature failed");
}

void Cube::BuildPSO(ID3D12Device* device)
{
	ComPtr<ID3DBlob> vs = CompileShader(L"Phong.hlsl", "VS", "vs_5_0");
	ComPtr<ID3DBlob> ps = CompileShader(L"Phong.hlsl", "PS", "ps_5_0");

	D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 24, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
	};

	D3D12_RASTERIZER_DESC rast = {};
	rast.FillMode = D3D12_FILL_MODE_SOLID;
	rast.CullMode = D3D12_CULL_MODE_BACK;
	rast.FrontCounterClockwise = FALSE;
	rast.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
	rast.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
	rast.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
	rast.DepthClipEnable = TRUE;

	D3D12_BLEND_DESC blend = {};
	blend.RenderTarget[0].BlendEnable = FALSE;
	blend.RenderTarget[0].SrcBlend = D3D12_BLEND_ONE;
	blend.RenderTarget[0].DestBlend = D3D12_BLEND_ZERO;
	blend.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
	blend.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
	blend.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;
	blend.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
	blend.RenderTarget[0].LogicOp = D3D12_LOGIC_OP_NOOP;
	blend.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

	D3D12_DEPTH_STENCIL_DESC depth = {};
	depth.DepthEnable = TRUE;
	depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
	depth.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
	depth.StencilEnable = FALSE;

	D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
	desc.InputLayout = { inputLayout, _countof(inputLayout) };
	desc.pRootSignature = rootSignature.Get();
	desc.VS = { vs->GetBufferPointer(), vs->GetBufferSize() };
	desc.PS = { ps->GetBufferPointer(), ps->GetBufferSize() };
	desc.RasterizerState = rast;
	desc.BlendState = blend;
	desc.DepthStencilState = depth;
	desc.SampleMask = UINT_MAX;
	desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	desc.NumRenderTargets = 1;
	desc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
	desc.SampleDesc.Count = 1;

	ThrowIfFailed(device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pso)), "CreateGraphicsPipelineState failed");
}

void Cube::Update(float dt, InputDevice& input, float aspectRatio)
{
	if (input.LeftButton)
	{
		yaw -= input.MouseOffsetX * 0.005f;
		pitch += input.MouseOffsetY * 0.005f;
	}
	if (pitch > 1.5f) pitch = 1.5f;
	if (pitch < -1.5f) pitch = -1.5f;

	radius -= input.WheelDelta * 0.5f;
	if (radius < 3.0f) radius = 3.0f;
	if (radius > 20.0f) radius = 20.0f;

	angle += 0.5f * dt;

	XMVECTOR eye = XMVectorSet(
		radius * cosf(pitch) * sinf(yaw),
		radius * sinf(pitch),
		-radius * cosf(pitch) * cosf(yaw),
		1.0f);

	XMMATRIX world = XMMatrixRotationY(angle) * XMMatrixRotationX(angle * 0.4f);
	XMMATRIX view = XMMatrixLookAtLH(eye, XMVectorZero(), XMVectorSet(0, 1, 0, 0));
	XMMATRIX proj = XMMatrixPerspectiveFovLH(XM_PIDIV4, aspectRatio, 0.1f, 100.0f);

	ObjectConstants c;
	XMStoreFloat4x4(&c.World, XMMatrixTranspose(world));
	XMStoreFloat4x4(&c.WorldViewProj, XMMatrixTranspose(world * view * proj));
	XMStoreFloat3(&c.EyePos, eye);
	XMStoreFloat3(&c.LightDir, XMVector3Normalize(XMVectorSet(-0.4f, -1.0f, 0.7f, 0.0f)));
	c.LightColor = XMFLOAT3(1.0f, 1.0f, 1.0f);
	c.Ambient = 0.15f;
	c.Specular = 0.6f;
	c.Shininess = 32.0f;

	memcpy(mappedData, &c, sizeof(ObjectConstants));
}

void Cube::Draw(ID3D12GraphicsCommandList* cmdList)
{
	cmdList->SetPipelineState(pso.Get());
	cmdList->SetGraphicsRootSignature(rootSignature.Get());

	ID3D12DescriptorHeap* heaps[] = { cbvHeap.Get() };
	cmdList->SetDescriptorHeaps(1, heaps);
	cmdList->SetGraphicsRootDescriptorTable(0, cbvHeap->GetGPUDescriptorHandleForHeapStart());

	cmdList->IASetVertexBuffers(0, 1, &vbView);
	cmdList->IASetIndexBuffer(&ibView);
	cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	cmdList->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);
}