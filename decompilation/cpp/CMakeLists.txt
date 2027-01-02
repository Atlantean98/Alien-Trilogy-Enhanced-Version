cmake_minimum_required(VERSION 3.20)
project(TrilogyRecovered LANGUAGES CXX)
# bgfx's sources have very long paths; deep folders can pass Windows' 260-character limit (fetched with core.longpaths,
# but some tools still struggle). Say so plainly instead of failing later with a missing-file compiler error.
string(LENGTH "${CMAKE_BINARY_DIR}" TRILOGY_BUILD_PATH_LENGTH)
if(WIN32 AND TRILOGY_BUILD_PATH_LENGTH GREATER 100)
    message(WARNING "The build folder's path is ${TRILOGY_BUILD_PATH_LENGTH} characters long. If the build fails with a missing file, "
                    "move the repository to a short folder such as C:/src/Alien-Trilogy-Enhanced-Version and configure again.")
endif()
# Keep this machine's folders out of the binaries: source, build and toolchain paths that the compiler records
# (debug info, lambda names, header asserts) are rewritten to short relative names.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    get_filename_component(TRILOGY_TOOLCHAIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(TRILOGY_TOOLCHAIN "${TRILOGY_TOOLCHAIN}" DIRECTORY)
    add_compile_options("-ffile-prefix-map=${CMAKE_BINARY_DIR}=build" "-ffile-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=." "-ffile-prefix-map=${TRILOGY_TOOLCHAIN}=toolchain")
    add_compile_options($<$<CONFIG:Release>:-gline-tables-only>)   # line tables to decode crash offsets; packaging strips the shipped copy and keeps this one
