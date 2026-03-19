#include "QuadRenderer.h"
#include <d3dcompiler.h>
#include <string>

#pragma comment(lib, "d3dcompiler.lib")

#pragma region Static Field Definitions

ID3D12RootSignature* QuadRenderer::rootSignature = nullptr;
ID3D12PipelineState* QuadRenderer::pso           = nullptr;
float                QuadRenderer::screenWidth    = 600.0f;
float                QuadRenderer::screenHeight   = 600.0f;

#pragma endregion Static Field Definitions

#pragma region Helpers

static ID3DBlob* LoadShaderBlob(const wchar_t* path) {
    ID3DBlob* blob = nullptr;
    D3DReadFileToBlob(path, &blob);
    return blob;
}

#pragma endregion Helpers

#pragma region Public Methods

bool QuadRenderer::Init(ID3D12Device* device) {
    // --- Root signature ---
    // One root constant buffer view (b0): 8 x float32 = 32 bytes
    D3D12_ROOT_PARAMETER rootParam = {};
    rootParam.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    rootParam.Constants.ShaderRegister = 0;
    rootParam.Constants.RegisterSpace  = 0;
    rootParam.Constants.Num32BitValues = 8; // float2 ndcPos, float2 ndcSize, float4 color
    rootParam.ShaderVisibility         = D3D12_SHADER_VISIBILITY_ALL;

    D3D12_ROOT_SIGNATURE_DESC rsDesc = {};
    rsDesc.NumParameters     = 1;
    rsDesc.pParameters       = &rootParam;
    rsDesc.NumStaticSamplers = 0;
    rsDesc.Flags             = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    ID3DBlob* rsBlob   = nullptr;
    ID3DBlob* errBlob  = nullptr;
    HRESULT hr = D3D12SerializeRootSignature(&rsDesc, D3D_ROOT_SIGNATURE_VERSION_1, &rsBlob, &errBlob);
    if (FAILED(hr)) return false;

    hr = device->CreateRootSignature(0, rsBlob->GetBufferPointer(), rsBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature));
    rsBlob->Release();
    if (FAILED(hr)) return false;

    // --- Load compiled shaders ---
    ID3DBlob* vs = LoadShaderBlob(L"Quad_vs.cso");
    ID3DBlob* ps = LoadShaderBlob(L"Quad_ps.cso");
    if (!vs || !ps) return false;

    // --- Pipeline state ---
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.pRootSignature = rootSignature;
    psoDesc.VS = { vs->GetBufferPointer(), vs->GetBufferSize() };
    psoDesc.PS = { ps->GetBufferPointer(), ps->GetBufferSize() };

    // No input layout — vertices are generated procedurally in the VS
    psoDesc.InputLayout = { nullptr, 0 };
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

    // Alpha blending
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

    psoDesc.SampleMask = UINT_MAX;

    // Rasterizer: no culling for 2D quads
    psoDesc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    psoDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;

    // Depth/stencil disabled for 2D rendering
    psoDesc.DepthStencilState.DepthEnable   = FALSE;
    psoDesc.DepthStencilState.StencilEnable = FALSE;

    psoDesc.NumRenderTargets = 1;
    psoDesc.RTVFormats[0]    = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.SampleDesc.Count = 1;

    hr = device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso));
    vs->Release();
    ps->Release();

    return SUCCEEDED(hr);
}

void QuadRenderer::Shutdown() {
    if (pso)           { pso->Release();           pso           = nullptr; }
    if (rootSignature) { rootSignature->Release();  rootSignature = nullptr; }
}

void QuadRenderer::DrawQuad(
    ID3D12GraphicsCommandList* cmdList,
    float x, float y, float width, float height,
    float r, float g, float b, float a
) {
    // Convert pixel coords (top-left origin) to NDC (centre origin, Y-up)
    float ndcX =  (x / screenWidth)  * 2.0f - 1.0f;
    float ndcY = -(y / screenHeight) * 2.0f + 1.0f;
    float ndcW =  (width  / screenWidth)  * 2.0f;
    float ndcH =  (height / screenHeight) * 2.0f;

    float constants[8] = { ndcX, ndcY, ndcW, ndcH, r, g, b, a };

    cmdList->SetPipelineState(pso);
    cmdList->SetGraphicsRootSignature(rootSignature);
    cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    cmdList->SetGraphicsRoot32BitConstants(0, 8, constants, 0);
    cmdList->DrawInstanced(6, 1, 0, 0);
}

#pragma endregion Public Methods
