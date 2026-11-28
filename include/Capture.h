#pragma once

#include <windows.h>
#include <dxgi1_4.h>
#include <d3d11.h>
#include "Image.h"
#include "PipelineStage.h"

class Capture : public PipelineStage {
public:
    Capture(int captureWidth, int captureHeight);
    ~Capture();

    bool initialize();
    bool process(const Image& input, Image& output) override;
    const char* name() const override { return "Capture"; }

    bool captureFrame(Image& outImage);
    bool captureGDI(Image& outImage);
    void cleanup();

private:
    int m_captureWidth;
    int m_captureHeight;

    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_ctx = nullptr;
    IDXGIOutputDuplication* m_duplication = nullptr;
    ID3D11Texture2D* m_stagingResource = nullptr;
};