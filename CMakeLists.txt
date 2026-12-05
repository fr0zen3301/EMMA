cmake_minimum_required(VERSION 3.28)
project(nbody VERSION 3.0.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # Read every source file as UTF-8
    add_compile_options(/utf-8)
endif()

# Lets CMake 4 build the downloaded libraries
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)

# Use an installed SFML 3 if there is one (Homebrew on macOS)
find_package(SFML 3 COMPONENTS Graphics Window System QUIET)
if(NOT SFML_FOUND)
    message(STATUS "SFML 3 not installed, building it from source")
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG 3.0.1
        GIT_SHALLOW ON
        EXCLUDE_FROM_ALL
        SYSTEM)
    FetchContent_MakeAvailable(SFML)
endif()

FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui
    GIT_TAG v1.91.6
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(imgui)

set(IMGUI_DIR ${imgui_SOURCE_DIR})
set(IMGUI_SFML_FIND_SFML OFF)
FetchContent_Declare(imgui-sfml
    GIT_REPOSITORY https://github.com/SFML/imgui-sfml
    GIT_TAG v3.0
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(imgui-sfml)

# The engine: physics, time, downloads and dates. No graphics, so the tests don't need SFML
add_library(emma_core STATIC
    engine/src/Simulation.cpp
    engine/src/World.cpp
    engine/src/Gravity.cpp
    engine/src/VerletIntegrator.cpp
    engine/src/IAS15Integrator.cpp
    engine/src/Collisions.cpp
    engine/src/Presets.cpp
    engine/src/Clock.cpp
    engine/src/Body.cpp
    engine/src/NeutronStar.cpp
    engine/src/Octree.cpp
    engine/src/Calendar.cpp
    engine/src/Horizons.cpp
    engine/src/Http.cpp
    engine/src/Spin.cpp)
target_include_directories(emma_core
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/engine/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/engine/src)
if(WIN32)
    target_link_libraries(emma_core PUBLIC winhttp)  # Windows' built-in HTTPS
endif()

# The app: the window, drawing and the sidebar
add_executable(nbody
    app/main.cpp
    app/Renderer.cpp
    app/Ui.cpp)
target_link_libraries(nbody PRIVATE emma_core SFML::Graphics ImGui-SFML::ImGui-SFML)

if(MSVC)
    # Release builds don't open a console window
    target_link_options(nbody PRIVATE
        $<$<CONFIG:Release>:/SUBSYSTEM:WINDOWS>
        $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>)
endif()

if(APPLE)
    # An app bundle, build/nbody.app, so macOS reads app/Info.plist.in. Its NSHighResolutionCapable
    # is what makes SFML ask for a full-resolution framebuffer on a Retina screen
    set_target_properties(nbody PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/app/Info.plist.in
        MACOSX_BUNDLE_BUNDLE_NAME "EMMA"
        MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.emma.nbody"
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION})
endif()

# Copy the fonts and textures next to the program on every build, so a changed texture gets
# there even when no code changed. Only files that differ are copied
add_custom_target(assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/fonts $<TARGET_FILE_DIR:nbody>/fonts
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/textures $<TARGET_FILE_DIR:nbody>/textures
    VERBATIM)
add_dependencies(nbody assets)

# Physics tests. Run: ctest --test-dir build -C Release --output-on-failure
enable_testing()
add_executable(physics_tests tests/physics_tests.cpp)
target_link_libraries(physics_tests PRIVATE emma_core)
foreach(test calendar horizons_parse horizons_reply j2000_start earth_year conservation close_pass head_on_merge
             barnes_hut dominant_body trail_smoothness clock ias15_earth_year ias15_conservation
             ias15_close_pass ias15_head_on_merge ias15_guard crowded_close_pass inclination
             galactic_frame black_hole_radius black_hole_shadow black_hole_photon_sphere black_hole_bending
             black_hole_doppler body_spin black_hole_horizon black_hole_swallow neutron_star_body
             neutron_star_grows neutron_star_collapse neutron_star_apparent_radius mercury_precession
             s2_precession pair_softening circular_pair peters_inspiral gw170817_band neutron_star_field_lines
             neutron_star_merger sky_direction neutron_star_tides sky_elsewhere quasar_beaming
             eddington_luminosity quasar_3c273 quasar_drift kerr_orbits millers_planet kerr_light kerr_disk kerr_spin_cap
             lense_thirring_lageos lense_thirring_orbit lense_thirring_no_work galaxy_model_masses
             galaxy_model_shape galaxy_sky_light galaxy_face_map)
    add_test(NAME ${test} COMMAND physics_tests ${test})
endforeach()

# View tests: the camera, the galaxy view and the bent grid. Separate, because they need SFML
add_executable(view_tests tests/view_tests.cpp)
target_include_directories(view_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/app)
target_link_libraries(view_tests PRIVATE emma_core SFML::Graphics)
# Where the project folder is, so tests can find textures/sky.jpg from any working folder
target_compile_definitions(view_tests PRIVATE EMMA_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
foreach(test camera_round_trip camera_clip camera_zoom camera_pan camera_pick_misses camera_fit
             camera_galactic_scale sun_path sheet_clocks sheet_ball sheet_falling sheet_center_clock
             galaxy_click camera_keep_out sky_orientation)
    add_test(NAME ${test} COMMAND view_tests ${test})
endforeach()
