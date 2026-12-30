add_executable(Sandbox Main.cpp Editor/EditorChecks.cpp Workbench/WorkbenchChecks.cpp)

target_link_libraries(Sandbox PRIVATE QuoinCode)
target_compile_options(Sandbox PRIVATE ${QuoinCompileOptions})
target_precompile_headers(Sandbox PRIVATE <PCH/PCH.h>)

if(QuoinBuildInterface)
    add_custom_command(TARGET Sandbox POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/ThirdParty/Fonts"
                "$<TARGET_FILE_DIR:Sandbox>/Assets/Fonts"
    )
endif()

add_test(NAME SandboxCoreChecks COMMAND Sandbox)
