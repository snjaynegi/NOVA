#pragma once

#include <windows.h>
#include <wrl.h>
#include <string>
#include <memory>
#include <atomic>
#include <thread>
#include "AppConfig.h"
#include "Pipeline.h"
#include "Capture.h"
#include "Upscaler.h"
#include "FrameGenerator.h"

// Forward declarations
struct ICoreWebView2Controller;
struct ICoreWebView2;

class WindowManager {
public:
    WindowManager(HINSTANCE hInstance);
    ~WindowManager();

    bool initialize(int nCmdShow);
    int runMessageLoop();

    void togglePipeline();
    void startPipeline();
    void stopPipeline();
    void saveConfig(const AppConfig& cfg);

    void sendTelemetry(double fps, double latencyMs, long long frameCount, size_t outputBytes);
    void sendLog(const std::string& msg, const std::string& type = "info");
    std::string encodeFrameToJpegBase64(const Image& img);

private:
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void initWebView();
    void onWebMessage(const std::wstring& message);
    void pipelineWorker();

    HINSTANCE m_hInstance;
    HWND m_hWnd = nullptr;
    AppConfig m_config;
    ULONG_PTR m_gdiplusToken = 0;

    Microsoft::WRL::ComPtr<ICoreWebView2Controller> m_webviewController;
    Microsoft::WRL::ComPtr<ICoreWebView2> m_webview;

    std::atomic<bool> m_pipelineRunning{false};
    std::unique_ptr<std::thread> m_workerThread;

    std::shared_ptr<Pipeline> m_pipeline;
    std::shared_ptr<Capture> m_captureStage;
    std::shared_ptr<Upscaler> m_upscalerStage;
    std::shared_ptr<FrameGenerator> m_frameGenStage;
};
