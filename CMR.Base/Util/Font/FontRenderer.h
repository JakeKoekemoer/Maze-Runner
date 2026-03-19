#pragma once
#include <d3d12.h>
#include <cstdint>

// FontRenderer renders text using a baked greyscale glyph atlas.
// The atlas is derived from Assets/Fonts/Delius/Delius-Regular.ttf via stb_truetype.
// Call Init() once after the D3D12 device is ready.
// Call DrawText() inside a scene's Render() method.
class FontRenderer {
public:
    // One-time setup: bakes the TTF into a D3D12 texture and creates the text PSO.
    // device     - the D3D12 device
    // cmdList    - an open command list used to schedule the texture upload
    // cmdQueue   - the command queue to flush the upload
    // Returns true on success.
    static bool Init(
        ID3D12Device* device,
        ID3D12GraphicsCommandList* cmdList,
        ID3D12CommandQueue* cmdQueue
    );

    // Releases all D3D12 resources.
    static void Shutdown();

    // Draw a null-terminated ASCII string.
    // x, y       - top-left origin in screen pixels
    // pixelSize  - font height in pixels
    // r, g, b, a - text colour [0.0, 1.0]
    static void DrawText(
        ID3D12GraphicsCommandList* cmdList,
        const char* text,
        float x, float y,
        float pixelSize,
        float r, float g, float b, float a
    );

private:
    static constexpr int ATLAS_WIDTH  = 512;
    static constexpr int ATLAS_HEIGHT = 512;
    static constexpr int FIRST_CHAR   = 32;   // ASCII space
    static constexpr int NUM_CHARS    = 96;   // printable ASCII
    static constexpr float BAKE_SIZE  = 32.0f; // pixels baked at

    static ID3D12Resource*       atlasTexture;
    static ID3D12Resource*       uploadBuffer;
    static ID3D12DescriptorHeap* srvHeap;
    static ID3D12RootSignature*  rootSignature;
    static ID3D12PipelineState*  pso;

    // stbtt_bakedchar stores UV and offset data for each glyph.
    // Defined as raw bytes here to avoid including stb_truetype.h in the header.
    static uint8_t bakedCharData[96 * 20]; // sizeof(stbtt_bakedchar) == 20

    static float screenWidth;
    static float screenHeight;
};
