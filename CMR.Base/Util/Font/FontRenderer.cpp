#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#include "FontRenderer.h"
#include <d3dcompiler.h>
#include <fstream>
#include <vector>
#include <cstring>

#pragma comment(lib, "d3dcompiler.lib")

#pragma region Static Field Definitions

ID3D12Resource*       FontRenderer::atlasTexture  = nullptr;
ID3D12Resource*       FontRenderer::uploadBuffer  = nullptr;
ID3D12DescriptorHeap* FontRenderer::srvHeap       = nullptr;
ID3D12RootSignature*  FontRenderer::rootSignature  = nullptr;
ID3D12PipelineState*  FontRenderer::pso            = nullptr;
uint8_t               FontRenderer::bakedCharData[96 * 20] = {};
float                 FontRenderer::screenWidth    = 600.0f;
float                 FontRenderer::screenHeight   = 600.0f;

#pragma endregion Static Field Definitions

#pragma region Private Helpers

static ID3DBlob* LoadBlob(const wchar_t* path) {
    ID3DBlob* blob = nullptr;
    D3DReadFileToBlob(path, &blob);
    return blob;
}

// Read entire file into a byte vector.
static std::vector<uint8_t> ReadFile(const char* path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) return {};
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<uint8_t> buf(static_cast<size_t>(size));
    file.read(reinterpret_cast<char*>(buf.data()), size);
    return buf;
}

#pragma endregion Private Helpers

#pragma region Public Methods

