add_executable(simtest simtest.cpp)
target_link_libraries(simtest PRIVATE us_simulation)

# Every test gets its own configuration and save directory in the build tree, so
# that tests can run in parallel and don't touch the user's settings and scores.
file(READ ${CMAKE_SOURCE_DIR}/ultimatestunts.conf.in conf_template)

function(add_test_conf name)
  set(dir ${CMAKE_CURRENT_BINARY_DIR}/${name})
  file(MAKE_DIRECTORY ${dir})
  string(REPLACE "@usdatadir@" "${CMAKE_SOURCE_DIR}/data/" conf "${conf_template}")
  string(REPLACE "~/.ultimatestunts/saveddata/" "${dir}/" conf "${conf}")
  if(name MATCHES "^rain_")
    string(REPLACE "weather = track" "weather = rain" conf "${conf}")
  endif()
  if(name MATCHES "^(classic|arcade|simulation)_")
    string(REPLACE "handling = sport" "handling = ${CMAKE_MATCH_1}" conf "${conf}")
  endif()
  file(WRITE ${dir}/test.conf "${conf}")
endfunction()

function(add_sim_test name)
  add_test_conf(${name})
  set(dir ${CMAKE_CURRENT_BINARY_DIR}/${name})
  add_test(NAME ${name}
    COMMAND simtest --conf=${dir}/test.conf ${ARGN}
    WORKING_DIRECTORY ${dir})
  set_tests_properties(${name} PROPERTIES TIMEOUT 400)
endfunction()

# How collisions of several speeds damage a car at every difficulty.
add_executable(damagetest damagetest.cpp)
target_link_libraries(damagetest PRIVATE us_simulation)
add_test(NAME damage COMMAND damagetest)

# Points and ranking of a championship.
add_executable(championshiptest championshiptest.cpp)
target_link_libraries(championshiptest PRIVATE us_simulation)
add_test(NAME championship COMMAND championshiptest ${CMAKE_SOURCE_DIR}/data/)

# Gamepads: codes, names, axes and menu keys, with virtual devices.
add_executable(gamepadtest gamepadtest.cpp)
target_link_libraries(gamepadtest PRIVATE us_graphics)
add_test(NAME gamepad COMMAND gamepadtest)

# Braking, corners and drifts with every handling model on every surface.
add_executable(handlingtest handlingtest.cpp)
target_link_libraries(handlingtest PRIVATE us_simulation)
add_test_conf(handling)
add_test(NAME handling
  COMMAND handlingtest --conf=${CMAKE_CURRENT_BINARY_DIR}/handling/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/handling)

# High cars stay on their wheels.
add_executable(rollovertest rollovertest.cpp)
target_link_libraries(rollovertest PRIVATE us_simulation)
add_test_conf(rollover)
add_test(NAME rollover
  COMMAND rollovertest --conf=${CMAKE_CURRENT_BINARY_DIR}/rollover/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/rollover)

# Points for jumps, rolls, loopings and drifts.
add_executable(stunttest stunttest.cpp)
target_link_libraries(stunttest PRIVATE us_simulation)
add_test_conf(stunts)
add_test(NAME stunts
  COMMAND stunttest --conf=${CMAKE_CURRENT_BINARY_DIR}/stunts/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/stunts)

# Putting cars back on the road, with and without permission.
add_executable(resettest resettest.cpp)
target_link_libraries(resettest PRIVATE us_simulation)
add_test_conf(ghost)
add_executable(ghosttest ghosttest.cpp)
target_link_libraries(ghosttest PRIVATE us_simulation)
add_test(NAME ghost
  COMMAND ghosttest --conf=${CMAKE_CURRENT_BINARY_DIR}/ghost/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/ghost)

# Going back in time, and the signpost for who has lost the way
add_test_conf(rewind)
add_executable(rewindtest rewindtest.cpp)
target_link_libraries(rewindtest PRIVATE us_simulation)
add_test(NAME rewind
  COMMAND rewindtest --conf=${CMAKE_CURRENT_BINARY_DIR}/rewind/test.conf tracks/default.track tracks/andr1.track tracks/andr2.track tracks/acropolis.track tracks/corners.track tracks/pinewood.track tracks/ustunts.track
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/rewind)

