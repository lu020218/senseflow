{
    "targets": [
        {
            "target_name": "addon",
            "sources": [
                "src/addon.cpp",
                "src/IntelliSense.cpp",
                "src/WinUtils.cpp",
                "src/core/EventAggregator.cpp",
                "src/core/Emitter.cpp",
                "src/core/HookService.cpp",
                "src/core/PolicyEngine.cpp",
                "src/context/UIAProvider.cpp",
                "src/context/ClipboardProvider.cpp",
                "src/context/ContextProvider.cpp"
            ],
            "include_dirs": ["<!@(node -p \"require('node-addon-api').include\")"],
            "dependencies": ["<!(node -p \"require('node-addon-api').gyp\")"],
            "defines": ["NAPI_CPP_EXCEPTIONS"],
            "libraries": ["-luiautomationcore", "-lole32"],
            "cflags_cc": ["/utf-8", "/EHsc"],
            "msvs_settings": {
                "VCCLCompilerTool": {
                    "AdditionalOptions": ["/utf-8", "/EHsc"]
                }
            }
        }
    ]
}
