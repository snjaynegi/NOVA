#pragma once
// NOVA iGPU Enhancer - lightweight CPU-side image buffer used by the pipeline.

#include <cstdint>
#include <vector>
#include <cstring>

struct Image {
    int width  = 0;
    int height = 0;
    int channels = 3;              // RGB
    std::vector<uint8_t> data;     // tightly packed, row-major, RGB

    Image() = default;
    Image(int w, int h, int c = 3) { resize(w, h, c); }

    void resize(int w, int h, int c = 3) {
        width = w; height = h; channels = c;
        data.assign(static_cast<size_t>(w) * h * c, 0);
    }

    size_t bytes() const { return data.size(); }
    size_t stride() const { return static_cast<size_t>(width) * channels; }
    bool empty() const { return width == 0 || height == 0; }

    void fill(uint8_t v) { std::memset(data.data(), v, data.size()); }
};
