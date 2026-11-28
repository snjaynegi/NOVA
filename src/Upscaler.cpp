#include "Upscaler.h"
#include <onnxruntime_cxx_api.h>
#include <dml_provider_factory.h>
#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include <cstring>

struct Upscaler::Impl {
    Ort::Env env{ nullptr };
    Ort::Session session{ nullptr };
    Ort::AllocatorWithDefaultOptions allocator;
    std::vector<int64_t> inputShape;
    std::vector<int64_t> outputShape;
    std::string inputName;
    std::string outputName;
    bool initialized = false;
};

Upscaler::Upscaler(const std::string& modelPath, bool useDirectML)
    : m_modelPath(modelPath), m_useDirectML(useDirectML), m_impl(std::make_unique<Impl>()) {
}

Upscaler::~Upscaler() {
    cleanup();
}

bool Upscaler::initialize(int scaleFactor) {
    m_scaleFactor = scaleFactor;

    if (!std::filesystem::exists(m_modelPath)) {
        std::cerr << "Upscaler model not found: " << m_modelPath << std::endl;
        m_initialized = false;
        return false;
    }

    try {
        Ort::Env env(ORT_LOGGING_LEVEL_WARNING, "NOVA-Upscaler");
        m_impl->env = std::move(env);

        Ort::SessionOptions sessionOptions;
        sessionOptions.SetIntraOpNumThreads(2);
        sessionOptions.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);

        // Prefer DirectML execution provider for Intel Iris Xe iGPU
        if (m_useDirectML) {
            Ort::ThrowOnError(
                OrtSessionOptionsAppendExecutionProvider_DML(sessionOptions, 0));
        }

        std::filesystem::path modelFsPath(m_modelPath);
        Ort::Session session(m_impl->env, modelFsPath.c_str(), sessionOptions);
        m_impl->session = std::move(session);

        // Query input/output info
        Ort::AllocatorWithDefaultOptions allocator;
        m_impl->allocator = std::move(allocator);

        auto inputCount = m_impl->session.GetInputCount();
        auto outputCount = m_impl->session.GetOutputCount();

        Ort::TypeInfo inputTypeInfo = m_impl->session.GetInputTypeInfo(0);
        auto inputTensorInfo = inputTypeInfo.GetTensorTypeAndShapeInfo();
        m_impl->inputShape = inputTensorInfo.GetShape();
        m_impl->inputName = m_impl->session.GetInputNameAllocated(0, m_impl->allocator).get();

        Ort::TypeInfo outputTypeInfo = m_impl->session.GetOutputTypeInfo(0);
        auto outputTensorInfo = outputTypeInfo.GetTensorTypeAndShapeInfo();
        m_impl->outputShape = outputTensorInfo.GetShape();
        m_impl->outputName = m_impl->session.GetOutputNameAllocated(0, m_impl->allocator).get();

        m_impl->initialized = true;
        m_initialized = true;

        std::cout << "Upscaler initialized via ONNX Runtime"
                  << (m_useDirectML ? " [DirectML/Iris Xe]" : "")
                  << ": scale=" << m_scaleFactor
                  << ", model=" << m_modelPath << std::endl;
        return true;
    }
    catch (const Ort::Exception& e) {
        std::cerr << "ONNX Runtime error initializing upscaler: " << e.what() << std::endl;
        m_initialized = false;
        return false;
    }
}

bool Upscaler::process(const Image& input, Image& output) {
    if (!m_initialized || !m_impl || !m_impl->initialized) {
        std::cerr << "Upscaler not initialized." << std::endl;
        return false;
    }

    int outWidth = input.width * m_scaleFactor;
    int outHeight = input.height * m_scaleFactor;
    output.resize(outWidth, outHeight, input.channels);

    try {
        // Normalize input to [0,1] float
        std::vector<float> inputTensorValues;
        inputTensorValues.reserve(input.data.size());
        for (uint8_t v : input.data) {
            inputTensorValues.push_back(static_cast<float>(v) / 255.0f);
        }

        // NCHW layout: [1, channels, height, width]
        std::vector<int64_t> inputShape = { 1, input.channels, input.height, input.width };
        Ort::MemoryInfo memInfo = Ort::MemoryInfo::CreateCpu(
            OrtAllocatorType::OrtArenaAllocator, OrtMemType::OrtMemTypeDefault);

        Ort::Value inputTensor = Ort::Value::CreateTensor<float>(
            memInfo, inputTensorValues.data(), inputTensorValues.size(),
            inputShape.data(), inputShape.size());

        const char* inputNames[] = { m_impl->inputName.c_str() };
        const char* outputNames[] = { m_impl->outputName.c_str() };

        auto outputTensors = m_impl->session.Run(
            Ort::RunOptions{ nullptr },
            inputNames, &inputTensor, 1,
            outputNames, 1);

        Ort::Value& outputTensor = outputTensors[0];
        float* outputData = outputTensor.GetTensorMutableData<float>();

        // Output shape: [1, channels, outHeight, outWidth]
        int oc = static_cast<int>(m_impl->outputShape[1]);
        int oh = static_cast<int>(m_impl->outputShape[2]);
        int ow = static_cast<int>(m_impl->outputShape[3]);

        output.resize(ow, oh, oc);

        for (int c = 0; c < oc; ++c) {
            for (int y = 0; y < oh; ++y) {
                for (int x = 0; x < ow; ++x) {
                    size_t idx = c * static_cast<size_t>(oh) * ow + y * ow + x;
                    float val = outputData[idx];
                    if (val < 0.0f) val = 0.0f;
                    if (val > 1.0f) val = 1.0f;
                    size_t outIdx = (y * ow + x) * oc + c;
                    output.data[outIdx] = static_cast<uint8_t>(val * 255.0f);
                }
            }
        }

        return true;
    }
    catch (const Ort::Exception& e) {
        std::cerr << "ONNX Runtime inference error: " << e.what() << std::endl;
        return false;
    }
}

void Upscaler::cleanup() {
    m_initialized = false;
    m_impl.reset();
}