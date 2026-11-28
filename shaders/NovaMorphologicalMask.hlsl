// =============================================================================
// NOVA-FG: Phase 1 - Morphological Invariance & Feathered HUD Protection
// Detects high-frequency static HUD elements (crosshairs, minimap, text)
// and protects them from optical motion warping artifacts using temporal variance.
// =============================================================================

Texture2D<float4> FramePrev : register(t0);
Texture2D<float4> FrameCurr : register(t1);
RWTexture2D<float> OutUiMask : register(u0);

cbuffer MaskParams : register(b0)
{
    uint2 Resolution;
    float ColorThreshold; // Typically 0.04 - 0.08
    float EdgeThreshold;  // Typically 0.12 - 0.18
};

// Convert RGB to perceptual Rec.709 Luminance
float Luminance(float3 c)
{
    return dot(c, float3(0.2126f, 0.7152f, 0.0722f));
}

[numthreads(16, 16, 1)]
void CSMain(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    int2 pos = int2(dispatchThreadId.xy);
    if (pos.x >= (int)Resolution.x || pos.y >= (int)Resolution.y)
        return;

    // 1. Compute temporal luminance delta at pixel (x, y)
    float4 p0 = FramePrev.Load(int3(pos, 0));
    float4 p1 = FrameCurr.Load(int3(pos, 0));
    float lum0 = Luminance(p0.rgb);
    float lum1 = Luminance(p1.rgb);
    float deltaTemporal = abs(lum1 - lum0);

    // 2. Compute 3x3 Sobel Spatial Gradient on Current Frame
    float l00 = Luminance(FrameCurr.Load(int3(clamp(pos + int2(-1, -1), int2(0,0), int2(Resolution) - int2(1,1)), 0)).rgb);
    float l10 = Luminance(FrameCurr.Load(int3(clamp(pos + int2( 0, -1), int2(0,0), int2(Resolution) - int2(1,1)), 0)).rgb);
    float l20 = Luminance(FrameCurr.Load(int3(clamp(pos + int2( 1, -1), int2(0,0), int2(Resolution) - int2(1,1)), 0)).rgb);

    float l01 = Luminance(FrameCurr.Load(int3(clamp(pos + int2(-1,  0), int2(0,0), int2(Resolution) - int2(1,1)), 0)).rgb);
    float l21 = Luminance(FrameCurr.Load(int3(clamp(pos + int2( 1,  0), int2(0,0), int2(Resolution) - int2(1,1)), 0)).rgb);

    float l02 = Luminance(FrameCurr.Load(int3(clamp(pos + int2(-1,  1), int2(0,0), int2(Resolution) - int2(1,1)), 0)).rgb);
    float l12 = Luminance(FrameCurr.Load(int3(clamp(pos + int2( 0,  1), int2(0,0), int2(Resolution) - int2(1,1)), 0)).rgb);
    float l22 = Luminance(FrameCurr.Load(int3(clamp(pos + int2( 1,  1), int2(0,0), int2(Resolution) - int2(1,1)), 0)).rgb);

    float gx = (l20 + 2.0f * l21 + l22) - (l00 + 2.0f * l01 + l02);
    float gy = (l02 + 2.0f * l12 + l22) - (l00 + 2.0f * l10 + l20);
    float edgeGradient = sqrt(gx * gx + gy * gy);

    // 3. Static HUD Condition with Smooth Feathering:
    float temporalInvariance = 1.0f - saturate(deltaTemporal / max(1e-4f, ColorThreshold));
    float spatialEdge = saturate((edgeGradient - EdgeThreshold) / 0.15f);
    float uiConfidence = temporalInvariance * spatialEdge;

    OutUiMask[pos] = uiConfidence;
}
