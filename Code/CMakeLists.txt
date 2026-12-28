file(GLOB_RECURSE QuoinSources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

add_library(QuoinCode STATIC ${QuoinSources})

# Code/ resolves <PCH/...> and <System/...>; the repository root resolves <Code/Code.h>.
target_include_directories(QuoinCode PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}"
)

target_compile_features(QuoinCode PUBLIC cxx_std_20)
target_compile_options(QuoinCode PRIVATE ${QuoinCompileOptions})
target_precompile_headers(QuoinCode PRIVATE <PCH/PCH.h>)
