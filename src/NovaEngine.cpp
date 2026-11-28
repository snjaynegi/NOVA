#include "NovaEngine.h"
#include <d3dcompiler.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <chrono>

#pragma comment(lib, "d3dcompiler.lib")

using namespace Microsoft::WRL;

struct MaskParamsCB {
    uint32_t resX;
    uint32_t resY;
    float colorThreshold;
    float edgeThreshold;
};

struct MotionParamsCB {
    uint32_t resX;
    uint32_t resY;
    uint32_t tileResX;
    uint32_t tileResY;
    int32_t tileSize;
    int32_t maxSearchRadius;
    float padding1;
    float padding2;
};

struct SynthesisParamsCB {
    uint32_t resX;
    uint32_t resY;
    float blendFactor;
    float occlusionSensitivity;
};

NovaEngine::NovaEngine() {}

NovaEngine::~NovaEngine() {
    cleanup();
}

void NovaEngine::cleanup() {
    m_initialized = false;
    m_csMask.Reset();
    m_csMotion.Reset();
    m_csSynthesis.Reset();
    m_texPrev.Reset();
    m_srvPrev.Reset();
    m_texCurr.Reset();
    m_srvCurr.Reset();
    m_texUiMask.Reset();
    m_srvUiMask.Reset();
    m_uavUiMask.Reset();
    m_texMotionField.Reset();
    m_srvMotionField.Reset();
    m_uavMotionField.Reset();
    m_texInterp.Reset();
    m_uavInterp.Reset();
    m_texStagingReadback.Reset();
    m_cbMaskParams.Reset();
    m_cbMotionParams.Reset();
    m_cbSynthesisParams.Reset();
    m_samplerLinear.Reset();
    m_ctx.Reset();
    m_device.Reset();
}

bool NovaEngine::compileComputeShader(const std::wstring& filename, const char* entryPoint, ID3D11ComputeShader** ppShader) {
    std::filesystem::path shaderPath = filename;
    if (!std::filesystem::exists(shaderPath)) {
        // Try relative to exe directory
        wchar_t exePath[MAX_PATH];
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        shaderPath = std::filesystem::path(exePath).parent_path() / filename;
    }

    if (!std::filesystem::exists(shaderPath)) {
        std::wcerr << L"NovaEngine: Shader file not found: " << filename << std::endl;
        return false;
    }

    UINT compileFlags = D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3;
    ComPtr<ID3DBlob> blob;
    ComPtr<ID3DBlob> errorBlob;

    HRESULT hr = D3DCompileFromFile(
        shaderPath.c_str(),
        nullptr,
        D3D_COMPILE_STANDARD_FILE_INCLUDE,
        entryPoint,
        "cs_5_0",
        compileFlags,
        0,
        &blob,
        &errorBlob
    );

    if (FAILED(hr)) {
        if (errorBlob) {
            std::cerr << "Shader compile error (" << entryPoint << "): "
                      << static_cast<const char*>(errorBlob->GetBufferPointer()) << std::endl;
        }
        return false;
    }

    hr = m_device->CreateComputeShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, ppShader);
    return SUCCEEDED(hr);
}

bool NovaEngine::initialize(ID3D11Device* pDevice, int width, int height) {
    if (m_initialized) {
        if (m_width == width && m_height == height) return true;
        return createResources(width, height);
    }

    if (!pDevice) {
        // Create standalone device
        UINT createFlags = 0;
        D3D_FEATURE_LEVEL featureLevel;
        HRESULT hr = D3D11CreateDevice(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createFlags,
            nullptr, 0, D3D11_SDK_VERSION, &m_device, &featureLevel, &m_ctx
        );
        if (FAILED(hr)) return false;
    } else {
        m_device = pDevice;
        m_device->GetImmediateContext(&m_ctx);
    }

    // Compile the 3 NOVA-FG Compute Shaders
    if (!compileComputeShader(L"shaders/NovaMorphologicalMask.hlsl", "CSMain", &m_csMask)) {
        std::cerr << "Failed to compile NovaMorphologicalMask shader" << std::endl;
        return false;
    }
    if (!compileComputeShader(L"shaders/NovaPhaseCorrelation.hlsl", "CSMain", &m_csMotion)) {
        std::cerr << "Failed to compile NovaPhaseCorrelation shader" << std::endl;
        return false;
    }
    if (!compileComputeShader(L"shaders/NovaFrameSynthesis.hlsl", "CSMain", &m_csSynthesis)) {
        std::cerr << "Failed to compile NovaFrameSynthesis shader" << std::endl;
        return false;
    }

    if (!createResources(width, height)) {
        return false;
    }

    m_initialized = true;
    std::cout << "NOVA-FG Engine Initialized successfully: " << width << "x" << height 
              << " (" << m_tileResX << "x" << m_tileResY << " motion tiles, SM 5.0 Compute)" << std::endl;
    return true;
}

