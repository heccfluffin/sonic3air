#
#	Sonic 3 A.I.R. - Nintendo 3DS homebrew build
#
#	Configure with devkitPro's 3DS toolchain, see how-to-build.md in this directory.
#	Target hardware: New 3DS / New 2DS XL (Old 3DS is not expected to reach full speed).
#

cmake_minimum_required(VERSION 3.13)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)

if (NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

project(Sonic3AIR_3DS C CXX)

if (NOT NINTENDO_3DS)
	message(FATAL_ERROR "This build must be configured with devkitPro's 3DS toolchain (e.g. via arm-none-eabi-cmake from /opt/devkitpro/portlibs/3ds/bin)")
endif()


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(WORKSPACE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../..)

# Release optimization: -O2 keeps code size (and instruction cache pressure) lower than -O3 on the ARM11
set(CMAKE_C_FLAGS_RELEASE   "-O2 -g0")
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -g0")

add_compile_options(-Wno-psabi -Wno-unused-function -Wno-stringop-overflow -ffunction-sections -fdata-sections)
# Keep the stores destructors make (like an emptied list's size): the script compiler has spots that touch an object right after
# it got destroyed, which works on PC but went wrong here once (see TokenProcessing.cpp, mods with the ?: operator)
add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-fno-lifetime-dse>)
add_link_options(-Wl,--gc-sections)
add_link_options(-Wl,--wrap=poll)		# No waiting inside of the system's sockets, see N3DSSocketWait.cpp

add_definitions(-DENDUSER)

# Lightweight frame profiler: prints timings to the bottom screen and logfile.txt every 2 seconds
option(S3AIR_3DS_PROFILER "Enable the 3DS frame profiler" ON)
if (S3AIR_3DS_PROFILER)
	add_definitions(-DN3DS_PROFILER)
endif()