add_executable(continuetest continuetest.cpp)
target_link_libraries(continuetest PRIVATE us_simulation)
add_test_conf(continue)
add_test(NAME continue
  COMMAND continuetest --conf=${CMAKE_CURRENT_BINARY_DIR}/continue/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/continue)

add_test_conf(reset)
add_test(NAME reset
  COMMAND resettest --conf=${CMAKE_CURRENT_BINARY_DIR}/reset/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/reset)
add_test_conf(resetdirection)
file(GLOB reset_tracks RELATIVE ${CMAKE_SOURCE_DIR}/data CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/data/tracks/*.track)
add_test(NAME resetdirection
  COMMAND resettest --conf=${CMAKE_CURRENT_BINARY_DIR}/resetdirection/test.conf directions ${reset_tracks}
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/resetdirection)

# Every track loads, and the physics stays sane for the first part of it.
file(GLOB tracks RELATIVE ${CMAKE_SOURCE_DIR}/data
  CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/data/tracks/*.track)
foreach(track ${tracks})
  get_filename_component(name ${track} NAME_WE)
  add_sim_test(track_${name} --time=60 cars/ferrarispider.conf ${track})
endforeach()

# Every car can be driven to the finish.
file(GLOB cars RELATIVE ${CMAKE_SOURCE_DIR}/data
  CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/data/cars/*.conf)
foreach(car ${cars})
  get_filename_component(name ${car} NAME_WE)
  add_sim_test(car_${name} --require-finish ${car} tracks/small.track)
endforeach()

# The computer player can drive these complete tracks: corners, slopes, jumps,
# cliffs and a looping.
foreach(name corners downhill clifftest hill serge)
  add_sim_test(finish_${name} --require-finish --time=400
    cars/ferrarispider.conf tracks/${name}.track)
endforeach()

# The same on a wet road.
foreach(name corners hill serge)
  add_sim_test(rain_${name} --require-finish --time=400
    cars/ferrarispider.conf tracks/${name}.track)
endforeach()

# The other models of the driving physics.
foreach(handling classic arcade simulation)
  add_sim_test(${handling}_serge --require-finish --time=400
    cars/ferrarispider.conf tracks/serge.track)
endforeach()

# Six cars at the same time.
add_sim_test(traffic_serge --require-finish --time=400 --opponents=5 --skill=0.83
  cars/ferrarispider.conf tracks/serge.track)

# All opponents with their characters: overtaking, blocking and barrel rolls.
add_sim_test(characters_oleg_sup --require-finish --time=400 --opponents=6 --skill=0.83 --characters
  cars/ferrarispider.conf tracks/oleg_sup.track)

# Random tracks that the computer player can drive.
add_executable(generatortest generatortest.cpp)
target_link_libraries(generatortest PRIVATE us_simulation)
add_test_conf(generator)
add_test(NAME generator
  COMMAND generatortest --conf=${CMAKE_CURRENT_BINARY_DIR}/generator/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/generator)

# The players and the track of the last game.
add_executable(playerlisttest playerlisttest.cpp)
target_link_libraries(playerlisttest PRIVATE us_simulation)
add_test_conf(playerlist)
add_test(NAME playerlist
  COMMAND playerlisttest --conf=${CMAKE_CURRENT_BINARY_DIR}/playerlist/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/playerlist)

# The days with decoration, and the setting for them.
add_executable(holidaytest holidaytest.cpp)
target_link_libraries(holidaytest PRIVATE us_simulation)
add_test_conf(holiday)
add_test(NAME holiday
  COMMAND holidaytest --conf=${CMAKE_CURRENT_BINARY_DIR}/holiday/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/holiday)

# The statistics of every human driver.
add_executable(driverstatstest driverstatstest.cpp)
target_link_libraries(driverstatstest PRIVATE us_simulation)
add_test_conf(driverstats)
add_test(NAME driverstats
  COMMAND driverstatstest --conf=${CMAKE_CURRENT_BINARY_DIR}/driverstats/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/driverstats)

# Medals for good times, and the same speed with every frame rate.
add_executable(medaltest medaltest.cpp)
target_link_libraries(medaltest PRIVATE us_simulation)
add_test_conf(medals)
add_test(NAME medals
  COMMAND medaltest --conf=${CMAKE_CURRENT_BINARY_DIR}/medals/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/medals)

add_executable(seasontest seasontest.cpp)
target_link_libraries(seasontest PRIVATE us_simulation)
add_test_conf(season)
add_test(NAME season
  COMMAND seasontest --conf=${CMAKE_CURRENT_BINARY_DIR}/season/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/season)

add_executable(trackgroupstest trackgroupstest.cpp)
target_link_libraries(trackgroupstest PRIVATE us_simulation)
add_test_conf(trackgroups)
add_test(NAME trackgroups
  COMMAND trackgroupstest --conf=${CMAKE_CURRENT_BINARY_DIR}/trackgroups/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/trackgroups)

# Messages, split times and songs share one line.
add_executable(messagelinetest messagelinetest.cpp)
target_link_libraries(messagelinetest PRIVATE us_graphics)
add_test_conf(messageline)
add_test(NAME messageline
  COMMAND messagelinetest --conf=${CMAKE_CURRENT_BINARY_DIR}/messageline/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/messageline)

# Titles of the music, for the line with messages.
add_executable(songtest songtest.cpp)
target_link_libraries(songtest PRIVATE us_simulation)
add_test(NAME song COMMAND songtest)

# Other music players, on a bus of its own.
find_program(DBUS_RUN_SESSION dbus-run-session)
if(HAVE_DBUS AND DBUS_RUN_SESSION)
  add_executable(mediatest mediatest.cpp)
  target_include_directories(mediatest SYSTEM PRIVATE ${DBUS_INCLUDE_DIRS})
  target_link_libraries(mediatest PRIVATE us_mediaplayer ${DBUS_LDFLAGS})
  add_test(NAME media COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:mediatest>)
  set_tests_properties(media PROPERTIES TIMEOUT 120)
endif()

if(WIN32)
  add_executable(mediawintest mediawintest.cpp)
  target_link_libraries(mediawintest PRIVATE us_mediaplayer runtimeobject)
  add_test(NAME media COMMAND mediawintest)
  set_tests_properties(media PROPERTIES TIMEOUT 120)
endif()

# What a car has hit, for the sound.
add_executable(surfacetest surfacetest.cpp)
target_link_libraries(surfacetest PRIVATE us_simulation)
add_test_conf(surface)
add_test(NAME surface
  COMMAND surfacetest --conf=${CMAKE_CURRENT_BINARY_DIR}/surface/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/surface)

# The roads of two tiles meet at the edge.
add_executable(jointstest jointstest.cpp)
target_link_libraries(jointstest PRIVATE us_simulation)
add_test_conf(joints)
add_test(NAME joints
  COMMAND jointstest --conf=${CMAKE_CURRENT_BINARY_DIR}/joints/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/joints)

# When a race is finished: direction, and missing parts of the track.
add_executable(finishtest finishtest.cpp)
target_link_libraries(finishtest PRIVATE us_simulation)
add_test_conf(finish)
add_test(NAME finish
  COMMAND finishtest --conf=${CMAKE_CURRENT_BINARY_DIR}/finish/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/finish)

# Rules and files of the career.
add_executable(careertest careertest.cpp)
target_link_libraries(careertest PRIVATE us_simulation)
add_test_conf(career)
add_test(NAME career
  COMMAND careertest --conf=${CMAKE_CURRENT_BINARY_DIR}/career/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/career)

# Road signs on every track, and the help in corners.
add_executable(roadtest roadtest.cpp)
target_link_libraries(roadtest PRIVATE us_simulation)
file(GLOB track_files RELATIVE ${CMAKE_SOURCE_DIR}/data CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/data/tracks/*.track)
add_test_conf(roadsigns)
add_test(NAME roadsigns
  COMMAND roadtest --conf=${CMAKE_CURRENT_BINARY_DIR}/roadsigns/test.conf signs ${track_files}
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/roadsigns)
add_test_conf(cornerhelp)
add_test(NAME cornerhelp
  COMMAND roadtest --conf=${CMAKE_CURRENT_BINARY_DIR}/cornerhelp/test.conf help
    cars/ferrarispider.conf tracks/corners.track tracks/pinewood.track
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/cornerhelp)
add_test_conf(steeringfeel)
add_test(NAME steeringfeel
  COMMAND roadtest --conf=${CMAKE_CURRENT_BINARY_DIR}/steeringfeel/test.conf steer
    cars/ferrarispider.conf tracks/corners.track tracks/pinewood.track tracks/default.track
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/steeringfeel)

# Recording and playing, with the weather.
add_executable(replaytest replaytest.cpp)
target_link_libraries(replaytest PRIVATE us_simulation)
add_test_conf(replay)
add_test(NAME replay
  COMMAND replaytest --conf=${CMAKE_CURRENT_BINARY_DIR}/replay/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/replay)

# Files over the network, with wrong names and wrong data.
add_executable(transfertest transfertest.cpp)
target_link_libraries(transfertest PRIVATE us_simulation)
add_test_conf(transfer)
add_test(NAME transfer
  COMMAND transfertest --conf=${CMAKE_CURRENT_BINARY_DIR}/transfer/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/transfer)

# Damaged files and messages must not crash the game.
add_executable(damagedtest damagedtest.cpp)
target_link_libraries(damagedtest PRIVATE us_simulation)
add_test_conf(damaged)
add_test(NAME damaged
  COMMAND damagedtest --conf=${CMAKE_CURRENT_BINARY_DIR}/damaged/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/damaged)

# The real server: somebody sends wrong messages to it, and a race. Every server takes a free port.
add_executable(networkclient networkclient.cpp)
target_link_libraries(networkclient PRIVATE us_simulation)
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  foreach(mode attack race)
    file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/network_${mode})
    add_test(NAME network_${mode}
      COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/networktest.py ${mode} $<TARGET_FILE:ustuntsserver>
        $<TARGET_FILE:networkclient> ${CMAKE_SOURCE_DIR}/ultimatestunts.conf.in ${CMAKE_SOURCE_DIR}/data
      WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/network_${mode})
    set_tests_properties(network_${mode} PROPERTIES TIMEOUT 300)
  endforeach()
endif()

# Tracks of the original Stunts, also in zip archives.
add_executable(importtest importtest.cpp)
target_link_libraries(importtest PRIVATE us_trackedit)
add_test_conf(import)
add_test(NAME import
  COMMAND importtest --conf=${CMAKE_CURRENT_BINARY_DIR}/import/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/import)

# Cars of the original Stunts, also compressed ones.
add_executable(carimporttest carimporttest.cpp)
target_link_libraries(carimporttest PRIVATE us_simulation)
add_test_conf(carimport)
add_test(NAME carimport
  COMMAND carimporttest --conf=${CMAKE_CURRENT_BINARY_DIR}/carimport/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/carimport)

# The power gear of the original game only works if it is switched on.
add_executable(powergeartest powergeartest.cpp)
target_link_libraries(powergeartest PRIVATE us_simulation)
add_test_conf(powergear)
add_test(NAME powergear
  COMMAND powergeartest --conf=${CMAKE_CURRENT_BINARY_DIR}/powergear/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/powergear)

# The track editor turns new tiles to the right direction.
add_executable(autorotatetest autorotatetest.cpp)
target_link_libraries(autorotatetest PRIVATE us_trackedit)
add_test_conf(autorotate)
add_test(NAME autorotate
  COMMAND autorotatetest --conf=${CMAKE_CURRENT_BINARY_DIR}/autorotate/test.conf
    tracks/default.track tracks/serge.track tracks/oleg_sup.track tracks/stuntpark.track
    tracks/mountain.track tracks/downhill.track tracks/corners.track tracks/icerun.track
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/autorotate)

# All tiles in the track editor, and new tracks.
add_executable(tilelisttest tilelisttest.cpp)
target_link_libraries(tilelisttest PRIVATE us_trackedit)
add_test_conf(tilelist)
add_test(NAME tilelist
  COMMAND tilelisttest --conf=${CMAKE_CURRENT_BINARY_DIR}/tilelist/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/tilelist)

# The pictures for the scenery, in the track editor.
add_executable(scenerypicturestest scenerypicturestest.cpp)
target_link_libraries(scenerypicturestest PRIVATE us_trackedit)
add_test_conf(scenerypictures)
add_test(NAME scenerypictures
  COMMAND scenerypicturestest --conf=${CMAKE_CURRENT_BINARY_DIR}/scenerypictures/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/scenerypictures)

# The view of the track editor
add_executable(editorcameratest editorcameratest.cpp)
target_link_libraries(editorcameratest PRIVATE us_trackedit)
add_test(NAME editorcamera COMMAND editorcameratest)

# The track editor raises and lowers the land.
add_executable(terraintest terraintest.cpp)
target_link_libraries(terraintest PRIVATE us_trackedit)
add_test_conf(terrain)
add_test(NAME terrain
  COMMAND terraintest --conf=${CMAKE_CURRENT_BINARY_DIR}/terrain/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/terrain)

# Packages with tiles and tracks: import, export and wrong ones.
add_executable(packagetest packagetest.cpp)
target_link_libraries(packagetest PRIVATE us_trackedit)
add_test_conf(package)
add_test(NAME package
  COMMAND packagetest --conf=${CMAKE_CURRENT_BINARY_DIR}/package/test.conf
    ${CMAKE_SOURCE_DIR}/doc/examples/tilepack
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/package)

# Pictures: SGI files of all kinds, and damaged ones.
add_executable(imagetest imagetest.cpp)
target_link_libraries(imagetest PRIVATE us_graphics)
add_test_conf(image)
add_test(NAME image
  COMMAND imagetest --conf=${CMAKE_CURRENT_BINARY_DIR}/image/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/image)

# The textures of the graphics style "Like in 1990".
add_executable(retrotest retrotest.cpp)
target_link_libraries(retrotest PRIVATE us_graphics)
add_test_conf(retro)
add_test(NAME retro
  COMMAND retrotest --conf=${CMAKE_CURRENT_BINARY_DIR}/retro/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/retro)

# The windscreen of a wrecked car.
add_executable(brokenglasstest brokenglasstest.cpp)
target_link_libraries(brokenglasstest PRIVATE us_graphics)
add_test(NAME brokenglass COMMAND brokenglasstest)

# The views inside a car, and the pictures of the cockpits.
add_executable(cockpittest cockpittest.cpp ../ultimatestunts/gamecamera.cpp)
target_include_directories(cockpittest PRIVATE ../ultimatestunts)
target_link_libraries(cockpittest PRIVATE us_graphics)
add_test_conf(cockpit)
add_test(NAME cockpit
  COMMAND cockpittest --conf=${CMAKE_CURRENT_BINARY_DIR}/cockpit/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/cockpit)

# German and English, with every setting of the system.
add_executable(languagetest languagetest.cpp)
target_link_libraries(languagetest PRIVATE us_shared)
add_test_conf(language)
add_test(NAME language
  COMMAND languagetest --conf=${CMAKE_CURRENT_BINARY_DIR}/language/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/language)

# Changing many settings at once.
add_executable(gamestyletest gamestyletest.cpp)
target_link_libraries(gamestyletest PRIVATE us_shared)
add_test_conf(gamestyle)
add_test(NAME gamestyle
  COMMAND gamestyletest --conf=${CMAKE_CURRENT_BINARY_DIR}/gamestyle/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/gamestyle)

# Every text of the game is translated into all languages.
find_program(XGETTEXT xgettext)
find_package(Python3 COMPONENTS Interpreter)
find_package(Git)
if(Python3_FOUND AND GIT_FOUND AND EXISTS ${CMAKE_SOURCE_DIR}/.git)
  add_test(NAME encoding
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/checkencoding.py)
endif()
if(XGETTEXT AND Python3_FOUND)
  add_test(NAME translations
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/translations.py --check)
endif()

# The data sheets of the cars, compared with really driving them.
add_executable(performancetest performancetest.cpp)
target_link_libraries(performancetest PRIVATE us_simulation)
add_test_conf(performance)
add_test(NAME performance
  COMMAND performancetest --conf=${CMAKE_CURRENT_BINARY_DIR}/performance/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/performance)

# Grass and sand slow down every car.
add_executable(groundtest groundtest.cpp)
target_link_libraries(groundtest PRIVATE us_simulation)
add_test_conf(ground)
add_test(NAME ground
  COMMAND groundtest --conf=${CMAKE_CURRENT_BINARY_DIR}/ground/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/ground)

# Opponents get over gaps, also when they are slow.
add_executable(opponenttest opponenttest.cpp)
target_link_libraries(opponenttest PRIVATE us_simulation)
add_test_conf(opponent)
add_test(NAME opponent
  COMMAND opponenttest --conf=${CMAKE_CURRENT_BINARY_DIR}/opponent/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/opponent)

# Cars that roll back can drive on.
add_executable(rollbacktest rollbacktest.cpp)
target_link_libraries(rollbacktest PRIVATE us_simulation)
add_test_conf(rollback)
add_test(NAME rollback
  COMMAND rollbacktest --conf=${CMAKE_CURRENT_BINARY_DIR}/rollback/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/rollback)

# A car that lands on a tunnel doesn't fall through its roof.
add_executable(tunnelrooftest tunnelrooftest.cpp)
target_link_libraries(tunnelrooftest PRIVATE us_simulation)
add_test_conf(tunnelroof)
add_test(NAME tunnelroof
  COMMAND tunnelrooftest --conf=${CMAKE_CURRENT_BINARY_DIR}/tunnelroof/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/tunnelroof)

# Landings, collisions and grass can be felt with a gamepad.
add_executable(feelingtest feelingtest.cpp)
target_link_libraries(feelingtest PRIVATE us_simulation)
add_test_conf(feeling)
add_test(NAME feeling
  COMMAND feelingtest --conf=${CMAKE_CURRENT_BINARY_DIR}/feeling/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/feeling)

# A hard landing damages a car, but a normal jump doesn't.
add_executable(landingtest landingtest.cpp)
target_link_libraries(landingtest PRIVATE us_simulation)
add_test_conf(landing)
add_test(NAME landing
  COMMAND landingtest --conf=${CMAKE_CURRENT_BINARY_DIR}/landing/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/landing)

# The sound of electric cars.
add_executable(electrictest electrictest.cpp)
target_link_libraries(electrictest PRIVATE us_simulation)
add_test_conf(electric)
add_test(NAME electric
  COMMAND electrictest --conf=${CMAKE_CURRENT_BINARY_DIR}/electric/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/electric)

# One can't drive through the parked cars.
add_executable(parkedcartest parkedcartest.cpp)
target_link_libraries(parkedcartest PRIVATE us_simulation)
add_test_conf(parkedcar)
add_test(NAME parkedcar
  COMMAND parkedcartest --conf=${CMAKE_CURRENT_BINARY_DIR}/parkedcar/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/parkedcar)

# The water stops the engine, and the car gets back to the road.
add_executable(watertest watertest.cpp)
target_link_libraries(watertest PRIVATE us_simulation)
add_test_conf(water)
add_test(NAME water
  COMMAND watertest --conf=${CMAKE_CURRENT_BINARY_DIR}/water/test.conf
  WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/water)