bool FontRenderer::Init(
    ID3D12Device* device,
    ID3D12GraphicsCommandList* cmdList,
    ID3D12CommandQueue* cmdQueue
) {
    // --- Bake the font atlas using stb_truetype ---
    auto ttfData = ReadFile("Assets/Fonts/Delius/Delius-Regular.ttf");
    if (ttfData.empty()) return false;

    std::vector<uint8_t> atlasBitmap(ATLAS_WIDTH * ATLAS_HEIGHT, 0);
    stbtt_bakedchar* charData = reinterpret_cast<stbtt_bakedchar*>(bakedCharData);

    int result = stbtt_BakeFontBitmap(
        ttfData.data(), 0,
        BAKE_SIZE,
        atlasBitmap.data(), ATLAS_WIDTH, ATLAS_HEIGHT,
        FIRST_CHAR, NUM_CHARS,
        charData
    );
    if (result <= 0) return false;

    // --- Upload the greyscale bitmap to a D3D12 R8_UNORM texture ---
    D3D12_RESOURCE_DESC texDesc = {};
    texDesc.Dimension          = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    texDesc.Width              = ATLAS_WIDTH;
    texDesc.Height             = ATLAS_HEIGHT;
    texDesc.DepthOrArraySize   = 1;
    texDesc.MipLevels          = 1;
    texDesc.Format             = DXGI_FORMAT_R8_UNORM;
    texDesc.SampleDesc.Count   = 1;
    texDesc.Layout             = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    texDesc.Flags              = D3D12_RESOURCE_FLAG_NONE;

    D3D12_HEAP_PROPERTIES defaultHeap = {};
    defaultHeap.Type = D3D12_HEAP_TYPE_DEFAULT;

    HRESULT hr = device->CreateCommittedResource(
        &defaultHeap, D3D12_HEAP_FLAG_NONE,
        &texDesc, D3D12_RESOURCE_STATE_COPY_DEST,
        nullptr, IID_PPV_ARGS(&atlasTexture)
    );
    if (FAILED(hr)) return false;

    // Upload heap buffer
    UINT64 uploadSize = 0;
    device->GetCopyableFootprints(&texDesc, 0, 1, 0, nullptr, nullptr, nullptr, &uploadSize);

    D3D12_RESOURCE_DESC uploadDesc = {};
    uploadDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    uploadDesc.Width     = uploadSize;
    uploadDesc.Height    = 1;
    uploadDesc.DepthOrArraySize = 1;
    uploadDesc.MipLevels = 1;
    uploadDesc.Format    = DXGI_FORMAT_UNKNOWN;
    uploadDesc.SampleDesc.Count = 1;
    uploadDesc.Layout    = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    D3D12_HEAP_PROPERTIES uploadHeap = {};
    uploadHeap.Type = D3D12_HEAP_TYPE_UPLOAD;

    hr = device->CreateCommittedResource(
        &uploadHeap, D3D12_HEAP_FLAG_NONE,
        &uploadDesc, D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr, IID_PPV_ARGS(&uploadBuffer)
    );
    if (FAILED(hr)) return false;

    // Map and copy bitmap rows
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {};
    UINT   numRows    = 0;
    UINT64 rowSize    = 0;
    UINT64 totalBytes = 0;
    device->GetCopyableFootprints(&texDesc, 0, 1, 0, &footprint, &numRows, &rowSize, &totalBytes);

    void* mapped = nullptr;
    uploadBuffer->Map(0, nullptr, &mapped);
    for (UINT row = 0; row < numRows; row++) {
        uint8_t* dest = static_cast<uint8_t*>(mapped) + row * footprint.Footprint.RowPitch;
        const uint8_t* src = atlasBitmap.data() + row * ATLAS_WIDTH;
        memcpy(dest, src, ATLAS_WIDTH);
    }
    uploadBuffer->Unmap(0, nullptr);

    // Schedule copy on the command list
    D3D12_TEXTURE_COPY_LOCATION destLoc = {};
    destLoc.pResource        = atlasTexture;
    destLoc.Type             = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    destLoc.SubresourceIndex = 0;

    D3D12_TEXTURE_COPY_LOCATION srcLoc = {};
    srcLoc.pResource       = uploadBuffer;
    srcLoc.Type            = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    srcLoc.PlacedFootprint = footprint;

    cmdList->CopyTextureRegion(&destLoc, 0, 0, 0, &srcLoc, nullptr);

    // Transition to shader resource
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type  = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource   = atlasTexture;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter  = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    cmdList->ResourceBarrier(1, &barrier);

    // Close, execute, and flush so the upload is complete before rendering
    cmdList->Close();
    ID3D12CommandList* lists[] = { cmdList };
    cmdQueue->ExecuteCommandLists(1, lists);

    // Simple CPU-side flush via a temporary fence
    ID3D12Fence* flushFence = nullptr;
    device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&flushFence));
    HANDLE flushEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    cmdQueue->Signal(flushFence, 1);
    flushFence->SetEventOnCompletion(1, flushEvent);
    WaitForSingleObject(flushEvent, INFINITE);
    CloseHandle(flushEvent);
    flushFence->Release();

    // --- SRV descriptor heap (one entry for the atlas) ---
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = 1;
    heapDesc.Type           = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.Flags          = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    hr = device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&srvHeap));
    if (FAILED(hr)) return false;

    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format                    = DXGI_FORMAT_R8_UNORM;
    srvDesc.ViewDimension             = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Shader4ComponentMapping   = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDesc.Texture2D.MipLevels       = 1;
    device->CreateShaderResourceView(atlasTexture, &srvDesc, srvHeap->GetCPUDescriptorHandleForHeapStart());

    // --- Root signature ---
    // Param 0: root constants (b0) — 10 floats: ndcPos, ndcSize, color, uvMin, uvMax
    // Param 1: descriptor table for t0 (the atlas SRV)
    D3D12_ROOT_PARAMETER params[2] = {};

    params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    params[0].Constants.ShaderRegister = 0;
    params[0].Constants.Num32BitValues = 12; // float2+float2+float4+float2+float2
    params[0].ShaderVisibility         = D3D12_SHADER_VISIBILITY_ALL;

    D3D12_DESCRIPTOR_RANGE srvRange = {};
    srvRange.RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    srvRange.NumDescriptors                    = 1;
    srvRange.BaseShaderRegister                = 0;
    srvRange.RegisterSpace                     = 0;
    srvRange.OffsetInDescriptorsFromTableStart = 0;

    params[1].ParameterType                       = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[1].DescriptorTable.NumDescriptorRanges = 1;
    params[1].DescriptorTable.pDescriptorRanges   = &srvRange;
    params[1].ShaderVisibility                    = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_STATIC_SAMPLER_DESC sampler = {};
    sampler.Filter         = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU       = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sampler.AddressV       = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sampler.AddressW       = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sampler.ShaderRegister = 0;
    sampler.RegisterSpace  = 0;
    sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_ROOT_SIGNATURE_DESC rsDesc = {};
    rsDesc.NumParameters     = 2;
    rsDesc.pParameters       = params;
    rsDesc.NumStaticSamplers = 1;
    rsDesc.pStaticSamplers   = &sampler;
    rsDesc.Flags             = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    ID3DBlob* rsBlob  = nullptr;
    ID3DBlob* errBlob = nullptr;
    hr = D3D12SerializeRootSignature(&rsDesc, D3D_ROOT_SIGNATURE_VERSION_1, &rsBlob, &errBlob);
    if (FAILED(hr)) return false;
    hr = device->CreateRootSignature(0, rsBlob->GetBufferPointer(), rsBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature));
    rsBlob->Release();
    if (FAILED(hr)) return false;

    // --- PSO ---
    ID3DBlob* vs = LoadBlob(L"Text_vs.cso");
    ID3DBlob* ps = LoadBlob(L"Text_ps.cso");
    if (!vs || !ps) return false;

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.pRootSignature        = rootSignature;
    psoDesc.VS                    = { vs->GetBufferPointer(), vs->GetBufferSize() };
    psoDesc.PS                    = { ps->GetBufferPointer(), ps->GetBufferSize() };
    psoDesc.InputLayout           = { nullptr, 0 };
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

    D3D12_RENDER_TARGET_BLEND_DESC blendDesc = {};
    blendDesc.BlendEnable           = TRUE;
    blendDesc.SrcBlend              = D3D12_BLEND_SRC_ALPHA;
    blendDesc.DestBlend             = D3D12_BLEND_INV_SRC_ALPHA;
    blendDesc.BlendOp               = D3D12_BLEND_OP_ADD;
    blendDesc.SrcBlendAlpha         = D3D12_BLEND_ONE;
    blendDesc.DestBlendAlpha        = D3D12_BLEND_ZERO;
    blendDesc.BlendOpAlpha          = D3D12_BLEND_OP_ADD;
    blendDesc.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    psoDesc.BlendState.RenderTarget[0] = blendDesc;

    psoDesc.SampleMask                        = UINT_MAX;
    psoDesc.RasterizerState.FillMode          = D3D12_FILL_MODE_SOLID;
    psoDesc.RasterizerState.CullMode          = D3D12_CULL_MODE_NONE;
    psoDesc.DepthStencilState.DepthEnable     = FALSE;
    psoDesc.DepthStencilState.StencilEnable   = FALSE;
    psoDesc.NumRenderTargets                  = 1;
    psoDesc.RTVFormats[0]                     = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.SampleDesc.Count                  = 1;

    hr = device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso));
    vs->Release();
    ps->Release();

    return SUCCEEDED(hr);
}

