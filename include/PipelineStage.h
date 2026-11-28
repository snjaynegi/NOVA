#pragma once

#include "Image.h"

class PipelineStage {
public:
    virtual ~PipelineStage() = default;
    virtual bool process(const Image& input, Image& output) = 0;
    virtual const char* name() const = 0;
};