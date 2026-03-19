#include <d3d12.h>
#include <dxgi1_4.h>
#include "DirectX.h"
#include "../Window/Window.h"
#include "../../Game/SceneManager/SceneManager.h"

#pragma region Fields

ID3D12Debug* DirectX::debugController;

IDXGIFactory4* DirectX::factory;
ID3D12Device* DirectX::device;

D3D12_COMMAND_QUEUE_DESC DirectX::queueDesc = {};
ID3D12CommandQueue* DirectX::commandQueue;

DXGI_SWAP_CHAIN_DESC1 DirectX::swapChainDescription;
IDXGISwapChain1* DirectX::swapChain;

D3D12_DESCRIPTOR_HEAP_DESC DirectX::renderTargetViewHeapDesc = {};
ID3D12DescriptorHeap* DirectX::renderTargetViewHeap;

ID3D12CommandAllocator* DirectX::cmdAllocators[2];
ID3D12GraphicsCommandList* DirectX::cmdList;

ID3D12Fence* DirectX::fence;
UINT64 DirectX::fenceValue;
HANDLE DirectX::fenceEvent;

D3D12_RESOURCE_BARRIER DirectX::barrier = {};
UINT DirectX::renderTargetViewDescriptorSize;

ID3D12Resource* DirectX::renderTargets[2];
UINT64 DirectX::frameFenceValues[2] = { 0, 0 };

#pragma endregion Fields

#pragma region Public Setup Methods

bool DirectX::SetupDebugController() {
	if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController)))) {
		debugController->EnableDebugLayer();
		return true;
	}
	else {
		return false;
	}
}

void DirectX::CreateGPUFactory() {
	IDXGIFactory4* factory;
	CreateDXGIFactory2(0, IID_PPV_ARGS(&factory));
	DirectX::SetGraphicalInterfaceFactory(factory);
}

void DirectX::CreateDrawDevice() {
	D3D12CreateDevice(
		nullptr,                // nullptr = use default adapter. IE: Use default graphics cards
		D3D_FEATURE_LEVEL_12_0, // minimum feature level
		IID_PPV_ARGS(&device)
	);
}

void DirectX::SetupDirectXQueues() {
	DirectX::queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	DirectX::device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&commandQueue));
}

void DirectX::SetupSwapChain() {
	swapChainDescription.BufferCount = 2;        // double buffering
	swapChainDescription.Width = 600;
	swapChainDescription.Height = 600;
	swapChainDescription.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDescription.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDescription.SampleDesc.Count = 1;

	factory->CreateSwapChainForHwnd(
		commandQueue,               // DX12 uses the queue, NOT the device
		Window::GetMainWindowHandle(),
		&swapChainDescription,
		nullptr,
		nullptr,
		&swapChain
	);
}

void DirectX::SetupRenderTargetViewHeap() {

	D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = GetRenderTargetViewHeapDesc();

	rtvHeapDesc.NumDescriptors = 2; // one per back buffer
	rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;

	SetRenderTargetViewHeapDesc(rtvHeapDesc);

	device->CreateDescriptorHeap(&renderTargetViewHeapDesc, IID_PPV_ARGS(&renderTargetViewHeap));
}

void DirectX::SetupRenderTargets() {
	UINT renderTargetViewDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	D3D12_CPU_DESCRIPTOR_HANDLE renderTargetViewHandle = renderTargetViewHeap->GetCPUDescriptorHandleForHeapStart();
	for (UINT i = 0; i < 2; i++) {
		swapChain->GetBuffer(i, IID_PPV_ARGS(&renderTargets[i]));
		device->CreateRenderTargetView(renderTargets[i], nullptr, renderTargetViewHandle);
		renderTargetViewHandle.ptr += renderTargetViewDescriptorSize;
	}
}

void DirectX::SetupCommandAllocatorAndList() {
	for (UINT i = 0; i < 2; i++) {
		device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&cmdAllocators[i]));
	}

	// Create the list using allocator[0] as the initial allocator
	// It doesn't matter which one, it gets reset immediately on first use
	device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, cmdAllocators[0], nullptr, IID_PPV_ARGS(&cmdList));
	cmdList->Close();
}

void DirectX::SetupGPUFence() {
	device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
	fenceValue = 0;
	fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
}

