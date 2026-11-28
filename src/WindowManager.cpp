#include "WindowManager.h"
#include <dwmapi.h>
#include <wrl/event.h>
#include <WebView2.h>
#include <gdiplus.h>
#include <filesystem>
#include <sstream>
#include <iostream>
#include <chrono>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "gdiplus.lib")

#define IDI_APP_ICON 101
#define HOTKEY_TOGGLE_ID 1001

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif
#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif

using namespace Microsoft::WRL;

static WindowManager* g_pInstance = nullptr;

WindowManager::WindowManager(HINSTANCE hInstance)
    : m_hInstance(hInstance) {
    g_pInstance = this;
    m_config = AppConfig::loadOrDefault("config.cfg");

    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::GdiplusStartup(&m_gdiplusToken, &gdiplusStartupInput, NULL);
}

WindowManager::~WindowManager() {
    stopPipeline();
    if (m_hWnd) {
        UnregisterHotKey(m_hWnd, HOTKEY_TOGGLE_ID);
    }
    if (m_gdiplusToken) {
        Gdiplus::GdiplusShutdown(m_gdiplusToken);
        m_gdiplusToken = 0;
    }
    g_pInstance = nullptr;
}

LRESULT CALLBACK WindowManager::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (g_pInstance && msg == WM_HOTKEY && wParam == HOTKEY_TOGGLE_ID) {
        g_pInstance->togglePipeline();
        return 0;
    }

    switch (msg) {
    case WM_SIZE: {
        if (g_pInstance && g_pInstance->m_webviewController) {
            RECT bounds;
            GetClientRect(hWnd, &bounds);
            g_pInstance->m_webviewController->put_Bounds(bounds);
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
}

bool WindowManager::initialize(int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"NovaEnhancerWindow";

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = m_hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(m_hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    wc.hIconSm = LoadIcon(m_hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);

    RegisterClassExW(&wc);

    int windowWidth = 1060;
    int windowHeight = 700;
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int posX = (screenWidth - windowWidth) / 2;
    int posY = (screenHeight - windowHeight) / 2;

    // Frameless styled window with resize borders
    m_hWnd = CreateWindowExW(
        WS_EX_APPWINDOW,
        CLASS_NAME,
        L"NOVA iGPU Enhancer",
        WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_VISIBLE,
        posX, posY, windowWidth, windowHeight,
        nullptr, nullptr, m_hInstance, nullptr
    );

    if (!m_hWnd) return false;

    // Enable Windows 11 Immersive Dark Mode and Rounded Corners
    BOOL darkMode = TRUE;
    DwmSetWindowAttribute(m_hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkMode, sizeof(darkMode));
    
    int cornerPreference = DWMWCP_ROUND;
    DwmSetWindowAttribute(m_hWnd, DWMWA_WINDOW_CORNER_PREFERENCE, &cornerPreference, sizeof(cornerPreference));

    // Register Global Hotkey (Ctrl + Shift + V)
    RegisterHotKey(m_hWnd, HOTKEY_TOGGLE_ID, MOD_CONTROL | MOD_SHIFT, 'V');

    ShowWindow(m_hWnd, nCmdShow);
    UpdateWindow(m_hWnd);

    initWebView();
    return true;
}

static void DebugLog(const std::string& msg) {
    std::ofstream f("nova_debug.log", std::ios::app);
    if (f.is_open()) {
        f << msg << std::endl;
    }
}

void WindowManager::initWebView() {
    DebugLog("initWebView called");
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::filesystem::path appDir = std::filesystem::path(exePath).parent_path();
    
    // Use local AppData to avoid OneDrive sync lock issues
    wchar_t* localAppData = nullptr;
    size_t len = 0;
    std::filesystem::path dataDir;
    if (_wdupenv_s(&localAppData, &len, L"LOCALAPPDATA") == 0 && localAppData) {
        dataDir = std::filesystem::path(localAppData) / "NOVA_iGPU_Enhancer" / "webview_data";
        free(localAppData);
    } else {
        dataDir = appDir / "webview_data";
    }

    std::error_code ec;
    std::filesystem::create_directories(dataDir, ec);

    DebugLog("dataDir: " + dataDir.string());

    HRESULT envHr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr,
        dataDir.c_str(),
        nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [this, appDir](HRESULT result, ICoreWebView2Environment* env) -> HRESULT {
                std::stringstream ss;
                ss << "CreateCoreWebView2EnvironmentWithOptions completed. result=0x" << std::hex << result << " env=" << env;
                DebugLog(ss.str());

                if (FAILED(result) || !env) {
                    DebugLog("Failed to create WebView2 environment!");
                    return result;
                }

                HRESULT ctrlHr = env->CreateCoreWebView2Controller(
                    m_hWnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [this, appDir](HRESULT res, ICoreWebView2Controller* controller) -> HRESULT {
                            std::stringstream ss2;
                            ss2 << "CreateCoreWebView2Controller completed. res=0x" << std::hex << res << " ctrl=" << controller;
                            DebugLog(ss2.str());

                            if (FAILED(res) || !controller) return res;

                            m_webviewController = controller;
                            m_webviewController->get_CoreWebView2(&m_webview);

                            RECT bounds;
                            GetClientRect(m_hWnd, &bounds);
                            m_webviewController->put_Bounds(bounds);
                            m_webviewController->put_IsVisible(TRUE);

                            // Configure Settings
                            ComPtr<ICoreWebView2Settings> settings;
                            m_webview->get_Settings(&settings);
                            if (settings) {
                                settings->put_IsScriptEnabled(TRUE);
                                settings->put_AreDefaultScriptDialogsEnabled(TRUE);
                                settings->put_IsWebMessageEnabled(TRUE);
                                settings->put_AreDevToolsEnabled(TRUE);
                            }

                            // Auto-grant permissions (e.g. screen capture, media)
                            EventRegistrationToken permToken;
                            m_webview->add_PermissionRequested(
                                Callback<ICoreWebView2PermissionRequestedEventHandler>(
                                    [](ICoreWebView2* /*sender*/, ICoreWebView2PermissionRequestedEventArgs* args) -> HRESULT {
                                        args->put_State(COREWEBVIEW2_PERMISSION_STATE_ALLOW);
                                        return S_OK;
                                    }).Get(), &permToken);

                            // Hook WebMessageReceived
                            EventRegistrationToken token;
                            m_webview->add_WebMessageReceived(
                                Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                    [this](ICoreWebView2* sender, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                                        LPWSTR messageRaw;
                                        args->TryGetWebMessageAsString(&messageRaw);
                                        if (messageRaw) {
                                            onWebMessage(messageRaw);
                                            CoTaskMemFree(messageRaw);
                                        }
                                        return S_OK;
                                    }).Get(), &token);

                            // Set virtual host mapping for clean, secure local asset loading
                            std::filesystem::path uiDir = appDir / "ui";
                            if (!std::filesystem::exists(uiDir)) {
                                uiDir = std::filesystem::current_path() / "ui";
                            }
                            
                            ComPtr<ICoreWebView2_3> webview3;
                            if (SUCCEEDED(m_webview.As(&webview3)) && webview3) {
                                HRESULT mapHr = webview3->SetVirtualHostNameToFolderMapping(
                                    L"nova.local",
                                    uiDir.c_str(),
                                    COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW
                                );
                                DebugLog("SetVirtualHostNameToFolderMapping result: 0x" + std::to_string(mapHr));
                            }

                            // Listen for navigation completed
                            EventRegistrationToken navToken;
                            m_webview->add_NavigationCompleted(
                                Callback<ICoreWebView2NavigationCompletedEventHandler>(
                                    [](ICoreWebView2* /*sender*/, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                                        BOOL isSuccess = FALSE;
                                        COREWEBVIEW2_WEB_ERROR_STATUS status = COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN;
                                        args->get_IsSuccess(&isSuccess);
                                        args->get_WebErrorStatus(&status);
                                        std::stringstream nss;
                                        nss << "NavigationCompleted: success=" << isSuccess << " errorStatus=" << (int)status;
                                        DebugLog(nss.str());
                                        return S_OK;
                                    }).Get(), &navToken);

                            // Navigate to UI
                            std::filesystem::path htmlPath = uiDir / "index.html";
                            DebugLog("Loading UI from: " + htmlPath.string());

                            // Try virtual host first, or fallback to file URL
                            std::wstring url = L"https://nova.local/index.html";
                            if (!webview3) {
                                url = L"file:///" + htmlPath.wstring();
                                for (auto& ch : url) {
                                    if (ch == L'\\') ch = L'/';
                                }
                            }
                            m_webview->Navigate(url.c_str());

                            return S_OK;
                        }).Get());
                return S_OK;
            }).Get());
    std::stringstream sInit;
    sInit << "CreateCoreWebView2EnvironmentWithOptions initiated: 0x" << std::hex << envHr;
    DebugLog(sInit.str());
}

