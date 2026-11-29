cmake_minimum_required(VERSION 3.25)

project(
  WorldDesignStudio
  DESCRIPTION "世界设计工作室引擎核心"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(WDS_BUILD_MODERN_STUDIO "Build the Qt desktop workbench" OFF)
option(WDS_BUILD_W15_LAB "Build the W15 TCP/TLS server and layer preview" OFF)
option(WDS_BUILD_RAYLIB_PREVIEW "Build the experimental raylib scene player" OFF)
option(WDS_BUILD_WINDOWS_PLAYER "Build the statically linked Windows x64 export runtime" OFF)
option(WDS_BUILD_POSIX_PLAYER "Build the native Linux x64 or macOS arm64 export runtime" OFF)
if(MSVC AND NOT WDS_BUILD_MODERN_STUDIO AND NOT WDS_BUILD_W15_LAB)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
if(WDS_BUILD_POSIX_PLAYER)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    set(wds_export_target linux-x64)
    set(wds_export_os "Ubuntu 24.04 x64")
    set(wds_gl_version 3.3)
    set(wds_export_graphics "OpenGL ${wds_gl_version} via X11")
  elseif(APPLE AND CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64" AND
         (NOT CMAKE_OSX_ARCHITECTURES OR CMAKE_OSX_ARCHITECTURES STREQUAL "arm64"))
    set(wds_export_target macos-arm64)
    set(wds_export_os "macOS 15 arm64")
    set(wds_gl_version 2.1)
    set(wds_export_graphics "OpenGL ${wds_gl_version} via Cocoa")
  else()
    message(FATAL_ERROR "Native POSIX exports require a Linux x64 or macOS arm64 desktop build.")
  endif()
endif()
if(WDS_BUILD_WINDOWS_PLAYER)
  if(NOT MSVC OR NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64" OR WDS_BUILD_MODERN_STUDIO OR WDS_BUILD_W15_LAB)
    message(FATAL_ERROR "Build the Windows player in a separate MSVC x64 build with Qt disabled.")
  endif()
  set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
endif()

# 编译告警统一挂在接口目标上，后续引擎目标直接链接即可继承同一组规则。
add_library(wds_compile_options INTERFACE)
if(MSVC)
  # /Zc:__cplusplus 让 __cplusplus 反映真实的 /std:c++20 模式，否则恒为 199711L。
  target_compile_options(wds_compile_options INTERFACE /W4 /WX /Zc:__cplusplus /utf-8)
else()
  target_compile_options(
    wds_compile_options
    INTERFACE -Wall -Wextra -Wpedantic -Werror
  )
endif()
if(EMSCRIPTEN)
  target_compile_options(wds_compile_options INTERFACE -fexceptions)
endif()

# 构建骨架的冒烟程序：只验证编译、链接、C++ 标准模式与 CTest 链路。
add_executable(wds_smoke tests/smoke.cpp)
target_link_libraries(wds_smoke PRIVATE wds_compile_options)

enable_testing()
add_test(NAME smoke COMMAND wds_smoke)

add_library(wds_m0 STATIC src/plugin_host.cpp src/project_store.cpp src/workspace.cpp)
target_include_directories(wds_m0 PUBLIC src)
target_link_libraries(wds_m0 PRIVATE wds_compile_options)

add_executable(wds_cli src/cli.cpp)
target_link_libraries(wds_cli PRIVATE wds_m0 wds_compile_options)

add_library(wds_png STATIC third_party/lodepng/lodepng.cpp)
target_include_directories(wds_png SYSTEM PUBLIC third_party/lodepng)
target_compile_definitions(wds_png PUBLIC
  LODEPNG_NO_COMPILE_ENCODER
  LODEPNG_NO_COMPILE_DISK
  LODEPNG_NO_COMPILE_ANCILLARY_CHUNKS
)

add_library(wds_project STATIC
  src/platform_project.cpp src/project_io.cpp src/project_export.cpp src/project_operations.cpp
  src/asset_import.cpp src/project_diff.cpp
  src/behavior.cpp src/signal_circuit.cpp src/tile_world.cpp src/voxel_palette.cpp
  src/workshop.cpp src/workshop_document.cpp
  src/scene_play.cpp src/expedition.cpp src/expedition_document.cpp)
target_include_directories(wds_project PUBLIC src)
target_include_directories(wds_project SYSTEM PRIVATE third_party/nlohmann)
target_link_libraries(wds_project PRIVATE wds_compile_options wds_png wds_m0)
target_link_libraries(wds_cli PRIVATE wds_project)
target_include_directories(wds_cli SYSTEM PRIVATE third_party/nlohmann)

if(EMSCRIPTEN)
  set(web_source "${CMAKE_CURRENT_SOURCE_DIR}/examples/web-garden")
  set(garden_source "${CMAKE_CURRENT_SOURCE_DIR}/examples/w25-lab")
  set(web_output "${CMAKE_CURRENT_BINARY_DIR}/web-garden")
  add_executable(wds_web_runtime "${web_source}/wasm.cpp")
  target_link_libraries(wds_web_runtime PRIVATE wds_project wds_compile_options)
  target_include_directories(wds_web_runtime SYSTEM PRIVATE third_party/nlohmann)
  set_target_properties(wds_web_runtime PROPERTIES
    OUTPUT_NAME garden-engine SUFFIX ".mjs" RUNTIME_OUTPUT_DIRECTORY "${web_output}")
  target_link_options(wds_web_runtime PRIVATE
    -fexceptions --no-entry -sMODULARIZE=1 -sEXPORT_ES6=1 -sALLOW_MEMORY_GROWTH=1
    -sEXPORTED_RUNTIME_METHODS=ccall
    "SHELL:--embed-file \"${garden_source}/assets@/garden/assets\""
    "SHELL:--embed-file \"${garden_source}/wds.project.json@/garden/wds.project.json\"")
  set_property(TARGET wds_web_runtime APPEND PROPERTY LINK_DEPENDS
    "${garden_source}/assets/entry.json" "${garden_source}/assets/expedition.json"
    "${garden_source}/wds.project.json")
  add_custom_target(wds_web_garden
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${web_source}/index.html" "${web_source}/garden.css" "${web_source}/garden.js"
      "${web_output}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${web_source}/wasm-runtime.mjs" "${web_output}/garden-runtime.mjs"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE" "${web_output}/WDS-LICENSE.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CMAKE_CURRENT_SOURCE_DIR}/third_party/nlohmann/LICENSE.MIT" "${web_output}/JSON-LICENSE.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lodepng/LICENSE" "${web_output}/PNG-LICENSE.txt"
    DEPENDS wds_web_runtime
    VERBATIM)
endif()

install(TARGETS wds_cli RUNTIME DESTINATION bin COMPONENT Tools)
install(FILES src/plugin_host.hpp src/plugin_host.cpp
  DESTINATION share/wds/plugin-sdk/src COMPONENT PluginSDK)
install(FILES examples/plugin-sdk/CMakeLists.txt examples/plugin-sdk/demo.cpp
  examples/plugin-sdk/palette_abi.h examples/plugin-sdk/native_palette.cpp
  examples/plugin-sdk/native_demo.cpp examples/plugin-sdk/verify_store.cmake
  examples/plugin-sdk/README.md LICENSE DESTINATION share/wds/plugin-sdk COMPONENT PluginSDK)

if(WIN32 OR WDS_BUILD_POSIX_PLAYER)
  set(kit_spec "${CMAKE_CURRENT_SOURCE_DIR}/cmake/windows-x64-runtime.json")
  file(READ "${kit_spec}" WDS_NATIVE_RUNTIME_SPEC)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${kit_spec}")
  if(WIN32)
    set(wds_export_target windows-x64)
    set(wds_player_name Play.exe)
    set(wds_gl_version 3.3)
    target_link_libraries(wds_project PRIVATE bcrypt)
  else()
    set(wds_player_name Play)
    target_compile_definitions(wds_project PUBLIC WDS_POSIX_EXPORT)
    if(NOT APPLE)
      find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)
      target_link_libraries(wds_project PRIVATE OpenSSL::Crypto)
    endif()
    string(JSON WDS_NATIVE_RUNTIME_SPEC SET "${WDS_NATIVE_RUNTIME_SPEC}" target "\"${wds_export_target}\"")
    string(JSON WDS_NATIVE_RUNTIME_SPEC SET "${WDS_NATIVE_RUNTIME_SPEC}" runtime_id "\"wds-scene-${wds_export_target}-v1\"")
    string(JSON WDS_NATIVE_RUNTIME_SPEC SET "${WDS_NATIVE_RUNTIME_SPEC}" minimum_environment os "\"${wds_export_os}\"")
    string(JSON WDS_NATIVE_RUNTIME_SPEC SET "${WDS_NATIVE_RUNTIME_SPEC}" minimum_environment graphics "\"OpenGL ${wds_gl_version}\"")
    string(JSON WDS_NATIVE_RUNTIME_SPEC SET "${WDS_NATIVE_RUNTIME_SPEC}" graphics_module "\"${wds_export_graphics}\"")
    string(JSON dependency_count LENGTH "${WDS_NATIVE_RUNTIME_SPEC}" dependencies)
    math(EXPR runtime_dependency "${dependency_count} - 1")
    string(JSON WDS_NATIVE_RUNTIME_SPEC SET "${WDS_NATIVE_RUNTIME_SPEC}" dependencies ${runtime_dependency}
      [[{"id":"cxx-runtime","linkage":"system"}]])
    set(kit_spec "${CMAKE_CURRENT_BINARY_DIR}/generated/${wds_export_target}-runtime.json")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
    file(CONFIGURE OUTPUT "${kit_spec}" CONTENT "${WDS_NATIVE_RUNTIME_SPEC}\n" @ONLY)
  endif()
  configure_file(cmake/native-runtime-spec.hpp.in generated/native_runtime_spec.hpp @ONLY)
  target_include_directories(wds_project PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
endif()

if(WDS_BUILD_RAYLIB_PREVIEW OR WDS_BUILD_WINDOWS_PLAYER OR WDS_BUILD_POSIX_PLAYER)
  enable_language(C)
  if(WDS_BUILD_WINDOWS_PLAYER OR WDS_BUILD_POSIX_PLAYER)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Link the packaged raylib statically" FORCE)
    set(PLATFORM Desktop CACHE STRING "Build the desktop runtime" FORCE)
    set(USE_EXTERNAL_GLFW OFF CACHE STRING "Use the GLFW bundled with raylib" FORCE)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
      set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "Use X11 for the initial Linux runtime" FORCE)
    endif()
    set(OPENGL_VERSION "${wds_gl_version}" CACHE STRING "Graphics API for the desktop runtime" FORCE)
    set(CUSTOMIZE_BUILD ON CACHE BOOL "Build only the raylib features used by the player" FORCE)
    foreach(feature USE_AUDIO SUPPORT_MODULE_RAUDIO SUPPORT_MODULE_RMODELS SUPPORT_CLIPBOARD_IMAGE
          SUPPORT_FILEFORMAT_PNG SUPPORT_FILEFORMAT_GIF SUPPORT_FILEFORMAT_QOI SUPPORT_FILEFORMAT_TTF
          SUPPORT_FILEFORMAT_FNT SUPPORT_SCREEN_CAPTURE SUPPORT_GIF_RECORDING SUPPORT_IMAGE_EXPORT
          SUPPORT_COMPRESSION_API SUPPORT_RPRAND_GENERATOR)
      set(${feature} OFF CACHE BOOL "Exclude unused desktop runtime features" FORCE)
    endforeach()
  endif()
  include(cmake/raylib.cmake)