endif()
add_library(trilogy_recovered STATIC OriginalUtilities.cpp InputRepeat.cpp RuntimeCallbacks.cpp TaskScheduler.cpp PlayerMovement.cpp WorldMovement.cpp PlayerStates.cpp PlayerControl.cpp WeaponRuntime.cpp ProjectileRuntime.cpp ProjectileSimulation.cpp CombatRuntime.cpp PlayerDamage.cpp DropRendering.cpp PickupRuntime.cpp PickupScene.cpp SoftwareRendering.cpp RenderCommands.cpp PolygonRasterizer.cpp ShaderSpans.cpp LevelLoading.cpp EnemyRuntime.cpp EnemyConstruction.cpp EnemyAI.cpp EnemySpecialTasks.cpp EnemyTask.cpp EnemyMovement.cpp DoorRuntime.cpp)
target_compile_features(trilogy_recovered PUBLIC cxx_std_20)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(trilogy_recovered PRIVATE -O2 -fwrapv)
endif()
target_include_directories(trilogy_recovered PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
enable_testing()
add_executable(recovered_checks tests.cpp)
target_link_libraries(recovered_checks PRIVATE trilogy_recovered)
add_test(NAME recovered_checks COMMAND recovered_checks)
if(WIN32)
    add_library(behavior_probe SHARED behavior_probe.cpp)
    target_link_libraries(behavior_probe PRIVATE trilogy_recovered)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    set_source_files_properties(PolygonRasterizer.cpp PROPERTIES COMPILE_OPTIONS "-fwrapv")
else()
    message(FATAL_ERROR "Polygon recovery requires a compiler supporting -fwrapv")
endif()

if(WIN32)
    set(BGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BGFX_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(BGFX_BUILD_TOOLS_GEOMETRY OFF CACHE BOOL "" FORCE)
    set(BGFX_BUILD_TOOLS_TEXTURE OFF CACHE BOOL "" FORCE)
    set(BGFX_INSTALL OFF CACHE BOOL "" FORCE)
    set(BGFX_CONFIG_VIDEO OFF CACHE BOOL "" FORCE)
    add_subdirectory(../third_party/bgfx.cmake ${CMAKE_BINARY_DIR}/bgfx)
    target_compile_options(bgfx PRIVATE -O2)
    target_compile_options(bx PRIVATE -O2)
    target_compile_options(bimg PRIVATE -O2)
    # The game's icon: tools/package/icon.ico when you have it locally (the original game's; git-ignored, never
    # published in the repository), else the project's own tools/package/public-icon.ico.
    enable_language(RC)
    # Release downloads build with -DTRILOGY_PUBLIC_ICON=ON, so the original's icon never ships inside the game.
    option(TRILOGY_PUBLIC_ICON "Use the project's own icon even when the original's is present (release downloads)" OFF)
    set(TRILOGY_ICON "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/package/icon.ico")
    if(TRILOGY_PUBLIC_ICON OR NOT EXISTS "${TRILOGY_ICON}")
        set(TRILOGY_ICON "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/package/public-icon.ico")
    endif()
    file(WRITE "${CMAKE_BINARY_DIR}/game_icon.rc" "1 ICON \"${TRILOGY_ICON}\"\n")
    add_executable(recovered_level_explorer WIN32 "${CMAKE_BINARY_DIR}/game_icon.rc" LevelExplorer.cpp ExplorerPs1Memory.cpp ExplorerCoop.cpp ExplorerController.cpp ExplorerGpu.cpp ExplorerEnemies.cpp ExplorerAssets.cpp ExplorerAudio.cpp ExplorerHud.cpp ExplorerLogic.cpp ExplorerLighting.cpp ExplorerPickups.cpp ExplorerObjects.cpp ExplorerMission.cpp ExplorerMenu.cpp ExplorerPresentation.cpp)
    set_property(SOURCE LevelExplorer.cpp APPEND PROPERTY OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/CoopSecureTransport.cs;${CMAKE_CURRENT_SOURCE_DIR}/../../tools/build_coop_transport.ps1")
    set(SDL3_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/sdl3/SDL3-3.4.20/x86_64-w64-mingw32")
    target_include_directories(recovered_level_explorer PRIVATE "${SDL3_ROOT}/include")
    target_link_libraries(recovered_level_explorer PRIVATE "${SDL3_ROOT}/lib/libSDL3.dll.a")
    add_custom_command(TARGET recovered_level_explorer POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SDL3_ROOT}/bin/SDL3.dll" "$<TARGET_FILE_DIR:recovered_level_explorer>/SDL3.dll")
    add_custom_command(TARGET recovered_level_explorer POST_BUILD COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/build_coop_transport.ps1" -OutputDirectory "$<TARGET_FILE_DIR:recovered_level_explorer>")
    set_target_properties(recovered_level_explorer PROPERTIES OUTPUT_NAME recovered_world_explorer)
    FetchContent_GetProperties(bgfx SOURCE_DIR TRILOGY_BGFX_SOURCE)
    include(../third_party/bgfx.cmake/cmake/bgfxToolUtils.cmake)
    bgfx_compile_shaders(TYPE VERTEX SHADERS shaders/vs_world.sc VARYING_DEF ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc INCLUDE_DIRS ${TRILOGY_BGFX_SOURCE}/src PROFILES s_5_0 spirv OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build/shaders OUT_FILES_VAR GPU_VS)
    bgfx_compile_shaders(TYPE FRAGMENT SHADERS shaders/fs_world.sc VARYING_DEF ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc INCLUDE_DIRS ${TRILOGY_BGFX_SOURCE}/src PROFILES s_5_0 spirv OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build/shaders OUT_FILES_VAR GPU_FS)
    bgfx_compile_shaders(TYPE FRAGMENT SHADERS shaders/fs_photo_depth.sc shaders/fs_photo_dof.sc VARYING_DEF ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc INCLUDE_DIRS ${TRILOGY_BGFX_SOURCE}/src PROFILES s_5_0 spirv OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build/shaders OUT_FILES_VAR PHOTO_FS)
    bgfx_compile_shaders(TYPE FRAGMENT SHADERS shaders/fs_bloom_bright.sc shaders/fs_bloom_blur.sc shaders/fs_bloom_combine.sc VARYING_DEF ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc INCLUDE_DIRS ${TRILOGY_BGFX_SOURCE}/src PROFILES s_5_0 spirv OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build/shaders OUT_FILES_VAR BLOOM_FS)
    bgfx_compile_shaders(TYPE FRAGMENT SHADERS shaders/fs_ssao.sc shaders/fs_ssao_apply.sc VARYING_DEF ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc INCLUDE_DIRS ${TRILOGY_BGFX_SOURCE}/src PROFILES s_5_0 spirv OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build/shaders OUT_FILES_VAR SSAO_FS)
    target_sources(recovered_level_explorer PRIVATE ${GPU_VS} ${GPU_FS} ${PHOTO_FS} ${BLOOM_FS} ${SSAO_FS})
    target_compile_options(recovered_level_explorer PRIVATE -O2)
    target_link_libraries(recovered_level_explorer PRIVATE trilogy_recovered bgfx ws2_32 advapi32 user32 gdi32 shell32 msimg32 ole32 uuid windowscodecs avrt cabinet bcrypt)
    # Service Record signatures (ExplorerService.h): the key is a local file, never committed. Release builds need it.
    set(TRILOGY_SERVICE_KEY_FILE "${CMAKE_CURRENT_SOURCE_DIR}/ServiceKey.txt")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${TRILOGY_SERVICE_KEY_FILE}")
    if(EXISTS "${TRILOGY_SERVICE_KEY_FILE}")
        file(STRINGS "${TRILOGY_SERVICE_KEY_FILE}" TRILOGY_SERVICE_KEY LIMIT_COUNT 1)
        target_compile_definitions(recovered_level_explorer PRIVATE "TRILOGY_SERVICE_KEY=\"${TRILOGY_SERVICE_KEY}\"")
    endif()
endif()

# ---------------------------------------------------------------------------
# Linux port (additive branch: the Windows build above is untouched).
#
#   * bgfx: same flags as the Windows branch (examples/tests/geometry/texture tools
#     and the install target off); bx/bimg/bgfx are fetched by bgfx.cmake itself.
#   * shaders: the Vulkan-capable "spirv" profile instead of Windows' "s_5_0"
#     (Direct3D) + "spirv" pair. ExplorerGpu.cpp reads build/shaders/spirv for the
#     Vulkan backend on every platform, so one profile covers Linux's renderers
#     (Vulkan and OpenGL, both enabled by bgfx's own Linux defaults).
#   * SDL3: built from the official 3.4.20 source (the repo ships prebuilt mingw
#     binaries for the Windows build only). Fetch the source once:
#       curl -L -o decompilation/third_party/sdl3/SDL3-3.4.20.tar.gz \
#            https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20.tar.gz
#       tar xzf decompilation/third_party/sdl3/SDL3-3.4.20.tar.gz
#       mv decompilation/third_party/sdl3/SDL3-3.4.20 decompilation/third_party/sdl3/SDL3-3.4.20-src
#     (that folder is git-ignored; see the repository .gitignore).
#   * The host executable keeps the Windows source list and output name
#     (recovered_world_explorer); the Windows-only pieces (icon .rc, the WIN32
#     subsystem, the PowerShell co-op step) are simply not there. The co-op
#     transport helper is a C# program with no Linux build yet: TRILOGY_BUILD_COOP
#     exists for parity, and on Linux the co-op code compiles as a documented stub
#     (ExplorerCoop.cpp) so the game runs without it.
# ---------------------------------------------------------------------------
if(LINUX)
    enable_language(C)   # SDL3's sources are C
    set(BGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BGFX_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(BGFX_BUILD_TOOLS_GEOMETRY OFF CACHE BOOL "" FORCE)
    set(BGFX_BUILD_TOOLS_TEXTURE OFF CACHE BOOL "" FORCE)
    set(BGFX_INSTALL OFF CACHE BOOL "" FORCE)
    set(BGFX_CONFIG_VIDEO OFF CACHE BOOL "" FORCE)
    add_subdirectory(../third_party/bgfx.cmake ${CMAKE_BINARY_DIR}/bgfx)
    target_compile_options(bgfx PRIVATE -O2)
    target_compile_options(bx PRIVATE -O2)
    target_compile_options(bimg PRIVATE -O2)

    set(SDL3_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/sdl3/SDL3-3.4.20-src")
    if(NOT EXISTS "${SDL3_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR
            "SDL3 3.4.20 source not found at ${SDL3_SOURCE_DIR}. Fetch it as described in the comment above this block.")
    endif()
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_VIDEO ON CACHE BOOL "" FORCE)     # windows, displays and input
    set(SDL_AUDIO ON CACHE BOOL "" FORCE)     # SDL3 audio (PipeWire/ALSA/Pulse, dummy last) feeds the Linux mixer port
    set(SDL_POWER OFF CACHE BOOL "" FORCE)
    set(SDL_JOYSTICK ON CACHE BOOL "" FORCE)  # the gamepad layer (ExplorerController)
    set(SDL_HAPTIC OFF CACHE BOOL "" FORCE)
    set(SDL_SENSOR OFF CACHE BOOL "" FORCE)
    set(SDL_CAMERA OFF CACHE BOOL "" FORCE)
    set(SDL_GPU OFF CACHE BOOL "" FORCE)
    set(SDL_RENDER OFF CACHE BOOL "" FORCE)
    set(SDL_VULKAN OFF CACHE BOOL "" FORCE)   # bgfx talks to Vulkan itself
    set(SDL_OPENGLES OFF CACHE BOOL "" FORCE)
    set(SDL_IBUS OFF CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    add_subdirectory(${SDL3_SOURCE_DIR} ${CMAKE_BINARY_DIR}/sdl3)

    find_package(ZLIB QUIET)                  # the Linux compression backend (ExplorerCompression.h)
    if(NOT ZLIB_FOUND)
        message(FATAL_ERROR "zlib is required for the Linux build (replay/movie compression backend)")
    endif()
    find_package(Threads REQUIRED)

    add_executable(recovered_level_explorer
        LevelExplorer.cpp ExplorerPs1Memory.cpp ExplorerCoop.cpp ExplorerController.cpp
        ExplorerGpu.cpp ExplorerEnemies.cpp ExplorerAssets.cpp ExplorerAudio.cpp ExplorerHud.cpp
        ExplorerLogic.cpp ExplorerLighting.cpp ExplorerPickups.cpp ExplorerObjects.cpp
        ExplorerMission.cpp ExplorerMenu.cpp ExplorerPresentation.cpp)
    set_target_properties(recovered_level_explorer PROPERTIES OUTPUT_NAME recovered_world_explorer)
    target_compile_options(recovered_level_explorer PRIVATE -O2)
    # On Linux the host sources' #include <windows.h> resolves to the shim in
    # linux_compat/, which pulls in Win32Compat.h (the portable Win32 layer).
    # This directory is added only here, so the Windows build is untouched.
    # third_party/stb carries the public-domain PNG codec for the Linux HD textures.
    target_include_directories(recovered_level_explorer PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/linux_compat" "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/stb")

    # The co-op transport helper (tools/build_coop_transport.ps1 + CoopSecureTransport.cs) is
    # Windows-only today; on Linux it is never built and the co-op code is a stub.
    option(TRILOGY_BUILD_COOP "Build the co-op transport helper (C# via PowerShell; Windows only today)" OFF)
    if(TRILOGY_BUILD_COOP AND NOT WIN32)
        message(WARNING "TRILOGY_BUILD_COOP is set but the co-op transport has no Linux build yet; ignoring it (co-op stays stubbed).")
    endif()

    include(../third_party/bgfx.cmake/cmake/bgfxToolUtils.cmake)
    FetchContent_GetProperties(bgfx SOURCE_DIR TRILOGY_BGFX_SOURCE)
    bgfx_compile_shaders(TYPE VERTEX SHADERS shaders/vs_world.sc VARYING_DEF ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc INCLUDE_DIRS ${TRILOGY_BGFX_SOURCE}/src PROFILES spirv OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build/shaders OUT_FILES_VAR GPU_VS)
    bgfx_compile_shaders(TYPE FRAGMENT SHADERS shaders/fs_world.sc VARYING_DEF ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc INCLUDE_DIRS ${TRILOGY_BGFX_SOURCE}/src PROFILES spirv OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build/shaders OUT_FILES_VAR GPU_FS)
    bgfx_compile_shaders(TYPE FRAGMENT SHADERS shaders/fs_photo_depth.sc shaders/fs_photo_dof.sc VARYING_DEF ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc INCLUDE_DIRS ${TRILOGY_BGFX_SOURCE}/src PROFILES spirv OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build/shaders OUT_FILES_VAR PHOTO_FS)
    bgfx_compile_shaders(TYPE FRAGMENT SHADERS shaders/fs_bloom_bright.sc shaders/fs_bloom_blur.sc shaders/fs_bloom_combine.sc VARYING_DEF ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc INCLUDE_DIRS ${TRILOGY_BGFX_SOURCE}/src PROFILES spirv OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build/shaders OUT_FILES_VAR BLOOM_FS)
    bgfx_compile_shaders(TYPE FRAGMENT SHADERS shaders/fs_ssao.sc shaders/fs_ssao_apply.sc VARYING_DEF ${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc INCLUDE_DIRS ${TRILOGY_BGFX_SOURCE}/src PROFILES spirv OUTPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/build/shaders OUT_FILES_VAR SSAO_FS)
    target_sources(recovered_level_explorer PRIVATE ${GPU_VS} ${GPU_FS} ${PHOTO_FS} ${BLOOM_FS} ${SSAO_FS})

    target_link_libraries(recovered_level_explorer PRIVATE trilogy_recovered bgfx SDL3::SDL3 ZLIB::ZLIB Threads::Threads)

    # The Windows build signs the Service Record with a local key file; the Linux build uses the
    # portable SHA-256 path in ExplorerService.h instead, so the key stays Windows-only.
endif()
