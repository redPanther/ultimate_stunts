cmake_minimum_required(VERSION 3.16)
project(ultimatestunts VERSION 1.1.0 LANGUAGES C CXX)
# "-dev" in main, like "-rc1" for a release candidate, or "". tools/version.sh reads both lines.
set(VERSION_SUFFIX "-dev")

include(GNUInstallDirs)
file(RELATIVE_PATH data_from_program ${CMAKE_INSTALL_FULL_BINDIR}
     ${CMAKE_INSTALL_FULL_DATADIR}/ultimatestunts)
if(WIN32)
  set(data_from_program data)
elseif(APPLE)
  set(data_from_program ../Resources/ultimatestunts)
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ---------------------------------------------------------------- dependencies
# libGL, because libOpenGL is missing on many computers of players, for example with Ubuntu
set(OpenGL_GL_PREFERENCE LEGACY)
find_package(PkgConfig REQUIRED)
find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)
find_package(ZLIB REQUIRED)
pkg_check_modules(SDL REQUIRED IMPORTED_TARGET sdl2)
pkg_check_modules(SDL_IMAGE REQUIRED IMPORTED_TARGET SDL2_image)

# SDL2main and "main" as a macro are not needed, see shared_main(). The windows of the
# programs are set below, so that the server and the tests keep their console.
if(WIN32)
  foreach(target PkgConfig::SDL PkgConfig::SDL_IMAGE)
    foreach(property INTERFACE_COMPILE_OPTIONS INTERFACE_LINK_LIBRARIES INTERFACE_LINK_OPTIONS)
      get_target_property(value ${target} ${property})
      if(value)
        list(FILTER value EXCLUDE REGEX "-Dmain=|SDL2main|-mwindows")
        set_target_properties(${target} PROPERTIES ${property} "${value}")
      endif()
    endforeach()
  endforeach()
endif()

# Sound is optional; without vorbisfile there are sound effects but no music.
pkg_check_modules(OPENAL IMPORTED_TARGET openal)
pkg_check_modules(VORBISFILE IMPORTED_TARGET vorbisfile)

set(HAVE_SDL 1)
set(HAVE_SDL_IMAGE 1)
set(SDL_IMAGE_HEADER 1)
set(HAVE_GLEXT_H 1)
if(OPENAL_FOUND)
  set(HAVE_LIBOPENAL 1)
  set(OPENAL_HEADER 1)
  if(VORBISFILE_FOUND)
    set(HAVE_VORBISFILE 1)
  else()
    message(WARNING "vorbisfile not found (Debian/Ubuntu: libvorbis-dev): building without music")
  endif()
else()
  message(WARNING "OpenAL not found: building without sound")
endif()

# What other music players play (MPRIS). Only the headers are needed: the game loads the library itself.
if(UNIX AND NOT APPLE)
  pkg_check_modules(DBUS dbus-1)
  if(DBUS_FOUND)
    set(HAVE_DBUS 1)
  else()
    message(STATUS "D-Bus not found (Debian/Ubuntu: libdbus-1-dev): building without support for other music players")
  endif()
endif()

configure_file(cmake/config.h.in ${CMAKE_BINARY_DIR}/generated/config.h @ONLY)

# ------------------------------------------------------- settings for all code
add_library(us_common INTERFACE)
target_compile_definitions(us_common INTERFACE
  HAVE_CONFIG_H
  SYSCONFDIR="${CMAKE_INSTALL_FULL_SYSCONFDIR}"
  DATA_FROM_PROGRAM="${data_from_program}"
  SDL_MAIN_HANDLED)
if(WIN32)
  target_compile_definitions(us_common INTERFACE
    WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)
endif()
target_include_directories(us_common INTERFACE ${CMAKE_BINARY_DIR}/generated)
option(WARNINGS_AS_ERRORS "Stop when the compiler gives a warning" OFF)
target_compile_options(us_common INTERFACE
  -Wall -Wextra $<$<BOOL:${WARNINGS_AS_ERRORS}>:-Werror>)

# ------------------------------------------------------------------- libraries
add_library(us_shared STATIC
  shared/binbuffer.cpp shared/bthread.cpp shared/cfile.cpp shared/cstring.cpp
  shared/datafile.cpp shared/datamanager.cpp shared/dataobject.cpp shared/debug.cpp
  shared/glbfile.cpp
  shared/gamestyle.cpp shared/hello.cpp shared/apriljoke.cpp shared/holiday.cpp shared/ipnumber.cpp shared/lconfig.cpp shared/matrix.cpp shared/songinfo.cpp shared/stuntsfile.cpp
  shared/timer.cpp shared/translate.cpp shared/usmisc.cpp shared/utf8.cpp shared/vector.cpp shared/zipfile.cpp)