endif()
if(WDS_BUILD_RAYLIB_PREVIEW)
  add_executable(wds_player_preview src/player_preview.cpp src/expedition_view.cpp)
  target_link_libraries(wds_player_preview PRIVATE raylib wds_project wds_compile_options)
  if(MINGW)
    target_link_options(wds_player_preview PRIVATE -municode)
  endif()
endif()
if(WDS_BUILD_WINDOWS_PLAYER OR WDS_BUILD_POSIX_PLAYER)
  add_executable(wds_player WIN32 src/player_preview.cpp src/player_package.cpp src/expedition_view.cpp)
  target_compile_definitions(wds_player PRIVATE WDS_PACKAGED_PLAYER)
  target_link_libraries(wds_player PRIVATE raylib wds_project wds_compile_options)
  if(WIN32)
    target_link_libraries(wds_player PRIVATE user32)
    set(runtime_component WindowsRuntime)
  else()
    set(runtime_component NativeRuntime)
  endif()
  set(kit_script "${CMAKE_CURRENT_SOURCE_DIR}/cmake/player-kit.cmake")
  set(runtime_kit "$<TARGET_FILE_DIR:wds_player>/wds-runtime/${wds_export_target}")
  install(DIRECTORY "${runtime_kit}" DESTINATION bin/wds-runtime
    USE_SOURCE_PERMISSIONS COMPONENT ${runtime_component})
  set_property(TARGET wds_player APPEND PROPERTY LINK_DEPENDS
    "${kit_script}" "${kit_spec}" "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lodepng/LICENSE"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/nlohmann/LICENSE.MIT"
    "${raylib_SOURCE_DIR}/LICENSE" "${raylib_SOURCE_DIR}/src/external/glfw/LICENSE.md")
  add_custom_command(TARGET wds_player POST_BUILD
    COMMAND ${CMAKE_COMMAND}
      "-DPLAYER=$<TARGET_FILE:wds_player>" "-DOUTPUT=${runtime_kit}" "-DLINKER=${CMAKE_LINKER}"
      "-DREPO=${CMAKE_CURRENT_SOURCE_DIR}" "-DRAYLIB=${raylib_SOURCE_DIR}" "-DSPEC=${kit_spec}"
      "-DTOOLCHAIN=${CMAKE_CXX_COMPILER_VERSION}" "-DSYSTEM=${CMAKE_SYSTEM_NAME}"
      "-DNAME=${wds_player_name}"
      -P "${kit_script}"
    VERBATIM)
  if(WIN32)
    install(DIRECTORY "${runtime_kit}" DESTINATION wds-runtime COMPONENT WindowsRuntime)
  endif()
