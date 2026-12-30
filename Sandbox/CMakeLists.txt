add_executable(Sandbox Main.cpp Editor/EditorChecks.cpp)

target_link_libraries(Sandbox PRIVATE QuoinCode)
target_compile_options(Sandbox PRIVATE ${QuoinCompileOptions})
target_precompile_headers(Sandbox PRIVATE <PCH/PCH.h>)

add_test(NAME SandboxCoreChecks COMMAND Sandbox)