bool NovaEngine::createResources(int width, int height) {
    m_width = width;
    m_height = height;

    m_tileSize = 16;
    m_tileResX = (width + m_tileSize - 1) / m_tileSize;
    m_tileResY = (height + m_tileSize - 1) / m_tileSize;

    m_texPrev.Reset();
    m_srvPrev.Reset();
    m_texCurr.Reset();
    m_srvCurr.Reset();
    m_texInterp.Reset();
    m_uavInterp.Reset();
    m_texUiMask.Reset();
    m_srvUiMask.Reset();
    m_uavUiMask.Reset();
    m_texMotionField.Reset();
    m_srvMotionField.Reset();
    m_uavMotionField.Reset();
    m_texStagingReadback.Reset();

    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = width;
    texDesc.Height = height;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;

    // Frame Prev & Curr
    if (FAILED(m_device->CreateTexture2D(&texDesc, nullptr, &m_texPrev))) return false;
    if (FAILED(m_device->CreateShaderResourceView(m_texPrev.Get(), nullptr, &m_srvPrev))) return false;

    if (FAILED(m_device->CreateTexture2D(&texDesc, nullptr, &m_texCurr))) return false;
    if (FAILED(m_device->CreateShaderResourceView(m_texCurr.Get(), nullptr, &m_srvCurr))) return false;

    // Output Interp
    if (FAILED(m_device->CreateTexture2D(&texDesc, nullptr, &m_texInterp))) return false;
    if (FAILED(m_device->CreateUnorderedAccessView(m_texInterp.Get(), nullptr, &m_uavInterp))) return false;

    // Morphological Mask Texture (R32_FLOAT)
    D3D11_TEXTURE2D_DESC maskDesc = texDesc;
    maskDesc.Format = DXGI_FORMAT_R32_FLOAT;
    if (FAILED(m_device->CreateTexture2D(&maskDesc, nullptr, &m_texUiMask))) return false;
    if (FAILED(m_device->CreateShaderResourceView(m_texUiMask.Get(), nullptr, &m_srvUiMask))) return false;
    if (FAILED(m_device->CreateUnorderedAccessView(m_texUiMask.Get(), nullptr, &m_uavUiMask))) return false;

    // Tiled Motion Field Texture (R32G32_FLOAT)
    D3D11_TEXTURE2D_DESC motionDesc = {};
    motionDesc.Width = m_tileResX;
    motionDesc.Height = m_tileResY;
    motionDesc.MipLevels = 1;
    motionDesc.ArraySize = 1;
    motionDesc.Format = DXGI_FORMAT_R32G32_FLOAT;
    motionDesc.SampleDesc.Count = 1;
    motionDesc.Usage = D3D11_USAGE_DEFAULT;
    motionDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;

    if (FAILED(m_device->CreateTexture2D(&motionDesc, nullptr, &m_texMotionField))) return false;
    if (FAILED(m_device->CreateShaderResourceView(m_texMotionField.Get(), nullptr, &m_srvMotionField))) return false;
    if (FAILED(m_device->CreateUnorderedAccessView(m_texMotionField.Get(), nullptr, &m_uavMotionField))) return false;

    // CPU Staging Readback Textures
    D3D11_TEXTURE2D_DESC stageDesc = texDesc;
    stageDesc.Usage = D3D11_USAGE_STAGING;
    stageDesc.BindFlags = 0;
    stageDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    if (FAILED(m_device->CreateTexture2D(&stageDesc, nullptr, &m_texStagingReadback))) return false;

    // Constant Buffers
    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    cbDesc.ByteWidth = sizeof(MaskParamsCB);
    if (FAILED(m_device->CreateBuffer(&cbDesc, nullptr, &m_cbMaskParams))) return false;

    cbDesc.ByteWidth = sizeof(MotionParamsCB);
    if (FAILED(m_device->CreateBuffer(&cbDesc, nullptr, &m_cbMotionParams))) return false;

    cbDesc.ByteWidth = sizeof(SynthesisParamsCB);
    if (FAILED(m_device->CreateBuffer(&cbDesc, nullptr, &m_cbSynthesisParams))) return false;

    // Sampler State
    D3D11_SAMPLER_DESC sampDesc = {};
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    if (FAILED(m_device->CreateSamplerState(&sampDesc, &m_samplerLinear))) return false;

    return true;
}

