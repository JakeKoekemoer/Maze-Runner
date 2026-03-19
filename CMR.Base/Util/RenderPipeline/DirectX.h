#pragma once
#include <d3d12.h>
#include <dxgi1_4.h>

class DirectX {
	private:
		static ID3D12Debug* debugController;
		static IDXGIFactory4* factory; // This is what speaks to the GPU.
		static ID3D12Device* device; // This is the actual GPU

		static D3D12_COMMAND_QUEUE_DESC queueDesc;
		static ID3D12CommandQueue* commandQueue;

		static DXGI_SWAP_CHAIN_DESC1 swapChainDescription;
		static IDXGISwapChain1* swapChain;

		static D3D12_DESCRIPTOR_HEAP_DESC renderTargetViewHeapDesc;
		static ID3D12DescriptorHeap* renderTargetViewHeap;

		static ID3D12CommandAllocator* cmdAllocators[2];
		static ID3D12GraphicsCommandList* cmdList;

		static ID3D12Fence* fence;
		static UINT64 fenceValue;
		static HANDLE fenceEvent;

		static D3D12_RESOURCE_BARRIER barrier;
		static UINT renderTargetViewDescriptorSize;

		static ID3D12Resource* renderTargets[2];
		static UINT64 frameFenceValues[2];

	public:
		static bool SetupDebugController();
		static void CreateGPUFactory();
		static void CreateDrawDevice();
		static void SetupDirectXQueues();
		static void SetupSwapChain();
		static void SetupRenderTargetViewHeap();
		static void SetupRenderTargets();
		static void SetupCommandAllocatorAndList();
		static void SetupGPUFence();

		static void RenderFrame();

		// Opens the command list using allocator[0] for a one-off GPU upload.
		// FontRenderer::Init() and similar startup operations use this to
		// schedule resource uploads; they are responsible for closing,
		// executing, and flushing the list themselves.
		static void OpenCommandListForSetup();

		static void SetGraphicalInterfaceFactory(IDXGIFactory4* factory);
		static IDXGIFactory4* GetGraphicalInterfaceFactory();

		static void SetDevice(ID3D12Device* device);
		static ID3D12Device* GetDevice();

		static ID3D12CommandQueue* GetCommandQueue();
		static IDXGISwapChain1* GetSwapChain();

		static D3D12_DESCRIPTOR_HEAP_DESC GetRenderTargetViewHeapDesc();
		static void SetRenderTargetViewHeapDesc(D3D12_DESCRIPTOR_HEAP_DESC renderTargetViewHeapDesc);

		static ID3D12DescriptorHeap* GetRenderTargetViewHeap();
		static void SetRenderTargetViewHeap(ID3D12DescriptorHeap* renderTargetViewHeap);

		static ID3D12GraphicsCommandList* GetCommandList();
};