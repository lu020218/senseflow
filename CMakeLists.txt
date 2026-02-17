cmake_minimum_required(VERSION 3.28)
project(senseflow)

set(CMAKE_CXX_STANDARD 17)

include_directories(${CMAKE_JS_INC})
include_directories(${CMAKE_SOURCE_DIR}/node_modules/node-addon-api)

set(SOURCES
    src/addon.cpp
    src/IntelliSense.cpp
    src/WinUtils.cpp
    src/core/EventAggregator.cpp
    src/core/Emitter.cpp
    src/core/HookService.cpp
    src/core/PolicyEngine.cpp
    src/context/UIAProvider.cpp
    src/context/ClipboardProvider.cpp
    src/context/ContextProvider.cpp
)

add_library(addon SHARED ${SOURCES})

if(WIN32)
    target_link_libraries(addon PRIVATE uiautomationcore ole32)
endif()