void WindowManager::onWebMessage(const std::wstring& message) {
    if (message.find(L"\"action\":\"minimize\"") != std::wstring::npos) {
        ShowWindow(m_hWnd, SW_MINIMIZE);
    }
    else if (message.find(L"\"action\":\"maximize\"") != std::wstring::npos) {
        WINDOWPLACEMENT wp = { sizeof(WINDOWPLACEMENT) };
        GetWindowPlacement(m_hWnd, &wp);
        if (wp.showCmd == SW_SHOWMAXIMIZED) {
            ShowWindow(m_hWnd, SW_RESTORE);
        } else {
            ShowWindow(m_hWnd, SW_MAXIMIZE);
        }
    }
    else if (message.find(L"\"action\":\"close\"") != std::wstring::npos) {
        DestroyWindow(m_hWnd);
    }
    else if (message.find(L"\"action\":\"startWindowDrag\"") != std::wstring::npos) {
        ReleaseCapture();
        SendMessage(m_hWnd, WM_SYSCOMMAND, 0xF012 /* SC_MOVE + HTCAPTION */, 0);
    }
    else if (message.find(L"\"action\":\"startPipeline\"") != std::wstring::npos) {
        startPipeline();
    }
    else if (message.find(L"\"action\":\"stopPipeline\"") != std::wstring::npos) {
        stopPipeline();
    }
    else if (message.find(L"\"action\":\"saveConfig\"") != std::wstring::npos) {
        saveConfig(m_config);
        sendLog("Saved configuration to config.cfg", "success");
    }
}

