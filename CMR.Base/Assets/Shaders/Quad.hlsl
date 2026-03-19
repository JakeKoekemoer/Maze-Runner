// Quad.hlsl - Solid colour 2D quad shader
// Vertices are generated procedurally in the VS from a quad index (0-5).
// Root constants supply NDC position/size and RGBA colour.

cbuffer QuadConstants : register(b0)
{
    float2 ndcPos;   // top-left corner in NDC
    float2 ndcSize;  // width/height in NDC
    float4 color;    // RGBA
};

struct VSOutput
{
    float4 pos   : SV_POSITION;
    float4 color : COLOR;
};

// Two-triangle strip: indices 0-5 map to the 4 corners of the quad.
static const float2 QUAD_VERTS[6] =
{
    float2(0, 0),   // top-left
    float2(1, 0),   // top-right
    float2(0, -1),  // bottom-left
    float2(1, 0),   // top-right
    float2(1, -1),  // bottom-right
    float2(0, -1),  // bottom-left
};

VSOutput VSMain(uint vertexID : SV_VertexID)
{
    VSOutput o;
    float2 localPos = QUAD_VERTS[vertexID];
    float2 worldPos = ndcPos + localPos * ndcSize;
    o.pos   = float4(worldPos, 0.0f, 1.0f);
    o.color = color;
    return o;
}

float4 PSMain(VSOutput input) : SV_TARGET
{
    return input.color;
}
