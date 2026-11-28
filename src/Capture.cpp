#include "Capture.h"
#include <iostream>

Capture::Capture(int captureWidth, int captureHeight)
    : m_captureWidth(captureWidth), m_captureHeight(captureHeight) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
}

Capture::~Capture() {
    cleanup();
    CoUninitialize();
}

bool Capture::initialize() {
    UINT createFlags = 0;
#ifdef _DEBUG
    createFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    HRESULT hr = D3D11CreateDevice(
        nullptr,                    // default adapter
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,                    // no software device
        createFlags,
        nullptr, 0,                 // default feature levels
        D3D11_SDK_VERSION,
        &m_device,
        nullptr,
        &m_ctx);

    if (FAILED(hr)) {
        std::cerr << "Capture: D3D11CreateDevice failed, HR=0x" << std::hex << hr << std::dec << std::endl;
        return false;
    }

    // Get adapter and output
    IDXGIDevice* dxgiDevice = nullptr;
    hr = m_device->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgiDevice);
    if (FAILED(hr)) {
        std::cerr << "Capture: QueryInterface IDXGIDevice failed" << std::endl;
        return false;
    }

    IDXGIAdapter* adapter = nullptr;
    hr = dxgiDevice->GetAdapter(&adapter);
    dxgiDevice->Release();
    if (FAILED(hr)) {
        std::cerr << "Capture: GetAdapter failed" << std::endl;
        return false;
    }

    IDXGIOutput* output = nullptr;
    hr = adapter->EnumOutputs(0, &output);
    adapter->Release();
    if (FAILED(hr)) {
        std::cerr << "Capture: EnumOutputs failed" << std::endl;
        return false;
    }

    DXGI_OUTPUT_DESC outDesc = {};
    if (SUCCEEDED(output->GetDesc(&outDesc))) {
        int desktopW = outDesc.DesktopCoordinates.right - outDesc.DesktopCoordinates.left;
        int desktopH = outDesc.DesktopCoordinates.bottom - outDesc.DesktopCoordinates.top;
        if (desktopW > 0 && desktopH > 0) {
            m_captureWidth = desktopW;
            m_captureHeight = desktopH;
        }
    }

    IDXGIOutput1* output1 = nullptr;
    hr = output->QueryInterface(__uuidof(IDXGIOutput1), (void**)&output1);
    output->Release();
    if (FAILED(hr)) {
        std::cerr << "Capture: QueryInterface IDXGIOutput1 failed, HR=0x" << std::hex << hr << std::dec << std::endl;
        return false;
    }

    hr = output1->DuplicateOutput(m_device, &m_duplication);
    output1->Release();
    if (FAILED(hr)) {
        std::cerr << "Capture: DuplicateOutput failed, HR=0x" << std::hex << hr << std::dec << std::endl;
        return false;
    }

    // Create staging texture for CPU readback
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = m_captureWidth;
    desc.Height = m_captureHeight;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.SampleDesc.Quality = 0;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.BindFlags = 0;
    desc.MiscFlags = 0;

    hr = m_device->CreateTexture2D(&desc, nullptr, &m_stagingResource);
    if (FAILED(hr)) {
        std::cerr << "Capture: CreateTexture2D staging failed, HR=0x" << std::hex << hr << std::dec << std::endl;
        return false;
    }

    std::cout << "Capture: Desktop Duplication initialized at " << m_captureWidth << "x" << m_captureHeight << std::endl;
    return true;
}

