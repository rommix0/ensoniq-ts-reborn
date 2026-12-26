# TS Reborn, the JUCE app (Plan 4): Standalone and VST3 (and AU on the Mac, A144) around ens::app::Engine.
# JUCE is fetched into the build directory (<build>/_deps), never into the source tree; configure with
# -DFETCHCONTENT_SOURCE_DIR_JUCE=<a JUCE 8.0.16-security checkout> to build without a download.
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE OFF)  # DECISION A148: JUCE and the app are built as before
if(MSVC AND ens_lto_ok)
  add_link_options($<$<CONFIG:Release>:/LTCG>)  # the cores' code is generated at the link; without it the link restarts
endif()
enable_language(C)  # JUCE compiles C sources; the default builds stay C++ only
include(FetchContent)
FetchContent_Declare(juce
  GIT_REPOSITORY https://github.com/juce-framework/JUCE
  GIT_TAG 8.0.16-security  # as KS-32 Reborn: the security release of 8.0.15
  GIT_SHALLOW TRUE
  GIT_CONFIG core.longpaths=true)  # JUCE's iOS demo images pass Windows' 260-character limit in a deep folder
FetchContent_MakeAvailable(juce)

# DECISION A144: AU on the Mac only (Logic, GarageBand); Standalone and VST3 everywhere.
set(TSR_FORMATS Standalone VST3)
if(APPLE)
  list(APPEND TSR_FORMATS AU)
endif()