# Build id shown by the profiler: given by the CI build, otherwise the current git commit if available
if (NOT S3AIR_3DS_BUILD_ID)
	execute_process(COMMAND git rev-parse --short=7 HEAD WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
		OUTPUT_VARIABLE S3AIR_3DS_BUILD_ID OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
endif()
if (S3AIR_3DS_BUILD_ID)
	add_definitions(-DS3AIR_3DS_BUILD_ID="${S3AIR_3DS_BUILD_ID}")
endif()



# --- SDL2 (bundled copy, includes the N3DS backend) ---

set(SDL_STATIC ON)
set(SDL_SHARED OFF)
set(SDL_TEST OFF)
add_subdirectory(${WORKSPACE_DIR}/framework/external/sdl/SDL2 SDL)
include_directories(${WORKSPACE_DIR}/framework/external/sdl/SDL2/include)
include_directories(${CMAKE_BINARY_DIR}/SDL/include)



# --- zlib (devkitPro portlib: 3ds-zlib) & minizip (bundled) ---
#  -> The bundled zlib's own CMake script renames zconf.h inside the source tree, so it's not used here

find_package(ZLIB REQUIRED)
include_directories(${WORKSPACE_DIR}/framework/external/zlib/zlib/contrib/minizip)

add_library(minizip STATIC
	${WORKSPACE_DIR}/framework/external/zlib/zlib/contrib/minizip/ioapi.c
	${WORKSPACE_DIR}/framework/external/zlib/zlib/contrib/minizip/unzip.c
	${WORKSPACE_DIR}/framework/external/zlib/zlib/contrib/minizip/zip.c)
target_link_libraries(minizip ZLIB::ZLIB)
target_compile_options(minizip PRIVATE -Wno-implicit-function-declaration -Wno-int-conversion)
target_compile_definitions(minizip PRIVATE USE_FILE32API)		# newlib has no fopen64 & co.



# --- Ogg / Vorbis (bundled) ---

include_directories(${WORKSPACE_DIR}/framework/external/ogg-vorbis/libogg/include)
include_directories(${WORKSPACE_DIR}/framework/external/ogg-vorbis/libvorbis/include)
include_directories(${WORKSPACE_DIR}/framework/external/ogg-vorbis/libvorbis/lib)

file(GLOB OGGVORBIS_SOURCES ${WORKSPACE_DIR}/framework/external/ogg-vorbis/libogg/src/*.c
							${WORKSPACE_DIR}/framework/external/ogg-vorbis/libvorbis/lib/*.c)
add_library(oggvorbis STATIC ${OGGVORBIS_SOURCES})



# --- Project include paths ---

include_directories(${WORKSPACE_DIR}/librmx/source)
include_directories(${WORKSPACE_DIR}/Oxygen/lemonscript/source)
include_directories(${WORKSPACE_DIR}/Oxygen/oxygenengine/source)
include_directories(${WORKSPACE_DIR}/Oxygen/sonic3air/source)
include_directories(${WORKSPACE_DIR}/Oxygen/sonic3air/source/external)



# --- rmxbase ---

file(GLOB_RECURSE RMXBASE_SOURCES ${WORKSPACE_DIR}/librmx/source/rmxbase/*.cpp)
add_library(rmxbase STATIC ${RMXBASE_SOURCES})
target_precompile_headers(rmxbase PRIVATE ${WORKSPACE_DIR}/librmx/source/rmxbase.h)
target_link_libraries(rmxbase ZLIB::ZLIB)



# --- rmxmedia (OpenGL parts compile to nothing on 3DS, see RMX_WITH_OPENGL_SUPPORT) ---

file(GLOB_RECURSE RMXMEDIA_SOURCES ${WORKSPACE_DIR}/librmx/source/rmxmedia/*.cpp)
add_library(rmxmedia STATIC ${RMXMEDIA_SOURCES})
target_link_libraries(rmxmedia rmxbase SDL2-static)



# --- rmxext_oggvorbis ---

file(GLOB RMXEXT_OGGVORBIS_SOURCES ${WORKSPACE_DIR}/librmx/source/rmxext_oggvorbis/*.cpp)
add_library(rmxext_oggvorbis STATIC ${RMXEXT_OGGVORBIS_SOURCES})
target_link_libraries(rmxext_oggvorbis rmxmedia oggvorbis)



# --- lemonscript ---

file(GLOB_RECURSE LEMONSCRIPT_SOURCES ${WORKSPACE_DIR}/Oxygen/lemonscript/source/lemon/*.cpp)
add_library(lemonscript STATIC ${LEMONSCRIPT_SOURCES})
target_precompile_headers(lemonscript PRIVATE ${WORKSPACE_DIR}/Oxygen/lemonscript/source/lemon/pch.h)
target_link_libraries(lemonscript rmxbase)



# --- oxygen_netcore ---

file(GLOB_RECURSE OXYGEN_NETCORE_SOURCES ${WORKSPACE_DIR}/Oxygen/oxygenengine/source/oxygen_netcore/*.cpp)
add_library(oxygen_netcore STATIC ${OXYGEN_NETCORE_SOURCES})
target_link_libraries(oxygen_netcore rmxbase)



# --- Oxygen engine ---

file(GLOB_RECURSE OXYGEN_SOURCES ${WORKSPACE_DIR}/Oxygen/oxygenengine/source/oxygen/*.cpp)
add_library(oxygen STATIC ${OXYGEN_SOURCES})
target_link_libraries(oxygen minizip rmxmedia rmxext_oggvorbis lemonscript oxygen_netcore)

# Loading screen picture (see splash/make_splash.py)
dkp_add_embedded_binary_library(s3air_3ds_splash_data ${CMAKE_CURRENT_SOURCE_DIR}/splash/s3air_splash.bin)
target_link_libraries(oxygen s3air_3ds_splash_data)

# Bottom screen: controls overview with touch buttons for save states, one artwork per theme (see bottomscreen/make_bottom_screen.py)
foreach(THEME blue crimson gold emerald night marble sea blocks city aurora sunset casino collision metallic metallicpast sandopolis)
	dkp_add_embedded_binary_library(s3air_3ds_bottom_screen_${THEME}_data ${CMAKE_CURRENT_SOURCE_DIR}/bottomscreen/s3air_bottom_screen_${THEME}.bin)
	target_link_libraries(oxygen s3air_3ds_bottom_screen_${THEME}_data)
endforeach()
# For the player's own background pictures (themes folder on the SD card): overlay with transparency, and the template picture
dkp_add_embedded_binary_library(s3air_3ds_bottom_screen_overlay_data ${CMAKE_CURRENT_SOURCE_DIR}/bottomscreen/s3air_bottom_screen_overlay.bin)
dkp_add_embedded_binary_library(s3air_3ds_theme_template_data ${CMAKE_CURRENT_SOURCE_DIR}/bottomscreen/s3air_theme_template.png)
target_link_libraries(oxygen s3air_3ds_bottom_screen_overlay_data s3air_3ds_theme_template_data)
# Digits and the battery for the clock in the title bar (see bottomscreen/make_clock_glyphs.py)
dkp_add_embedded_binary_library(s3air_3ds_bottom_screen_clock_data ${CMAKE_CURRENT_SOURCE_DIR}/bottomscreen/s3air_bottom_screen_clock.bin)
target_link_libraries(oxygen s3air_3ds_bottom_screen_clock_data)

# GameBanana mod browser (Mods menu): HTTPS with libcurl and mbedTLS, JPEG previews with libjpeg-turbo (devkitPro portlibs),
# and Mozilla's root certificates for checking the servers (net/cacert.pem, from https://curl.se/docs/caextract.html)
dkp_add_embedded_binary_library(s3air_3ds_cacert_data ${CMAKE_CURRENT_SOURCE_DIR}/net/cacert.pem)
# What's New in the 3DS menu's Journal
dkp_add_embedded_binary_library(s3air_3ds_whatsnew_data ${CMAKE_CURRENT_SOURCE_DIR}/whatsnew.txt)
target_link_libraries(oxygen s3air_3ds_whatsnew_data)
# Espio and Trip for Eggspionage (see guests/make_guest.py)
dkp_add_embedded_binary_library(s3air_3ds_espio_data ${CMAKE_CURRENT_SOURCE_DIR}/guests/espio.guest)
target_link_libraries(oxygen s3air_3ds_espio_data)
dkp_add_embedded_binary_library(s3air_3ds_trip_data ${CMAKE_CURRENT_SOURCE_DIR}/guests/trip.guest)
target_link_libraries(oxygen s3air_3ds_trip_data)
# The mod browser's song
dkp_add_embedded_binary_library(s3air_3ds_modbrowser_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/modbrowser.ogg)
target_link_libraries(oxygen s3air_3ds_modbrowser_song_data)
# The song of the fight against Mecha Sonic
dkp_add_embedded_binary_library(s3air_3ds_mechasonic_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/mechasonic.ogg)
target_link_libraries(oxygen s3air_3ds_mechasonic_song_data)
# "Sweet Mountain", for the Act Machine
dkp_add_embedded_binary_library(s3air_3ds_sweetmountain_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/sweetmountain.ogg)
target_link_libraries(oxygen s3air_3ds_sweetmountain_song_data)
# And the one of Eggspionage's meetings
dkp_add_embedded_binary_library(s3air_3ds_meeting_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/meeting.smps)
target_link_libraries(oxygen s3air_3ds_meeting_song_data)
dkp_add_embedded_binary_library(s3air_3ds_cornered_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/cornered.smps)
target_link_libraries(oxygen s3air_3ds_cornered_song_data)
dkp_add_embedded_binary_library(s3air_3ds_wawario_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/wawario.smps)
target_link_libraries(oxygen s3air_3ds_wawario_song_data)
dkp_add_embedded_binary_library(s3air_3ds_wawaboss_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/wawaboss.smps)
target_link_libraries(oxygen s3air_3ds_wawaboss_song_data)
dkp_add_embedded_binary_library(s3air_3ds_wawafinal_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/wawafinal.smps)
target_link_libraries(oxygen s3air_3ds_wawafinal_song_data)
dkp_add_embedded_binary_library(s3air_3ds_wawadoom_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/wawadoom.smps)
target_link_libraries(oxygen s3air_3ds_wawadoom_song_data)
dkp_add_embedded_binary_library(s3air_3ds_wawaland_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/wawaland.smps)
target_link_libraries(oxygen s3air_3ds_wawaland_song_data)
dkp_add_embedded_binary_library(s3air_3ds_wawatax_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/wawatax.smps)
target_link_libraries(oxygen s3air_3ds_wawatax_song_data)
dkp_add_embedded_binary_library(s3air_3ds_knockout_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/knockout.smps)
target_link_libraries(oxygen s3air_3ds_knockout_song_data)
dkp_add_embedded_binary_library(s3air_3ds_weighin_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/weighin.smps)
target_link_libraries(oxygen s3air_3ds_weighin_song_data)
dkp_add_embedded_binary_library(s3air_3ds_deepsea_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/deepsea.smps)
target_link_libraries(oxygen s3air_3ds_deepsea_song_data)
dkp_add_embedded_binary_library(s3air_3ds_bigarms_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/bigarms.smps)
target_link_libraries(oxygen s3air_3ds_bigarms_song_data)
dkp_add_embedded_binary_library(s3air_3ds_wawaspecial_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/wawaspecial.smps)
target_link_libraries(oxygen s3air_3ds_wawaspecial_song_data)
dkp_add_embedded_binary_library(s3air_3ds_wawaraps_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/wawaraps.bin)
target_link_libraries(oxygen s3air_3ds_wawaraps_song_data)
dkp_add_embedded_binary_library(s3air_3ds_frostpine_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/frostpine.smps)
target_link_libraries(oxygen s3air_3ds_frostpine_song_data)
dkp_add_embedded_binary_library(s3air_3ds_icecave_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/icecave.smps)
target_link_libraries(oxygen s3air_3ds_icecave_song_data)
dkp_add_embedded_binary_library(s3air_3ds_chimewood_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/chimewood.smps)
target_link_libraries(oxygen s3air_3ds_chimewood_song_data)
dkp_add_embedded_binary_library(s3air_3ds_musicbox_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/musicbox.smps)
target_link_libraries(oxygen s3air_3ds_musicbox_song_data)
dkp_add_embedded_binary_library(s3air_3ds_pressworks_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/pressworks.smps)
target_link_libraries(oxygen s3air_3ds_pressworks_song_data)
dkp_add_embedded_binary_library(s3air_3ds_hauntville_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/hauntville.smps)
target_link_libraries(oxygen s3air_3ds_hauntville_song_data)
dkp_add_embedded_binary_library(s3air_3ds_ironkeep_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/ironkeep.smps)
target_link_libraries(oxygen s3air_3ds_ironkeep_song_data)
dkp_add_embedded_binary_library(s3air_3ds_luckygrove_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/luckygrove.smps)
target_link_libraries(oxygen s3air_3ds_luckygrove_song_data)
dkp_add_embedded_binary_library(s3air_3ds_skyline_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/skyline.smps)
target_link_libraries(oxygen s3air_3ds_skyline_song_data)
dkp_add_embedded_binary_library(s3air_3ds_nightlight_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/nightlight.smps)
target_link_libraries(oxygen s3air_3ds_nightlight_song_data)
dkp_add_embedded_binary_library(s3air_3ds_courtyard_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/courtyard.smps)
target_link_libraries(oxygen s3air_3ds_courtyard_song_data)
dkp_add_embedded_binary_library(s3air_3ds_clocktower_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/clocktower.smps)
target_link_libraries(oxygen s3air_3ds_clocktower_song_data)
dkp_add_embedded_binary_library(s3air_3ds_wawamini_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/wawamini.smps)
target_link_libraries(oxygen s3air_3ds_wawamini_song_data)
# And the one of Robotnik's Quiz
dkp_add_embedded_binary_library(s3air_3ds_quiz_song_data ${CMAKE_CURRENT_SOURCE_DIR}/music/quiz.smps)
target_link_libraries(oxygen s3air_3ds_quiz_song_data)
# And the number of Robotnik's phone, for the Sonic Gear
dkp_add_embedded_binary_library(s3air_3ds_dialing_data ${CMAKE_CURRENT_SOURCE_DIR}/music/dialing.ogg)
target_link_libraries(oxygen s3air_3ds_dialing_data)
target_link_libraries(oxygen s3air_3ds_cacert_data curl mbedtls mbedx509 mbedcrypto turbojpeg ZLIB::ZLIB)
# Mods as .rar and .7z (GameBanana and the Wi-Fi install): libarchive and what it decompresses with (devkitPro portlibs)
target_link_libraries(oxygen archive bz2 lzma lz4 zstd ZLIB::ZLIB)
# For tests in the emulator only (it has no Wi-Fi of its own): a local stand-in for gamebanana.com, like "http://127.0.0.1:8000"
set(S3AIR_3DS_GAMEBANANA_TEST_URL "" CACHE STRING "Test builds only: address of a local GameBanana stand-in")
if (S3AIR_3DS_GAMEBANANA_TEST_URL)
	add_compile_definitions(N3DS_GAMEBANANA_TEST_URL="${S3AIR_3DS_GAMEBANANA_TEST_URL}")
endif()
# The same for updates of the port, like "http://127.0.0.1:8000/" in place of GitHub's ".../releases/"
set(S3AIR_3DS_UPDATE_TEST_URL "" CACHE STRING "Test builds only: address of local updates")
if (S3AIR_3DS_UPDATE_TEST_URL)
	add_compile_definitions(N3DS_UPDATE_TEST_URL="${S3AIR_3DS_UPDATE_TEST_URL}")
endif()

# Presenting frames with the PICA200 GPU (citro3d) instead of SDL's CPU-side rotated copy
option(S3AIR_3DS_GPU_PRESENT "Present frames via the 3DS GPU" ON)
set(S3AIR_3DS_GPU_LIBS "")
if (S3AIR_3DS_GPU_PRESENT)
	target_compile_definitions(oxygen PRIVATE N3DS_GPU_PRESENT)
	ctr_add_shader_library(s3air_3ds_shaders ${CMAKE_CURRENT_SOURCE_DIR}/gpu/quad.v.pica)
	dkp_add_embedded_binary_library(s3air_3ds_shader_data s3air_3ds_shaders)
	target_link_libraries(oxygen s3air_3ds_shader_data)
	set(S3AIR_3DS_GPU_LIBS citro3d)
endif()



# --- Sonic 3 A.I.R. executable ---

file(GLOB_RECURSE SONIC3AIR_SOURCES ${WORKSPACE_DIR}/Oxygen/sonic3air/source/sonic3air/*.cpp)
add_executable(sonic3air ${SONIC3AIR_SOURCES})
target_precompile_headers(sonic3air PRIVATE ${WORKSPACE_DIR}/Oxygen/sonic3air/source/sonic3air/pch.h)
target_link_libraries(sonic3air oxygen SDL2main SDL2-static ${S3AIR_3DS_GPU_LIBS} ctru m)

# Homebrew metadata and .3dsx packaging
ctr_generate_smdh(sonic3air.smdh
	NAME        "Sonic 3 A.I.R."
	DESCRIPTION "Angel Island Revisited - unofficial 3DS port by heccfluffin"
	AUTHOR      "heccfluffin (3DS port) / Eukaryot (original)"
	ICON        ${CMAKE_CURRENT_SOURCE_DIR}/icon.png
)
ctr_create_3dsx(sonic3air SMDH sonic3air.smdh)