void WindowManager::togglePipeline() {
    if (m_pipelineRunning) {
        stopPipeline();
        if (m_webview) {
            m_webview->ExecuteScript(L"window.onNovaLog && window.onNovaLog('Pipeline stopped via hotkey.', 'warning');", nullptr);
            m_webview->ExecuteScript(L"window.onNovaTelemetry && window.onNovaTelemetry({ isRunning: false });", nullptr);
        }
    } else {
        startPipeline();
        if (m_webview) {
            m_webview->ExecuteScript(L"window.onNovaLog && window.onNovaLog('Pipeline started via hotkey.', 'success');", nullptr);
            m_webview->ExecuteScript(L"window.onNovaTelemetry && window.onNovaTelemetry({ isRunning: true });", nullptr);
        }
    }
}

void WindowManager::startPipeline() {
    if (m_pipelineRunning) return;

    m_pipelineRunning = true;
    m_workerThread = std::make_unique<std::thread>(&WindowManager::pipelineWorker, this);
}

void WindowManager::stopPipeline() {
    if (!m_pipelineRunning) return;

    m_pipelineRunning = false;
    if (m_workerThread && m_workerThread->joinable()) {
        m_workerThread->join();
    }
    m_workerThread.reset();
}

void WindowManager::pipelineWorker() {
    m_pipeline = std::make_shared<Pipeline>();
    m_pipeline->setWorkerThreads(m_config.workerThreads);

    m_captureStage = std::make_shared<Capture>(m_config.captureWidth, m_config.captureHeight);
    m_upscalerStage = std::make_shared<Upscaler>(m_config.srModelPath, m_config.preferDirectML);
    m_frameGenStage = std::make_shared<FrameGenerator>(m_config.fiModelPath, m_config.enableFrameGeneration);

    m_pipeline->addStage(m_captureStage);
    m_pipeline->addStage(m_upscalerStage);
    m_pipeline->addStage(m_frameGenStage);

    bool captureInit = m_captureStage->initialize();
    bool upscalerInit = m_upscalerStage->initialize(m_config.scaleFactor);
    bool frameGenInit = m_frameGenStage->initialize();

    sendLog(captureInit ? "DX11 Desktop Duplication active." : "Desktop Duplication in background/fallback mode.",
            captureInit ? "success" : "warning");
    if (m_config.enableFrameGeneration) {
        sendLog(frameGenInit ? "NOVA-FG Hardware Engine active (Iris Xe SM 5.0 Compute)." : "NOVA-FG in fallback mode.",
                frameGenInit ? "success" : "warning");
    }

    Image inFrame, outFrame;
    LARGE_INTEGER freq, lastTime, currentTime;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&lastTime);

    long long frameCount = 0;
    double smoothedFps = 60.0;
    double smoothedLatency = 16.6;

    while (m_pipelineRunning) {
        QueryPerformanceCounter(&currentTime);
        double deltaSec = static_cast<double>(currentTime.QuadPart - lastTime.QuadPart) / freq.QuadPart;
        lastTime = currentTime;

        double currentFps = (deltaSec > 0.0001) ? (1.0 / deltaSec) : 60.0;
        if (currentFps > 120.0) currentFps = 120.0;
        smoothedFps = 0.9 * smoothedFps + 0.1 * currentFps;
        smoothedLatency = 0.9 * smoothedLatency + 0.1 * (deltaSec * 1000.0);

        if (captureInit && upscalerInit) {
            m_pipeline->run(inFrame, outFrame);
        }

        frameCount++;

        // Stream real captured game frame to Cinema UI at ~20 FPS
        if (frameCount % 3 == 0 && m_webview && outFrame.width > 0 && !outFrame.data.empty()) {
            std::string dataUrl = encodeFrameToJpegBase64(outFrame);
            if (!dataUrl.empty()) {
                std::wstring wscript = L"window.onNovaLiveFrame && window.onNovaLiveFrame('" +
                    std::wstring(dataUrl.begin(), dataUrl.end()) + L"');";
                m_webview->ExecuteScript(wscript.c_str(), nullptr);
            }
        }

        if (frameCount % 6 == 0) {
            sendTelemetry(smoothedFps, smoothedLatency, frameCount, outFrame.bytes());
        }

        // Target FPS throttle
        int delayMs = (m_config.targetFps > 0) ? (1000 / m_config.targetFps) : 16;
        if (delayMs > 0) Sleep(delayMs);
    }

    if (captureInit) m_captureStage->cleanup();
    if (upscalerInit) m_upscalerStage->cleanup();
    m_frameGenStage->cleanup();
}