bool Capture::captureFrame(Image& outImage) {
    if (!m_duplication || !m_ctx || !m_stagingResource) {
        return false;
    }

    DXGI_OUTDUPL_FRAME_INFO frameInfo = {};
    IDXGIResource* desktopResource = nullptr;

    HRESULT hr = m_duplication->AcquireNextFrame(30, &frameInfo, &desktopResource);
    if (FAILED(hr)) {
        if (hr == DXGI_ERROR_WAIT_TIMEOUT) {
            return true; // No new frame rendered by GPU yet
        }
        return false;
    }

    ID3D11Texture2D* srcTexture = nullptr;
    hr = desktopResource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&srcTexture);
    desktopResource->Release();

    if (SUCCEEDED(hr) && srcTexture) {
        m_ctx->CopyResource(m_stagingResource, srcTexture);
        srcTexture->Release();
    }

    m_duplication->ReleaseFrame(); // Crucial: release back to DXGI pipeline

    D3D11_MAPPED_SUBRESOURCE mapped;
    hr = m_ctx->Map(m_stagingResource, 0, D3D11_MAP_READ, 0, &mapped);
    if (FAILED(hr)) {
        return false;
    }

    outImage.resize(m_captureWidth, m_captureHeight, 3);

    const BYTE* src = static_cast<const BYTE*>(mapped.pData);
    const int srcRowPitch = static_cast<int>(mapped.RowPitch);
    for (int y = 0; y < m_captureHeight; ++y) {
        for (int x = 0; x < m_captureWidth; ++x) {
            size_t srcIdx = static_cast<size_t>(y) * srcRowPitch + x * 4;
            size_t dstIdx = static_cast<size_t>(y) * m_captureWidth * 3 + x * 3;
            outImage.data[dstIdx + 0] = src[srcIdx + 2]; // R
            outImage.data[dstIdx + 1] = src[srcIdx + 1]; // G
            outImage.data[dstIdx + 2] = src[srcIdx + 0]; // B
        }
    }

    m_ctx->Unmap(m_stagingResource, 0);
    return true;
}

bool Capture::captureGDI(Image& outImage) {
    HDC hScreenDC = GetDC(NULL);
    if (!hScreenDC) return false;
    HDC hMemoryDC = CreateCompatibleDC(hScreenDC);
    if (!hMemoryDC) {
        ReleaseDC(NULL, hScreenDC);
        return false;
    }

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    if (screenW <= 0 || screenH <= 0) {
        DeleteDC(hMemoryDC);
        ReleaseDC(NULL, hScreenDC);
        return false;
    }

    int targetW = m_captureWidth > 0 ? m_captureWidth : 1280;
    int targetH = m_captureHeight > 0 ? m_captureHeight : 720;

    HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, targetW, targetH);
    if (!hBitmap) {
        DeleteDC(hMemoryDC);
        ReleaseDC(NULL, hScreenDC);
        return false;
    }

    HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemoryDC, hBitmap);
    SetStretchBltMode(hMemoryDC, HALFTONE);
    StretchBlt(hMemoryDC, 0, 0, targetW, targetH, hScreenDC, 0, 0, screenW, screenH, SRCCOPY);

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = targetW;
    bmi.bmiHeader.biHeight = -targetH; // Top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    std::vector<BYTE> bgra(targetW * targetH * 4);
    GetDIBits(hMemoryDC, hBitmap, 0, targetH, bgra.data(), &bmi, DIB_RGB_COLORS);

    SelectObject(hMemoryDC, hOldBitmap);
    DeleteObject(hBitmap);
    DeleteDC(hMemoryDC);
    ReleaseDC(NULL, hScreenDC);

    outImage.resize(targetW, targetH, 3);
    for (int i = 0; i < targetW * targetH; ++i) {
        outImage.data[i * 3 + 0] = bgra[i * 4 + 2]; // R
        outImage.data[i * 3 + 1] = bgra[i * 4 + 1]; // G
        outImage.data[i * 3 + 2] = bgra[i * 4 + 0]; // B
    }
    return true;
}

bool Capture::process(const Image& /*input*/, Image& output) {
    if (m_duplication && captureFrame(output)) {
        return true;
    }
    return captureGDI(output);
}

void Capture::cleanup() {
    if (m_stagingResource) { m_stagingResource->Release(); m_stagingResource = nullptr; }
    if (m_duplication) { m_duplication->Release(); m_duplication = nullptr; }
    if (m_ctx) { m_ctx->Release(); m_ctx = nullptr; }
    if (m_device) { m_device->Release(); m_device = nullptr; }
}