// Text.hlsl - Font atlas glyph shader
// Each glyph is a quad; UV coords cover the glyph region in the atlas.
// The atlas is a greyscale R8 texture; its value drives the alpha channel.

cbuffer GlyphConstants : register(b0)
{
    float2 ndcPos;   // top-left corner in NDC
    float2 ndcSize;  // width/height in NDC
    float4 color;    // RGB tint + base alpha
    float2 uvMin;    // atlas UV top-left
    float2 uvMax;    // atlas UV bottom-right
};

Texture2D    fontAtlas : register(t0);
SamplerState fontSampler : register(s0);

struct VSOutput
{
    float4 pos   : SV_POSITION;
    float2 uv    : TEXCOORD;
    float4 color : COLOR;
};

static const float2 QUAD_VERTS[6] =
{
    float2(0, 0),
    float2(1, 0),
    float2(0, -1),
    float2(1, 0),
    float2(1, -1),
    float2(0, -1),
};

VSOutput VSMain(uint vertexID : SV_VertexID)
{
    VSOutput o;
    float2 localPos = QUAD_VERTS[vertexID];
    float2 worldPos = ndcPos + localPos * ndcSize;
    o.pos   = float4(worldPos, 0.0f, 1.0f);

    // Map local [0,1] / [0,-1] space to atlas UV
    float2 uvLocal = float2(localPos.x, -localPos.y); // flip Y for UV
    o.uv    = uvMin + uvLocal * (uvMax - uvMin);
    o.color = color;
    return o;
}

float4 PSMain(VSOutput input) : SV_TARGET
{
    float alpha = fontAtlas.Sample(fontSampler, input.uv).r;
    return float4(input.color.rgb, input.color.a * alpha);
}
