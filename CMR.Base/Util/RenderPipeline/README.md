# DirectX Pipeline

## Overview

The DirectX pipeline initialises Direct3D 12 and owns the render loop. It sits between the OS window and the scene system. Every frame it prepares the GPU, hands control to the active scene to record draw calls, then submits and presents.

---

## Initialisation Sequence

All setup methods must be called in this exact order from `AttachDirectX()` in `MazeMain.cpp`. Each step depends on the one before it.

```
SetupDebugController()          // enables the D3D12 validation/debug layer
CreateGPUFactory()              // creates IDXGIFactory4 - the entry point for GPU enumeration
CreateDrawDevice()              // creates ID3D12Device - the logical representation of the GPU
SetupDirectXQueues()            // creates the command queue - the GPU's inbox for work
SetupSwapChain()                // binds the swap chain to the window and command queue
SetupRenderTargetViewHeap()     // allocates descriptor heap slots for the two back buffers
SetupRenderTargets()            // retrieves the back buffer textures and creates their RTVs
SetupCommandAllocatorAndList()  // creates one command allocator per frame slot + one command list
SetupGPUFence()                 // creates the fence and event used for CPU/GPU synchronisation
```

---

## Key Concepts

### Device (`ID3D12Device`)
The logical GPU. You use it to create almost every other DirectX object. It does not submit work - it only creates things.

### Command Queue (`ID3D12CommandQueue`)
The GPU's work inbox. You submit a filled command list to the queue and the GPU executes it. The swap chain also binds to the queue, not the device.

### Swap Chain
Double-buffered. At any time one buffer is being displayed on screen (front buffer) and one is being drawn into (back buffer). `Present()` flips them. `BufferCount = 2` means there are always exactly two.

### Descriptor Heap (RTV Heap)
A block of GPU memory that holds descriptors - small structures that describe how a resource should be used. The RTV heap holds one render target view descriptor per back buffer (2 total). Descriptors are accessed by offsetting into the heap by `GetDescriptorHandleIncrementSize()` - this size varies per GPU, which is why it cannot be hardcoded.

### Command Allocators
Memory pools that store recorded GPU commands. One allocator per frame slot (2 total). An allocator **cannot be reset while the GPU is still executing commands recorded from it**. The fence ensures we never reset an allocator too early.

### Command List (`ID3D12GraphicsCommandList`)
The recording buffer. You open it, record commands (barriers, clears, draw calls), close it, then submit it to the queue. There is one command list shared across both frame slots. It is reset at the start of each frame with the allocator belonging to that frame's slot.

### Fence
The CPU/GPU synchronisation primitive. After submitting a frame, the CPU signals the fence with a value. On the next time that frame slot is used, the CPU checks if the GPU has completed past that value before resetting the allocator.

### Resource Barrier
An explicit instruction that tells the GPU a texture is changing how it is being used. The back buffer must transition from `PRESENT` state to `RENDER_TARGET` state before you can draw into it, and back to `PRESENT` before you can display it.

---

## The Render Loop

`RenderFrame()` is called every iteration of `MainLoop()`. It follows this sequence:

```
1.  GetCurrentBackBufferIndex()          determine which back buffer slot is active
2.  Fence wait                           ensure the GPU finished the last time we used this slot
3.  Reset cmdAllocators[frameIndex]      reclaim the allocator's memory
4.  Reset cmdList                        open the command list for recording
5.  ResourceBarrier PRESENT → RT         tell GPU this buffer is now a render target
6.  RSSetViewports                       set the rasterisation viewport (full window)
7.  RSSetScissorRects                    set the scissor clipping rect (full window)
8.  OMSetRenderTargets                   tell GPU where to draw
9.  ClearRenderTargetView                fill the buffer with the background colour
10. SceneManager::Render()               active scene records its draw calls here
11. ResourceBarrier RT → PRESENT         tell GPU this buffer is ready to display
12. Close cmdList                        stop recording
13. ExecuteCommandLists                  submit to the GPU queue
14. Present                              flip buffers - show this frame on screen
15. Signal fence                         mark this slot's work as submitted
```

---

## Frame Fence Values

Each frame slot tracks its own fence value independently via `frameFenceValues[2]`. This prevents unnecessary stalling.

| Frame | Slot | Wait for | Signal |
|---|---|---|---|
| 1 | 0 | `frameFenceValues[0]` = 0 → no wait | Signals 1, stores in `[0]` |
| 2 | 1 | `frameFenceValues[1]` = 0 → no wait | Signals 2, stores in `[1]` |
| 3 | 0 | Checks if GPU finished value stored in `[0]` | Signals 3, stores in `[0]` |
| 4 | 1 | Checks if GPU finished value stored in `[1]` | Signals 4, stores in `[1]` |

The CPU only ever waits for the specific slot it is about to reuse, not for the most recently submitted frame.

---

## Accessing the Command List From a Scene

Scenes record draw calls by retrieving the command list via:

```cpp
ID3D12GraphicsCommandList* cmdList = DirectX::GetCommandList();
```

The command list is already open and already has a render target set when `SceneManager::Render()` is called. Scenes must **not** open, close, or reset the command list themselves - that is owned entirely by `RenderFrame()`.

---

## Public API

| Method | Description |
|---|---|
| `SetupDebugController()` | Enables the D3D12 debug/validation layer. Returns false if unavailable. |
| `CreateGPUFactory()` | Creates the DXGI factory. |
| `CreateDrawDevice()` | Creates the D3D12 device using the default adapter. |
| `SetupDirectXQueues()` | Creates the direct command queue. |
| `SetupSwapChain()` | Creates the swap chain bound to the main window. |
| `SetupRenderTargetViewHeap()` | Creates the RTV descriptor heap with 2 slots. |
| `SetupRenderTargets()` | Retrieves back buffers from the swap chain and creates their RTVs. |
| `SetupCommandAllocatorAndList()` | Creates 2 command allocators and 1 command list. |
| `SetupGPUFence()` | Creates the fence and Windows event for synchronisation. |
| `RenderFrame()` | Executes one full frame. Called every iteration of the main loop. |
| `OpenCommandListForSetup()` | Resets allocator[0] and opens the command list for a one-off GPU upload. Used by renderer init code (e.g. `FontRenderer::Init()`) during startup to schedule texture uploads before the main loop begins. |
| `GetCommandList()` | Returns the active command list. Used by scenes during `Render()`. |
| `GetDevice()` | Returns the D3D12 device. Used when creating GPU resources. |
| `GetCommandQueue()` | Returns the command queue. |
| `GetSwapChain()` | Returns the swap chain. |
| `GetRenderTargetViewHeap()` | Returns the RTV descriptor heap. |
