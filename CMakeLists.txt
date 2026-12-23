cmake_minimum_required(VERSION 3.20)
set(TARGET xmesh)
if(NOT CMAKE_TOOLCHAIN_FILE AND NOT DEFINED CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER clang++) # A toolchain (ex: cmake/toolchain/mingw-w64.cmake) or -DCMAKE_CXX_COMPILER wins
endif()
project(${TARGET} VERSION 1.2.0 LANGUAGES CXX)

# =========================
# Options
# =========================
option(XMESH_STABLE_RELEASE "Channel as stable release" OFF)
option(XMESH_GUI "Window of xmesh (Qt 6), when Qt is found" ON)
option(XMESH_OPENCV "Printed markers and turntable masks (OpenCV), when it is found" ON)
option(BUILD_TESTS "Build unit tests" OFF)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}) # TARGET destination
add_compile_definitions(XMESH_VERSION="${PROJECT_VERSION}")

# =========================
# Requirement
# =========================
find_package(utils 5.0.0 CONFIG REQUIRED) # Check utils dependencies existance
find_package(Threads REQUIRED)
find_package(libx 0.6 CONFIG REQUIRED COMPONENTS app design security net web OPTIONAL_COMPONENTS ui) # Shared parts of the x applications

set(XMESH_WITH_GUI OFF)
if(XMESH_GUI)
    find_package(Qt6 6.4 QUIET COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets) # Window and its 3D view
    if(Qt6_FOUND AND TARGET x::ui)
        set(XMESH_WITH_GUI ON)
    else()
        message(STATUS "Window of xmesh skipped: Qt 6 or x::ui not found")
    endif()
endif()

set(XMESH_WITH_OPENCV OFF)
if(XMESH_OPENCV)
    find_package(OpenCV QUIET COMPONENTS core imgcodecs imgproc objdetect) # ArUco detector in objdetect since 4.7
    if(OpenCV_FOUND AND OpenCV_VERSION VERSION_GREATER_EQUAL 4.7)
        set(XMESH_WITH_OPENCV ON)
    else()
        message(STATUS "Printed markers and turntable masks skipped: OpenCV 4.7 or above not found")
    endif()
endif()

# Ccache
find_program(CCACHE_PROGRAM ccache)
if (CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE_PROGRAM})
endif()

# =========================
# Warnings
# =========================
add_compile_options(
    -W
    -Wall
    -Wextra
    -Wpedantic
    -Wunused-parameter
    -Wshadow
    -Wuninitialized
)

# =========================
# Sources
# =========================
set(SRC
    # Entry
    src/xmesh/app/main.cpp

    ## App
    src/xmesh/app/commands.cpp
    src/xmesh/app/edit.cpp
    src/xmesh/app/doctor.cpp
    src/xmesh/app/link.cpp

    ## Ui
    src/xmesh/ui/Interrupt.cpp

    ## Ui (sub-part: tty)
    src/xmesh/ui/tty/progress.cpp
    src/xmesh/ui/tty/menu.cpp
    src/xmesh/ui/tty/node.cpp

    ## Ui (sub-part: web)
    src/xmesh/ui/web/web.cpp
)

set(SRC_SHARED
    ## App
    src/xmesh/app/options.cpp
    src/xmesh/app/parse.cpp

    ## Core (sub-part: geometry)
    src/xmesh/core/geometry/align.cpp
    src/xmesh/core/geometry/PointTree.cpp
    src/xmesh/core/geometry/triangle.cpp

    ## Core (sub-part: mesh)
    src/xmesh/core/mesh/Mesh.cpp
    src/xmesh/core/mesh/pick.cpp
    src/xmesh/core/mesh/topology.cpp
    src/xmesh/core/mesh/cleanup.cpp
    src/xmesh/core/mesh/decimate.cpp
    src/xmesh/core/mesh/solid.cpp
    src/xmesh/core/mesh/merge.cpp
    src/xmesh/core/mesh/measure.cpp
    src/xmesh/core/mesh/floorplan.cpp
    src/xmesh/core/mesh/compare.cpp

    ## Core (sub-part: export)
    src/xmesh/core/export/files.cpp
    src/xmesh/core/export/glb.cpp
    src/xmesh/core/export/obj.cpp
    src/xmesh/core/export/ply.cpp
    src/xmesh/core/export/splat.cpp
    src/xmesh/core/export/plan.cpp

    ## Core (sub-part: capture)
    src/xmesh/core/capture/zip.cpp
    src/xmesh/core/capture/Capture.cpp
    src/xmesh/core/capture/import.cpp
    src/xmesh/core/capture/record.cpp
    src/xmesh/core/capture/masks.cpp

    ## Core (sub-part: recon, everything that knows the engines)
    src/xmesh/core/recon/Pipeline.cpp
    src/xmesh/core/recon/engines.cpp
    src/xmesh/core/recon/sparse.cpp
    src/xmesh/core/recon/colmap.cpp
    src/xmesh/core/recon/openmvs.cpp
    src/xmesh/core/recon/alicevision.cpp
    src/xmesh/core/recon/brush.cpp

    ## Core (sub-part: scale)
    src/xmesh/core/scale/scale.cpp
    src/xmesh/core/scale/marker.cpp

    ## Core (sub-part: project)
    src/xmesh/core/project/settings.cpp
    src/xmesh/core/project/Project.cpp
    src/xmesh/core/project/build.cpp
    src/xmesh/core/project/edit.cpp
    src/xmesh/core/project/compare.cpp
    src/xmesh/core/project/summary.cpp

    ## Core (sub-part: compute, the link between a phone, a machine and the one that computes)
    src/xmesh/core/compute/Tokens.cpp
    src/xmesh/core/compute/UploadStore.cpp
    src/xmesh/core/compute/JobQueue.cpp
    src/xmesh/core/compute/runner.cpp
    src/xmesh/core/compute/Session.cpp
    src/xmesh/core/compute/HttpApi.cpp
    src/xmesh/core/compute/Node.cpp
    src/xmesh/core/compute/Client.cpp

    ## Ui (sub-part: parts without a window nor a server, tested)
    src/xmesh/ui/web/Api.cpp
    src/xmesh/ui/gui/Orbit.cpp
    src/xmesh/ui/gui/texts.cpp

    ## Platform
    src/xmesh/platform/gpu.cpp
)

