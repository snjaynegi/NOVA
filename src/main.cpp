#include "WindowManager.h"
#include <windows.h>
#include <iostream>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/, LPSTR /*lpCmdLine*/, int nCmdShow) {
    // Enable Per-Monitor V2 DPI awareness for modern Windows & WebView2 alignment
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    HINSTANCE hInst = hInstance ? hInstance : GetModuleHandle(nullptr);
    WindowManager app(hInst);

    if (!app.initialize(nCmdShow ? nCmdShow : SW_SHOW)) {
        std::cerr << "Failed to initialize NOVA window." << std::endl;
        CoUninitialize();
        return -1;
    }

    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    CoUninitialize();
    return static_cast<int>(msg.wParam);
}

int main(int /*argc*/, char* /*argv*/[]) {
    return WinMain(GetModuleHandle(nullptr), nullptr, nullptr, SW_SHOW);
}