# DECISION A142: the author as the company (a DAW's vendor), the copyright line for the program's own code, and the
# project's page and a contact e-mail; the ROMs are separate files, and Ensoniq's names and ROMs are left to their
# owners.
juce_add_plugin(TSReborn
  PRODUCT_NAME "TS Reborn"
  VERSION 1.3.0
  BUNDLE_ID com.tsreborn.tsreborn
  COMPANY_NAME "Anthony C. Bartman"
  COMPANY_COPYRIGHT "Copyright (C) 2026 Anthony C. Bartman. Licensed under AGPL-3.0. Ensoniq, TS-10, TS-12 and the Ensoniq ROMs belong to their owners."
  COMPANY_WEBSITE "https://github.com/rommix0/ensoniq-ts-reborn"
  COMPANY_EMAIL "abartman20@gmail.com"
  PLUGIN_MANUFACTURER_CODE Tsre
  PLUGIN_CODE Tsrb
  FORMATS ${TSR_FORMATS}
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/resources/AppIcon.png")

# DECISION A132: juceaide makes an icns from the 1024 image so the plist names it. On macOS,
# replace that icns with the drawn iconset, whose small sizes are not a resample of the big one.
if(APPLE)
  execute_process(COMMAND iconutil -c icns "${CMAKE_CURRENT_SOURCE_DIR}/resources/AppIcon.iconset"
      -o "${CMAKE_CURRENT_BINARY_DIR}/TSReborn_artefacts/JuceLibraryCode/AppIcon.icns"
    COMMAND_ERROR_IS_FATAL ANY)
endif()

# The panel's logos (A122, A140): TsArt::ts10_logo_svg, TsArt::ts12_logo_svg; the
# display's font (A141): TsArt::EnsoniqVFD_otf (SIL OFL 1.1, resources/fonts/OFL.txt).
juce_add_binary_data(TSReborn_Art HEADER_NAME TsArt.h NAMESPACE TsArt
  SOURCES resources/ts10_logo.svg resources/ts12_logo.svg resources/fonts/EnsoniqVFD.otf)

set(TSR_SOURCES source/Processor.cpp source/PanelEditor.cpp source/AppSettings.cpp source/RomFolder.cpp
  source/MemoryFile.cpp source/SettingsPage.cpp source/DiskDrive.cpp source/CdDrive.cpp)

# DECISION A143: ASIO in the Windows Standalone. Steinberg's ASIO SDK, under its GPLv3 option (this project is
# AGPL-3.0), is not in the repository: TSR_ASIO_SDK_DIR points at a local copy (the folder with common/asio.h), else
# misc/ASIOSDK in the repository (git-ignored) is used; when neither has it, the configure downloads ASIO SDK 2.3.4 from Steinberg, pinned by its SHA-256. TSR_REQUIRE_ASIO=ON
# (tools\dist.ps1) stops the configure when ASIO cannot be enabled, so a release never loses it.
set(TSR_ASIO_DEFS "")
set(TSR_ASIO_INCLUDE "")
if(WIN32)
  option(TSR_ASIO "ASIO in the Windows Standalone (the SDK is downloaded when TSR_ASIO_SDK_DIR has none)" ON)
  option(TSR_REQUIRE_ASIO "Stop the configure when ASIO cannot be enabled" OFF)
  set(TSR_ASIO_SDK_DIR "C:/programs/asiosdk/ASIOSDK" CACHE PATH "Steinberg ASIO SDK folder (contains common/asio.h)")
  set(tsr_asio_dir "")
  if(TSR_ASIO)
    if(EXISTS "${TSR_ASIO_SDK_DIR}/common/asio.h")
      set(tsr_asio_dir "${TSR_ASIO_SDK_DIR}")
    elseif(EXISTS "${CMAKE_SOURCE_DIR}/misc/ASIOSDK/common/asio.h")
      set(tsr_asio_dir "${CMAKE_SOURCE_DIR}/misc/ASIOSDK")
    else()
      # file(DOWNLOAD) rather than FetchContent: a failed download (no network, or a CMake whose TLS cannot check the
      # certificate, as MinGW's GnuTLS build) leaves ASIO off instead of failing the configure. A wrong hash still
      # stops it.
      set(tsr_asio_root "${CMAKE_BINARY_DIR}/_deps/asiosdk")
      file(GLOB tsr_asio_h "${tsr_asio_root}/common/asio.h" "${tsr_asio_root}/*/common/asio.h")
      if(NOT tsr_asio_h)
        set(tsr_asio_zip "${CMAKE_BINARY_DIR}/_deps/ASIO-SDK_2.3.4_2025-10-15.zip")
        # The hash is checked here, not with EXPECTED_HASH, which also fails the configure when the download fails.
        file(DOWNLOAD https://download.steinberg.net/sdk_downloads/ASIO-SDK_2.3.4_2025-10-15.zip "${tsr_asio_zip}"
          STATUS tsr_asio_status)
        list(GET tsr_asio_status 0 tsr_asio_code)
        if(tsr_asio_code EQUAL 0)
          file(SHA256 "${tsr_asio_zip}" tsr_asio_sha)
          if(NOT tsr_asio_sha STREQUAL "d5ebf0c20dd2c5f43771fd0c1418f4b361bf52434ee670097cfa6b3a335e2eca")
            file(REMOVE "${tsr_asio_zip}")
            message(FATAL_ERROR "TS Reborn: the downloaded ASIO SDK has SHA-256 ${tsr_asio_sha}, not the pinned one")
          endif()
          file(ARCHIVE_EXTRACT INPUT "${tsr_asio_zip}" DESTINATION "${tsr_asio_root}")
          file(GLOB tsr_asio_h "${tsr_asio_root}/common/asio.h" "${tsr_asio_root}/*/common/asio.h")
        else()
          message(WARNING "TS Reborn: the ASIO SDK download failed (${tsr_asio_status})")
        endif()
        file(REMOVE "${tsr_asio_zip}")
      endif()
      if(tsr_asio_h)
        list(GET tsr_asio_h 0 tsr_asio_h)
        get_filename_component(tsr_asio_dir "${tsr_asio_h}" DIRECTORY)  # .../common
        get_filename_component(tsr_asio_dir "${tsr_asio_dir}" DIRECTORY)
      endif()
    endif()
  endif()
  if(tsr_asio_dir)
    set(TSR_ASIO_DEFS JUCE_ASIO=1)
    set(TSR_ASIO_INCLUDE "${tsr_asio_dir}/common")
    message(STATUS "TS Reborn: ASIO enabled (${tsr_asio_dir})")
  elseif(TSR_REQUIRE_ASIO)
    message(FATAL_ERROR "TS Reborn: ASIO is required (TSR_REQUIRE_ASIO) but the ASIO SDK is not available")
  else()
    message(STATUS "TS Reborn: ASIO off; the Standalone has the Windows Audio drivers only")
  endif()
endif()

# StandaloneApp.cpp is the Standalone's application (A120): the wrapper takes it instead of JUCE's own.
target_sources(TSReborn PRIVATE ${TSR_SOURCES} source/StandaloneApp.cpp)
target_compile_definitions(TSReborn PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1 ${TSR_ASIO_DEFS})
if(TSR_ASIO_INCLUDE)
  target_include_directories(TSReborn PRIVATE "${TSR_ASIO_INCLUDE}")
endif()
target_link_libraries(TSReborn
  PRIVATE ens_app TSReborn_Art juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

# The checks that need JUCE but no window of their own: the ROM folder, the memory file, the
# processor's memory-file guards (dummy files only), its two buses, the panel editor painted offscreen and
# the built VST3 loaded through JUCE's VST3 host (the last three need the ROMs, but for the editor's no-ROM
# case). The processor is compiled in as a plain class (no wrapper).
juce_add_console_app(TSReborn_AppTests PRODUCT_NAME "TSReborn_AppTests" VERSION 1.3.0)
target_sources(TSReborn_AppTests PRIVATE tests/app_tests.cpp ${TSR_SOURCES})
target_compile_definitions(TSReborn_AppTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1
  JucePlugin_Name="TS Reborn" JucePlugin_Build_Standalone=0
  TSR_ROM_DIR="${ENS_ROM_DIR}" TSR_DISK_DIR="${ENS_DISK_DIR}"
  TSR_VST3_PATH="$<GENEX_EVAL:$<TARGET_PROPERTY:TSReborn_VST3,JUCE_PLUGIN_ARTEFACT_FILE>>")
add_dependencies(TSReborn_AppTests TSReborn_VST3)
target_link_libraries(TSReborn_AppTests
  PRIVATE ens_app TSReborn_Art juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
add_test(NAME app_tests COMMAND TSReborn_AppTests)