# Platform (sub-part: one folder per system)
if(WIN32)
    list(APPEND SRC_SHARED
        src/xmesh/platform/windows/camera.cpp
        src/xmesh/platform/windows/machine.cpp
    )
else()
    list(APPEND SRC_SHARED
        src/xmesh/platform/linux/camera.cpp
        src/xmesh/platform/linux/machine.cpp
    )
endif()

# Vision: with OpenCV, or the answer "not built in"
if(XMESH_WITH_OPENCV)
    list(APPEND SRC_SHARED src/xmesh/core/vision/opencv.cpp)
else()
    list(APPEND SRC_SHARED src/xmesh/core/vision/none.cpp)
endif()

# Window: with Qt, or the answer "not built in"
if(XMESH_WITH_GUI)
    list(APPEND SRC
        ## Ui (sub-part: gui)
        src/xmesh/ui/gui/gui.cpp
        src/xmesh/ui/gui/ModelView.cpp
        src/xmesh/ui/gui/window/MainWindow.cpp
        src/xmesh/ui/gui/window/tasks.cpp
        src/xmesh/ui/gui/window/scale.cpp
        src/xmesh/ui/gui/window/measure.cpp
        src/xmesh/ui/gui/window/files.cpp
        src/xmesh/ui/gui/window/edit.cpp
        src/xmesh/ui/gui/window/compare.cpp
    )
else()
    list(APPEND SRC src/xmesh/ui/gui/none.cpp)
endif()

add_library(${TARGET}_lib STATIC ${SRC_SHARED})
add_executable(${TARGET} ${SRC})

include(${libx_CMAKE_DIR}/XBuildTypes.cmake)
x_web_pack(${TARGET} FOLDER ${CMAKE_SOURCE_DIR}/web NAME xmesh) # 3D viewer of the web interface

# =========================
# Special Targets
# =========================
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# =========================
# Release (build ...)
# =========================
add_custom_target(release
    COMMAND ${CMAKE_COMMAND} -S ${CMAKE_SOURCE_DIR} -B ${CMAKE_BINARY_DIR} -DCMAKE_BUILD_TYPE=Optimized
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${TARGET}
    VERBATIM
)

# =========================
# Dependencies
# =========================
target_include_directories(${TARGET}_lib PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(${TARGET}_lib PUBLIC
    utils::utils
    x::app
    x::design
    x::net
    x::security
    x::web
    Threads::Threads
)
if(XMESH_WITH_OPENCV)
    target_include_directories(${TARGET}_lib SYSTEM PRIVATE ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(${TARGET}_lib PRIVATE ${OpenCV_LIBS})
endif()
target_link_libraries(${TARGET} PRIVATE ${TARGET}_lib)
if(XMESH_WITH_GUI)
    target_link_libraries(${TARGET} PRIVATE
        x::ui
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::OpenGL
        Qt6::OpenGLWidgets
    )
endif()
if(WIN32)
    target_link_options(${TARGET} PRIVATE -static-libgcc -static-libstdc++) # no MinGW runtime dll
endif()

# =========================
# Modes
# =========================
x_build_types(${TARGET}_lib)
x_build_types(${TARGET})

# =========================
# Installation
# =========================
include(GNUInstallDirs)
install(TARGETS ${TARGET} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/${TARGET})

# =========================
# Utils
# =========================
add_custom_target(get_unregistered_files
    COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/cmake/scripts/unregistered.cmake
    COMMENT "Sources of src/ and tests/ missing from the CMake lists"
    VERBATIM
)

# =========================
# Package Building
# =========================
include(${libx_CMAKE_DIR}/XPackaging.cmake)
x_packaging_begin(
    FILE ${TARGET}
    URL https://github.com/TsukiNi22/xmesh
    STABLE ${XMESH_STABLE_RELEASE}
    RELEASE "${PACKAGE_RELEASE}"
)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON) # Qt, OpenCV and OpenSSL as named by the distribution that builds
x_package(NAME ${TARGET} SUMMARY "Photos or a phone walk-through to a 3D file at real scale"
    ARCH qt6-base opencv openssl
)
x_packaging_end()