bool NovaEngine::generateIntermediateFrame(const Image& framePrev, const Image& frameCurr, Image& outInterp) {
    if (!m_initialized) return false;

    LARGE_INTEGER freq, tStart, tEnd;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&tStart);

    // 1. Convert/Copy RGB 3-channel input to RGBA 4-channel staging buffers
    std::vector<uint8_t> rgbaPrev(m_width * m_height * 4);
    std::vector<uint8_t> rgbaCurr(m_width * m_height * 4);

    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            size_t idx3 = (static_cast<size_t>(y) * m_width + x) * 3;
            size_t idx4 = (static_cast<size_t>(y) * m_width + x) * 4;

            if (idx3 + 2 < framePrev.data.size()) {
                rgbaPrev[idx4 + 0] = framePrev.data[idx3 + 0];
                rgbaPrev[idx4 + 1] = framePrev.data[idx3 + 1];
                rgbaPrev[idx4 + 2] = framePrev.data[idx3 + 2];
                rgbaPrev[idx4 + 3] = 255;
            }

            if (idx3 + 2 < frameCurr.data.size()) {
                rgbaCurr[idx4 + 0] = frameCurr.data[idx3 + 0];
                rgbaCurr[idx4 + 1] = frameCurr.data[idx3 + 1];
                rgbaCurr[idx4 + 2] = frameCurr.data[idx3 + 2];
                rgbaCurr[idx4 + 3] = 255;
            }
        }
    }

    m_ctx->UpdateSubresource(m_texPrev.Get(), 0, nullptr, rgbaPrev.data(), m_width * 4, 0);
    m_ctx->UpdateSubresource(m_texCurr.Get(), 0, nullptr, rgbaCurr.data(), m_width * 4, 0);

    // -------------------------------------------------------------------------
    // Phase 1: Morphological HUD & UI Protection Mask
    // -------------------------------------------------------------------------
    {
        D3D11_MAPPED_SUBRESOURCE mapped;
        if (SUCCEEDED(m_ctx->Map(m_cbMaskParams.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
            MaskParamsCB* cb = static_cast<MaskParamsCB*>(mapped.pData);
            cb->resX = m_width;
            cb->resY = m_height;
            cb->colorThreshold = 0.05f;
            cb->edgeThreshold = 0.14f;
            m_ctx->Unmap(m_cbMaskParams.Get(), 0);
        }

        ID3D11ShaderResourceView* srvs[] = { m_srvPrev.Get(), m_srvCurr.Get() };
        m_ctx->CSSetShaderResources(0, 2, srvs);
        m_ctx->CSSetUnorderedAccessViews(0, 1, m_uavUiMask.GetAddressOf(), nullptr);
        m_ctx->CSSetConstantBuffers(0, 1, m_cbMaskParams.GetAddressOf());
        m_ctx->CSSetShader(m_csMask.Get(), nullptr, 0);

        m_ctx->Dispatch((m_width + 15) / 16, (m_height + 15) / 16, 1);

        // Unbind UAV
        ID3D11UnorderedAccessView* nullUav[] = { nullptr };
        m_ctx->CSSetUnorderedAccessViews(0, 1, nullUav, nullptr);
    }

    // -------------------------------------------------------------------------
    // Phase 2: SIMD Parallel Tiled Motion Field Estimation (Mob-FGSR / NeuFlow v2)
    // -------------------------------------------------------------------------
    {
        D3D11_MAPPED_SUBRESOURCE mapped;
        if (SUCCEEDED(m_ctx->Map(m_cbMotionParams.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
            MotionParamsCB* cb = static_cast<MotionParamsCB*>(mapped.pData);
            cb->resX = m_width;
            cb->resY = m_height;
            cb->tileResX = m_tileResX;
            cb->tileResY = m_tileResY;
            cb->tileSize = m_tileSize;
            cb->maxSearchRadius = 16;
            cb->padding1 = 0.0f;
            cb->padding2 = 0.0f;
            m_ctx->Unmap(m_cbMotionParams.Get(), 0);
        }

        ID3D11ShaderResourceView* srvs[] = { m_srvPrev.Get(), m_srvCurr.Get() };
        m_ctx->CSSetShaderResources(0, 2, srvs);
        m_ctx->CSSetUnorderedAccessViews(0, 1, m_uavMotionField.GetAddressOf(), nullptr);
        m_ctx->CSSetConstantBuffers(0, 1, m_cbMotionParams.GetAddressOf());
        m_ctx->CSSetShader(m_csMotion.Get(), nullptr, 0);

        // Dispatch 8x8 threadgroups across macroblock tiles
        m_ctx->Dispatch((m_tileResX + 7) / 8, (m_tileResY + 7) / 8, 1);

        // Unbind UAV
        ID3D11UnorderedAccessView* nullUav[] = { nullptr };
        m_ctx->CSSetUnorderedAccessViews(0, 1, nullUav, nullptr);
    }

    // -------------------------------------------------------------------------
    // Phase 3: Dense Motion Splatting & Confidence-Weighted Synthesis
    // -------------------------------------------------------------------------
    {
        D3D11_MAPPED_SUBRESOURCE mapped;
        if (SUCCEEDED(m_ctx->Map(m_cbSynthesisParams.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
            SynthesisParamsCB* cb = static_cast<SynthesisParamsCB*>(mapped.pData);
            cb->resX = m_width;
            cb->resY = m_height;
            cb->blendFactor = 0.5f; // Mid-frame interpolation (2x multiplier)
            cb->occlusionSensitivity = 8.0f;
            m_ctx->Unmap(m_cbSynthesisParams.Get(), 0);
        }

        ID3D11ShaderResourceView* srvs[] = {
            m_srvPrev.Get(),
            m_srvCurr.Get(),
            m_srvUiMask.Get(),
            m_srvMotionField.Get()
        };
        m_ctx->CSSetShaderResources(0, 4, srvs);
        m_ctx->CSSetUnorderedAccessViews(0, 1, m_uavInterp.GetAddressOf(), nullptr);
        m_ctx->CSSetSamplers(0, 1, m_samplerLinear.GetAddressOf());
        m_ctx->CSSetConstantBuffers(0, 1, m_cbSynthesisParams.GetAddressOf());
        m_ctx->CSSetShader(m_csSynthesis.Get(), nullptr, 0);

        m_ctx->Dispatch((m_width + 15) / 16, (m_height + 15) / 16, 1);

        // Clear bindings to prevent resource hazards
        ID3D11ShaderResourceView* nullSrvs[] = { nullptr, nullptr, nullptr, nullptr };
        m_ctx->CSSetShaderResources(0, 4, nullSrvs);
        ID3D11UnorderedAccessView* nullUav[] = { nullptr };
        m_ctx->CSSetUnorderedAccessViews(0, 1, nullUav, nullptr);
    }

    // 4. Read back synthesized intermediate frame
    m_ctx->CopyResource(m_texStagingReadback.Get(), m_texInterp.Get());

    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(m_ctx->Map(m_texStagingReadback.Get(), 0, D3D11_MAP_READ, 0, &mapped))) {
        outInterp.resize(m_width, m_height, 3);
        const uint8_t* pSrc = static_cast<const uint8_t*>(mapped.pData);

        for (int y = 0; y < m_height; ++y) {
            for (int x = 0; x < m_width; ++x) {
                size_t srcIdx = static_cast<size_t>(y) * mapped.RowPitch + x * 4;
                size_t dstIdx = (static_cast<size_t>(y) * m_width + x) * 3;

                outInterp.data[dstIdx + 0] = pSrc[srcIdx + 0]; // R
                outInterp.data[dstIdx + 1] = pSrc[srcIdx + 1]; // G
                outInterp.data[dstIdx + 2] = pSrc[srcIdx + 2]; // B
            }
        }

        m_ctx->Unmap(m_texStagingReadback.Get(), 0);
    }

    QueryPerformanceCounter(&tEnd);
    m_lastExecutionMs = static_cast<double>(tEnd.QuadPart - tStart.QuadPart) * 1000.0 / freq.QuadPart;

    return true;
}