static int GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    UINT num = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;
    auto pImageCodecInfo = (Gdiplus::ImageCodecInfo*)(malloc(size));
    if (!pImageCodecInfo) return -1;
    Gdiplus::GetImageEncoders(num, size, pImageCodecInfo);
    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
            *pClsid = pImageCodecInfo[j].Clsid;
            free(pImageCodecInfo);
            return j;
        }
    }
    free(pImageCodecInfo);
    return -1;
}

static std::string Base64Encode(const BYTE* buf, unsigned int bufLen) {
    static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string ret;
    int i = 0, j = 0;
    BYTE c3[3], c4[4];

    while (bufLen--) {
        c3[i++] = *(buf++);
        if (i == 3) {
            c4[0] = (c3[0] & 0xfc) >> 2;
            c4[1] = ((c3[0] & 0x03) << 4) + ((c3[1] & 0xf0) >> 4);
            c4[2] = ((c3[1] & 0x0f) << 2) + ((c3[2] & 0xc0) >> 6);
            c4[3] = c3[2] & 0x3f;
            for (i = 0; i < 4; i++) ret += b64[c4[i]];
            i = 0;
        }
    }
    if (i) {
        for (j = i; j < 3; j++) c3[j] = '\0';
        c4[0] = (c3[0] & 0xfc) >> 2;
        c4[1] = ((c3[0] & 0x03) << 4) + ((c3[1] & 0xf0) >> 4);
        c4[2] = ((c3[1] & 0x0f) << 2) + ((c3[2] & 0xc0) >> 6);
        for (j = 0; j < i + 1; j++) ret += b64[c4[j]];
        while ((i++ < 3)) ret += '=';
    }
    return ret;
}

