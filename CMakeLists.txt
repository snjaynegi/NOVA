cmake_minimum_required(VERSION 3.18)
project(NOVA_iGPU_Enhancer LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# ONNX Runtime DirectML
# ---------------------------------------------------------------------------
set(ONNXRUNTIME_ROOT "" CACHE PATH "Root directory of ONNX Runtime installation")

if(NOT ONNXRUNTIME_ROOT AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/onnxruntime")
    set(ONNXRUNTIME_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/onnxruntime")
endif()

if(ONNXRUNTIME_ROOT)
    include_directories(${ONNXRUNTIME_ROOT}/include)
    link_directories(${ONNXRUNTIME_ROOT}/lib)
endif()

# ---------------------------------------------------------------------------
# WebView2 SDK
# ---------------------------------------------------------------------------
set(WEBVIEW2_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/webview2/build/native")
if(EXISTS "${WEBVIEW2_ROOT}")
    include_directories(${WEBVIEW2_ROOT}/include)
endif()

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

file(GLOB SOURCES "src/*.cpp")
set(RESOURCES "${CMAKE_CURRENT_SOURCE_DIR}/resources/resource.rc")

add_executable(${PROJECT_NAME} WIN32 ${SOURCES} ${RESOURCES})

# Windows platform & graphics libraries
target_link_libraries(${PROJECT_NAME}
    dxgi
    d3d11
    d3dcompiler
    version
    dwmapi
    shlwapi
    gdiplus
    gdi32
)

# WebView2 static loader
if(EXISTS "${WEBVIEW2_ROOT}/x64/WebView2LoaderStatic.lib")
    target_link_libraries(${PROJECT_NAME} "${WEBVIEW2_ROOT}/x64/WebView2LoaderStatic.lib")
endif()

# ONNX Runtime + DirectML
if(ONNXRUNTIME_ROOT)
    target_link_libraries(${PROJECT_NAME} onnxruntime)
    if(EXISTS "${ONNXRUNTIME_ROOT}/lib/onnxruntime_providers_dml.lib")
        target_link_libraries(${PROJECT_NAME} onnxruntime_providers_dml)
    endif()

    if(EXISTS "${ONNXRUNTIME_ROOT}/bin/onnxruntime.dll")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ONNXRUNTIME_ROOT}/bin/onnxruntime.dll"
            $<TARGET_FILE_DIR:${PROJECT_NAME}>)
    endif()
endif()

# Copy UI assets, shaders, and config to output directory and root
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/ui"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/ui"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/config.cfg"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/config.cfg"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "$<TARGET_FILE:${PROJECT_NAME}>"
    "${CMAKE_CURRENT_SOURCE_DIR}/NOVA-iGPU-Enhancer.exe"
)
