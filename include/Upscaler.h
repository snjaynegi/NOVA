#pragma once

#include <string>
#include <memory>
#include "Image.h"
#include "PipelineStage.h"

class Upscaler : public PipelineStage {
public:
    // modelPath: path to ONNX super-resolution model
    // useDirectML: prefer Intel Iris Xe via DirectML execution provider
    Upscaler(const std::string& modelPath, bool useDirectML);
    ~Upscaler();

    // Load model and set scale factor (e.g., 2 for 720p->1080p)
    bool initialize(int scaleFactor);

    // Scale input image to higher resolution via ONNX inference
    bool process(const Image& input, Image& output) override;

    const char* name() const override { return "Upscaler"; }

    void cleanup();

private:
    std::string m_modelPath;
    bool m_useDirectML;
    int m_scaleFactor = 2;
    bool m_initialized = false;

    // Pimpl hides all ONNX Runtime types from the header.
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};