target_include_directories(us_shared PUBLIC shared)
target_link_libraries(us_shared PUBLIC
  us_common PkgConfig::SDL Threads::Threads ZLIB::ZLIB)
if(WIN32)
  target_link_libraries(us_shared PUBLIC ws2_32)
  # Every program tells Windows that its texts and file names are UTF-8
  enable_language(RC)
  target_sources(us_shared INTERFACE
    $<$<STREQUAL:$<TARGET_PROPERTY:TYPE>,EXECUTABLE>:${CMAKE_SOURCE_DIR}/desktop/utf8.rc>)
endif()

add_library(us_simulation STATIC
  simulation/aiplayercar.cpp simulation/approximation.cpp simulation/bound.cpp
  simulation/car.cpp simulation/career.cpp simulation/carengine.cpp simulation/carinput.cpp
  simulation/carimport.cpp simulation/carperformance.cpp simulation/carrulestatus.cpp simulation/carwheel.cpp
  simulation/chatmessage.cpp simulation/chatsystem.cpp
  simulation/clientnet.cpp simulation/clientplayercontrol.cpp
  simulation/clientsim.cpp simulation/collisiondata.cpp
  simulation/collisiondetector.cpp simulation/collisionface.cpp
  simulation/championship.cpp simulation/collisionmodel.cpp
  simulation/conditions.cpp simulation/codriver.cpp simulation/drivingaid.cpp simulation/drivingline.cpp simulation/driverstats.cpp simulation/gamecore.cpp simulation/ghost.cpp simulation/signpost.cpp
  simulation/handling.cpp simulation/hiscore.cpp
  simulation/hiscorefile.cpp simulation/material.cpp simulation/message.cpp
  simulation/messagebuffer.cpp simulation/metaserver.cpp
  simulation/movingobject.cpp simulation/movobjinput.cpp
  simulation/netfilecontrol.cpp simulation/objectchoice.cpp simulation/opponents.cpp
  simulation/stuntscockpit.cpp
  simulation/medals.cpp simulation/physics.cpp simulation/player.cpp simulation/playercontrol.cpp simulation/playerlist.cpp
  simulation/racestatus.cpp
  simulation/replayer.cpp simulation/roadsigns.cpp simulation/routefinder.cpp simulation/rulecontrol.cpp simulation/season.cpp simulation/simulation.cpp
  simulation/stunts.cpp
  simulation/stuntsnet.cpp simulation/textmessage.cpp simulation/tilemodel.cpp
  simulation/track.cpp simulation/trackgenerator.cpp simulation/trackgroups.cpp simulation/carfeeling.cpp simulation/keysteering.cpp simulation/udpnet.cpp simulation/world.cpp)
target_include_directories(us_simulation PUBLIC simulation)
target_link_libraries(us_simulation PUBLIC us_shared)

add_library(us_graphics STATIC
  graphics/background.cpp graphics/colorselect.cpp graphics/console.cpp
  graphics/brokenglass.cpp graphics/widecockpit.cpp graphics/dashboard.cpp graphics/dynamicreflection.cpp
  graphics/dynamicshadow.cpp graphics/fileselect.cpp graphics/gamepad.cpp
  graphics/glextensions.cpp graphics/graphicworld.cpp graphics/graphobj.cpp
  graphics/gui.cpp graphics/guipage.cpp graphics/iconbar.cpp
  graphics/iconlist.cpp graphics/image.c graphics/inputbox.cpp
  graphics/label.cpp
  graphics/lodtexture.cpp graphics/longmenu.cpp graphics/menu.cpp
  graphics/messagebox.cpp graphics/mousecursor.cpp graphics/objectviewer.cpp
  graphics/objectviewwidget.cpp graphics/particlesystem.cpp
  graphics/reflection.cpp graphics/renderer.cpp graphics/renderwidget.cpp graphics/retro.cpp graphics/sceneshader.cpp
  graphics/settingsmenu.cpp graphics/sky.cpp graphics/smoke.cpp graphics/staticreflection.cpp graphics/texture.cpp graphics/trackmap.cpp
  graphics/uidraw.cpp graphics/widget.cpp graphics/winsystem.cpp)
target_include_directories(us_graphics PUBLIC graphics)
target_link_libraries(us_graphics PUBLIC
  us_simulation PkgConfig::SDL_IMAGE OpenGL::GL)

