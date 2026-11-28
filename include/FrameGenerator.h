#pragma once

#include <string>
#include <memory>
#include "Image.h"
#include "PipelineStage.h"

class NovaEngine;

class FrameGenerator : public PipelineStage {
public:
    FrameGenerator(const std::string& modelPath, bool enable);
    ~FrameGenerator();

    bool initialize();
    bool process(const Image& input, Image& output) override;
    const char* name() const override { return "NOVA-FG FrameGenerator"; }
    void cleanup();

    double getLastExecutionTimeMs() const;
    void getGlobalMotion(float& outDx, float& outDy) const;

private:
    std::string m_modelPath;
    bool m_enable;
    bool m_initialized = false;
    std::unique_ptr<NovaEngine> m_novaEngine;
    Image m_prevFrame;
    bool m_hasPrevFrame = false;
};