endif()

if(WDS_BUILD_MODERN_STUDIO)
  find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets LinguistTools)
  include(GNUInstallDirs)
  qt_add_executable(wds_studio_modern WIN32 MACOSX_BUNDLE
    src/studio/main.cpp
    src/studio/asset_preview.cpp
    src/studio/bridge.cpp
    src/studio/i18n/language.cpp
    src/studio/output_panel.cpp
    src/studio/palette_dialog.cpp
    src/studio/resource_panel.cpp
    src/studio/scene_tree.cpp
    src/studio/theme/theme.cpp
    src/studio/viewport.cpp
    src/studio/voxel_viewport.cpp
    src/studio/workshop_dialog.cpp
  )
  set_target_properties(wds_studio_modern PROPERTIES AUTOMOC ON)
  target_link_libraries(wds_studio_modern PRIVATE Qt6::Widgets wds_project wds_compile_options)
  add_executable(wds_palette_tool examples/plugin-sdk/native_demo.cpp)
  target_link_libraries(wds_palette_tool PRIVATE wds_m0 ${CMAKE_DL_LIBS})
  target_compile_definitions(wds_palette_tool PRIVATE
    WDS_PALETTE_MODULE_SUFFIX="${CMAKE_SHARED_MODULE_SUFFIX}")
  if(MINGW)
    target_link_options(wds_palette_tool PRIVATE -municode)
  endif()
  foreach(palette IN ITEMS daylight overcast obsolete)
    add_library(wds_test_palette_${palette} MODULE examples/plugin-sdk/native_palette.cpp)
    target_compile_definitions(wds_test_palette_${palette} PRIVATE WDS_BUILD_PALETTE)
  endforeach()
  target_compile_definitions(wds_test_palette_daylight PRIVATE WDS_SAMPLE_ABI=1 WDS_SAMPLE_BLUE=0xc0)
  target_compile_definitions(wds_test_palette_overcast PRIVATE WDS_SAMPLE_ABI=1 WDS_SAMPLE_BLUE=0x60)
  target_compile_definitions(wds_test_palette_obsolete PRIVATE WDS_SAMPLE_ABI=0 WDS_SAMPLE_BLUE=0xff)
  add_dependencies(wds_studio_modern wds_cli wds_palette_tool
    wds_test_palette_daylight wds_test_palette_overcast wds_test_palette_obsolete)
  qt_add_resources(wds_studio_modern studio_theme PREFIX "/studio" BASE "src/studio"
    FILES src/studio/theme/workbench.qss)
  qt_add_translations(wds_studio_modern
    SOURCE_TARGETS wds_studio_modern
    TS_FILES src/studio/i18n/workbench_zh_CN.ts
    RESOURCE_PREFIX "/studio/i18n")
  set(studio_deploy_options)
  if(WIN32)
    list(APPEND studio_deploy_options DEPLOY_TOOL_OPTIONS --include-plugins qoffscreen)
  elseif(APPLE)
    # The bundle uses the same sibling CLI lookup as the other standalone builds.
    set_property(TARGET wds_studio_modern APPEND PROPERTY LINK_DEPENDS
      "$<TARGET_FILE:wds_cli>" "$<TARGET_FILE:wds_palette_tool>")
    add_custom_command(TARGET wds_studio_modern POST_BUILD
      COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:wds_cli>" "$<TARGET_FILE_DIR:wds_studio_modern>"
      COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "$<TARGET_FILE:wds_palette_tool>" "$<TARGET_FILE_DIR:wds_studio_modern>"
      VERBATIM)
  else()
    set_target_properties(wds_studio_modern PROPERTIES
      INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
  endif()
  if(WDS_BUILD_POSIX_PLAYER)
    add_dependencies(wds_studio_modern wds_player)
    if(APPLE)
      set(studio_runtime "wds_studio_modern.app/Contents/MacOS/wds-runtime")
      add_custom_command(TARGET wds_studio_modern POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${runtime_kit}"
          "$<TARGET_FILE_DIR:wds_studio_modern>/wds-runtime/${wds_export_target}"
        VERBATIM)
    else()
      set(studio_runtime "${CMAKE_INSTALL_BINDIR}/wds-runtime")
    endif()
    install(DIRECTORY "${runtime_kit}" DESTINATION "${studio_runtime}"
      USE_SOURCE_PERMISSIONS COMPONENT Workbench)
  endif()
  install(CODE [[
    if(NOT IS_ABSOLUTE "${CMAKE_INSTALL_PREFIX}")
      get_filename_component(CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}" ABSOLUTE)
    endif()
  ]] COMPONENT Workbench)
  install(TARGETS wds_studio_modern
    BUNDLE DESTINATION . COMPONENT Workbench
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT Workbench)
  if(APPLE)
    install(PROGRAMS "$<TARGET_FILE:wds_cli>" "$<TARGET_FILE:wds_palette_tool>"
      DESTINATION "wds_studio_modern.app/Contents/MacOS" COMPONENT Workbench)
    install(FILES "$<TARGET_FILE:Qt6::QOffscreenIntegrationPlugin>"
      DESTINATION "wds_studio_modern.app/Contents/PlugIns/platforms" COMPONENT Workbench)
  else()
    install(TARGETS wds_cli wds_palette_tool
      RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}" COMPONENT Workbench)
    if(UNIX)
      install(FILES "$<TARGET_FILE:Qt6::QOffscreenIntegrationPlugin>"
        DESTINATION "plugins/platforms" COMPONENT Workbench)
    endif()
  endif()
  install(FILES LICENSE DESTINATION . COMPONENT Workbench)
  install(FILES third_party/nlohmann/LICENSE.MIT DESTINATION licenses
    RENAME nlohmann-json.txt COMPONENT Workbench)
  install(FILES third_party/lodepng/LICENSE DESTINATION licenses
    RENAME lodepng.txt COMPONENT Workbench)
  install(DIRECTORY examples/scene-editing examples/voxel-workyard examples/w25-lab
    DESTINATION examples COMPONENT Workbench
    FILES_MATCHING PATTERN "*.json" PATTERN "*.txt" PATTERN "__pycache__" EXCLUDE)
  qt_generate_deploy_app_script(TARGET wds_studio_modern OUTPUT_SCRIPT studio_deploy
    NO_UNSUPPORTED_PLATFORM_ERROR ${studio_deploy_options})
  install(SCRIPT "${studio_deploy}" COMPONENT Workbench)
  add_test(NAME workbench_behavior_smoke COMMAND wds_studio_modern --smoke
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/shared-behavior"
    "${CMAKE_CURRENT_BINARY_DIR}/w11-workbench.png")
  add_test(NAME workbench_smoke COMMAND wds_studio_modern --smoke
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/reef-delivery")
  add_test(NAME workbench_voxel_smoke COMMAND wds_studio_modern --smoke
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/voxel-workshop")
  add_test(NAME workbench_workyard_smoke COMMAND wds_studio_modern --smoke
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/voxel-workyard")
  set_tests_properties(workbench_behavior_smoke workbench_smoke workbench_voxel_smoke
    workbench_workyard_smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 25)
endif()

if(WDS_BUILD_W15_LAB)
  find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets Network)
  add_executable(wds_w15_server examples/w15-lab/server.cpp examples/w15-lab/campaign.cpp)
  target_link_libraries(wds_w15_server PRIVATE Qt6::Network wds_project wds_compile_options)
  target_include_directories(wds_w15_server SYSTEM PRIVATE third_party/nlohmann)
  qt_add_executable(wds_w15_layers WIN32 examples/w15-lab/layers.cpp)
  target_link_libraries(wds_w15_layers PRIVATE Qt6::Widgets wds_compile_options)
  find_package(Python3 3.10 QUIET COMPONENTS Interpreter)
  if(Python3_Interpreter_FOUND)
    add_test(NAME w15_runtime_lab COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/examples/w15-lab/probe.py"
      --cli $<TARGET_FILE:wds_cli> --server $<TARGET_FILE:wds_w15_server>
      --layers $<TARGET_FILE:wds_w15_layers> --output "${CMAKE_CURRENT_BINARY_DIR}/w15-evidence")
    set_tests_properties(w15_runtime_lab PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_test(NAME w15_tls_lab COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/examples/w15-lab/tls_probe.py"
      --server $<TARGET_FILE:wds_w15_server> --work "${CMAKE_CURRENT_BINARY_DIR}")
    set_tests_properties(w15_tls_lab PROPERTIES TIMEOUT 90)
  endif()
endif()

add_library(wds_voxel STATIC src/voxel_world.cpp src/voxel_terrain.cpp src/voxel_dynamics.cpp src/sandbox_rules.cpp src/voxel_content.cpp)
target_include_directories(wds_voxel PUBLIC src)
target_link_libraries(wds_voxel PRIVATE wds_compile_options)
target_link_libraries(wds_project PRIVATE wds_voxel)

if(WIN32)
  if(MINGW)
    target_link_options(wds_cli PRIVATE -municode)
  endif()
  add_executable(wds_editor WIN32 src/windows_editor.cpp)
  target_link_libraries(wds_editor PRIVATE wds_m0 wds_compile_options shell32 user32 gdi32)
  if(MINGW)
    target_link_options(wds_editor PRIVATE -municode)
  endif()
  set(wds_gui_option -DGUI=$<TARGET_FILE:wds_editor>)

  add_executable(wds_sandbox WIN32 src/windows_sandbox.cpp)
  target_link_libraries(wds_sandbox PRIVATE wds_voxel wds_compile_options user32 gdi32 shell32)
  if(MINGW)
    target_link_options(wds_sandbox PRIVATE -municode)
  endif()
  install(TARGETS wds_sandbox RUNTIME DESTINATION .)
endif()

install(TARGETS wds_cli RUNTIME DESTINATION .)
install(FILES LICENSE DESTINATION .)
install(FILES third_party/nlohmann/LICENSE.MIT DESTINATION licenses RENAME nlohmann-json.txt)
install(FILES third_party/lodepng/LICENSE DESTINATION licenses RENAME lodepng.txt)

add_executable(wds_plugin_test tests/plugin_host.cpp)
target_link_libraries(wds_plugin_test PRIVATE wds_m0 wds_compile_options)
add_test(NAME plugin_host COMMAND wds_plugin_test)

add_executable(wds_voxel_test tests/voxel_world.cpp)
target_link_libraries(wds_voxel_test PRIVATE wds_voxel wds_compile_options)
add_test(NAME voxel_world COMMAND wds_voxel_test)
add_executable(wds_workshop_test tests/workshop_projects.cpp)
target_link_libraries(wds_workshop_test PRIVATE wds_project wds_compile_options)
add_test(NAME workshop_projects COMMAND "${CMAKE_COMMAND}"
  -DPROBE=$<TARGET_FILE:wds_workshop_test>
  -DROOT=${CMAKE_CURRENT_BINARY_DIR}/workshop-projects
  -DEXAMPLES=${CMAKE_CURRENT_SOURCE_DIR}/examples
  -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/workshop_projects.cmake")

add_executable(wds_w13_probe tests/seeded_worlds.cpp)
target_link_libraries(wds_w13_probe PRIVATE wds_project wds_compile_options)
add_test(NAME seeded_worlds COMMAND "${CMAKE_COMMAND}"
  -DPROBE=$<TARGET_FILE:wds_w13_probe>
  -DROOT=${CMAKE_CURRENT_BINARY_DIR}/seeded-worlds
  -DEXAMPLES=${CMAKE_CURRENT_SOURCE_DIR}/examples
  -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/seeded_worlds.cmake")

add_executable(wds_w17_probe tests/world_ecology.cpp)
target_link_libraries(wds_w17_probe PRIVATE wds_project wds_compile_options)
add_test(NAME world_ecology COMMAND "${CMAKE_COMMAND}"
  -DPROBE=$<TARGET_FILE:wds_w17_probe>
  -DCLI=$<TARGET_FILE:wds_cli>
  -DROOT=${CMAKE_CURRENT_BINARY_DIR}/world-ecology
  -DEXAMPLES=${CMAKE_CURRENT_SOURCE_DIR}/examples/w17-worlds
  -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/world_ecology.cmake")

add_executable(wds_expedition_save tests/expedition_save.cpp)
target_link_libraries(wds_expedition_save PRIVATE wds_project wds_compile_options)
find_package(Python3 3.10 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
  if(WDS_BUILD_MODERN_STUDIO)
    add_test(NAME workbench_install COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/workbench_install.py"
      --cmake "${CMAKE_COMMAND}" --build "${CMAKE_CURRENT_BINARY_DIR}"
      --qt-config "${Qt6_DIR}" --bindir "${CMAKE_INSTALL_BINDIR}" --config "$<CONFIG>"
      --palettes "$<TARGET_FILE:wds_test_palette_daylight>"
      "$<TARGET_FILE:wds_test_palette_overcast>" "$<TARGET_FILE:wds_test_palette_obsolete>")
    set_tests_properties(workbench_install PROPERTIES TIMEOUT 170)
  endif()
  add_test(NAME expedition_replay COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/w24-expeditions/verify.py"
    --cli $<TARGET_FILE:wds_cli> --probe $<TARGET_FILE:wds_expedition_save>
    --work "${CMAKE_CURRENT_BINARY_DIR}/expedition-tests")
  add_test(NAME living_systems COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/examples/w25-lab/verify.py"
    --cli $<TARGET_FILE:wds_cli> --probe $<TARGET_FILE:wds_expedition_save>
    --work "${CMAKE_CURRENT_BINARY_DIR}/living-system-tests")
  find_package(Git QUIET)
  if(Git_FOUND)
    add_test(NAME project_collaboration COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/project_collaboration.py"
      "$<TARGET_FILE:wds_cli>" "${GIT_EXECUTABLE}" "${CMAKE_CURRENT_BINARY_DIR}/collaboration-tests")
  endif()
endif()

add_executable(wds_w12_probe EXCLUDE_FROM_ALL examples/w12-lab/probe.cpp)
target_link_libraries(wds_w12_probe PRIVATE wds_project wds_compile_options)

add_executable(wds_voxel_project_test tests/voxel_project.cpp)
target_link_libraries(wds_voxel_project_test PRIVATE wds_project wds_compile_options)
add_test(NAME voxel_project COMMAND "${CMAKE_COMMAND}"
  -DTEST=$<TARGET_FILE:wds_voxel_project_test>
  -DROOT=${CMAKE_CURRENT_BINARY_DIR}/voxel-projects
  -DEXAMPLE=${CMAKE_CURRENT_SOURCE_DIR}/examples/voxel-workshop
  -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/voxel_project.cmake")
add_test(
  NAME platform_project
  COMMAND ${CMAKE_COMMAND} -DCLI=$<TARGET_FILE:wds_cli>
          -DROOT=${CMAKE_CURRENT_BINARY_DIR}/project-fixture
          -DFIXTURES=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/project-v1
          -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/platform_project.cmake
)
add_test(
  NAME scene_play
  COMMAND ${CMAKE_COMMAND} -DCLI=$<TARGET_FILE:wds_cli>
          -DROOT=${CMAKE_CURRENT_BINARY_DIR}/scene-play
          -DEXAMPLE=${CMAKE_CURRENT_SOURCE_DIR}/examples/scene-motion
          -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/scene_play.cmake
)
add_test(NAME behavior_project COMMAND "${CMAKE_COMMAND}"
  -DCLI=$<TARGET_FILE:wds_cli>
  -DROOT=${CMAKE_CURRENT_BINARY_DIR}/behavior-projects
  -DEXAMPLE=${CMAKE_CURRENT_SOURCE_DIR}/examples/shared-behavior
  -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/behavior_project.cmake")
add_test(NAME project_request COMMAND "${CMAKE_COMMAND}"
  -DCLI=$<TARGET_FILE:wds_cli>
  -DROOT=${CMAKE_CURRENT_BINARY_DIR}/project-requests
  -DEXAMPLE=${CMAKE_CURRENT_SOURCE_DIR}/examples/scene-motion
  -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/project_request.cmake")
add_executable(wds_scene_controls_test tests/scene_controls.cpp)
target_link_libraries(wds_scene_controls_test PRIVATE wds_project wds_compile_options)
add_test(NAME scene_controls COMMAND wds_scene_controls_test
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/examples/reef-delivery")
if(WDS_BUILD_WINDOWS_PLAYER OR WDS_BUILD_POSIX_PLAYER)
  add_test(NAME project_export COMMAND "${CMAKE_COMMAND}"
    -DCLI=$<TARGET_FILE:wds_cli>
    -DKIT=${runtime_kit}
    -DTARGET=${wds_export_target}
    -DPLAYER=${wds_player_name}
    -DROOT=${CMAKE_CURRENT_BINARY_DIR}/exports
    -DEXAMPLE=${CMAKE_CURRENT_SOURCE_DIR}/examples/reef-delivery
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/project_export.cmake")
endif()
add_test(
  NAME resource_import
  COMMAND ${CMAKE_COMMAND} -DCLI=$<TARGET_FILE:wds_cli>
          -DROOT=${CMAKE_CURRENT_BINARY_DIR}/import-fixture
          -DEXAMPLE=${CMAKE_CURRENT_SOURCE_DIR}/examples/scene-editing
          -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/resource_import.cmake
)
add_test(
  NAME sandbox_rules
  COMMAND ${CMAKE_COMMAND} -DCLI=$<TARGET_FILE:wds_cli>
          -DROOT=${CMAKE_CURRENT_BINARY_DIR}/rules-fixture
          -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/sandbox_rules.cmake
)
add_test(
  NAME rename_flow
  COMMAND ${CMAKE_COMMAND} -DCLI=$<TARGET_FILE:wds_cli>
          ${wds_gui_option}
          -DROOT=${CMAKE_CURRENT_BINARY_DIR}/rename-fixture
          -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/rename_flow.cmake
)
