#include "FrameGenerator.h"
#include "NovaEngine.h"
#include <iostream>

FrameGenerator::FrameGenerator(const std::string& modelPath, bool enable)
    : m_modelPath(modelPath), m_enable(enable) {
    m_novaEngine = std::make_unique<NovaEngine>();
}

FrameGenerator::~FrameGenerator() {
    cleanup();
}

bool FrameGenerator::initialize() {
    if (!m_enable) {
        m_initialized = true;
        return true;
    }

    m_initialized = true;
    m_hasPrevFrame = false;
    std::cout << "[NOVA-FG] FrameGenerator initialized with Neural-Orthogonal Vector Acceleration Engine." << std::endl;
    return true;
}

bool FrameGenerator::process(const Image& input, Image& output) {
    if (!m_initialized) {
        std::cerr << "FrameGenerator not initialized." << std::endl;
        return false;
    }

    if (!m_enable || input.width <= 0 || input.height <= 0 || input.data.empty()) {
        output = input;
        return true;
    }

    // Lazy initialization of GPU compute resources based on incoming frame size
    if (!m_hasPrevFrame || m_prevFrame.width != input.width || m_prevFrame.height != input.height) {
        if (!m_novaEngine->initialize(nullptr, input.width, input.height)) {
            std::cerr << "[NOVA-FG] GPU initialization fallback: passing frame through." << std::endl;
            output = input;
            m_prevFrame = input;
            m_hasPrevFrame = true;
            return true;
        }
        m_prevFrame = input;
        m_hasPrevFrame = true;
        output = input;
        return true;
    }

    // Synthesize intermediate frame using NOVA-FG
    Image interpolated;
    if (m_novaEngine->generateIntermediateFrame(m_prevFrame, input, interpolated)) {
        output = std::move(interpolated);
    } else {
        output = input;
    }

    m_prevFrame = input;
    return true;
}

double FrameGenerator::getLastExecutionTimeMs() const {
    if (m_novaEngine) {
        return m_novaEngine->getLastExecutionTimeMs();
    }
    return 0.0;
}

void FrameGenerator::getGlobalMotion(float& outDx, float& outDy) const {
    if (m_novaEngine) {
        m_novaEngine->getGlobalMotion(outDx, outDy);
    } else {
        outDx = 0.0f;
        outDy = 0.0f;
    }
}

void FrameGenerator::cleanup() {
    if (m_novaEngine) {
        m_novaEngine->cleanup();
    }
    m_hasPrevFrame = false;
    m_initialized = false;
}