std::string WindowManager::encodeFrameToJpegBase64(const Image& img) {
    if (img.width <= 0 || img.height <= 0 || img.data.empty()) return "";

    int w = img.width;
    int h = img.height;
    std::vector<BYTE> bgr(w * h * 3);
    for (int i = 0; i < w * h; ++i) {
        bgr[i * 3 + 0] = img.data[i * 3 + 2]; // B
        bgr[i * 3 + 1] = img.data[i * 3 + 1]; // G
        bgr[i * 3 + 2] = img.data[i * 3 + 0]; // R
    }

    Gdiplus::Bitmap bitmap(w, h, w * 3, PixelFormat24bppRGB, bgr.data());

    CLSID jpgClsid;
    if (GetEncoderClsid(L"image/jpeg", &jpgClsid) < 0) return "";

    Gdiplus::EncoderParameters encoderParams;
    encoderParams.Count = 1;
    encoderParams.Parameter[0].Guid = Gdiplus::EncoderQuality;
    encoderParams.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
    encoderParams.Parameter[0].NumberOfValues = 1;
    ULONG quality = 65;
    encoderParams.Parameter[0].Value = &quality;

    IStream* pStream = nullptr;
    if (CreateStreamOnHGlobal(NULL, TRUE, &pStream) != S_OK) return "";

    bitmap.Save(pStream, &jpgClsid, &encoderParams);

    STATSTG stat;
    pStream->Stat(&stat, STATFLAG_NONAME);
    ULONG streamSize = (ULONG)stat.cbSize.QuadPart;

    std::vector<BYTE> buffer(streamSize);
    LARGE_INTEGER liZero = {};
    pStream->Seek(liZero, STREAM_SEEK_SET, NULL);
    ULONG bytesRead = 0;
    pStream->Read(buffer.data(), streamSize, &bytesRead);
    pStream->Release();

    return "data:image/jpeg;base64," + Base64Encode(buffer.data(), bytesRead);
}

void WindowManager::sendTelemetry(double fps, double latencyMs, long long frameCount, size_t outputBytes) {
    if (!m_webview) return;

    std::wstringstream wss;
    wss << L"window.onNovaTelemetry && window.onNovaTelemetry({"
        << L"fps: " << fps << L","
        << L"latency: " << latencyMs << L","
        << L"frameCount: " << frameCount << L","
        << L"outputBytes: " << outputBytes << L","
        << L"isRunning: true"
        << L"});";

    m_webview->ExecuteScript(wss.str().c_str(), nullptr);
}

void WindowManager::sendLog(const std::string& msg, const std::string& type) {
    if (!m_webview) return;

    std::wstring wmsg(msg.begin(), msg.end());
    std::wstring wtype(type.begin(), type.end());

    std::wstringstream wss;
    wss << L"window.onNovaLog && window.onNovaLog('" << wmsg << L"', '" << wtype << L"');";
    m_webview->ExecuteScript(wss.str().c_str(), nullptr);
}

void WindowManager::saveConfig(const AppConfig& cfg) {
    m_config = cfg;
    std::ofstream out("config.cfg");
    if (!out.is_open()) return;

    out << "captureWidth=" << cfg.captureWidth << "\n";
    out << "captureHeight=" << cfg.captureHeight << "\n";
    out << "outputWidth=" << cfg.outputWidth << "\n";
    out << "outputHeight=" << cfg.outputHeight << "\n";
    out << "srModelPath=" << cfg.srModelPath << "\n";
    out << "fiModelPath=" << cfg.fiModelPath << "\n";
    out << "enableFrameGeneration=" << (cfg.enableFrameGeneration ? "true" : "false") << "\n";
    out << "scaleFactor=" << cfg.scaleFactor << "\n";
    out << "preferDirectML=" << (cfg.preferDirectML ? "true" : "false") << "\n";
    out << "workerThreads=" << cfg.workerThreads << "\n";
    out << "targetFps=" << cfg.targetFps << "\n";
    out << "showStats=" << (cfg.showStats ? "true" : "false") << "\n";
}