void FontRenderer::Shutdown() {
    if (pso)           { pso->Release();           pso           = nullptr; }
    if (rootSignature) { rootSignature->Release();  rootSignature = nullptr; }
    if (srvHeap)       { srvHeap->Release();        srvHeap       = nullptr; }
    if (atlasTexture)  { atlasTexture->Release();   atlasTexture  = nullptr; }
    if (uploadBuffer)  { uploadBuffer->Release();   uploadBuffer  = nullptr; }
}

void FontRenderer::DrawText(
    ID3D12GraphicsCommandList* cmdList,
    const char* text,
    float x, float y,
    float pixelSize,
    float r, float g, float b, float a
) {
    if (!pso || !rootSignature || !srvHeap) return;

    const stbtt_bakedchar* charData = reinterpret_cast<const stbtt_bakedchar*>(bakedCharData);
    float scale = pixelSize / BAKE_SIZE;

    cmdList->SetPipelineState(pso);
    cmdList->SetGraphicsRootSignature(rootSignature);
    cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    ID3D12DescriptorHeap* heaps[] = { srvHeap };
    cmdList->SetDescriptorHeaps(1, heaps);
    cmdList->SetGraphicsRootDescriptorTable(1, srvHeap->GetGPUDescriptorHandleForHeapStart());

    float cursorX = x;

    for (const char* c = text; *c; ++c) {
        int idx = (int)(*c) - FIRST_CHAR;
        if (idx < 0 || idx >= NUM_CHARS) {
            cursorX += pixelSize * 0.3f;
            continue;
        }

        const stbtt_bakedchar& ch = charData[idx];

        float gx = cursorX + ch.xoff * scale;
        float gy = y + ch.yoff * scale;
        float gw = (ch.x1 - ch.x0) * scale;
        float gh = (ch.y1 - ch.y0) * scale;

        float ndcX =  (gx / screenWidth)  * 2.0f - 1.0f;
        float ndcY = -(gy / screenHeight) * 2.0f + 1.0f;
        float ndcW =  (gw / screenWidth)  * 2.0f;
        float ndcH =  (gh / screenHeight) * 2.0f;

        float uvMinX = ch.x0 / (float)ATLAS_WIDTH;
        float uvMinY = ch.y0 / (float)ATLAS_HEIGHT;
        float uvMaxX = ch.x1 / (float)ATLAS_WIDTH;
        float uvMaxY = ch.y1 / (float)ATLAS_HEIGHT;

        float constants[12] = {
            ndcX, ndcY, ndcW, ndcH,
            r, g, b, a,
            uvMinX, uvMinY, uvMaxX, uvMaxY
        };

        cmdList->SetGraphicsRoot32BitConstants(0, 12, constants, 0);
        cmdList->DrawInstanced(6, 1, 0, 0);

        cursorX += ch.xadvance * scale;
    }
}

#pragma endregion Public Methods
