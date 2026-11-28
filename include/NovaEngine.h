#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <string>
#include <vector>
#include "Image.h"

// =============================================================================
// NOVA-FG: Neural-Orthogonal Vector Acceleration Hardware Engine
// High-performance, SIMD-tiled frame generation algorithm for integrated GPUs
// Inspired by Mob-FGSR (SIGGRAPH 2024) & NeuFlow v2 (2024)
// =============================================================================

class NovaEngine {
public:
    NovaEngine();
    ~NovaEngine();

    bool initialize(ID3D11Device* pDevice, int width, int height);
    bool generateIntermediateFrame(const Image& framePrev, const Image& frameCurr, Image& outInterp);

    double getLastExecutionTimeMs() const { return m_lastExecutionMs; }
    void getGlobalMotion(float& outDx, float& outDy) const { outDx = m_globalDx; outDy = m_globalDy; }

    void cleanup();

private:
    bool compileComputeShader(const std::wstring& filename, const char* entryPoint, ID3D11ComputeShader** ppShader);
    bool createResources(int width, int height);

    Microsoft::WRL::ComPtr<ID3D11Device> m_device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> m_ctx;

    // Shaders
    Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_csMask;
    Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_csMotion;
    Microsoft::WRL::ComPtr<ID3D11ComputeShader> m_csSynthesis;

    // Textures & Views
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texPrev;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_srvPrev;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texCurr;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_srvCurr;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texUiMask;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_srvUiMask;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> m_uavUiMask;

    // Tiled Motion Vector Field Texture (Mob-FGSR / NeuFlow v2)
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texMotionField;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_srvMotionField;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> m_uavMotionField;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texInterp;
    Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> m_uavInterp;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_texStagingReadback;

    // Sampler & Constant Buffers
    Microsoft::WRL::ComPtr<ID3D11SamplerState> m_samplerLinear;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_cbMaskParams;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_cbMotionParams;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_cbSynthesisParams;

    int m_width = 0;
    int m_height = 0;
    int m_tileResX = 0;
    int m_tileResY = 0;
    int m_tileSize = 16;

    bool m_initialized = false;
    double m_lastExecutionMs = 0.0;
    float m_globalDx = 0.0f;
    float m_globalDy = 0.0f;
};