add_library(us_trackedit STATIC
  trackedit/actionwidget.cpp trackedit/compass.cpp trackedit/edittrack.cpp
  trackedit/environmentaction.cpp trackedit/mainpage.cpp trackedit/package.cpp
  trackedit/picturelist.cpp trackedit/pictureselect.cpp
  trackedit/replaceaction.cpp trackedit/replaceactionwidget.cpp
  trackedit/resizeaction.cpp trackedit/routetracker.cpp
  trackedit/scenerypictures.cpp trackedit/scenerypreview.cpp trackedit/tecamera.cpp trackedit/tegui.cpp
  trackedit/temanager.cpp trackedit/terenderer.cpp trackedit/terrain.cpp trackedit/tetile.cpp
  trackedit/tilegroups.cpp trackedit/tileselect.cpp trackedit/trackdocument.cpp
  trackedit/trackimport.cpp trackedit/trkfile.cpp trackedit/tr2file.cpp)
target_include_directories(us_trackedit PUBLIC trackedit)
target_link_libraries(us_trackedit PUBLIC us_graphics)

# ---------------------------------------------------------------- executables
add_executable(ustunts
  ultimatestunts/aldevice.cpp
  ultimatestunts/carviewer.cpp ultimatestunts/gamecamera.cpp
  ultimatestunts/gamegui.cpp ultimatestunts/gamerenderer.cpp
  ultimatestunts/gamewinsystem.cpp ultimatestunts/humanplayer.cpp
  ultimatestunts/highlights.cpp ultimatestunts/holidayscene.cpp ultimatestunts/menuroad.cpp ultimatestunts/pausepanel.cpp ultimatestunts/raceframes.cpp
  ultimatestunts/scenecamera.cpp ultimatestunts/scenemenu.cpp ultimatestunts/selectpage.cpp ultimatestunts/startgrid.cpp ultimatestunts/driverprofile.cpp
  ultimatestunts/main.cpp ultimatestunts/music.cpp
  ultimatestunts/raceeffects.cpp ultimatestunts/racesetup.cpp ultimatestunts/rearlights.cpp
  ultimatestunts/carradio.cpp ultimatestunts/medalview.cpp ultimatestunts/settings.cpp ultimatestunts/signs.cpp
  ultimatestunts/fence.cpp ultimatestunts/trackpreview.cpp
  ultimatestunts/sndsample.cpp ultimatestunts/sound.cpp
  ultimatestunts/soundobj.cpp ultimatestunts/soundtools.cpp
  ultimatestunts/soundworld.cpp ultimatestunts/uscore.cpp
  ultimatestunts/usserver.cpp)
# A library of its own for the test
add_library(us_mediaplayer STATIC ultimatestunts/mediaplayer.cpp ultimatestunts/mediaplayerwin.cpp)
target_include_directories(us_mediaplayer PUBLIC ultimatestunts)
target_include_directories(us_mediaplayer SYSTEM PRIVATE ${DBUS_INCLUDE_DIRS})
target_link_libraries(us_mediaplayer PUBLIC us_shared ${CMAKE_DL_LIBS})
target_link_libraries(ustunts PRIVATE us_trackedit us_mediaplayer)
if(HAVE_LIBOPENAL)
  target_link_libraries(ustunts PRIVATE PkgConfig::OPENAL)
endif()
if(HAVE_VORBISFILE)
  target_link_libraries(ustunts PRIVATE PkgConfig::VORBISFILE)
endif()

add_executable(ustuntstrackedit trackedit/main.cpp)
target_link_libraries(ustuntstrackedit PRIVATE us_trackedit)

add_executable(ustuntsserver
  stuntsserver/consolethread.cpp stuntsserver/gamecorethread.cpp
  stuntsserver/main.cpp stuntsserver/networkthread.cpp
  stuntsserver/uploadmanager.cpp)
target_link_libraries(ustuntsserver PRIVATE us_simulation)

add_executable(ustuntsai stuntsai/main.cpp)
target_link_libraries(ustuntsai PRIVATE us_simulation)

# The *funcs.cpp files here are #included by main.cpp, not compiled separately.
add_executable(ustunts3dedit
  stunts3dedit/3ds.cpp stunts3dedit/editcamera.cpp
  stunts3dedit/editgraphobj.cpp stunts3dedit/editrenderer.cpp
  stunts3dedit/load3ds.cpp stunts3dedit/loadglt.cpp stunts3dedit/loadlwo.cpp
  stunts3dedit/loadobj.cpp stunts3dedit/loadraw.cpp stunts3dedit/lw.c
  stunts3dedit/main.cpp stunts3dedit/textureloader.cpp)
