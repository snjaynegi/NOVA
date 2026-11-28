#include "Pipeline.h"
#include <iostream>

Pipeline::Pipeline() {
}

Pipeline::~Pipeline() {
}

void Pipeline::addStage(std::shared_ptr<PipelineStage> stage) {
    m_stages.push_back(stage);
}

bool Pipeline::run(const Image& input, Image& output) {
    Image current = input;
    Image next;

    for (auto& stage : m_stages) {
        if (!stage->process(current, next)) {
            std::cerr << "Pipeline stage failed: " << stage->name() << std::endl;
            return false;
        }
        current = next;
    }

    output = current;
    return true;
}

void Pipeline::setWorkerThreads(int count) {
    m_workerThreads = count;
}

int Pipeline::getWorkerThreads() const {
    return m_workerThreads;
}