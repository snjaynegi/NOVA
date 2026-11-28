// =============================================================================
// NOVA-FG: Phase 3 - Dense Motion Splatting & Confidence-Weighted Synthesis
// Inspired by Mob-FGSR (SIGGRAPH 2024)
// Synthesizes the intermediate frame using bilinear motion field sampling,
// feathered HUD protection, and photometric occlusion confidence.
// =============================================================================

Texture2D<float4> FramePrev : register(t0);
Texture2D<float4> FrameCurr : register(t1);
Texture2D<float> UiMask : register(t2);
Texture2D<float2> MotionField : register(t3);

RWTexture2D<float4> OutInterpFrame : register(u0);

SamplerState LinearClampSampler : register(s0);

cbuffer SynthesisParams : register(b0)
{
    uint2 Resolution;
    float BlendFactor; // 0.5 for mid-frame
    float OcclusionSensitivity; // e.g. 8.0 - 10.0
};

[numthreads(16, 16, 1)]
void CSMain(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    int2 pos = int2(dispatchThreadId.xy);
    if (pos.x >= (int)Resolution.x || pos.y >= (int)Resolution.y)
        return;

    float2 normCoord = (float2(pos) + 0.5f) / float2(Resolution);
    float2 texelSize = 1.0f / float2(Resolution);

    // 1. Check HUD Invariance Protection Mask
    float uiWeight = UiMask.SampleLevel(LinearClampSampler, normCoord, 0);
    if (uiWeight > 0.45f)
    {
        // Static HUD / Text / Minimap: Direct passthrough of current sharp frame
        OutInterpFrame[pos] = FrameCurr.Load(int3(pos, 0));
        return;
    }

    // 2. Bilinearly sample dense local motion vector from tiled motion field
    float2 motion = MotionField.SampleLevel(LinearClampSampler, normCoord, 0);

    // 3. Compute Bidirectional Warping along Motion Vector Field
    // Half-step vectors for 2x interpolation (t = 0.5)
    float2 fwdOffset = (motion * (1.0f - BlendFactor)) * texelSize;
    float2 bwdOffset = (-motion * BlendFactor) * texelSize;

    float2 uvPrev = clamp(normCoord + fwdOffset, 0.0f, 1.0f);
    float2 uvCurr = clamp(normCoord + bwdOffset, 0.0f, 1.0f);

    float4 samplePrev = FramePrev.SampleLevel(LinearClampSampler, uvPrev, 0);
    float4 sampleCurr = FrameCurr.SampleLevel(LinearClampSampler, uvCurr, 0);

    // 4. Photometric Consistency & Occlusion Estimation (Mob-FGSR confidence)
    float3 diff = sampleCurr.rgb - samplePrev.rgb;
    float colorDistSq = dot(diff, diff);
    float confidence = exp(-OcclusionSensitivity * colorDistSq);

    // 5. Confidence-Weighted Blending
    // When confidence is high (consistent motion), blend smoothly.
    // When an occlusion/hole is detected, bias toward current frame to prevent tearing.
    float weightPrev = (1.0f - BlendFactor) * confidence;
    float weightCurr = BlendFactor * confidence + (1.0f - confidence);

    float sumWeight = max(1e-4f, weightPrev + weightCurr);
    float4 finalColor = (samplePrev * weightPrev + sampleCurr * weightCurr) / sumWeight;

    // Feathered HUD edge preservation
    if (uiWeight > 0.05f)
    {
        float4 sharpCurr = FrameCurr.Load(int3(pos, 0));
        finalColor = lerp(finalColor, sharpCurr, uiWeight);
    }

    OutInterpFrame[pos] = float4(finalColor.rgb, 1.0f);
}
