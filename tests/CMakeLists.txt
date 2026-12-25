set(TARGET unit_tests)

# =========================
# Compilateur & Standard
# =========================
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}) # TARGET destination

# =========================
# Requirement
# =========================
if(CMAKE_CROSSCOMPILING)
    find_package(GTest CONFIG QUIET) # built for the target in the sysroot (ex: mingw64-unit-tests image)
endif()
if(CMAKE_CROSSCOMPILING AND NOT GTest_FOUND)
    # No GTest package for the target (ex: MinGW): built from the sources
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
        DOWNLOAD_EXTRACT_TIMESTAMP ON
    )
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
elseif(NOT CMAKE_CROSSCOMPILING)
    find_package(GTest REQUIRED)
endif()

# =========================
# Sources
# =========================
set(SRC
    ## App
    app/options.cpp
    app/parse.cpp

    ## Core (sub-part: geometry)
    core/geometry/Vector.cpp
    core/geometry/align.cpp
    core/geometry/PointTree.cpp

    ## Core (sub-part: mesh)
    core/mesh/Mesh.cpp
    core/mesh/pick.cpp
    core/mesh/topology.cpp
    core/mesh/cleanup.cpp
    core/mesh/decimate.cpp
    core/mesh/solid.cpp
    core/mesh/merge.cpp
    core/mesh/measure.cpp
    core/mesh/floorplan.cpp
    core/mesh/compare.cpp

    ## Core (sub-part: export)
    core/export/formats.cpp
    core/export/splat.cpp
    core/export/plan.cpp

    ## Core (sub-part: capture)
    core/capture/zip.cpp
    core/capture/Capture.cpp
    core/capture/import.cpp
    core/capture/masks.cpp

    ## Core (sub-part: recon)
    core/recon/engines.cpp
    core/recon/Pipeline.cpp
    core/recon/sparse.cpp

    ## Core (sub-part: scale)
    core/scale/scale.cpp

    ## Core (sub-part: project)
    core/project/Project.cpp
    core/project/job.cpp
    core/project/build.cpp
    core/project/edit.cpp
    core/project/compare.cpp

    ## Core (sub-part: compute)
    core/compute/Tokens.cpp
    core/compute/file_piece.cpp
    core/compute/UploadStore.cpp
    core/compute/JobQueue.cpp
    core/compute/question.cpp
    core/compute/Session.cpp
    core/compute/Node.cpp
    core/compute/HttpApi.cpp
    core/compute/Client.cpp

    ## Ui
    ui/web/Api.cpp
    ui/gui/Orbit.cpp

    ## Platform
    platform/camera.cpp
)
if(XMESH_WITH_OPENCV)
    ## Core (sub-part: vision), and what reads photos
    list(APPEND SRC core/vision/markers.cpp core/project/marker.cpp)
endif()
add_executable(${TARGET} ${SRC})

# =========================
# Dependencies
# =========================
target_include_directories(${TARGET} PRIVATE .)
target_link_libraries(${TARGET} PRIVATE ${PROJECT_NAME}_front GTest::gtest GTest::gtest_main)
if(XMESH_WITH_OPENCV)
    target_include_directories(${TARGET} SYSTEM PRIVATE ${OpenCV_INCLUDE_DIRS}) # the tests render their photos
    target_link_libraries(${TARGET} PRIVATE ${OpenCV_LIBS})
endif()
if(WIN32)
    target_link_options(${TARGET} PRIVATE -static-libgcc -static-libstdc++) # Qt stays in its dll
endif()

# =========================
# Modes
# =========================
target_compile_options(${TARGET} PRIVATE -g -ggdb3)
if(NOT WIN32)
    target_compile_options(${TARGET} PRIVATE $<$<CONFIG:Asan>:-fsanitize=address -fno-omit-frame-pointer>)
    target_link_options(${TARGET} PRIVATE $<$<CONFIG:Asan>:-fsanitize=address>)
endif()

include(GoogleTest)
if(CMAKE_CROSSCOMPILING)
    # Listed when ctest runs (CMAKE_CROSSCOMPILING_EMULATOR, ex: wine), not at the build
    gtest_discover_tests(${TARGET}
        DISCOVERY_MODE PRE_TEST
        DISCOVERY_TIMEOUT 120 # first start of wine
    )
else()
    gtest_discover_tests(${TARGET})
endif()
