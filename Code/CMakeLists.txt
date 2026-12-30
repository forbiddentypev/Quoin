file(GLOB_RECURSE QuoinSources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

if(NOT QuoinBuildInterface)
    list(FILTER QuoinSources EXCLUDE REGEX "/(Interface|Platform/Dialogs)/.*\\.cpp$")
endif()

add_library(QuoinCode STATIC ${QuoinSources})

# Code/ resolves <PCH/...> and <System/...>; the repository root resolves <Code/Code.h>.
target_include_directories(QuoinCode PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}"
)

target_compile_features(QuoinCode PUBLIC cxx_std_20)
target_compile_options(QuoinCode PRIVATE ${QuoinCompileOptions})
target_precompile_headers(QuoinCode PRIVATE <PCH/PCH.h>)

# forkpty lives in libutil on some systems.
if(UNIX)
    find_library(QuoinUtilLibrary util)
    if(QuoinUtilLibrary)
        target_link_libraries(QuoinCode PUBLIC ${QuoinUtilLibrary})
    endif()
endif()

if(QuoinBuildInterface)
    # A local prebuilt SDL3 may live in ThirdParty/SDL3; otherwise the system one is used.
    find_package(SDL3 REQUIRED CONFIG HINTS "${PROJECT_SOURCE_DIR}/ThirdParty/SDL3")

    set(QuoinImGui "${PROJECT_SOURCE_DIR}/ThirdParty/ImGui")
    if(NOT EXISTS "${QuoinImGui}/imgui.cpp")
        message(FATAL_ERROR "Dear ImGui is missing. Run: git submodule update --init ThirdParty/ImGui")
    endif()

    # Only the core and the two backends in use. No demo.
    add_library(ImGui STATIC
        "${QuoinImGui}/imgui.cpp"
        "${QuoinImGui}/imgui_draw.cpp"
        "${QuoinImGui}/imgui_tables.cpp"
        "${QuoinImGui}/imgui_widgets.cpp"
        "${QuoinImGui}/backends/imgui_impl_sdl3.cpp"
        "${QuoinImGui}/backends/imgui_impl_sdlrenderer3.cpp"
    )
    target_include_directories(ImGui SYSTEM PUBLIC "${QuoinImGui}" "${QuoinImGui}/backends")
    # 32-bit characters so input outside the basic plane is kept.
    target_compile_definitions(ImGui PUBLIC IMGUI_USE_WCHAR32 IMGUI_DISABLE_DEMO_WINDOWS)
    target_link_libraries(ImGui PUBLIC SDL3::SDL3)

    target_link_libraries(QuoinCode PRIVATE ImGui)
    target_compile_definitions(QuoinCode PUBLIC QuoinHasInterface)
    # Used when no Assets folder sits beside the executable.
    target_compile_definitions(QuoinCode PRIVATE QuoinFontDirectory="${PROJECT_SOURCE_DIR}/ThirdParty/Fonts")
endif()
