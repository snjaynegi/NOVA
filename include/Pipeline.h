#pragma once

#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <memory>
#include "Image.h"
#include "PipelineStage.h"

class Pipeline {
public:
    Pipeline();
    ~Pipeline();

    // Add a stage to the pipeline (capture -> upscale -> framegen)
    void addStage(std::shared_ptr<PipelineStage> stage);

    // Run one full pipeline pass: input -> stage1 -> stage2 -> ... -> output
    bool run(const Image& input, Image& output);

    void setWorkerThreads(int count);
    int getWorkerThreads() const;

private:
    std::vector<std::shared_ptr<PipelineStage>> m_stages;
    int m_workerThreads = 2;
};