#pragma endregion Public Setup Methods

#pragma region Getters & Setters

void DirectX::SetGraphicalInterfaceFactory(IDXGIFactory4* factory) {
	DirectX::factory = factory;
}

IDXGIFactory4* DirectX::GetGraphicalInterfaceFactory() {
	return DirectX::factory;
}

void DirectX::SetDevice(ID3D12Device* device) {
	DirectX::device = device;
}

ID3D12Device* DirectX::GetDevice() {
	return DirectX::device;
}

ID3D12CommandQueue* DirectX::GetCommandQueue() {
	return DirectX::commandQueue;
}

IDXGISwapChain1* DirectX::GetSwapChain() {
	return DirectX::swapChain;
}

D3D12_DESCRIPTOR_HEAP_DESC DirectX::GetRenderTargetViewHeapDesc() {
	return DirectX::renderTargetViewHeapDesc;
}

void DirectX::SetRenderTargetViewHeapDesc(D3D12_DESCRIPTOR_HEAP_DESC renderTargetViewHeapDesc) {
	DirectX::renderTargetViewHeapDesc = renderTargetViewHeapDesc;
}

ID3D12DescriptorHeap* DirectX::GetRenderTargetViewHeap() {
	return DirectX::renderTargetViewHeap;
}

void DirectX::SetRenderTargetViewHeap(ID3D12DescriptorHeap* renderTargetViewHeap) {
	DirectX::renderTargetViewHeap = renderTargetViewHeap;
}

ID3D12GraphicsCommandList* DirectX::GetCommandList() {
	return cmdList;
}

#pragma endregion Getters & Setters

#pragma region Render Methods

void DirectX::OpenCommandListForSetup() {
	cmdAllocators[0]->Reset();
	cmdList->Reset(cmdAllocators[0], nullptr);
}

void DirectX::RenderFrame() {
	// 1. Figure out which back buffer we're targeting this frame
	UINT frameIndex = ((IDXGISwapChain3*)swapChain)->GetCurrentBackBufferIndex();

	// 2. Wait for THIS slot's previous work to be done
	//    (the GPU may still be processing the last time we used this buffer)
	if (fence->GetCompletedValue() < frameFenceValues[frameIndex]) {
		fence->SetEventOnCompletion(frameFenceValues[frameIndex], fenceEvent);
		WaitForSingleObject(fenceEvent, INFINITE);
	}

	// 3. Reset allocator and command list
	cmdAllocators[frameIndex]->Reset();
	cmdList->Reset(cmdAllocators[frameIndex], nullptr);

	// 4. Transition back buffer: PRESENT → RENDER_TARGET
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	barrier.Transition.pResource = renderTargets[frameIndex];
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	cmdList->ResourceBarrier(1, &barrier);

	// 5. Set viewport and scissor rect (required for rasterization)
	D3D12_VIEWPORT viewport = { 0.0f, 0.0f, (float)swapChainDescription.Width, (float)swapChainDescription.Height, 0.0f, 1.0f };
	D3D12_RECT scissorRect = { 0, 0, (LONG)swapChainDescription.Width, (LONG)swapChainDescription.Height };
	cmdList->RSSetViewports(1, &viewport);
	cmdList->RSSetScissorRects(1, &scissorRect);

	// 6. Set render target and clear it
	UINT rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = renderTargetViewHeap->GetCPUDescriptorHandleForHeapStart();
	rtvHandle.ptr += frameIndex * rtvDescriptorSize;
	cmdList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);
	float clearColor[] = { 0.0f, 0.2f, 0.4f, 1.0f };
	cmdList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);

	SceneManager::Render();

	// 7. Transition back buffer: RENDER_TARGET → PRESENT
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	cmdList->ResourceBarrier(1, &barrier);

	// 8. Close and execute
	cmdList->Close();
	ID3D12CommandList* lists[] = { cmdList };
	commandQueue->ExecuteCommandLists(1, lists);

	// 9. Present
	swapChain->Present(1, 0);

	// 10. Signal the fence with the next value and store it for THIS frame slot
	fenceValue++;
	commandQueue->Signal(fence, fenceValue);
	frameFenceValues[frameIndex] = fenceValue;
}

#pragma endregion Render Methods