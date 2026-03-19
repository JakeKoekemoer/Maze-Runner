#pragma once
#include <d3d12.h>
#include <cstdint>

// QuadRenderer draws axis-aligned solid-colour 2D rectangles.
// Coordinates are in screen pixels; conversion to NDC is done internally.
// Call Init() once after the D3D12 device is created.
// Call DrawQuad() inside a scene's Render() method (between BeginFrame/EndFrame handled by DirectX).
class QuadRenderer {
public:
    // One-time setup: creates the root signature and PSO from the compiled Quad shaders.
    static bool Init(ID3D12Device* device);

    // Releases all D3D12 resources.
    static void Shutdown();

    // Draw a filled rectangle.
    // x, y        - top-left corner in screen pixels (origin top-left)
    // width, height - dimensions in pixels
    // r, g, b, a  - colour components [0.0, 1.0]
    static void DrawQuad(
        ID3D12GraphicsCommandList* cmdList,
        float x, float y, float width, float height,
        float r, float g, float b, float a
    );

private:
    static ID3D12RootSignature* rootSignature;
    static ID3D12PipelineState* pso;

    // Swap-chain dimensions; used to convert pixels to NDC.
    static float screenWidth;
    static float screenHeight;
};
