cmake_minimum_required(VERSION 3.21)
project(WoPlay_FCEUmm LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
if(UNIX AND NOT CMAKE_CROSSCOMPILING)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
endif()
get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(FRONTEND "${ROOT}/../GBAStationEX" CACHE PATH "WoPlay SDK")
set(HOST_ROOT "${ROOT}/../woplay-mgba" CACHE PATH "Shared WoPlay Vulkan host")
set(HOST "${HOST_ROOT}/gbastation")
set(TICO "${HOST_ROOT}/tico")
find_program(WOPLAY_PYTHON NAMES python3 python py NO_CMAKE_FIND_ROOT_PATH REQUIRED)
set(resources "${CMAKE_CURRENT_BINARY_DIR}/module-resources")
file(GLOB language_sources CONFIGURE_DEPENDS "${ROOT}/tico/lang/*.json" "${TICO}/lang/*.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS prepare_resources.py
    "${ROOT}/tico/module/settings.json" "${TICO}/module/settings.json" ${language_sources})
execute_process(COMMAND "${WOPLAY_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/prepare_resources.py"
    "${ROOT}/tico" "${TICO}" "${resources}" COMMAND_ERROR_IS_FATAL ANY)
set(IMGUI "${FRONTEND}/third_party/imgui")
set(GBS_CORE_SDK_ONLY ON CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
find_package(Threads REQUIRED)
add_subdirectory("${FRONTEND}" sdk EXCLUDE_FROM_ALL)
set(GBS_THIRD_PARTY "${FRONTEND}/third_party")
set(GBS_VULKAN_GLASS ON)
include("${FRONTEND}/cmake/dependencies/GlassShaders.cmake")
foreach(option ENABLE_OPT ENABLE_HLSL ENABLE_GLSLANG_BINARIES GLSLANG_TESTS BUILD_EXTERNAL ENABLE_SPVREMAPPER GLSLANG_ENABLE_INSTALL)
    set(${option} OFF CACHE BOOL "" FORCE)
endforeach()
if(GBS_PLATFORM STREQUAL "switch")
    set(CMAKE_DISABLE_PRECOMPILE_HEADERS ON)
endif()
add_subdirectory("${TICO}/deps/glslang" glslang EXCLUDE_FROM_ALL)

set(SRC "${ROOT}/src")
set(LRC "${SRC}/drivers/libretro/libretro-common")
file(GLOB peripherals CONFIGURE_DEPENDS "${SRC}/input/*.c" "${SRC}/hdpack/*.c")
add_library(fceumm_core STATIC ${peripherals} nes_memory.c)
target_sources(fceumm_core PRIVATE
    "${SRC}/ntsc/nes_ntsc.c"
    "${SRC}/drivers/libretro/libretro.c"
    "${SRC}/drivers/libretro/libretro_dipswitch.c"
    "${SRC}/cart.c"
    "${SRC}/cheat.c"
    "${SRC}/crc32.c"
    "${SRC}/fceu-endian.c"
    "${SRC}/fceu-memory.c"
    "${SRC}/fceu.c"
    "${SRC}/fds.c"
    "${SRC}/fds_apu.c"
    "${SRC}/file.c"
    "${SRC}/filter.c"
    "${SRC}/general.c"
    "${SRC}/input.c"
    "${SRC}/md5.c"
    "${SRC}/nsf.c"
    "${SRC}/palette.c"
    "${SRC}/ppu.c"
    "${SRC}/sound.c"
    "${SRC}/state.c"
    "${SRC}/video.c"
    "${SRC}/vsuni.c"
    "${SRC}/ines.c"
    "${SRC}/unif.c"
    "${SRC}/x6502.c"
    "${LRC}/formats/png/rpng.c"
    "${LRC}/formats/dds/rdds.c"
    "${LRC}/formats/webp/rwebp.c"
    "${LRC}/formats/vp8/rvp8.c"
    "${LRC}/formats/vorbis/rvorbis.c"
    "${LRC}/formats/wav/rwav.c"
    "${LRC}/streams/trans_stream.c"
    "${LRC}/streams/trans_stream_pipe.c"
    "${LRC}/streams/trans_stream_deflate.c"
    "${LRC}/encodings/encoding_deflate.c"
    "${LRC}/streams/memory_stream.c"
    "${LRC}/compat/compat_posix_string.c"
    "${LRC}/compat/compat_snprintf.c"
    "${LRC}/compat/compat_strcasestr.c"
    "${LRC}/compat/compat_strl.c"
    "${LRC}/compat/fopen_utf8.c"
    "${LRC}/encodings/encoding_utf.c"
    "${LRC}/file/file_path.c"
    "${LRC}/file/file_path_io.c"
    "${LRC}/streams/file_stream.c"
    "${LRC}/streams/file_stream_transforms.c"
    "${LRC}/string/stdstring.c"
    "${LRC}/time/rtime.c"
    "${LRC}/vfs/vfs_implementation.c"
)
target_include_directories(fceumm_core PRIVATE "${SRC}" "${SRC}/ntsc" "${SRC}/drivers/libretro" "${SRC}/input" "${SRC}/boards" "${LRC}/include")
target_compile_definitions(fceumm_core PRIVATE __LIBRETRO__ FCEU_VERSION_NUMERIC=9900 FRONTEND_SUPPORTS_RGB565 HAVE_NTSC_FILTER HAVE_HDPACK LSB_FIRST)
# MinGW-hosted devkitA64 cannot pass all mapper objects to ar in one command.
foreach(prefix "[0-3]" "[4-9]" "[a-cA-C]" "[d-hD-H]" "[i-mI-M]" "[n-rN-R]" "[s-zS-Z]")
    file(GLOB batch CONFIGURE_DEPENDS "${SRC}/boards/${prefix}*.c")
    if(batch)
        list(LENGTH mapper_libraries index)
        set(mapper fceumm_mappers_${index})
        add_library(${mapper} STATIC ${batch})
        target_include_directories(${mapper} PRIVATE $<TARGET_PROPERTY:fceumm_core,INCLUDE_DIRECTORIES>)
        target_compile_definitions(${mapper} PRIVATE $<TARGET_PROPERTY:fceumm_core,COMPILE_DEFINITIONS>)
        list(APPEND mapper_libraries ${mapper})
    endif()
endforeach()
file(GLOB cheevos "${ROOT}/rcheevos/src/*.c" "${ROOT}/rcheevos/src/*/*.c")
list(FILTER cheevos EXCLUDE REGEX "rc_client_external\\.c$")
add_library(rcheevos STATIC ${cheevos})
target_include_directories(rcheevos PUBLIC "${ROOT}/rcheevos/include" PRIVATE "${LRC}/include")
target_compile_definitions(rcheevos PUBLIC RC_CLIENT_SUPPORTS_HASH PRIVATE md5_finish=rc_md5_finish)
include("${HOST}/desktop_module.cmake")
woplay_add_session_host(woplay-fceumm "${HOST}/shader_workspace.cpp" "${HOST}/netplay.cpp" "${HOST}/local_play.cpp" "${HOST}/link_room.cpp" "${HOST}/session_host.cpp" "${HOST}/menu_host.cpp" "${HOST}/state_store.cpp" "${HOST}/menu_effects.cpp" "${HOST}/rewind_hud.cpp"
    "${TICO}/TicoMain.cpp" "${TICO}/TicoCore.cpp" "${TICO}/UsbStorage.cpp" "${TICO}/TicoVulkan.cpp" "${TICO}/TicoShaderChain.cpp" "${TICO}/TicoSlang.cpp"
    "${TICO}/overlay/imgui_overlay.cpp" "${TICO}/overlay/overlay_ui.cpp" "${TICO}/overlay/ra_alerts.cpp" "${TICO}/overlay/tico_config.cpp" "${TICO}/overlay/translation_manager.cpp"
    "${TICO}/deps/SPIRV-Reflect/spirv_reflect.c" "${IMGUI}/backends/imgui_impl_vulkan.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/module.json")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/module.json" descriptor_json)
string(JSON core_version GET "${descriptor_json}" version)
target_compile_definitions(woplay-fceumm PRIVATE WOPLAY_HOST WOPLAY_FCEUMM IMGUI_IMPL_VULKAN_NO_PROTOTYPES TICO_APP_VERSION="${core_version}")
target_include_directories(woplay-fceumm PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated" "${FRONTEND}/modules/frontend/src/online" "${FRONTEND}/modules/rendering/src/effects"
    "${IMGUI}" "${IMGUI}/backends" "${FRONTEND}/third_party/json/include/nlohmann" "${TICO}" "${TICO}/deps" "${TICO}/deps/volk" "${TICO}/deps/vulkan-headers" "${TICO}/deps/SPIRV-Reflect" "${LRC}/include")
if(APPLE)
    set(host_core_libraries fceumm_core ${mapper_libraries})
else()
    set(host_core_libraries "-Wl,--start-group" fceumm_core ${mapper_libraries} "-Wl,--end-group")
endif()
target_link_libraries(woplay-fceumm PRIVATE gbs::core_ui ${host_core_libraries} rcheevos glslang glslang-default-resource-limits Threads::Threads)
if(GBS_PLATFORM STREQUAL "switch")
    target_sources(woplay-fceumm PRIVATE "${TICO}/TicoStubs.cpp")
    set(MESA_NVK_DIR "${ROOT}/../mesa-switch/builddir-gbs-switch" CACHE PATH "Switch Mesa NVK build")
    set(NVK "${MESA_NVK_DIR}/src/nouveau/vulkan/libvulkan.a")
    if(NOT EXISTS "${NVK}")
        message(FATAL_ERROR "Set MESA_NVK_DIR to the Switch Mesa NVK build")
    endif()
    target_compile_definitions(woplay-fceumm PRIVATE VK_USE_PLATFORM_VI_NN DISABLE_LOGGING LIBARCHIVE_STATIC)
    target_include_directories(woplay-fceumm PRIVATE "$ENV{DEVKITPRO}/portlibs/switch/include" "$ENV{DEVKITPRO}/portlibs/switch/include/SDL2"
        "${TICO}/deps/usbhsfs/include")
    target_link_directories(woplay-fceumm PRIVATE "$ENV{DEVKITPRO}/portlibs/switch/lib" "${TICO}/deps/usbhsfs/lib"
        "${MESA_NVK_DIR}/src/nouveau/lib")
    target_link_libraries(woplay-fceumm PRIVATE "${NVK}" SDL2_mixer mpg123 modplug opusfile opus vorbisidec ogg
        SDL2 archive curl sodium mbedtls mbedx509 mbedcrypto expat bz2 lzma lz4 z zstd usbhsfs usbntfs nx m)
    set_target_properties(woplay-fceumm PROPERTIES SUFFIX ".elf")
    find_program(ELF2NRO elf2nro HINTS "$ENV{DEVKITPRO}/tools/bin" REQUIRED)
    find_program(NACPTOOL nacptool HINTS "$ENV{DEVKITPRO}/tools/bin" REQUIRED)
    set(TICO_ROMFS "${CMAKE_CURRENT_BINARY_DIR}/tico-romfs")
    set(SIDEBAR_FONT "${FRONTEND}/assets/fonts/MaterialIcons-Regular.ttf")
    file(GLOB_RECURSE tico_romfs_assets CONFIGURE_DEPENDS
        "${TICO}/assets/*" "${TICO}/fonts/*" "${TICO}/lang/*" "${TICO}/shaders/*")
    add_custom_command(OUTPUT core.nacp
        COMMAND "${NACPTOOL}" --create "WoPlay FCEUmm" "WoPlay" "${core_version}" core.nacp DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/module.json" VERBATIM)
    add_custom_command(OUTPUT woplay-fceumm.nro
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${TICO_ROMFS}/module"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${TICO}/assets" "${TICO_ROMFS}/assets"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${TICO}/fonts" "${TICO_ROMFS}/fonts"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${resources}/lang" "${TICO_ROMFS}/lang"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${TICO}/shaders" "${TICO_ROMFS}/shaders"
        COMMAND "${CMAKE_COMMAND}" -E copy "${resources}/settings.json" "${TICO_ROMFS}/module/settings.json"
        COMMAND "${CMAKE_COMMAND}" -E copy "${SIDEBAR_FONT}" "${TICO_ROMFS}/fonts/"
        COMMAND "${ELF2NRO}" "$<TARGET_FILE:woplay-fceumm>" woplay-fceumm.nro --nacp=core.nacp --romfsdir=${TICO_ROMFS}
        DEPENDS woplay-fceumm core.nacp ${tico_romfs_assets} "${SIDEBAR_FONT}" "${resources}/settings.json" VERBATIM)
    add_custom_target(woplay_fceumm_nro ALL DEPENDS woplay-fceumm.nro)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/woplay-fceumm.nro" DESTINATION .)
elseif(GBS_PLATFORM STREQUAL "windows")
    enable_language(RC)
    set_property(SOURCE windows.rc APPEND PROPERTY OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/windows.manifest")
    target_sources(woplay-fceumm PRIVATE windows.rc "${TICO}/deps/volk/volk.c" "${IMGUI}/backends/imgui_impl_sdl2.cpp")
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "The WoPlay Windows core requires a 64-bit toolchain")
    endif()
    find_package(SDL2 REQUIRED CONFIG)
    find_package(SDL2_mixer REQUIRED CONFIG)
    find_package(CURL REQUIRED)
    find_package(LibArchive REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)
    pkg_get_variable(sodium_library_dir libsodium libdir)
    get_filename_component(sodium_bin "${sodium_library_dir}/../bin" ABSOLUTE)
    get_filename_component(compiler_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    target_compile_definitions(woplay-fceumm PRIVATE VK_NO_PROTOTYPES NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(woplay-fceumm PRIVATE crypt32 ws2_32 z SDL2::SDL2main SDL2::SDL2 SDL2_mixer::SDL2_mixer
        CURL::libcurl LibArchive::LibArchive PkgConfig::SODIUM)
    install(TARGETS woplay-fceumm RUNTIME_DEPENDENCY_SET fceumm_runtime RUNTIME DESTINATION .)
    install(RUNTIME_DEPENDENCY_SET fceumm_runtime
        DIRECTORIES "$<TARGET_FILE_DIR:SDL2::SDL2>" "${compiler_bin}" "${sodium_bin}"
        PRE_EXCLUDE_REGEXES "^api-ms-" "^ext-ms-"
        POST_EXCLUDE_REGEXES ".*[/\\\\][Ss][Yy][Ss][Tt][Ee][Mm]32[/\\\\].*"
        RUNTIME DESTINATION .)
elseif(GBS_PLATFORM STREQUAL "ios")
    target_sources(woplay-fceumm PRIVATE "${TICO}/deps/volk/volk.c" "${IMGUI}/backends/imgui_impl_sdl2.cpp")
    include("${HOST}/ios_module.cmake")
    woplay_link_ios(woplay-fceumm)
elseif(ANDROID)
    target_sources(woplay-fceumm PRIVATE "${TICO}/deps/volk/volk.c" "${IMGUI}/backends/imgui_impl_sdl2.cpp")
    include("${HOST}/android_module.cmake")
    woplay_link_android(woplay-fceumm)
elseif(GBS_PLATFORM MATCHES "^(linux|macos)$")
    target_sources(woplay-fceumm PRIVATE "${TICO}/deps/volk/volk.c" "${IMGUI}/backends/imgui_impl_sdl2.cpp")
    woplay_link_posix(woplay-fceumm)
else()
    message(FATAL_ERROR "Unsupported FCEUmm module platform: ${GBS_PLATFORM}")
endif()
install(FILES module.json icon.png "${resources}/settings.json" DESTINATION .)
install(FILES "${ROOT}/Copying" DESTINATION . RENAME LICENSE-FCEUmm.txt)
install(DIRECTORY "${resources}/lang" "${TICO}/shaders" "${ROOT}/tico/module/gamelists" DESTINATION .)
install(DIRECTORY "${FRONTEND}/assets/fonts" DESTINATION ui/assets)
install(FILES "${FRONTEND}/assets/frontend/focus_ring_gradient.png" "${FRONTEND}/assets/frontend/avatar-default.webp" DESTINATION ui/assets/frontend)

if(GBS_PLATFORM STREQUAL "windows")
    enable_testing()
    add_executable(fceumm_core_test EXCLUDE_FROM_ALL core_test.c)
    target_include_directories(fceumm_core_test PRIVATE "${LRC}/include")
    target_link_libraries(fceumm_core_test PRIVATE "-Wl,--start-group" fceumm_core ${mapper_libraries} "-Wl,--end-group")
    add_test(NAME fceumm_core_runtime COMMAND fceumm_core_test)
endif()
