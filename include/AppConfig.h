#pragma once
// NOVA iGPU Enhancer - configuration

#include <string>
#include <fstream>
#include <sstream>

struct AppConfig {
    // ---- Capture -------------------------------------------------------
    int captureWidth   = 1280;   // internal render / capture width
    int captureHeight  = 720;    // internal render / capture height
    int outputWidth    = 1920;
    int outputHeight   = 1080;

    // ---- Models --------------------------------------------------------
    std::string srModelPath = "models/sr_x2.onnx";   // 2x super-resolution
    std::string fiModelPath = "models/rife_lite.onnx"; // optional frame-gen
    bool enableFrameGeneration = true;

    // ---- Performance ---------------------------------------------------
    int  scaleFactor   = 2;      // 2 = 720p -> 1080p-ish (2x)
    bool preferDirectML = true;  // use Intel Iris Xe via DirectML when possible
    int  workerThreads  = 2;
    int  targetFps      = 60;    // pipeline budget target

    // ---- Debug ---------------------------------------------------------
    bool showStats = true;

    // Minimal "key=value" config loader. Unknown keys are ignored.
    static AppConfig loadOrDefault(const std::string& path) {
        AppConfig cfg;
        std::ifstream in(path);
        if (!in.is_open()) return cfg;

        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string key = trim(line.substr(0, eq));
            std::string val = trim(line.substr(eq + 1));

            if      (key == "captureWidth")        cfg.captureWidth   = std::stoi(val);
            else if (key == "captureHeight")       cfg.captureHeight  = std::stoi(val);
            else if (key == "outputWidth")         cfg.outputWidth    = std::stoi(val);
            else if (key == "outputHeight")        cfg.outputHeight   = std::stoi(val);
            else if (key == "srModelPath")         cfg.srModelPath    = val;
            else if (key == "fiModelPath")         cfg.fiModelPath    = val;
            else if (key == "enableFrameGeneration") cfg.enableFrameGeneration = (val == "1" || val == "true");
            else if (key == "scaleFactor")         cfg.scaleFactor    = std::stoi(val);
            else if (key == "preferDirectML")      cfg.preferDirectML = (val == "1" || val == "true");
            else if (key == "workerThreads")       cfg.workerThreads  = std::stoi(val);
            else if (key == "targetFps")           cfg.targetFps      = std::stoi(val);
            else if (key == "showStats")           cfg.showStats      = (val == "1" || val == "true");
        }
        return cfg;
    }

private:
    static std::string trim(const std::string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        size_t b = s.find_last_not_of(" \t\r\n");
        if (a == std::string::npos) return "";
        return s.substr(a, b - a + 1);
    }
};