target_link_libraries(ustunts3dedit PRIVATE us_graphics)

if(WIN32)
  target_sources(ustunts PRIVATE desktop/ultimatestunts.rc)
  target_sources(ustuntstrackedit PRIVATE desktop/ultimatestunts.rc)
  # No console next to the window; the messages go to a file
  set_target_properties(ustunts ustuntstrackedit PROPERTIES WIN32_EXECUTABLE ON)
endif()

# --------------------------------------------------------------------- tests
include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

# --------------------------------------------------------- configuration, data
if(WIN32)
  # Everything is in one folder, which can be anywhere
  set(usdatadir @programdir/data/)
else()
  # Relative to the program, so that every --prefix works
  set(usdatadir @programdir/${data_from_program})
endif()
configure_file(ultimatestunts.conf.in ${CMAKE_BINARY_DIR}/ultimatestunts.conf @ONLY)

# When started from the source tree, the programs read ./ultimatestunts.conf
# and rewrite it when settings change, so never overwrite an existing one.
if(NOT EXISTS ${CMAKE_SOURCE_DIR}/ultimatestunts.conf)
  configure_file(${CMAKE_BINARY_DIR}/ultimatestunts.conf
                 ${CMAKE_SOURCE_DIR}/ultimatestunts.conf COPYONLY)
endif()

add_custom_target(run
  COMMAND $<TARGET_FILE:ustunts>
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  DEPENDS ustunts
  USES_TERMINAL)

set(data_folders data/cars data/environment data/lang data/misc data/music
                 data/replays data/sounds data/textures data/tiles data/tracks)
if(APPLE)
  # An application; tools/makemacapp.sh adds the libraries
  set(contents "Ultimate Stunts.app/Contents")
  install(TARGETS ustunts ustuntstrackedit ustuntsserver RUNTIME DESTINATION "${contents}/MacOS")
  install(FILES ${CMAKE_BINARY_DIR}/ultimatestunts.conf data/textures.dat data/licenses.txt LICENSE
          DESTINATION "${contents}/Resources/ultimatestunts")
  install(DIRECTORY ${data_folders} DESTINATION "${contents}/Resources/ultimatestunts")
  configure_file(desktop/Info.plist.in ${CMAKE_BINARY_DIR}/Info.plist @ONLY)
  install(FILES ${CMAKE_BINARY_DIR}/Info.plist DESTINATION "${contents}")
elseif(WIN32)
  # A folder that runs without an installation: programs, libraries and data
  install(TARGETS ustunts ustuntstrackedit ustuntsserver ustunts3dedit
          RUNTIME DESTINATION .)
  install(FILES ${CMAKE_BINARY_DIR}/ultimatestunts.conf README.md DESTINATION .)
  install(FILES LICENSE DESTINATION . RENAME LICENSE.txt)
  install(DIRECTORY ${data_folders} DESTINATION data)
  install(FILES data/textures.dat data/licenses.txt DESTINATION data)
else()
  install(TARGETS ustunts ustuntstrackedit ustuntsserver ustunts3dedit)
  install(FILES ${CMAKE_BINARY_DIR}/ultimatestunts.conf
          DESTINATION ${CMAKE_INSTALL_DATADIR}/ultimatestunts)
  install(DIRECTORY ${data_folders}
          DESTINATION ${CMAKE_INSTALL_DATADIR}/ultimatestunts)
  install(FILES data/textures.dat data/licenses.txt DESTINATION ${CMAKE_INSTALL_DATADIR}/ultimatestunts)

  # Entries in the start menu. The folder of the programs is known when installing:
  # ~/.local/bin is not always in the path of the desktop.
  install(CODE "
    get_filename_component(bindir \"${CMAKE_INSTALL_BINDIR}\" ABSOLUTE BASE_DIR \"\${CMAKE_INSTALL_PREFIX}\")
    foreach(entry ultimatestunts ultimatestunts-trackedit)
      configure_file(\"${CMAKE_SOURCE_DIR}/desktop/\${entry}.desktop.in\"
                     \"${CMAKE_BINARY_DIR}/\${entry}.desktop\" @ONLY)
    endforeach()")
  install(FILES ${CMAKE_BINARY_DIR}/ultimatestunts.desktop
                ${CMAKE_BINARY_DIR}/ultimatestunts-trackedit.desktop
          DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  foreach(size 16 24 32 48 64 128 256)
    install(FILES desktop/icons/${size}.png RENAME ultimatestunts.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps)
  endforeach()
  install(FILES desktop/ultimatestunts.svg
          DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif()
